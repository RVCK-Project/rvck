// SPDX-License-Identifier: GPL-2.0
/*
 * dup page tables for NUMA node
 *
 * Per-node replica of the kernel text, plus the per-mm per-node pgd
 * selection that lets each CPU's instruction fetches hit its own node's
 * local physical copy.
 */

#include <asm/dup_pgd.h>
#include <asm/fixmap.h>
#include <asm/mmu_context.h>
#include <asm/page.h>
#include <asm/pgalloc.h>
#include <asm/pgtable.h>
#include <asm/sbi.h>
#include <asm/sections.h>
#include <asm/tlbflush.h>

#include <linux/cpumask.h>
#include <linux/debugfs.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <linux/memory.h>
#include <linux/mm.h>
#include <linux/mmap_lock.h>
#include <linux/mmzone.h>
#include <linux/nodemask.h>
#include <linux/printk.h>
#include <linux/sched.h>
#include <linux/sched/mm.h>
#include <linux/sched/signal.h>
#include <linux/sched/stat.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/static_key.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <linux/workqueue.h>

#define dup_info(fmt, arg...)	pr_info("dup-pgt: " fmt, ##arg)
#define dup_warn(fmt, arg...)	pr_warn("dup-pgt: " fmt, ##arg)
#define dup_err(fmt, arg...)	pr_err("dup-pgt: " fmt, ##arg)

#ifdef DUP_DEBUG
static bool dbg;
#define dup_dbg(fmt, arg...)	do { if (dbg) pr_info("dup-pgt: " fmt, ##arg); } while (0)
#else
#define dup_dbg(fmt, arg...)	do { } while (0)
#endif

/* dupktext_reserved: the feature is up (replicas populated, per-node
 * templates built, selection live). Set once at boot in dupktext_reserve()
 * and never cleared. Single gate for every path: switch_mm table selection,
 * patch mirroring, permission re-sync, module-mapping replay.
 *
 * There is no runtime on/off switch. The feature is compiled in but inert
 * until the boot parameter selects a mode: dupktext=on builds per-node
 * tables lazily for every mm, one per replica node it actually runs
 * on (placement-driven), and dupktext=off (the default when no
 * parameter is given) skips the reservation and leaves this branch off.
 */
DEFINE_STATIC_KEY_FALSE(dupktext_reserved);

/* Global boot mode, set once by dupktext_setup and immutable afterwards:
 * DUPKTEXT_MODE_OFF (default, also the no-parameter behaviour) skips the
 * reservation entirely (dupktext_reserve() then leaves the static branch
 * off, so every path stays inert); DUPKTEXT_MODE_ON builds per-node
 * tables lazily for every mm, one per replica node the mm actually
 * runs on - placement-driven, no affinity judgement. */
static int dupktext_boot_mode = DUPKTEXT_MODE_OFF;

static const char *dupktext_mode_name(int mode)
{
	switch (mode) {
	case DUPKTEXT_MODE_ON:	return "on";
	default:		return "off";
	}
}

/* Per-node state. Index by NUMA node id (<= MAX_DUP_PGD_NODES). */
struct dup_pgtable_data dup_pgt[MAX_DUP_PGD_NODES];

/* Number of online nodes, cached right after the boot gate: per-mm slot
 * loops and the build bitmap use this instead of MAX_DUP_PGD_NODES, so a
 * 2-node system scans 2 slots, not 16. num_online_nodes() is the only
 * correct source here:
 *  - nr_node_ids is computed later (mm_core_init, after setup_arch) and
 *    still holds MAX_NUMNODES at this call site;
 *  - num_possible_nodes() happens to be equal (drivers/base/arch_numa.c
 *    onlines every parsed node and sets node_possible_map to the same
 *    mask in one loop, so possible == online here), but online is the
 *    set the gate bounds and reserve iterates - the span must be the
 *    same set. Under the density premise (QEMU contiguous, ACPI
 *    first_unset_node) num_online_nodes() == max node id + 1, and ids
 *    beyond it never get a replica, so skipping them is exact. */
static unsigned int dup_node_span;


/* Debug knob surfaced via debugfs. */
static unsigned long dup_addr_show;

/* =========================================================================
 * Range / PGD-entry checks
 * ======================================================================= */

bool dup_pgd_mapping_check(unsigned long start, unsigned long end)
{
	unsigned long last = end > start ? end - 1 : start;

	/* Only the PGD entry that holds the kernel text needs special
	 * handling; any range outside it can keep using swapper_pg_dir's
	 * entry verbatim. Note the ktext slot is NOT ktext-only under
	 * SV48/SV57 (modules share it, see the erratum note at
	 * arch_sync_kernel_mappings below) - which is exactly why the
	 * whole slot gets the private-subtree treatment and this check
	 * filters by slot, not by the ktext span.
	 *
	 * pgd_populate_kernel()/p4d_populate_kernel() notify with
	 * end == start; treat that as the single address @start.
	 */
	if (pgd_index(start) > KTEXT_PGD_INDEX ||
	    pgd_index(last) < KTEXT_PGD_INDEX)
		return false;

	/* A caller range may span several PGD slots; the replay helpers
	 * clamp it to the ktext slot instead of requiring it to fit. */
	return true;
}

/* =========================================================================
 * Page-table page allocation (node-local)
 * ======================================================================= */

/* Allocate a zeroed page-table page on @nid.
 *
 * The vmalloc replay (arch_sync_kernel_mappings <- __vmap_pages_range)
 * reaches here with vmap_area_lock held and irqs off, where a blocking
 * allocation is illegal - caught as sleeping-function-called-from-
 * invalid-context on a PREEMPT_COUNT build (insmod under module churn).
 * There the allocation drops to GFP_ATOMIC: on failure the subtree stays
 * stale until the next sync re-walks the whole slot (the replay is
 * idempotent, and module loading follows up with preemptible
 * set_memory_* replays) - exactly the failed-replay contract that
 * arch_sync_kernel_mappings documents and warns about.
 *
 * Without CONFIG_PREEMPT_COUNT preemptible() is a constant false, which
 * would silently demote every caller (incl. the sleepable build paths)
 * to GFP_ATOMIC - gate so !PREEMPT_COUNT keeps the blocking gfp. */
static void *dup_page_alloc_node(int nid)
{
	bool can_block = IS_ENABLED(CONFIG_PREEMPT_COUNT) ? preemptible()
							  : true;
	gfp_t gfp = can_block ? GFP_PGTABLE_KERNEL : (GFP_ATOMIC | __GFP_ZERO);
	struct page *page;

	page = alloc_pages_node(nid, gfp, 0);
	if (!page)
		return NULL;

	memset(page_address(page), 0, PAGE_SIZE);
	smp_wmb();
	return page_address(page);
}

/* =========================================================================
 * Runtime page-table subtree duplication (M1 core)
 *
 * Cannot reuse create_pgd_mapping()/pt_ops - they are __initdata/__init and
 * freed after boot (see design doc 11.1). This is a self-contained runtime
 * walker that copies the swapper_pg_dir subtree for [start,end] into the
 * per-node dup_pgd, redirecting leaf PFNs to this node's ktext replica.
 * ======================================================================= */

/* Translate an original ktext physical address to this node's replica PA.
 * For a reuse node (kernel image already local), replica == original. */
static phys_addr_t dup_ktext_to_replica_pa(int nid, phys_addr_t orig_pa)
{
	return dup_pgt[nid].ktext_paddr +
	       (orig_pa - __pa_symbol(_text));
}

/* True if a leaf mapping of @size bytes at @addr overlaps the per-node
 * replica span [_text, _text + DUP_KTEXT_SIZE). Only such leaves are
 * redirected to the replica; the rest of the kernel image (init/rodata/
 * data/bss) shares swapper's mapping verbatim.
 *
 * Block-INTERSECTION, not containment: unlike arm64's 2M-aligned _text,
 * RISC-V _text carries a phase inside its 2M block (the Image header
 * precedes _text), so the FIRST 2M block starts below _text. Its
 * [_text, block-end) part belongs to the replica span and must execute
 * from the replica; the reservation pads the replica base with the same
 * leading phase for exactly this (see dupktext_reserve_replicas). The span END is
 * 2M-aligned (__init_begin = ALIGN(SECTION_ALIGN)), so no leaf can stick
 * out past that edge. */
static bool dup_addr_in_ktext(int nid, unsigned long addr,
			      unsigned long size)
{
	if (dup_pgt[nid].reuse)
		return false;	/* everything shares the original mapping */
	return addr + size > (unsigned long)_text &&
	       addr < (unsigned long)_text + DUP_KTEXT_SIZE;
}

/*
 * A ktext leaf must continue to map the running kernel image to this
 * node's replica.  The source leaf is still expected to describe the
 * original image; a changed PFN means the source mapping was replaced by
 * something else (for example the original page on a mirror node) and
 * must not be propagated into the replica subtree.
 */
static bool dup_ktext_source_pa_valid(int nid, unsigned long addr,
				      phys_addr_t src_pa)
{
	phys_addr_t expected;

	if (addr >= (unsigned long)_text)
		expected = __pa_symbol(_text) +
			   (addr - (unsigned long)_text);
	else
		expected = __pa_symbol(_text) -
			   ((unsigned long)_text - addr);

	if (unlikely(src_pa != expected)) {
		pr_warn_once("dup-pgt: node %d ktext mapping %px has unexpected source PA %pa (expected %pa); keeping existing replica mapping\n",
			     nid, (void *)addr, &src_pa, &expected);
		return false;
	}
	return true;
}

static int dup_pte(int nid, pmd_t *dst_pmdp, pmd_t *src_pmdp,
		   unsigned long start, unsigned long end)
{
	pte_t *src_ptep, *dst_ptep;
	unsigned long addr;

	if (pmd_none(READ_ONCE(*dst_pmdp)) || pmd_leaf(READ_ONCE(*dst_pmdp))) {
		dst_ptep = dup_page_alloc_node(nid);
		if (!dst_ptep)
			return -ENOMEM;
		pmd_populate_kernel(&init_mm, dst_pmdp, dst_ptep);
		/* A new PTE table must be filled for the whole PMD: the
		 * source PMD may just have been split from a huge leaf, so
		 * entries outside the replayed sub-range are live too. */
		start = ALIGN_DOWN(start, PMD_SIZE);
		end = start + PMD_SIZE;
	}

	addr = start;
	dst_ptep = pte_offset_kernel(dst_pmdp, start);
	src_ptep = pte_offset_kernel(src_pmdp, start);
	do {
		pte_t pte = READ_ONCE(*src_ptep);

		if (pte_none(pte)) {
			if (dup_addr_in_ktext(nid, addr, PAGE_SIZE)) {
				pr_warn_once("dup-pgt: node %d ktext PTE %px unexpectedly cleared; keeping existing replica mapping\n",
					     nid, (void *)addr);
				continue;
			}
			/* Source entry went away (vunmap/vfree): drop the
			 * copy too, or the subtree keeps a stale present
			 * entry pointing at a freed page - walked silently,
			 * no fault ever fires to repair it. */
			if (!pte_none(READ_ONCE(*dst_ptep)))
				pte_clear(&init_mm, addr, dst_ptep);
			continue;
		}
		{
			pte_t newpte = pte;

			if (dup_addr_in_ktext(nid, addr, PAGE_SIZE)) {
				phys_addr_t replica;
				pgprot_t prot;

				if (!dup_ktext_source_pa_valid(nid, addr,
						(phys_addr_t)pte_pfn(pte) << PAGE_SHIFT))
					continue;
				replica = dup_ktext_to_replica_pa(nid,
						(phys_addr_t)pte_pfn(pte) << PAGE_SHIFT);
				prot = pte_pgprot(pte);
				newpte = pfn_pte(PFN_DOWN(replica), prot);
			}
			/* The whole ktext PGD slot is replayed on every
			 * vmalloc/module change; most entries (ktext and
			 * the rest of the kernel image in particular) are
			 * unchanged. Skip the redundant store. */
			if (pte_val(READ_ONCE(*dst_ptep)) !=
			    pte_val(newpte))
				set_pte(dst_ptep, newpte);
		}
	} while (dst_ptep++, src_ptep++, addr += PAGE_SIZE, addr != end);

	return 0;
}

