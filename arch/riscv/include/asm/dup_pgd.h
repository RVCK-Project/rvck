#ifndef _ASM_RISCV_DUP_PGD_H
#define _ASM_RISCV_DUP_PGD_H

#ifndef __ASSEMBLY__

#include <linux/types.h>
#include <linux/spinlock_types.h>
#include <linux/atomic.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/nodemask.h>
#include <asm/pgtable.h>

#define MAX_DUP_PGD_NODES	(16)

/* Per-mm table-slot states (permm design §2). READY is the only usable
 * state and the select path tests for it with ==; keep NONE < BUILDING
 * < READY as the natural lifecycle order. The mirror (kernel-image)
 * node never gets a slot at all: select() returns mm->pgd there
 * permanently and dup_node_wants_table() keeps it out of the kick
 * path - there is no "reuse" slot state.
 */
enum dupktext_slot_state {
	DUPKTEXT_NONE = 0,	/* no usable table right now: not built yet,
				 * a failed/killed build left it here for a
				 * retry, or (mirror/failed nodes) never */
	DUPKTEXT_BUILDING,	/* page allocated, snapshot in flight */
	DUPKTEXT_READY,		/* published, selectable */
};

/* Global boot mode, selected once by the dupktext= kernel parameter. The
 * feature is compiled in but stays inert unless a mode is selected: OFF
 * (the default when no parameter is given) skips the reservation entirely
 * (cannot be enabled at runtime); ON builds per-node tables lazily for
 * every mm, one per NUMA node with a local replica that the mm actually
 * runs on (placement-driven - no affinity judgement). */
enum dupktext_mode {
	DUPKTEXT_MODE_OFF = 0,	/* opt-out: no reservation, feature inert */
	DUPKTEXT_MODE_ON,	/* judgement-driven per-node tables */
};

/**
 * struct dupktext_mm - per-mm carrier for per-node pgd tables (permm design §2).
 * @node_pgd[i]:        per-node pgd root, index strictly == node id. NULL until
 *                      published; once published (first build attempt) it stays
 *                      published for the mm's lifetime - a killed attempt keeps
 *                      its page up as a spare (the lockless hooks keep
 *                      servicing it while the slot is NONE) and only
 *                      dupktext_mm_exit() frees it. Sized MAX_DUP_PGD_NODES:
 *                      the supported_check() boot gate rejects any topology
 *                      with node ids beyond it, so the carrier never needs
 *                      more slots (and stays ~200B regardless of a large
 *                      NODES_SHIFT config).
 * @node_state[i]:      slot lifecycle, see enum dupktext_slot_state.
 * @build_pending:      queue_work() dedup bitmap only - NOT a state machine;
 *                      cleared on both success and failure.
 * @work:               lazy-build carrier (system_wq, may sleep).
 * @mm:                 backpointer for the work context.
 *
 * Allocated in mm_init() whenever the feature is up (one ~200B carrier per
 * mm; NULL on allocation failure - that mm just never gets node tables).
 * Tables are built lazily per actually-visited replica node. Slot pgd
 * pointers are published via smp_store_release paired with the state store,
 * see dupktext_select()/dupktext_build_work().
 */
struct dupktext_mm {
	pgd_t		*node_pgd[MAX_DUP_PGD_NODES];
	atomic_t	node_state[MAX_DUP_PGD_NODES];
	unsigned long	build_pending[BITS_TO_LONGS(MAX_DUP_PGD_NODES)];
	struct work_struct work;
	struct mm_struct *mm;
};

/*
 * The dupktext range is [_text, __init_begin).
 *
 * NOTE: RISC-V _text carries a phase inside its 2M block (Image header), so
 * the replica (and its memcpy source) covers the whole first block including
 * that leading pad, and leaf redirection uses block-INTERSECTION semantics
 * (dup_addr_in_ktext) - the first 2M leaf maps into the replica as well.
 */
#define DUP_KTEXT_SIZE		((unsigned long)(__init_begin - _text))

/**
 * struct dup_pgtable_data - per-node duplicate page-table state.
 * @dup_pgd:	  root of the per-node ktext subtree (the replacement for the
 *		  single ktext PGD entry).
 * @reuse:	  true if the original kernel image already lives on this node;
 *		  in that case no separate replica is allocated.
 * @ktext_paddr:  physical address of this node's local ktext replica.
 * @ktext_vaddr:  virtual address of the writable vmap alias of the replica.
 *		  The alias maps from the replica's 2M-block base (head pad
 *		  included), so _text corresponds to ktext_vaddr + phase.
 * @ktext_loaded: atomic flag set once the replica is populated.
 * @pgd_lock:	  spinlock protecting modifications to the dup page-table tree.
 * @resync_pending: a partial (range) replay failed to allocate a page; the
 *		  next sync does a full-slot replay to repair it. Protected by
 *		  @pgd_lock.
 */