static int dup_pmd(int nid, pud_t *dst_pudp, pud_t *src_pudp,
		   unsigned long start, unsigned long end)
{
	pmd_t *src_pmdp, *dst_pmdp;
	unsigned long next, addr;

	if (pud_none(READ_ONCE(*dst_pudp)) || pud_leaf(READ_ONCE(*dst_pudp))) {
		dst_pmdp = dup_page_alloc_node(nid);
		if (!dst_pmdp)
			return -ENOMEM;
		pud_populate(&init_mm, dst_pudp, dst_pmdp);
		/* Filling a fresh PMD table must cover the complete PUD
		 * entry: a 1G leaf split, or a sibling PMD mapping outside
		 * the replayed sub-range, would otherwise stay missing.
		 * Under SV39 the PUD is folded and dst_pudp is the
		 * pre-populated synthetic root, so this path never runs
		 * there and PMD-granular replays stay PMD-granular. */
		start = ALIGN_DOWN(start, PUD_SIZE);
		end = start + PUD_SIZE;
	}
	addr = start;
	dst_pmdp = pmd_offset(dst_pudp, start);
	src_pmdp = pmd_offset(src_pudp, start);
	do {
		pmd_t pmd = READ_ONCE(*src_pmdp);

		next = pmd_addr_end(addr, end);
		if (pmd_none(pmd)) {
			if (dup_addr_in_ktext(nid, addr, PMD_SIZE)) {
				pr_warn_once("dup-pgt: node %d ktext PMD %px unexpectedly cleared; keeping existing replica mapping\n",
					     nid, (void *)addr);
				continue;
			}
			/* Source went away (vunmap): drop the copy as well,
			 * same rationale as the pte-level clear above. */
			if (!pmd_none(READ_ONCE(*dst_pmdp)))
				pmd_clear(dst_pmdp);
			continue;
		}

		if (pmd_leaf(pmd)) {
			/* 2M block mapping: redirect to replica if it covers
			 * the ktext span; otherwise share the original entry
			 * verbatim (init/rodata/data/bss must stay mapped in
			 * the dup subtree too - the whole PGD slot replaces
			 * swapper's, not just the ktext blocks). */
			pmd_t newpmd = pmd;

			if (dup_addr_in_ktext(nid, addr, PMD_SIZE)) {
				phys_addr_t replica;
				pgprot_t prot;

				if (!dup_ktext_source_pa_valid(nid, addr,
						(phys_addr_t)pmd_pfn(pmd) << PAGE_SHIFT))
					continue;
				replica = dup_ktext_to_replica_pa(nid,
						(phys_addr_t)pmd_pfn(pmd) << PAGE_SHIFT);
				prot = __pgprot(pmd_val(pmd) & ~_PAGE_PFN_MASK);
				newpmd = pfn_pmd(PFN_DOWN(replica), prot);
			}
			if (pmd_val(READ_ONCE(*dst_pmdp)) !=
			    pmd_val(newpmd))
				set_pmd(dst_pmdp, newpmd);
		} else {
			if (dup_pte(nid, dst_pmdp, src_pmdp, addr, next))
				return -ENOMEM;
		}
	} while (dst_pmdp++, src_pmdp++, addr = next, addr != end);

	return 0;
}

static int dup_pud(int nid, p4d_t *dst_p4dp, p4d_t *src_p4dp,
		   unsigned long start, unsigned long end)
{
	pud_t *src_pudp, *dst_pudp;
	unsigned long next, addr;

	if (p4d_none(READ_ONCE(*dst_p4dp))) {
		dst_pudp = dup_page_alloc_node(nid);
		if (!dst_pudp)
			return -ENOMEM;
		p4d_populate(&init_mm, dst_p4dp, dst_pudp);
		/* Filling a fresh PUD table must cover the complete P4D
		 * entry (SV57 only; under SV48/SV39 the P4D is folded and
		 * this branch does not allocate). */
		start = ALIGN_DOWN(start, P4D_SIZE);
		end = start + P4D_SIZE;
	}
	addr = start;
	dst_pudp = pud_offset(dst_p4dp, start);
	src_pudp = pud_offset(src_p4dp, start);
	do {
		pud_t pud = READ_ONCE(*src_pudp);

		next = pud_addr_end(addr, end);
		if (pud_none(pud)) {
			if (dup_addr_in_ktext(nid, addr, PUD_SIZE)) {
				pr_warn_once("dup-pgt: node %d ktext PUD %px unexpectedly cleared; keeping existing replica mapping\n",
					     nid, (void *)addr);
				continue;
			}
			/* Source went away (vunmap): drop the copy as well,
			 * same rationale as the pte-level clear above. */
			if (!pud_none(READ_ONCE(*dst_pudp)))
				pud_clear(dst_pudp);
			continue;
		}

		if (pud_leaf(pud)) {
			/* A 1G leaf covering ktext cannot be redirected
			 * wholesale (it is larger than the ktext span and
			 * would also redirect unrelated mappings), so keep
			 * any existing replica mapping and warn instead of
			 * exposing the original page on this node.  The
			 * kernel image is mapped with 2M leaves, so this is
			 * not expected in practice. */
			if (dup_addr_in_ktext(nid, addr, PUD_SIZE)) {
				pr_warn_once("dup-pgt: node %d ktext covered by a 1G leaf %px; keeping existing replica mapping\n",
					     nid, (void *)addr);
				continue;
			}
			if (pud_val(READ_ONCE(*dst_pudp)) != pud_val(pud))
				set_pud(dst_pudp, pud);
		} else {
			if (dup_pmd(nid, dst_pudp, src_pudp, addr, next))
				return -ENOMEM;
		}
	} while (dst_pudp++, src_pudp++, addr = next, addr != end);

	return 0;
}

static int dup_p4d(int nid, pgd_t *dst_pgdp, pgd_t *src_pgdp,
		   unsigned long start, unsigned long end)
{
	p4d_t *src_p4dp, *dst_p4dp;
	unsigned long next, addr = start;

	/* Under SV57 (5-level), a fresh dup_pgd entry is still none:
	 * p4d_offset(dst_pgdp, ...) would dereference the zero entry as
	 * a table pointer (__va(0)). Allocate and link the p4d table
	 * first. Under 4-level folding p4d_offset() returns dst_pgdp
	 * itself, so no table is needed. */
	if (pgtable_l5_enabled && pgd_none(READ_ONCE(*dst_pgdp))) {
		p4d_t *p4dp = dup_page_alloc_node(nid);

		if (!p4dp)
			return -ENOMEM;
		pgd_populate(&init_mm, dst_pgdp, p4dp);
	}

	dst_p4dp = p4d_offset(dst_pgdp, start);
	src_p4dp = p4d_offset(src_pgdp, start);
	do {
		next = p4d_addr_end(addr, end);
		if (p4d_none(READ_ONCE(*src_p4dp))) {
			if (dup_addr_in_ktext(nid, addr, P4D_SIZE)) {
				pr_warn_once("dup-pgt: node %d ktext P4D %px unexpectedly cleared; keeping existing replica mapping\n",
					     nid, (void *)addr);
				continue;
			}
			/* Source went away (vunmap): drop the copy as well,
			 * same rationale as the pte-level clear above. */
			if (!p4d_none(READ_ONCE(*dst_p4dp)))
				p4d_clear(dst_p4dp);
			continue;
		}

		if (dup_pud(nid, dst_p4dp, src_p4dp, addr, next))
			return -ENOMEM;
	} while (dst_p4dp++, src_p4dp++, addr = next, addr != end);

	return 0;
}

/* Copy the swapper_pg_dir subtree for [start,end] into dup_pgt[nid].dup_pgd.
 * This is the unfiltered walker; callers that only care about the ktext PGD
 * entry gate with dup_pgd_mapping_check(). */
static int dup_page_tables(int nid, unsigned long start, unsigned long end)
{
	/* Synthetic root entry that already links to the dup root page.
	 *
	 * dup_pgd hangs off the ktext PGD entry as the next-level table:
	 * p4d-level under SV57, pud-level under SV48, pmd-level under SV39.
	 * The hardware therefore indexes it with that level's index
	 * (p4d_index/pud_index/pmd_index), NOT pgd_index. Indexing with
	 * pgd_index() stores the child tables in the wrong slot under
	 * SV48/SV39 (pgd_index(_text)=511 vs pud_index=510 / pmd_index=0),
	 * leaving the hardware walk on a zero entry - an exec page-fault
	 * storm on the first switch to a table built this way (SV57 only
	 * survived because pgd_index(_text)==p4d_index(_text)==511 by
	 * coincidence).
	 *
	 * Seeding a prefilled root entry makes the runtime-folded
	 * p4d_offset()/pud_offset()/pmd_offset() chain below land on
	 * dup_pgd and index it with the correct level's index in every
	 * mode; the per-level walkers then run unmodified. */
	pgd_t root_entry;
	pgd_t *src_pgdp;
	unsigned long next, addr = start;

	root_entry = __pgd((virt_to_pfn(dup_pgt[nid].dup_pgd)
			   << _PAGE_PFN_SHIFT) | _PAGE_TABLE);

	src_pgdp = pgd_offset_k(start);
	do {
		next = pgd_addr_end(addr, end);
		if (pgd_none(READ_ONCE(*src_pgdp))) {
			if (dup_addr_in_ktext(nid, addr, PGDIR_SIZE))
				pr_warn_once("dup-pgt: node %d ktext PGD %px unexpectedly cleared; keeping existing replica mapping\n",
					     nid, (void *)addr);
			continue;
		}

		if (dup_p4d(nid, &root_entry, src_pgdp, addr, next))
			return -ENOMEM;
	} while (src_pgdp++, addr = next, addr != end);

	return 0;
}

/* =========================================================================
 * Per-node ktext subtree duplication
 *
 * Walk PGD->P4D->PUD->PMD->PTE for [start,end] in swapper_pg_dir and
 * replicate the subtree into dup_pgt[nid].dup_pgd (dup_page_tables above).
 * ======================================================================= */

int dup_pgd_copy(int nid)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];
	unsigned long start, end;

	/* Reuse nodes never allocate a subtree (create_dup_pgd skips them)
	 * and reservation-failed or failed-load nodes have none: all are
	 * normal states, not worth a warning per call. Real alloc failures
	 * logged once in create_dup_pgd(). */
	if (!dpgt->dup_pgd || !atomic_read(&dpgt->ktext_loaded))
		return 0;

	/* The dup subtree REPLACES the whole PGD slot (hardware walks it as
	 * the next-level table under the ktext PGD entry), so it must cover
	 * everything that PGD slot maps - not just the ktext span. The kernel
	 * image lives in one PGD slot: _text .. _end (init/rodata/data/bss
	 * follow ktext inside the same slot). Copy the whole slot; leaves
	 * inside [_text, _text+DUP_KTEXT_SIZE) get redirected to the replica
	 * (dup_addr_in_ktext), the rest is shared verbatim with swapper.
	 *
	 * Derive both edges from the slot base instead of rounding the
	 * caller's [start,end): under SV48/SV57 the ktext slot is the TOP
	 * PGD entry, so round_up() of an in-slot end wraps to 0. The walkers
	 * treat 0 as the natural end-of-address-space terminator (their
	 * *_addr_end() boundary arithmetic is designed to wrap), but that
	 * only holds while end stays strictly inside the slot - an end
	 * exactly on the slot boundary would spill into the neighbouring
	 * slot, for which the subtree root (one level down, exactly one
	 * parent slot's worth of entries) has no space. Working from the
	 * slot base makes the one-slot contract structural. */
	start = (unsigned long)_text & PGDIR_MASK;
	end = start + PGDIR_SIZE;	/* wraps to 0 for the top slot */

	return dup_page_tables(nid, start, end);
}

int dup_pgd_copy_lock(int nid)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];
	unsigned long flags;
	int rc;

	/* Same normal-state rationale as dup_pgd_copy: reuse nodes and
	 * reservation-failed/failed-load nodes legitimately have no subtree. */
	if (!dpgt->dup_pgd || !atomic_read(&dpgt->ktext_loaded))
		return 0;

	spin_lock_irqsave(&dpgt->pgd_lock, flags);
	rc = dup_pgd_copy(nid);
	if (!rc)
		dpgt->resync_pending = false;
	spin_unlock_irqrestore(&dpgt->pgd_lock, flags);
	return rc;
}

/* Range-limited replay: only the PMD entries touched by [start, end) within
 * the ktext PGD slot need to be re-walked; callers such as vmalloc pass the
 * exact mapped/unmapped range. A range may span several PGD slots, so clamp
 * it to the one slot the dup subtree replaces. The caller has already
 * filtered the range with dup_pgd_mapping_check(). */
static int dup_pgd_copy_range(int nid, unsigned long start, unsigned long end)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];
	unsigned long slot_start = (unsigned long)_text & PGDIR_MASK;
	unsigned long slot_end = slot_start + PGDIR_SIZE;	/* 0: top slot */

	if (!dpgt->dup_pgd)
		return 0;

	if (start < slot_start)
		start = slot_start;
	if (slot_end && end > slot_end)
		end = slot_end;
	if (end <= start)
		return 0;

	/* Round outward to a PMD boundary so the walkers always handle whole
	 * PMD entries. If replay has to allocate a lower-level table (or
	 * replace a huge leaf), dup_pte/dup_pmd/dup_pud expand the copy to
	 * the full parent entry so sibling mappings are not left behind. */
	start = ALIGN_DOWN(start, PMD_SIZE);
	end = ALIGN(end, PMD_SIZE);
	if (slot_end && end > slot_end)
		end = slot_end;

	return dup_page_tables(nid, start, end);
}

/* Sync the ktext slot for a generic page-table change in [start, end).
 *
 * A failed range replay leaves the affected entries stale; record that and
 * make the next sync re-walk the whole slot (idempotent) to repair them.
 * Failures can happen in atomic contexts where the allocation drops to
 * GFP_ATOMIC (see dup_page_alloc_node), so the repair must not depend on an
 * immediate retry here. */
static int dup_pgd_sync_kernel_range(int nid, unsigned long start,
				     unsigned long end)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];
	unsigned long flags;
	int rc;

	if (!dpgt->dup_pgd || !atomic_read(&dpgt->ktext_loaded))
		return 0;

	spin_lock_irqsave(&dpgt->pgd_lock, flags);
	if (dpgt->resync_pending) {
		rc = dup_pgd_copy(nid);
		if (!rc)
			dpgt->resync_pending = false;
	} else {
		rc = dup_pgd_copy_range(nid, start, end);
		if (rc)
			dpgt->resync_pending = true;
	}
	spin_unlock_irqrestore(&dpgt->pgd_lock, flags);

	return rc;
}

/* =========================================================================
 * Per-mm state (placement-driven, lazy build) - permm design §3
 *
 * One carrier (struct dupktext_mm) per mm, born in mm_init() whenever the
 * feature is up. Tables are built lazily and per actually-visited node:
 * the first switch_mm to a replica node's CPU records a kick (per-CPU
 * slot, drained in finish_task_switch); the work snapshots the user half
 * under the mmap read lock and publishes the table one scheduling tick
 * later (select falls back to mm->pgd meanwhile - safe transition). Which nodes
 * a process MIGHT run on (affinity) is never consulted - the actual
 * running node is the only trigger, so a table exists exactly for the
 * replica nodes the mm has really run on.
 * ======================================================================= */

/* A node benefits from a per-mm table when a build there can actually
 * succeed: the replica content is loaded (ktext_loaded - excludes
 * reservation-failed nodes) and the ktext subtree root exists
 * (excludes the mirror node, which never gets one, and nodes whose
 * create_dup_pgd allocation failed). Exactly the inputs build_one()
 * needs, so the select-path kick never enters build churn.
 * Read-only after dupktext_init(); @nid is range-guaranteed by
 * dupktext_supported_check(). */
static bool dup_node_wants_table(int nid)
{
	return atomic_read(&dup_pgt[nid].ktext_loaded) &&
	       dup_pgt[nid].dup_pgd;
}

static void dupktext_build_work(struct work_struct *w);

static struct dupktext_mm *dupktext_mm_alloc(struct mm_struct *mm)
{
	struct dupktext_mm *d;

	d = kzalloc(sizeof(*d), GFP_KERNEL);
	if (!d)
		return NULL;

	INIT_WORK(&d->work, dupktext_build_work);
	d->mm = mm;

	return d;
}

/* Carrier birth: called from mm_init() (fork / exec / mm_alloc - all
 * sleepable). The carrier always precedes the mm's publication, so no
 * cmpxchg/acquire dance is needed anywhere: switch_mm only ever sees a
 * fully initialized carrier (or NULL when the allocation failed, in
 * which case this mm simply never gets node tables - plain kernel
 * behaviour). ~200B per mm; the tables themselves stay lazy. */
void dupktext_mm_init(struct mm_struct *mm)
{
	mm->dupktext = NULL;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	mm->dupktext = dupktext_mm_alloc(mm);
	if (!mm->dupktext)
		pr_warn_ratelimited("dup-pgt: carrier alloc failed; mm runs without node tables\n");
}

/* Queue the build work for @idx unless one is already in flight. */
static void dupktext_queue_build(struct dupktext_mm *d, int idx)
{
	if (test_and_set_bit(idx, d->build_pending))
		return;
	queue_work(system_wq, &d->work);
}

/* =========================================================================
 * Deferred build kick
 *
 * select() runs in atomic context (rq->lock + irqs off) where
 * queue_work() deadlocks against the scheduler (kick_pool needs
 * pi_lock/task_rq_lock), but it is the only place that knows which node
 * the task has actually landed on. The per-CPU single-slot todo below
 * bridges the gap: select() records the wanted (mm, node), and
 * finish_task_switch() consumes it on the same CPU after rq->lock is
 * dropped and irqs are re-enabled, and queues the build from there.
 * ======================================================================= */

/* Per-CPU pending-kick slot. Written by dupktext_select() (atomic
 * context) and drained by dupktext_kick_drain() (process context) - both
 * strictly on the SAME cpu and separated by switch_to(), so plain
 * this_cpu_read/write is enough: no atomics, no cross-cpu barriers.
 *
 * Single slot: if the previous record is still unconsumed the new one is
 * DROPPED (never overwrite - returning the old mm's mm_count reference
 * from atomic context could cascade into __mmdrop's sleeping paths). The
 * dropped request re-arms itself: select() re-enters the NONE branch on
 * every switch_mm until the table is READY.
 *
 * The recorded mm holds one mm_count reference (mmgrab when raised,
 * mmdrop_sched when drained): it pins both the mm_struct and the
 * mm->dupktext carrier against __mmdrop -> dupktext_mm_exit() -> kfree.
 */
struct dupktext_kick_slot {
	struct mm_struct	*mm;	/* non-NULL means occupied */
	int			idx;	/* dup_pgtable index (clamped node id) */
};
static DEFINE_PER_CPU(struct dupktext_kick_slot, dupktext_kick);

/* Sticky "a raise was dropped here" mark. The drop-and-re-arm contract
 * of the single slot assumes every later switch_mm re-enters the NONE
 * branch - but switch_mm() short-circuits on prev == next (the lone
 * user task on this CPU sleeping and waking under the idle borrow), so
 * a dropped request could starve forever. Once set, every drain
 * re-checks the CURRENT mm until its need is served; it never clears
 * (the few loads per switch are the price of closing the starvation). */
static DEFINE_PER_CPU(bool, dupktext_recheck);

/* Record a wanted build for @mm on this CPU's node. Atomic context
 * (switch_mm): only this_cpu accesses, mm is alive (the incoming task
 * holds its mm_users). */
static void dupktext_kick_raise(struct mm_struct *mm, int idx)
{
	if (this_cpu_read(dupktext_kick.mm)) {
		this_cpu_write(dupktext_recheck, true);
		return;			/* slot busy: dropped, but the
					 * drain-side compensation below
					 * re-checks current on every
					 * switch until it is served */
	}
	mmgrab(mm);
	this_cpu_write(dupktext_kick.idx, idx);
	this_cpu_write(dupktext_kick.mm, mm);	/* publish occupancy */
}

/* Consume the pending kick recorded by dupktext_select() on this CPU.
 * Called from finish_task_switch() after finish_lock_switch(): rq->lock
 * released, irqs on, preemption still disabled (sleeping forbidden).
 * queue_work() and mmdrop_sched() are both safe here - the same context
 * already calls mmdrop_lazy_tlb_sched() for rq->prev_mm. */
static void dupktext_kick_compensate(void);