struct dup_pgtable_data {
	pgd_t *dup_pgd;

	bool reuse;
	phys_addr_t ktext_paddr;
	u64 ktext_vaddr;
	atomic_t ktext_loaded;

	spinlock_t pgd_lock;
	bool resync_pending;
};

extern struct dup_pgtable_data dup_pgt[MAX_DUP_PGD_NODES];

DECLARE_STATIC_KEY_FALSE(dupktext_reserved);

/* Query helpers ----------------------------------------------------------- */

/* PGD index of the kernel text. The ktext range is required to live within a
 * single PGD entry (validated in dupktext_supported_check).
 */
#define KTEXT_PGD_INDEX	pgd_index((unsigned long)_text)

/* Returns true if [start, end) overlaps the ktext PGD entry; dup page-table
 * synchronization only needs to act on such ranges. A zero-length range
 * (end <= start) is treated as the single address @start, matching the
 * pgd_populate_kernel()/p4d_populate_kernel() sync notifications.
 */
bool dup_pgd_mapping_check(unsigned long start, unsigned long end);

/* Mapping sync ------------------------------------------------------------
 *
 * Copy the whole ktext PGD slot from swapper_pg_dir into the per-node dup
 * subtree. Range-limited sync goes through arch_sync_kernel_mappings();
 * these are the full-slot copy and its locking wrapper.
 */
int dup_pgd_copy(int nid);
int dup_pgd_copy_lock(int nid);

/* Text-patch sync ---------------------------------------------------------
 *
 * Mirror a kernel-text write into all per-node replicas. Called from the
 * RISC-V patch primitives (__patch_insn_write / __patch_insn_set).
 *
 * Unlike arm64's fixed-4-byte dup_patch_kernel_text(void*, __le32), the RISC-V
 * variant must take an explicit length: RISC-V has 2-byte compressed
 * instructions and ftrace patches 8-byte auipc+jalr pairs.
 */
int dup_patch_kernel_text(void *addr, const void *insn, size_t len);

/* Boot / init ------------------------------------------------------------ */
void __init dupktext_reserve_replicas(void);

/* Called from setup_arch after NUMA online + memblock still available */
void __init dupktext_reserve(void);

void dup_update_ktext_all(void);

/* Re-copy the kernel-image PGD slot from swapper into every per-node dup
 * subtree after swapper's kernel permissions changed post-init (init NX in
 * free_initmem, rodata RO in mark_rodata_ro), so the dup subtree does not
 * keep stale executable/read-only-wide permissions. Called from sleepable
 * contexts only.
 */
void dup_pgd_sync_perms(void);

/* Per-mm layer (permm design §3) ------------------------------------------ */

/* Carrier birth: called from mm_init() (fork / exec / mm_alloc, all
 * sleepable). Installs a fresh carrier when the feature is up, NULL
 * otherwise (and NULL stays on allocation failure - plain kernel mm).
 * Must run before the mm becomes visible to other CPUs. */
void dupktext_mm_init(struct mm_struct *mm);

/* Select the pgd root for @mm on @cpu (switch_mm fast path). Atomic-safe:
 * only static branches, acquire loads and READ_ONCE. Returns mm->pgd
 * whenever no READY table exists for this node. */
pgd_t *dupktext_select(struct mm_struct *mm, unsigned int cpu);

/* Consume the pending build-kick recorded by dupktext_select() on this
 * CPU. Called from finish_task_switch() after rq->lock is dropped and
 * irqs are on (sleeping still forbidden); no-op when the feature is off
 * or the slot is empty. */
void dupktext_kick_drain(void);

/* Release every table page and the carrier; called from __mmdrop before
 * mm_free_pgd(). Runs cancel_work_sync() internally - __mmdrop() keeps
 * that off atomic reapers via dupktext_mmdrop_defer() (fork.c). */
void dupktext_mm_exit(struct mm_struct *mm);

/* User-half top-level-entry sync (permm design §6). */
void dupktext_sync_pgd_new(struct mm_struct *mm, unsigned long addr);
void dupktext_sync_pgd_clear(struct mm_struct *mm,
			     unsigned long start, unsigned long end);

/* Debugfs dump of the dup page table entry chain for @addr (0 == none). */
void show_dup_pte(unsigned long addr);

#endif /* __ASSEMBLY__ */
#endif /* _ASM_RISCV_DUP_PGD_H */