void dupktext_kick_drain(void)
{
	struct dupktext_kick_slot *slot = this_cpu_ptr(&dupktext_kick);
	struct mm_struct *mm;
	struct dupktext_mm *d;
	int idx;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	mm = slot->mm;
	if (!mm) {
		if (unlikely(this_cpu_read(dupktext_recheck)))
			dupktext_kick_compensate();
		return;
	}
	idx = slot->idx;
	slot->mm = NULL;		/* take the content, free the slot */

	/* The mmgrab from dupktext_kick_raise() keeps mm and its carrier
	 * alive: __mmdrop (which clears mm->dupktext and frees the carrier)
	 * cannot run while our mm_count reference is held. The carrier was
	 * fully initialized in mm_init() before the mm ever became visible,
	 * so the acquire is documentation-grade ordering. */
	d = smp_load_acquire(&mm->dupktext);
	if (d && atomic_read(&d->node_state[idx]) == DUPKTEXT_NONE)
		dupktext_queue_build(d, idx);

	/* Drop the reference taken in dupktext_kick_raise(). In the paired
	 * path (the slot was filled by the switch_mm of this very context
	 * switch) current still holds mm_users so this never frees; in the
	 * residual path (kthread_use_mm raised it, no schedule happened, mm
	 * has since died) this may be the last reference - the deferred
	 * mmdrop_sched() handles that, exactly like rq->prev_mm above. */
	mmdrop_sched(mm);
}

static void dupktext_kick_compensate(void)
{
	/* NOTE: CURRENT's mm, not the (empty) kick-slot entry the caller
	 * checked - the slot request was dropped, so serve the task that is
	 * actually running here. A kernel thread (idle, etc.) has no user
	 * mm and nothing to build. */
	struct mm_struct *cur_mm = current->mm;
	struct dupktext_mm *d;
	int idx;

	if (!cur_mm)
		return;				/* kthread: nothing to serve */

	idx = cpu_to_node(smp_processor_id());
	d = READ_ONCE(cur_mm->dupktext);
	if (d && atomic_read(&d->node_state[idx]) == DUPKTEXT_NONE &&
	    dup_node_wants_table(idx))
		/* current is running: it holds mm_users itself, no extra
		 * reference needed. queue_build is test_and_set-deduped,
		 * so re-running this on every switch is harmless. */
		dupktext_queue_build(d, idx);
}

pgd_t *dupktext_select(struct mm_struct *mm, unsigned int cpu)
{
	struct dupktext_mm *d;
	int idx, state;

	if (!static_branch_unlikely(&dupktext_reserved))
		return mm->pgd;

	/* The carrier is born in mm_init() before the mm becomes visible;
	 * acquire keeps that ordering explicit (see dupktext_mm_init). */
	d = smp_load_acquire(&mm->dupktext);
	if (!d)
		return mm->pgd;		/* alloc failed: plain kernel mm */

	idx = cpu_to_node(cpu);
	/* Pairs with smp_store_release() of the state in
	 * dupktext_build_work(). */
	state = atomic_read_acquire(&d->node_state[idx]);
	if (state == DUPKTEXT_READY)
		return READ_ONCE(d->node_pgd[idx]);
		/* READY implies a published pointer: the release store of the
		 * state pairs with this acquire, and the page outlives every
		 * selectable table (freed only after mm_users==0, when no
		 * switch_mm on this mm can run). */

	/* NONE/BUILDING: fall back to mm->pgd for this tick (safe transition).
	 * For the mirror node and reservation-failed nodes that is the
	 * PERMANENT answer - mm->pgd already serves the local image there and
	 * dup_node_wants_table() keeps them out of the kick below, so no
	 * build churn ever starts for them.
	 *
	 * DO NOT queue the build from here: switch_mm runs inside
	 * context_switch() with rq->lock held and irqs off, and
	 * queue_work() -> kick_pool() -> wake_up_process() needs
	 * pi_lock/task_rq_lock - a self-deadlock against our own rq->lock
	 * (observed as a hard lockup under QEMU). Instead record the wanted
	 * (mm, idx) in the per-CPU pending slot: this CPU's
	 * finish_task_switch() drains it right after switch_to() returns,
	 * once rq->lock is dropped. BUILDING is not recorded: a build is
	 * already in flight and build_pending dedups it. */
	if (state == DUPKTEXT_NONE && dup_node_wants_table(idx))
		dupktext_kick_raise(mm, idx);
	return mm->pgd;
}

/* Copy the kernel half from this node's template and snapshot the user half
 * from mm->pgd. Runs on system_wq (sleepable). */
static void dupktext_build_one(struct dupktext_mm *d, unsigned int nid)
{
	struct mm_struct *mm = d->mm;

	pgd_t *pgd;
	int rc, i;

	if (!atomic_read(&dup_pgt[nid].ktext_loaded) ||
		(atomic_read(&d->node_state[nid]) != DUPKTEXT_NONE))
		goto clear;

	/* The data layer below must be fully built: the ktext slot of the
	 * new table links to this node's dup subtree. A node whose subtree
	 * allocation failed - or the mirror node, which never gets a
	 * subtree (the original image already serves it via mm->pgd; select
	 * never kicks it, and this guard catches even a wrongly-queued
	 * build) - has nothing to link to, so bail out and stay NONE
	 * (select keeps mm->pgd). */
	if (!dup_pgt[nid].dup_pgd)
		goto clear;

	pgd = READ_ONCE(d->node_pgd[nid]);
	if (!pgd) {
		pgd = (pgd_t *)get_zeroed_page(GFP_KERNEL);
		if (!pgd)
			goto clear;		/* retry next tick */

		/* Zeroed so that uninstalled user-half slots read as none
		 * without a store; race closure comes from the present-guard
		 * in the user-half arm below, not from the zero page. */

		/* Publish the pointer *before* filling it; the BUILDING state
		 * store lags (it happens right below, common to both paths).
		 * The gap is harmless: hooks key on the pointer alone and
		 * select() on the state alone - select() keeps falling back
		 * to mm->pgd while state < READY, but the forward-sync hook
		 * target set (node_pgd non-NULL) already includes this table,
		 * so top-level entries installed from publication onward are
		 * written straight into it. */
		smp_store_release(&d->node_pgd[nid], pgd);
	}
	/* (Re)enter BUILDING. For a reused spare the pointer never left
	 * the hooks' target set across the killed attempt's NONE interval,
	 * so installs were forwarded and teardowns cleared throughout - it
	 * holds no stale entries, and the fill loop below only backfills
	 * slots installed before that first publication (see the killed
	 * branch below). */
	atomic_set(&d->node_state[nid], DUPKTEXT_BUILDING);

	/* Why the READ flavor: the fill's only correctness dependency on
	 * this lock is the window property "no top-level teardown while the
	 * loop runs" - master top-level entries must stay monotonic so that
	 * every present value committed under the slot lock is the same one
	 * the forward hooks store (see the user-half arm below). Top-level
	 * teardown (free_pgtables -> pgd_clear) runs under the WRITE side of
	 * this very rwsem, so the read side excludes exactly that - the
	 * minimal sufficient exclusion. Read-lock allocators and per-VMA-lock
	 * faults stay concurrent with the fill: they only INSTALL top-level
	 * entries (monotonic, no teardown), so they join the same commutation
	 * set the VMA-lock faults were already argued into. The former write
	 * lock additionally quieted every read-lock fault in the system for
	 * the duration of the one-shot fill - a strictly larger disruption
	 * than this change needs to pay for. */
	rc = mmap_read_lock_killable(mm);
	if (rc) {
		/* Killed: abandon the attempt, stay NONE, retry later.
		 *
		 * Do NOT free the page, and do NOT unpublish it: the forward
		 * hooks are lockless, so a hook that sampled node_pgd[nid]
		 * just before an unpublish could still run its set_pgd()
		 * after the free - an 8-byte write into a page the buddy may
		 * already have handed out again. No barrier closes that
		 * window (read->set_pgd racing unpublish->free needs a grace
		 * period, which lockless readers do not give us). Instead
		 * the page stays published as a spare: with the slot back in
		 * NONE, select() keeps returning mm->pgd, the hooks keep the
		 * spare maintained across the NONE interval, and the next
		 * attempt reuses it above. The only freer is
		 * dupktext_mm_exit(), which runs after cancel_work_sync()
		 * with mm_users == 0 - no fault, hence no hook, can race it. */
		atomic_set(&d->node_state[nid], DUPKTEXT_NONE);
		goto clear;
	}

	/* Fill the whole table by region:
	 *
	 *   [0, USER_PTRS_PER_PGD)             <- mm->pgd     (this mm's user space)
	 *   [USER_PTRS_PER_PGD, PTRS_PER_PGD)  <- init_mm.pgd (reference kernel map)
	 *   KTEXT_PGD_INDEX                    <- this node's dup-subtree link
	 *
	 * The kernel half must be sourced from init_mm, never from the
	 * mm->pgd snapshot: on RISC-V the kernel-half PGD entries of a user
	 * page table are LAZY - copied from init_mm only when that table
	 * happens to be the faulting CPU's SATP and takes a vmalloc-area
	 * fault (vmalloc_fault()). A node table is only ever walked by
	 * hardware once published - nothing faults it back to health - so a
	 * stale entry still pointing at a freed/reused lower-level table
	 * page would be followed silently (observed as reads landing on
	 * recycled physical pages - module refcnt returning garbage - and
	 * nested-fault lockups under module churn). Misses that land after
	 * publication self-heal the same way: vmalloc_fault() patches the
	 * faulting SATP table directly.
	 *
	 * User-half slots carry the one rule that makes this loop race-free
	 * against the forward hooks: NEVER store a none sampled from
	 * master. A first-touch fault holding only a VMA lock
	 * (CONFIG_PER_VMA_LOCK - it never takes the mmap rwsem) can install
	 * mm->pgd[idx] and forward it into this BUILDING table concurrently
	 * with this loop; a sampled-none may be older than such a forward
	 * (the install need not have become visible here yet - under RVWMO
	 * the two loads may observe in either order), and an unconditional
	 * store - the bulk memcpy this loop replaces - could commit it after
	 * the forward, losing the entry for good: the fault handler only
	 * fixes mm->pgd while hardware keeps walking this table, so later
	 * accesses to the range would refault forever. Hence the
	 * present-guard: only a freshly-sampled present entry is
	 * stored, and since master top-level entries are monotonic
	 * while the fill holds the mmap READ lock (top-level teardown
	 * runs under the WRITE side of the same lock, which the read
	 * side excludes), that value is exactly what the forward hooks
	 * store - every writer in the window stores the same value in
	 * the same direction, so the writes commute and every
	 * interleaving converges on present+correct. The n != m compare
	 * is only a redundant-store skip; the zeroed page is likewise
	 * not load-bearing for the race (it just makes uninstalled
	 * slots read as none without a store).
	 */
	for (i = 0; i < USER_PTRS_PER_PGD; i++) {
		pgd_t m = READ_ONCE(mm->pgd[i]);
		pgd_t n = READ_ONCE(pgd[i]);

		/* Raw Valid-bit test, NOT pgd_present(): with p4d
		 * folded into pgd (sv39 and sv48) pgd_present() is the
		 * generic constant-true placeholder - the folding model
		 * judges that very word through the p4d_ and pud_
		 * direct view instead - so it would never skip here and
		 * this loop would commit sampled-nones, reopening the
		 * race closed above. A user-half master slot is either
		 * 0 or a next-table pointer, so testing the hardware
		 * Valid bit directly is exact in every folding mode. */
		if (!(m.pgd & _PAGE_PRESENT))
			continue;
		if (n.pgd != m.pgd) {
			unsigned long flags;

			/* Same lock as the hooks: a per-VMA-lock
			 * fault's forward store of this very slot
			 * must not land between our (locked)
			 * sample and commit... and since BOTH
			 * sides now sample inside the lock and
			 * the mmap read lock keeps top-level
			 * teardown out, master entries stay
			 * monotonic - the values written are
			 * identical anyway - the lock makes
			 * the commutation argument
			 * unconditional. */
			spin_lock_irqsave(&dup_pgt[nid].pgd_lock, flags);
			m = READ_ONCE(mm->pgd[i]);
			set_pgd(pgd + i, m);
			spin_unlock_irqrestore(&dup_pgt[nid].pgd_lock,
					       flags);
		}
	}

	/* Kernel half: init_mm is the reference kernel map (mm->pgd's own
	 * kernel entries may be stale lazy copies). Then override the one
	 * slot whose contents are node-specific: the ktext PGD slot must
	 * point at this node's dup subtree root. */
	for (i = USER_PTRS_PER_PGD; i < PTRS_PER_PGD; i++)
		set_pgd(pgd + i, READ_ONCE(init_mm.pgd[i]));
	set_pgd(pgd + KTEXT_PGD_INDEX,
		__pgd((virt_to_pfn(dup_pgt[nid].dup_pgd) << _PAGE_PFN_SHIFT) |
		      _PAGE_TABLE));

	mmap_read_unlock(mm);

	/* Publish READY last: select() starts using the table only when
	 * state >= READY, and the acquire read pairs with this release. */
	atomic_set_release(&d->node_state[nid], DUPKTEXT_READY);
	dup_info("mm %px node %u: pgd ready (%px)\n", mm, nid, pgd);

clear:
	clear_bit(nid, d->build_pending);
}

static void dupktext_build_work(struct work_struct *w)
{
	struct dupktext_mm *d = container_of(w, struct dupktext_mm, work);
	unsigned int nid;

	for_each_set_bit(nid, d->build_pending, dup_node_span)
		dupktext_build_one(d, nid);

	/* Bits raised after the forward-only scan passed them are missed by
	 * this pass, and their test_and_set already happened so the raiser
	 * may rely on a queue_work that no-op'd against a pending run.
	 * One re-arm run covers every leftover bit: queue_work() dedups
	 * per work item, not per bit. */
	if (!bitmap_empty(d->build_pending, dup_node_span))
		queue_work(system_wq, &d->work);
}

/* Release every self-built table page and the carrier. Called from
 * __mmdrop before mm_free_pgd().
 *
 * SLEEPING CONTRACT: requires a preemptible caller, OR an atomic caller
 * with no build in flight (cancel_work_sync() on an idle work is a pure
 * bit-steal, it never sleeps). __mmdrop honors this via
 * dupktext_mmdrop_defer(), which requeues the whole teardown to a kworker
 * when the last mm_count is dropped from finish_task_switch while a build
 * is still in flight - observed as scheduling-while-atomic at boot+3s
 * under a fork/exit churn (WARN straight out of finish_task_switch ->
 * __mmdrop -> dupktext_mm_exit -> cancel_work_sync). */
void dupktext_mm_exit(struct mm_struct *mm)
{
	struct dupktext_mm *d = mm->dupktext;
	int nid;
	bool built = false;

	if (!d)
		return;

	/* Drain any build still in flight: after this returns no worker is
	 * touching the carrier, and no new work can be queued (mm_users==0,
	 * switch_mm on this mm can no longer run). */
	cancel_work_sync(&d->work);

	for (nid = 0; nid < dup_node_span; nid++) {
		int state = atomic_read(&d->node_state[nid]);

		if ((state != DUPKTEXT_NONE) && d->node_pgd[nid])
			built = true;
	}

	/* The kernel-half entries of a node table are GLOBAL TLB entries
	 * (the copied swapper entries carry _PAGE_GLOBAL). A remote CPU
	 * that ever selected this table may still hold them cached even
	 * though its SATP has since moved on; freeing the table pages now
	 * would let the buddy reuse and dirty them under those stale G
	 * entries, corrupting subsequent walks on the remote CPU (observed
	 * as an exec-fault storm / silently dying tasks after a taskset'd
	 * process exits under SV48). Flush every CPU that ever ran this mm
	 * before releasing any page.
	 *
	 * mm_cpumask is exactly that set: with the ASID allocator it only
	 * accumulates (bits are cleared solely on mm reset), and without it
	 * switch-away clears the bit only after the local TLB was flushed.
	 * An mm that never built a table has nothing cached under its own
	 * tables - skip the broadcast entirely, or short-lived helper
	 * processes would turn every exit into a machine-wide sync TLB
	 * flush.
	 *
	 * The flush itself is routed through the arch-standard SBI rfence
	 * path (sbi_remote_sfence_vma_asid on this platform) instead of
	 * on_each_cpu(): an IPI broadcast would spin on csd_lock_wait()
	 * with preemption disabled, and crossed with cpu hotplug
	 * (stop_machine spinning with IRQs off in S-mode) it deadlocks
	 * both ways - the target never services the IPI and this CPU can
	 * never enter its own stop thread (observed as a watchdog LOCKUP
	 * storm under a 16-vCPU exit storm crossed with replica-node
	 * hotplug). The SBI rfence ecall completes in M-mode and waits
	 * there for the remote harts to drain their tlb FIFO, which is
	 * independent of S-mode IRQ state - the same reason flush_tlb_all()
	 * is hotplug-safe. It also must NOT take cpus_read_lock():
	 * __mmdrop can be reached from finish_cpu() deep inside the hotplug
	 * teardown path while the write side of cpu_hotplug_lock is held,
	 * where down_read would deadlock (observed as hung_task reports on
	 * vmstat_shepherd/cpuset_hotplug during replica hotplug). The
	 * hartmask path intersects with the harts OpenSBI considers
	 * interruptible, so offline targets are never waited on. */
	if (built) {
		struct cpumask *target = mm_cpumask(mm);

		local_flush_tlb_all();
		sbi_remote_sfence_vma_asid(target, 0, FLUSH_TLB_MAX_SIZE,
					   FLUSH_TLB_NO_ASID);
	}

	for (nid = 0; nid < dup_node_span; nid++) {
		/* Free regardless of slot state: a killed build leaves its
		 * page published as a spare with state NONE (see
		 * dupktext_build_one). After cancel_work_sync() with
		 * mm_users == 0 no fault can run, hence no hook can race
		 * these frees. */
		if (d->node_pgd[nid]) {
			free_page((unsigned long)d->node_pgd[nid]);
			d->node_pgd[nid] = NULL;
		}
	}
	kfree(d);
	mm->dupktext = NULL;
}

/* Forward top-level entries: mm->pgd[idx] just gained a next-level table.
 * Copies into every published table (BUILDING included - that is
 * what closes the snapshot window in dupktext_build_one()). */
void dupktext_sync_pgd_new(struct mm_struct *mm, unsigned long addr)
{
	struct dupktext_mm *d;
	int i;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	d = READ_ONCE(mm->dupktext);
	if (!d)
		return;

	for (i = 0; i < dup_node_span; i++) {
		pgd_t *pgd = READ_ONCE(d->node_pgd[i]);
		unsigned long flags;

		if (!pgd)
			continue;
		/* Sample-and-commit must be atomic vs dupktext_sync_pgd_clear
		 * and the build fill (same lock): without it a stalled
		 * sample of a present entry can commit after a concurrent
		 * munmap's clear+free_pgtables, leaving a stale-present in
		 * a READY table pointing at freed pages (observed: reads of
		 * munmapped memory succeeding with freed-page garbage via
		 * the node table - F2 repro, bb_20260922_f2_hit.log.keep). */
		spin_lock_irqsave(&dup_pgt[i].pgd_lock, flags);
		set_pgd(&pgd[pgd_index(addr)],
			READ_ONCE(mm->pgd[pgd_index(addr)]));
		spin_unlock_irqrestore(&dup_pgt[i].pgd_lock, flags);
	}
}

/* Clear top-level entries for [start, end): free_pgtables has just removed
 * them (and their subtrees) from mm->pgd. BUILDING tables are included. */
void dupktext_sync_pgd_clear(struct mm_struct *mm,
			     unsigned long start, unsigned long end)
{
	struct dupktext_mm *d;
	unsigned long addr;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	d = READ_ONCE(mm->dupktext);
	if (!d)
		return;

	for (addr = start; addr < end && addr != 0;
	     addr = pgd_addr_end(addr, end)) {
		int idx = pgd_index(addr);
		int i;

		for (i = 0; i < dup_node_span; i++) {
			pgd_t *pgd = READ_ONCE(d->node_pgd[i]);
			unsigned long flags;

			if (!pgd)
				continue;
			/* Same lock as the forward hook and the build fill:
			 * a clear racing an in-flight hook store could
			 * otherwise be reordered after it (hook commits the
			 * stale sample post-clear). */
			spin_lock_irqsave(&dup_pgt[i].pgd_lock, flags);
			set_pgd(&pgd[idx], __pgd(0));
			spin_unlock_irqrestore(&dup_pgt[i].pgd_lock, flags);
		}
	}
}

/* =========================================================================
 * ktext replica load + ro_after_init sync
 * ======================================================================= */

/* Sync ro_after_init (and any other late) changes from _text into this node's
 * replica, before SATP is switched to a dup table. Diffs outside the
 * ro_after_init section are warned about (unexpected). */
static void dup_update_ktext_node(int nid)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];
	void *replica = (void *)(unsigned long)dpgt->ktext_vaddr;
	unsigned long phase, n;
	u32 *old, *new;
	unsigned long count = 0;
	int i;

	if (!atomic_read(&dpgt->ktext_loaded) || dpgt->reuse)
		return;

	/* The alias covers the whole first 2M block (head pad + ktext span,
	 * see load_dup_kernel_text); only the [_text, ...] part participates
	 * in the ro_after_init diff - the head pad must stay untouched. */
	phase = (unsigned long)__pa_symbol(_text) & (PMD_SIZE - 1);
	old = (u32 *)(replica + phase);
	new = (u32 *)_text;
	n = DUP_KTEXT_SIZE / sizeof(u32);

	for (i = 0; i < n; i++) {
		if (old[i] != new[i]) {
			count++;
			old[i] = new[i];
			dup_dbg("node[%d] ktext diff at %px (old 0x%08x new 0x%08x)\n",
				nid, &new[i], old[i], new[i]);
		}
	}

	if (count) {
		dup_info("node[%d] ktext updated, %lu words changed\n", nid, count);
		flush_icache_range((unsigned long)replica + phase,
				   (unsigned long)replica + phase + DUP_KTEXT_SIZE);
	}
}

void dup_update_ktext_all(void)
{
	int i;

	for_each_online_node(i) {
		/* Sync the ktext replica to swapper's final state across two
		 * independent dimensions, all needed before activation:
		 *  (1) data layer   - ro_after_init byte changes written back
		 *  (2) struct layer - dup subtree PTE perms (mark_rodata_ro made
		 *      swapper's rodata RO after the subtree was first copied at
		 *      late_initcall; re-copy to pick up the RO permission)
		 * Note: (2) does NOT require re-copying any per-mm node table -
		 * its ktext PGD entry points at the dup subtree root (fixed page),
		 * so the new PTE perms are seen automatically. */
		dup_update_ktext_node(i);
		dup_pgd_copy(i);
	}
}

void dup_pgd_sync_perms(void)
{
	int i;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	/* Swapper's kernel mapping changed permissions AFTER the dup subtree
	 * was last copied (free_initmem NX's the init range, mark_rodata_ro
	 * RO's the rodata range). The subtree only holds VERBATIM shared
	 * entries for those ranges (they are outside [_text, __init_begin)),
	 * so its copies are now stale - e.g. freed init pages would stay
	 * executable through the dup subtree while swapper already made them
	 * NX. Re-copy the whole kernel-image PGD slot from swapper to pick up
	 * the final permissions; the ktext leaves land on the same replica
	 * PFNs as before, so nothing else changes. */
	for_each_online_node(i)
		dup_pgd_copy_lock(i);
}

/* =========================================================================
 * Text-patch sync
 *
 * Hooked from __patch_insn_write / __patch_insn_set in patch.c. Mirrors the
 * write into every per-node replica. arm64 needs two hooks (insn + alt);
 * RISC-V needs only this one because alternatives/cpufeature/errata/ftrace/
 * kprobes/jump_label/BPF all funnel through __patch_insn_write (design §4.3).
 * ======================================================================= */

int dup_patch_kernel_text(void *addr, const void *insn, size_t len)
{
	unsigned long uintaddr = (unsigned long)addr;
	unsigned long phase;
	int i;

	/* Gated on dupktext_reserved: mirroring must run as long as replicas
	 * exist, i.e. for the whole lifetime of the feature. */
	if (!static_branch_unlikely(&dupktext_reserved))
		return 0;

	/* Only patches that target kernel text need mirroring into the
	 * replicas. Module text patches are handled by the load/unload path. */
	if (uintaddr < (unsigned long)_stext ||
	    uintaddr >= (unsigned long)_etext)
		return 0;

	/* The alias maps the replica from its 2M-block base (ktext_paddr -
	 * phase, head pad included), so _text sits at alias + phase. */
	phase = (unsigned long)__pa_symbol(_text) & (PMD_SIZE - 1);

	for_each_online_node(i) {
		struct dup_pgtable_data *dpgt = &dup_pgt[i];
		unsigned long offset, target;

		if (!atomic_read(&dpgt->ktext_loaded) || dpgt->reuse)
			continue;

		offset = uintaddr - (unsigned long)_text;
		target = (unsigned long)dpgt->ktext_vaddr + phase + offset;

		/* ktext_vaddr is a writable vmap alias of the replica, so we can
		 * write directly. copy_to_kernel_nofault tolerates faults. */
		copy_to_kernel_nofault((void *)target, insn, len);
		flush_icache_range(target, target + len);

		dup_dbg("node[%d] patch %px -> %px len %zu\n",
			i, uintaddr, target, len);
	}

	return 0;
}

/* =========================================================================
 * Per-node page-table construction (M1: steps 3-5)
 *
 * create_dup_pgd: allocate the dup subtree root.
 * load_dup_kernel_text: copy _text into the local replica (via a vmap alias).
 * mapping_dup_pgd: populate the dup subtree by copying swapper's ktext
 *                  mapping redirected to the replica.
 *
 * NOTE: these must NOT use create_pgd_mapping()/pt_ops (freed after boot);
 * they reuse the runtime walker dup_page_tables() above.
 * ======================================================================= */

/* Allocate the per-node dup page-table root. */
static void create_dup_pgd(int nid)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];

	/* Reservation-failed node: no replica exists (ktext_paddr==0), so
	 * a subtree would be a waste of two pages populated with garbage
	 * PFNs (the walker computes replica addresses as ktext_paddr +
	 * delta). Nothing can ever point at it (the per-mm predicate
	 * excludes the node), but do not build it in the first place. */
	if (!dpgt->ktext_paddr)
		return;

	/* A node whose replica text failed to load (kmalloc/vmap failure)
	 * must never get a subtree: the walker would redirect ktext leaves
	 * to an unpopulated replica. Keep dup_pgd NULL so all copy/sync
	 * paths turn into a no-op for this node, matching the reuse and
	 * reservation-failed cases. */
	if (!atomic_read(&dpgt->ktext_loaded))
		return;

	/* Mirror node: hardware never walks a private subtree here (per-mm
	 * selects return mm->pgd permanently on this node - the select
	 * predicate keeps mirror nodes out of the kicks, and build_one's
	 * !dup_pgd guard catches even a wrongly-queued build), and its
	 * mapping copies would be verbatim clones of swapper anyway
	 * (dup_addr_in_ktext is always false for the mirror node). Skip
	 * the allocation; dup_pgd stays NULL, which the existing !dup_pgd
	 * guards in mapping_dup_pgd / dup_pgd_copy / arch_sync_kernel_mappings
	 * turn into a no-op for this node. */
	if (dpgt->reuse)
		return;

	if (dpgt->dup_pgd)
		return;

	spin_lock_init(&dpgt->pgd_lock);
	/* Do not reset ktext_loaded here: dup_pgd_init_node() calls
	 * load_dup_kernel_text() (which sets it) BEFORE us; wiping it would
	 * leave the node permanently "not loaded" and per-mm builds would
	 * silently no-op on the !ktext_loaded check. */

	/* Root of the duplicated ktext subtree (replaces the ktext PGD entry). */
	dpgt->dup_pgd = dup_page_alloc_node(nid);
	if (!dpgt->dup_pgd) {
		dup_err("failed to allocate dup_pgd for node %d\n", nid);
		return;
	}

	dup_dbg("node %d dup_pgd=%px\n", nid, dpgt->dup_pgd);
}

/* Copy the ktext replica into local memory via a writable vmap alias, then
 * record the alias for later ro_after_init writeback. */
static void load_dup_kernel_text(int nid)
{
	struct dup_pgtable_data *dpgt = &dup_pgt[nid];
	unsigned long nr_pages, i, phase, copy_size;
	phys_addr_t replica_base;
	struct page **pages;
	void *alias;

	/* Reservation failed for this node (or it never went through
	 * dupktext_reserve_replicas): there is no replica to load and no writable
	 * alias. Stay "not loaded" - every consumer (build_one / patch
	 * mirror / ro_after_init writeback) then degrades safely and the
	 * node's CPUs keep executing from the original kernel image. */
	if (!dpgt->ktext_paddr)
		return;

	if (dpgt->reuse) {
		atomic_set(&dpgt->ktext_loaded, 1);
		return;
	}

	/* The replica carries the whole FIRST 2M block, not just [_text,...):
	 * the leading pad mirrors the Image header area before _text, so the
	 * block-intersecting redirect in dup_pmd() can redirect the first
	 * block to a phase-matched replica base (ktext_paddr - phase is
	 * 2M-aligned, see dupktext_reserve_replicas). The reservation already covers
	 * round_up(phase + DUP_KTEXT_SIZE, PMD_SIZE) bytes.
	 *
	 * The alias therefore starts at the replica BLOCK BASE (ktext_paddr
	 * rounded down to 2M), so alias[0] is the head-pad page and the
	 * content stream [head|text] lands phase-matched: PA base+0 ==
	 * _text-0x2000. Mapping from ktext_paddr instead would shift every
	 * byte by the phase and node CPUs would execute garbage from the
	 * first block (caught by stresscheck warmup on CPU1). */
	phase = (unsigned long)__pa_symbol(_text) & (PMD_SIZE - 1);
	copy_size = round_up(phase + DUP_KTEXT_SIZE, PMD_SIZE);
	replica_base = dpgt->ktext_paddr - phase;

	nr_pages = DIV_ROUND_UP(copy_size, PAGE_SIZE);
	pages = kmalloc_array(nr_pages, sizeof(struct page *), GFP_KERNEL);
	if (!pages)
		return;

	for (i = 0; i < nr_pages; i++)
		pages[i] = pfn_to_page(PFN_DOWN(replica_base) + i);

	/* Map the replica physical pages into a writable vmalloc alias so we
	 * can memcpy the (read-only-execute) kernel text into them. */
	alias = vmap(pages, nr_pages, VM_MAP, PAGE_KERNEL);
	kfree(pages);
	if (!alias) {
		dup_err("failed to vmap ktext replica for node %d\n", nid);
		return;
	}

	memcpy(alias, (void *)((unsigned long)_text - phase), copy_size);
	flush_icache_range((unsigned long)alias,
			   (unsigned long)alias + copy_size);

	dpgt->ktext_vaddr = (u64)(unsigned long)alias;
	atomic_set(&dpgt->ktext_loaded, 1);

	dup_dbg("node %d ktext replica loaded va=%px pa=%pa size=0x%lx\n",
		nid, alias, &dpgt->ktext_paddr, copy_size);
}

/* Populate the dup subtree for this node. The subtree covers the WHOLE ktext
 * PGD slot (the kernel image _text.._end shares that slot under SV48/SV39);
 * leaves inside the ktext span are redirected to the local replica, the rest
 * is shared verbatim with swapper. Protection flags are inherited from the
 * source entries. */
static void mapping_dup_pgd(int nid)
{
	if (!dup_pgt[nid].dup_pgd)
		return;

	dup_pgd_copy(nid);
}

/* =========================================================================
 * Boot reservation
 * ======================================================================= */

/* Reserve space on each node for a local copy of the kernel text. Called early
 * (memblock still available). Mirrors arm64 dupktext_reserve_replicas().
 */
void __init dupktext_reserve_replicas(void)
{
	phys_addr_t default_text_pa = __pa_symbol(_text);
	phys_addr_t start, end;
	struct dup_pgtable_data *dpgt;
	int nid;

	for_each_online_node(nid) {
		start = node_start_pfn(nid) << PAGE_SHIFT;
		end = node_end_pfn(nid) << PAGE_SHIFT;
		dpgt = &dup_pgt[nid];

		if (default_text_pa >= start && default_text_pa <= end) {
			dup_info("kernel text already on node %d, reuse\n", nid);
			dpgt->ktext_paddr = default_text_pa;
			dpgt->reuse = true;
			continue;
		}

		/* Allocate a node-local region for the ktext replica. Use the
		 * per-node memblock API so the replica physically lives on the
		 * target node (exact_nid=false allows fallback to avoid making
		 * the feature unavailable if a node is too small).
		 *
		 * Alignment: RISC-V requires a superpage leaf's PA to be aligned
		 * to the leaf size. The walker computes replica PAs as
		 *   ktext_paddr + (orig_pa - __pa_symbol(_text))
		 * so the FIRST 2M leaf (whose original PA is __pa_symbol(_text)
		 * minus its phase within the block) lands at ktext_paddr - phase.
		 * That must be 2M-aligned: keep ktext_paddr at alloc_base + phase
		 * where alloc_base is PMD-aligned and the reservation covers the
		 * whole [alloc_base, alloc_base + round_up(phase + size)) span
		 * (the leading pad mirrors the Image header area before _text).
		 */
		{
			phys_addr_t phase = __pa_symbol(_text) & (PMD_SIZE - 1);
			phys_addr_t size = round_up(phase + DUP_KTEXT_SIZE,
						   PMD_SIZE);
			phys_addr_t base;

			base = memblock_alloc_range_nid(size, PMD_SIZE,
							start, end,
							nid, false);
			if (!base) {
				dup_warn("cannot reserve ktext on node %d (size 0x%pa)\n",
					 nid, &size);
				continue;
			}
			dpgt->ktext_paddr = base + phase;
			dup_dbg("reserved ktext on node %d pa=%pa (region %pa..%pa)\n",
				nid, &dpgt->ktext_paddr, &base,
				&(phys_addr_t){ base + size });
		}
	}
}

/* =========================================================================
 * Feasibility check
 * ======================================================================= */

static bool __init dupktext_supported_check(void)
{
	int num = num_online_nodes();

	/* A single node is a normal, fully-supported configuration (nothing
	 * to duplicate): stay silent, the feature is simply inert. */
	if (num == 1)
		return false;

	/* Node ids are dense on RISC-V (QEMU enforces contiguity; ACPI
	 * allocates via first_unset_node), so the node count bounds the
	 * id range. This single gate is what every dup_pgt[] /
	 * node_pgd[] indexing downstream relies on; nothing re-checks
	 * bounds downstream. */
	if (num > MAX_DUP_PGD_NODES) {
		dup_warn("node count %d outside support range [2-%d]\n",
			 num, MAX_DUP_PGD_NODES);
		return false;
	}

	/* ktext must fit in a single PGD entry. SV39 PGDIR_SIZE=1GB; SV48/57
	 * far larger. */
	if (pgd_index((unsigned long)_text) !=
	    pgd_index((unsigned long)_text + DUP_KTEXT_SIZE)) {
		dup_warn("ktext range crosses a PGD entry\n");
		return false;
	}

	/* The ktext PGD entry must not coincide with the fixmap text-poke
	 * slot, otherwise patching would alias. */
	if (pgd_index((unsigned long)_text) ==
	    pgd_index((unsigned long)__fix_to_virt(FIX_TEXT_POKE0))) {
		dup_warn("ktext and FIX_TEXT_POKE0 share a PGD entry\n");
		return false;
	}

	return true;
}

/* =========================================================================
 * Kernel parameter: dupktext={on|off}
 *
 * The feature is compiled in but stays inert unless the parameter selects
 * a mode. "off" (the default) skips the per-node reservation entirely: no
 * memory is consumed, no path is active, and it cannot be enabled at
 * runtime. "on" builds per-node tables lazily for every mm, one per
 * replica node the mm actually runs on (placement-driven).
 * ======================================================================= */

static int __init dupktext_setup(char *str)
{
	while (str) {
		char *k = strchr(str, ',');

		if (k)
			*k++ = 0;
		if (*str) {
			if (!strcasecmp(str, "on")) {
				dupktext_boot_mode = DUPKTEXT_MODE_ON;
			} else if (!strcasecmp(str, "off")) {
				dupktext_boot_mode = DUPKTEXT_MODE_OFF;
			} else {
				pr_warn("dup-pgt: unknown mode '%s' (use on|off), keeping off\n",
					str);
			}
		}
		str = k;
	}

	dup_info("mode=%s\n", dupktext_mode_name(dupktext_boot_mode));
	return 0;
}
early_param("dupktext", dupktext_setup);

/* Called from setup_arch after NUMA nodes are online and memblock is still
 * available. Performs the actual per-node ktext reservation. */
void __init dupktext_reserve(void)
{
	/* OFF (the default when no parameter is given): without the static
	 * branch every gated path (select / kick drain / sync / patch mirror)
	 * stays inert and no memory is reserved; enabling later would
	 * require a reboot (the memblock window has passed). */
	if (dupktext_boot_mode == DUPKTEXT_MODE_OFF) {
		dup_info("disabled (boot mode=off), skipping reservation\n");
		return;
	}

	/* The feasibility check needs num_online_nodes(), which is only
	 * valid here (after arch_numa_init). */
	if (!dupktext_supported_check())
		return;

	dup_node_span = num_online_nodes();
	dupktext_reserve_replicas();
	static_branch_enable(&dupktext_reserved);
	dup_info("reserved, mode=%s\n", dupktext_mode_name(dupktext_boot_mode));
}

#ifdef DUP_DEBUG
static int __init dup_dbg_setup(char *str)
{
	if (!strcasecmp(str, "off") || !strcmp(str, "0"))
		dbg = 0;
	else if (!strcasecmp(str, "on") || !strcmp(str, "1"))
		dbg = 1;
	else
		pr_err("dup-pgt: invalid dup_dbg value (%s)\n", str);
	return 0;
}
__setup("dup_dbg=", dup_dbg_setup);
#endif

/* =========================================================================
 * Kernel-half sync model
 *
 * The kernel-code segment (KTEXT_PGD_INDEX) page table is frozen after boot
 * (mark_rodata_ro runs at boot end, before SYSTEM_RUNNING; swapper kernel PGD
 * entries are pre-allocated), so the ktext span itself needs no runtime
 * page-table sync - runtime instruction patches are mirrored via dup_patch_*.
 *
 * BUT the ktext PGD slot is not ktext-only: under SV48 the top PGD entry
 * (index 511, 512G) also covers the MODULES area (MODULES_VADDR = _end-2G,
 * i.e. 0xffffffff00000000.._end) and the tail of vmalloc. The dup subtree
 * replaces that whole slot, and its lower levels are PRIVATE copies, so any
 * vmalloc/module mapping installed or removed there after boot must be
 * replayed into every subtree or node CPUs walk stale entries - silently,
 * because a stale PRESENT entry never faults (observed as module refcnt
 * reads returning recycled-page garbage and nested-fault lockups under
 * rmmod/insmod churn; an early design assumption that ktext, vmalloc
 * and modules live in distinct PGD entries only holds for SV57).
 *
 * The replay rides the generic vmalloc hook: mm/vmalloc.c calls
 * arch_sync_kernel_mappings(start, end) whenever its walkers modified page
 * tables, gated by ARCH_PAGE_TABLE_SYNC_MASK (defined in asm/pgtable.h).
 * The replay is range-limited: dup_pgd_sync_kernel_range() re-walks only
 * the PMD entries overlapping the [start, end) range the caller modified
 * (clamped to the ktext slot), copying new entries (leaves redirected into
 * the replica only inside the ktext span) and clearing removed ones
 * (dup_p4d/pud/pmd/pte level clears). A failed range replay records
 * resync_pending so the next sync repairs the whole slot. Per-mm node
 * tables need nothing here: their kernel half is
 * reconciled against init_mm at build time (dupktext_build_one) and they
 * share the subtree for the ktext slot itself.
 * ======================================================================= */
void arch_sync_kernel_mappings(unsigned long start, unsigned long end)
{
	int nid;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	/* pgd_populate_kernel() and p4d_populate_kernel() call this hook with
	 * end == start to report a newly linked top-level table; turn that
	 * into a one-byte range so the replay still visits the changed entry. */
	if (end <= start)
		end = start + 1;

	/* Only the ktext PGD slot is replaced by dup subtrees; everything
	 * else is served by the shared swapper entries in every table. A
	 * failed replay leaves the affected entries stale; the next sync
	 * re-walks the whole slot because resync_pending was recorded -
	 * warn so the window is at least visible. */
	if (!dup_pgd_mapping_check(start, end))
		return;

	for_each_online_node(nid) {
		int rc = dup_pgd_sync_kernel_range(nid, start, end);

		if (rc)
			pr_warn_ratelimited("dup-pgt: node %d subtree replay [%lx-%lx] failed: %d\n",
					    nid, start, end, rc);
	}
}

/* =========================================================================
 * Late init: build the per-node dup tables
 * ======================================================================= */

static void dup_pgd_init_node(int nid)
{
	/* Order matters: load the replica text first (needs ktext_paddr), then
	 * build the dup subtree root, then copy the ktext mapping (which
	 * redirects PFNs to the replica).
	 */
	load_dup_kernel_text(nid);
	create_dup_pgd(nid);
	mapping_dup_pgd(nid);
}

static void dup_pgd_init(void)
{
	int i;

	for_each_online_node(i)
		dup_pgd_init_node(i);
}

/* Forward declaration: debugfs code is defined after dupktext_init() below. */
static void __init dupktext_init_debugfs(void);

static int __init dupktext_init(void)
{
	if (!static_branch_unlikely(&dupktext_reserved))
		return 0;

	dupktext_init_debugfs();

	/* Build the per-node dup tables (replica load + page-table copy). */
	dup_pgd_init();

	/* Sync ro_after_init changes into the replicas before selection
	 * goes live for the first cross-node process. */
	dup_update_ktext_all();

	/* Per-mm node tables are built lazily as cross-node processes fork /
	 * migrate (permm design §3); nothing to allocate here. Selection is
	 * live from dupktext_reserve() on (dupktext_reserved). */

	dup_info("initialized (data layer ready, mode=%s)\n",
		 dupktext_mode_name(dupktext_boot_mode));
	return 0;
}
late_initcall(dupktext_init);

/* =========================================================================
 * Page-table walk helpers (for debug + sync)
 *
 * These walk a top-level pgd and return the leaf page-table entry values for
 * a given address. They work on both swapper_pg_dir and a per-node dup_pgd,
 * and tolerate folded levels (p4d is folded on SV48/SV39 RISC-V). Used by
 * show_dup_pte() (debugfs + oops) and by the runtime subtree copy above.
 * ======================================================================= */

static void dup_pte_walk(pgd_t *pgt, bool subtree, unsigned long addr,
			 pgd_t *pgd, p4d_t *p4d, pud_t *pud,
			 pmd_t *pmd, pte_t *pte)
{
	pgd_t root_entry;
	pgd_t *pgdp;
	p4d_t *p4dp;
	pud_t *pudp;
	pmd_t *pmdp;

	/* @subtree selects the geometry of @pgt:
	 *
	 *  false - a real PGD root (swapper_pg_dir). The generic offset
	 *          chain with runtime level folding (pgtable_l4/l5_enabled)
	 *          indexes every level exactly as hardware does.
	 *
	 *  true  - a dup subtree root page. It hangs off the ktext PGD
	 *          entry as the NEXT-level table (p4d under SV57, pud under
	 *          SV48, pmd under SV39) and is indexed by hardware with
	 *          that level's index - walking it with pgd_offset_pgd()
	 *          reads the wrong slot (pgd_index(_text)=511 vs
	 *          pud_index=510 / pmd_index=0) and prints an all-zero
	 *          "subtree missing" chain for mappings that hardware
	 *          resolves fine. Seed a synthetic root entry pointing at
	 *          the subtree root (same trick as dup_page_tables) so the
	 *          folded offset chain below descends into it at the right
	 *          level. */
	if (subtree) {
		root_entry = __pgd((virt_to_pfn(pgt)
				    << _PAGE_PFN_SHIFT) | _PAGE_TABLE);
		pgdp = &root_entry;
	} else {
		pgdp = pgd_offset_pgd(pgt, addr);
	}

	*pgd = READ_ONCE(*pgdp);
	if (pgd_none(*pgd) || pgd_bad(*pgd))
		return;

	p4dp = p4d_offset(pgdp, addr);
	*p4d = READ_ONCE(*p4dp);
	if (p4d_none(*p4d) || p4d_bad(*p4d))
		return;

	pudp = pud_offset(p4dp, addr);
	*pud = READ_ONCE(*pudp);
	if (pud_none(*pud) || pud_bad(*pud))
		return;

	pmdp = pmd_offset(pudp, addr);
	*pmd = READ_ONCE(*pmdp);
	if (pmd_none(*pmd) || pmd_bad(*pmd))
		return;

	if (pmd_present(*pmd) && !pmd_leaf(*pmd))
		*pte = READ_ONCE(*pte_offset_kernel(pmdp, addr));
}

/*
 * Print the per-node dup page-table chain for @addr, plus the master
 * swapper_pg_dir entry for comparison. If a node's dup_pgd is not yet
 * built, only the "not built" line is shown. Mirrors arm64's show_dup_pte().
 *
 * Gated on dupktext_reserved: die_kernel_fault() calls this on EVERY
 * kernel oops, and when the feature is inert (off / single node) the
 * walk output would be pure noise - "not built" lines that misleadingly
 * suggest dupktext involvement - injected into the oops report.
 */
void show_dup_pte(unsigned long addr)
{
	int nid;

	if (!static_branch_unlikely(&dupktext_reserved))
		return;

	pr_alert("dup pgtable walk for addr=0x%016lx\n", addr);

	for_each_online_node(nid) {
		struct dup_pgtable_data *dpgt = &dup_pgt[nid];
		pgd_t pgd = (pgd_t){ 0 };
		p4d_t p4d = (p4d_t){ 0 };
		pud_t pud = (pud_t){ 0 };
		pmd_t pmd = (pmd_t){ 0 };
		pte_t pte = (pte_t){ 0 };

		if (!dpgt->dup_pgd) {
			pr_alert("  node %d: dup_pgd not built\n", nid);
			continue;
		}

		dup_pte_walk(dpgt->dup_pgd, true, addr, &pgd, &p4d, &pud, &pmd, &pte);
		pr_alert("  node %d: pgd=%016llx p4d=%016llx pud=%016llx pmd=%016llx pte=%016llx\n",
			 nid, (u64)pgd_val(pgd), (u64)p4d_val(p4d),
			 (u64)pud_val(pud), (u64)pmd_val(pmd), (u64)pte_val(pte));
	}

	/* Master table for comparison. */
	{
		pgd_t pgd = (pgd_t){ 0 };
		p4d_t p4d = (p4d_t){ 0 };
		pud_t pud = (pud_t){ 0 };
		pmd_t pmd = (pmd_t){ 0 };
		pte_t pte = (pte_t){ 0 };

		dup_pte_walk(swapper_pg_dir, false, addr, &pgd, &p4d, &pud, &pmd, &pte);
		pr_alert("  master: pgd=%016llx p4d=%016llx pud=%016llx pmd=%016llx pte=%016llx\n",
			 (u64)pgd_val(pgd), (u64)p4d_val(p4d),
			 (u64)pud_val(pud), (u64)pmd_val(pmd), (u64)pte_val(pte));
	}
}

/* =========================================================================
 * Debugfs: /sys/kernel/debug/dupktext/{layout,satp,addr}
 *
 *  layout  - VA layout + per-node ktext replica info + sync count (ro)
 *  satp    - per-CPU SATP value (ro)
 *  addr    - dump the page-table chain at an address: write the address,
 *            then read the result (direct read shows address 0)
 *
 * All files work even before dup tables are built: they report the
 * layout / master table so the feature can be observed.
 * ======================================================================= */

#ifdef CONFIG_DEBUG_FS

static void __init dupktext_init_debugfs(void);

static void get_remote_satp(void *arg)
{
	*(unsigned long *)arg = csr_read(CSR_SATP);
}

static int dupktext_layout_show(struct seq_file *m, void *private)
{
	int i;

	seq_printf(m, "Virtual Address Layout (%luk pages)\n", PAGE_SIZE / SZ_1K);
	seq_printf(m, "-----------------------------------------\n");
	seq_printf(m, "Modules  [0x%016lx - 0x%016lx]\n",
		   (unsigned long)MODULES_VADDR, (unsigned long)MODULES_END);
	seq_printf(m, "Vmalloc  [0x%016lx - 0x%016lx]\n",
		   (unsigned long)VMALLOC_START, (unsigned long)VMALLOC_END);
	seq_printf(m, "Fixmap   [0x%016lx - 0x%016lx]\n",
		   (unsigned long)FIXADDR_START, (unsigned long)FIXADDR_TOP);
	seq_printf(m, "Linear   [0x%016lx - 0x%016lx]\n",
		   (unsigned long)PAGE_OFFSET,
		   (unsigned long)(PAGE_OFFSET +
				    ((u64)max_pfn << PAGE_SHIFT)));
	seq_printf(m, "Vmemmap  [0x%016lx - 0x%016lx]\n",
		   (unsigned long)VMEMMAP_START,
		   (unsigned long)(VMEMMAP_START + VMEMMAP_SIZE));
	seq_printf(m, "\n");
	seq_printf(m, "Kernel text  [0x%016lx - 0x%016lx] (dup range size 0x%lx)\n",
		   (unsigned long)_text, (unsigned long)_text + DUP_KTEXT_SIZE,
		   DUP_KTEXT_SIZE);
	seq_printf(m, "\n");
	seq_printf(m, "Dup pgtables %s (boot mode: %s)\n",
		   static_branch_unlikely(&dupktext_reserved) ? "Enabled" : "Disabled",
		   dupktext_mode_name(dupktext_boot_mode));
	seq_printf(m, "\n");
	seq_printf(m, "Per-node ktext replicas:\n");
	for_each_online_node(i) {
		struct dup_pgtable_data *dpgt = &dup_pgt[i];

		if (!dpgt->dup_pgd && !dpgt->reuse && !dpgt->ktext_paddr)
			continue;

		seq_printf(m, "  node %d: pa=0x%016llx reuse=%d loaded=%d%s\n",
			   i, (u64)dpgt->ktext_paddr, dpgt->reuse,
			   atomic_read(&dpgt->ktext_loaded),
			   dpgt->dup_pgd ? "" : " (dup_pgd not built)");
	}

	return 0;
}

static int dupktext_satp_show(struct seq_file *m, void *private)
{
	int cpu;

	seq_printf(m, "Dup pgtables %s\n",
		   static_branch_unlikely(&dupktext_reserved) ? "Enabled" : "Disabled");
	seq_printf(m, "----------------------------------------\n");
	for_each_online_cpu(cpu) {
		unsigned long satp;

		if (cpu == smp_processor_id())
			satp = csr_read(CSR_SATP);
		else
			smp_call_function_single(cpu, get_remote_satp, &satp, 1);

		seq_printf(m, "  cpu %03d : satp=0x%016lx (pgd_pfn=0x%05lx)\n",
			   cpu, satp,
			   (satp & SATP_PPN));
	}

	return 0;
}

static int dupktext_addr_show(struct seq_file *m, void *private)
{
	int i;

	seq_printf(m, "Walk for addr=0x%016lx\n", dup_addr_show);
	seq_printf(m, "-----------------------------------------------------------\n");
	for_each_online_node(i) {
		struct dup_pgtable_data *dpgt = &dup_pgt[i];
		pgd_t pgd = (pgd_t){ 0 };
		p4d_t p4d = (p4d_t){ 0 };
		pud_t pud = (pud_t){ 0 };
		pmd_t pmd = (pmd_t){ 0 };
		pte_t pte = (pte_t){ 0 };

		if (!dpgt->dup_pgd)
			continue;

		/* A node table's kernel half is init_mm's map with the ktext
		 * PGD slot pointing at this node's dup subtree. Inside that
		 * slot walk the subtree root directly (the synthetic-root
		 * geometry in dup_pte_walk); elsewhere the shared swapper
		 * entry is what hardware would follow. */
		if (pgd_index(dup_addr_show) == KTEXT_PGD_INDEX)
			dup_pte_walk(dpgt->dup_pgd, true, dup_addr_show,
				     &pgd, &p4d, &pud, &pmd, &pte);
		else
			dup_pte_walk(swapper_pg_dir, false, dup_addr_show,
				     &pgd, &p4d, &pud, &pmd, &pte);
		seq_printf(m, "Node %2d : pgd=%016llx p4d=%016llx pud=%016llx pmd=%016llx pte=%016llx\n",
			   i, (u64)pgd_val(pgd), (u64)p4d_val(p4d),
			   (u64)pud_val(pud), (u64)pmd_val(pmd), (u64)pte_val(pte));
	}

	if (1) {
		pgd_t pgd = (pgd_t){ 0 };
		p4d_t p4d = (p4d_t){ 0 };
		pud_t pud = (pud_t){ 0 };
		pmd_t pmd = (pmd_t){ 0 };
		pte_t pte = (pte_t){ 0 };

		dup_pte_walk(swapper_pg_dir, false, dup_addr_show, &pgd, &p4d, &pud, &pmd, &pte);
		seq_printf(m, "Master : pgd=%016llx p4d=%016llx pud=%016llx pmd=%016llx pte=%016llx\n",
			   (u64)pgd_val(pgd), (u64)p4d_val(p4d),
			   (u64)pud_val(pud), (u64)pmd_val(pmd), (u64)pte_val(pte));
	}
	return 0;
}

static ssize_t dupktext_addr_write(struct file *file, const char __user *buf,
				   size_t count, loff_t *ppos)
{
	char kbuf[64] = { 0 };

	if (count >= sizeof(kbuf))
		return -E2BIG;
	if (copy_from_user(kbuf, buf, count))
		return -EFAULT;
	if (kstrtoul(kbuf, 0, &dup_addr_show))
		return -EINVAL;
	return count;
}

DEFINE_SHOW_ATTRIBUTE(dupktext_layout);

DEFINE_SHOW_ATTRIBUTE(dupktext_satp);

static int dupktext_addr_open(struct inode *inode, struct file *file)
{
	return single_open(file, dupktext_addr_show, inode->i_private);
}

static const struct file_operations dupktext_addr_fops = {
	.owner		= THIS_MODULE,
	.open		= dupktext_addr_open,
	.write		= dupktext_addr_write,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static void __init dupktext_init_debugfs(void)
{
	struct dentry *root = debugfs_create_dir("dupktext", NULL);

	debugfs_create_file("layout", 0400, root, NULL, &dupktext_layout_fops);
	debugfs_create_file("satp", 0400, root, NULL, &dupktext_satp_fops);
	debugfs_create_file("addr", 0600, root, NULL, &dupktext_addr_fops);
}
#else  /* !CONFIG_DEBUG_FS */
static inline void dupktext_init_debugfs(void) { }
#endif /* CONFIG_DEBUG_FS */
