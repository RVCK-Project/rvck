// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2021 Western Digital Corporation or its affiliates.
 * Copyright (C) 2022 Ventana Micro Systems Inc.
 *
 * Authors:
 *	Anup Patel <apatel@ventanamicro.com>
 */

#include <linux/atomic.h>
#include <linux/bitmap.h>
#include <linux/cpu.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/irqchip/riscv-imsic.h>
#include <linux/irqdesc.h>
#include <linux/kvm_host.h>
#include <linux/kvm_irqfd.h>
#include <linux/math.h>
#include <linux/msi.h>
#include <linux/spinlock.h>
#include <linux/swab.h>
#include <kvm/iodev.h>
#include <asm/csr.h>
#include <asm/kvm_mmu.h>

#define IMSIC_MAX_EIX	(IMSIC_MAX_ID / BITS_PER_TYPE(u64))

struct imsic_mrif_eix {
	unsigned long eip[BITS_PER_TYPE(u64) / BITS_PER_LONG];
	unsigned long eie[BITS_PER_TYPE(u64) / BITS_PER_LONG];
};

struct imsic_mrif {
	struct imsic_mrif_eix eix[IMSIC_MAX_EIX];
	unsigned long eithreshold;
	unsigned long eidelivery;
};

struct imsic {
	struct kvm_io_device iodev;

	u32 nr_msis;
	u32 nr_eix;
	u32 nr_hw_eix;

	/*
	 * At any point in time, the register state is in
	 * one of the following places:
	 *
	 * 1) Hardware: IMSIC VS-file (vsfile_cpu >= 0)
	 * 2) Software: IMSIC SW-file (vsfile_cpu < 0)
	 */

	/* IMSIC VS-file */
	rwlock_t vsfile_lock;
	/* Writers hold both locks; scheduler-out only takes hgei_lock. */
	raw_spinlock_t hgei_lock;
	int vsfile_cpu;
	int vsfile_hgei;
	void __iomem *vsfile_va;
	phys_addr_t vsfile_pa;
	/* A partial retarget can keep this VS-file reachable until destruction. */
	int failed_vsfile_cpu;
	int failed_vsfile_hgei;

	/* IMSIC SW-file */
	struct imsic_mrif *swfile;
	phys_addr_t swfile_pa;
	raw_spinlock_t swfile_extirq_lock;

	/*
	 * CPU hotplug walks imsic_notices via notice_node and uses vcpu
	 * to update the owner's interrupt target.
	 */
	struct kvm_vcpu *vcpu;
	struct list_head notice_node;
	/* Host IMSIC destination used when this vCPU's target is an MRIF. */
	struct imsic_mrif_notice notice;
	/* Allocated during migration. Keep both IRQs if the switch fails. */
	struct imsic_mrif_notice spare;
};

static LIST_HEAD(imsic_notices);
static DEFINE_MUTEX(imsic_notice_lock);

#define imsic_vs_csr_read(__c)			\
({						\
	unsigned long __r;			\
	csr_write(CSR_VSISELECT, __c);		\
	__r = csr_read(CSR_VSIREG);		\
	__r;					\
})

#define imsic_read_switchcase(__ireg)			\
	case __ireg:					\
		return imsic_vs_csr_read(__ireg);
#define imsic_read_switchcase_2(__ireg)			\
	imsic_read_switchcase(__ireg + 0)		\
	imsic_read_switchcase(__ireg + 1)
#define imsic_read_switchcase_4(__ireg)			\
	imsic_read_switchcase_2(__ireg + 0)		\
	imsic_read_switchcase_2(__ireg + 2)
#define imsic_read_switchcase_8(__ireg)			\
	imsic_read_switchcase_4(__ireg + 0)		\
	imsic_read_switchcase_4(__ireg + 4)
#define imsic_read_switchcase_16(__ireg)		\
	imsic_read_switchcase_8(__ireg + 0)		\
	imsic_read_switchcase_8(__ireg + 8)
#define imsic_read_switchcase_32(__ireg)		\
	imsic_read_switchcase_16(__ireg + 0)		\
	imsic_read_switchcase_16(__ireg + 16)
#define imsic_read_switchcase_64(__ireg)		\
	imsic_read_switchcase_32(__ireg + 0)		\
	imsic_read_switchcase_32(__ireg + 32)

static unsigned long imsic_eix_read(int ireg)
{
	switch (ireg) {
	imsic_read_switchcase_64(IMSIC_EIP0)
	imsic_read_switchcase_64(IMSIC_EIE0)
	}

	return 0;
}

#define imsic_vs_csr_swap(__c, __v)		\
({						\
	unsigned long __r;			\
	csr_write(CSR_VSISELECT, __c);		\
	__r = csr_swap(CSR_VSIREG, __v);	\
	__r;					\
})

#define imsic_swap_switchcase(__ireg, __v)		\
	case __ireg:					\
		return imsic_vs_csr_swap(__ireg, __v);
#define imsic_swap_switchcase_2(__ireg, __v)		\
	imsic_swap_switchcase(__ireg + 0, __v)		\
	imsic_swap_switchcase(__ireg + 1, __v)
#define imsic_swap_switchcase_4(__ireg, __v)		\
	imsic_swap_switchcase_2(__ireg + 0, __v)	\
	imsic_swap_switchcase_2(__ireg + 2, __v)
#define imsic_swap_switchcase_8(__ireg, __v)		\
	imsic_swap_switchcase_4(__ireg + 0, __v)	\
	imsic_swap_switchcase_4(__ireg + 4, __v)
#define imsic_swap_switchcase_16(__ireg, __v)		\
	imsic_swap_switchcase_8(__ireg + 0, __v)	\
	imsic_swap_switchcase_8(__ireg + 8, __v)
#define imsic_swap_switchcase_32(__ireg, __v)		\
	imsic_swap_switchcase_16(__ireg + 0, __v)	\
	imsic_swap_switchcase_16(__ireg + 16, __v)
#define imsic_swap_switchcase_64(__ireg, __v)		\
	imsic_swap_switchcase_32(__ireg + 0, __v)	\
	imsic_swap_switchcase_32(__ireg + 32, __v)

static unsigned long imsic_eix_swap(int ireg, unsigned long val)
{
	switch (ireg) {
	imsic_swap_switchcase_64(IMSIC_EIP0, val)
	imsic_swap_switchcase_64(IMSIC_EIE0, val)
	}

	return 0;
}

#define imsic_vs_csr_write(__c, __v)		\
do {						\
	csr_write(CSR_VSISELECT, __c);		\
	csr_write(CSR_VSIREG, __v);		\
} while (0)

#define imsic_write_switchcase(__ireg, __v)		\
	case __ireg:					\
		imsic_vs_csr_write(__ireg, __v);	\
		break;
#define imsic_write_switchcase_2(__ireg, __v)		\
	imsic_write_switchcase(__ireg + 0, __v)		\
	imsic_write_switchcase(__ireg + 1, __v)
#define imsic_write_switchcase_4(__ireg, __v)		\
	imsic_write_switchcase_2(__ireg + 0, __v)	\
	imsic_write_switchcase_2(__ireg + 2, __v)
#define imsic_write_switchcase_8(__ireg, __v)		\
	imsic_write_switchcase_4(__ireg + 0, __v)	\
	imsic_write_switchcase_4(__ireg + 4, __v)
#define imsic_write_switchcase_16(__ireg, __v)		\
	imsic_write_switchcase_8(__ireg + 0, __v)	\
	imsic_write_switchcase_8(__ireg + 8, __v)
#define imsic_write_switchcase_32(__ireg, __v)		\
	imsic_write_switchcase_16(__ireg + 0, __v)	\
	imsic_write_switchcase_16(__ireg + 16, __v)
#define imsic_write_switchcase_64(__ireg, __v)		\
	imsic_write_switchcase_32(__ireg + 0, __v)	\
	imsic_write_switchcase_32(__ireg + 32, __v)

static void imsic_eix_write(int ireg, unsigned long val)
{
	switch (ireg) {
	imsic_write_switchcase_64(IMSIC_EIP0, val)
	imsic_write_switchcase_64(IMSIC_EIE0, val)
	}
}

#define imsic_vs_csr_set(__c, __v)		\
do {						\
	csr_write(CSR_VSISELECT, __c);		\
	csr_set(CSR_VSIREG, __v);		\
} while (0)

#define imsic_set_switchcase(__ireg, __v)		\
	case __ireg:					\
		imsic_vs_csr_set(__ireg, __v);		\
		break;
#define imsic_set_switchcase_2(__ireg, __v)		\
	imsic_set_switchcase(__ireg + 0, __v)		\
	imsic_set_switchcase(__ireg + 1, __v)
#define imsic_set_switchcase_4(__ireg, __v)		\
	imsic_set_switchcase_2(__ireg + 0, __v)		\
	imsic_set_switchcase_2(__ireg + 2, __v)
#define imsic_set_switchcase_8(__ireg, __v)		\
	imsic_set_switchcase_4(__ireg + 0, __v)		\
	imsic_set_switchcase_4(__ireg + 4, __v)
#define imsic_set_switchcase_16(__ireg, __v)		\
	imsic_set_switchcase_8(__ireg + 0, __v)		\
	imsic_set_switchcase_8(__ireg + 8, __v)
#define imsic_set_switchcase_32(__ireg, __v)		\
	imsic_set_switchcase_16(__ireg + 0, __v)	\
	imsic_set_switchcase_16(__ireg + 16, __v)
#define imsic_set_switchcase_64(__ireg, __v)		\
	imsic_set_switchcase_32(__ireg + 0, __v)	\
	imsic_set_switchcase_32(__ireg + 32, __v)

static void imsic_eix_set(int ireg, unsigned long val)
{
	switch (ireg) {
	imsic_set_switchcase_64(IMSIC_EIP0, val)
	imsic_set_switchcase_64(IMSIC_EIE0, val)
	}
}

static unsigned long imsic_mrif_atomic_rmw(struct imsic_mrif *mrif,
					   unsigned long *ptr,
					   unsigned long new_val,
					   unsigned long wr_mask)
{
	unsigned long old_val = 0, tmp = 0;

	new_val &= wr_mask;
	old_val = READ_ONCE(*ptr);
	do {
		tmp = (old_val & ~wr_mask) | new_val;
	} while (!try_cmpxchg(ptr, &old_val, tmp));

	return old_val;
}

static unsigned long imsic_mrif_atomic_or(struct imsic_mrif *mrif,
					  unsigned long *ptr,
					  unsigned long val)
{
	return atomic_long_fetch_or(val, (atomic_long_t *)ptr);
}

#define imsic_mrif_atomic_write(__mrif, __ptr, __new_val)	\
		imsic_mrif_atomic_rmw(__mrif, __ptr, __new_val, -1UL)
#define imsic_mrif_atomic_read(__mrif, __ptr)			\
		imsic_mrif_atomic_or(__mrif, __ptr, 0)

static u32 imsic_mrif_topei(struct imsic_mrif *mrif, u32 nr_eix, u32 nr_msis)
{
	struct imsic_mrif_eix *eix;
	u32 i, imin, imax, ei, max_msi;
	unsigned long eipend[BITS_PER_TYPE(u64) / BITS_PER_LONG];
	unsigned long eithreshold = imsic_mrif_atomic_read(mrif,
							&mrif->eithreshold);

	max_msi = (eithreshold && (eithreshold <= nr_msis)) ?
		   eithreshold : nr_msis;
	for (ei = 0; ei < nr_eix; ei++) {
		eix = &mrif->eix[ei];
		eipend[0] = imsic_mrif_atomic_read(mrif, &eix->eie[0]) &
			    imsic_mrif_atomic_read(mrif, &eix->eip[0]);
#ifdef CONFIG_32BIT
		eipend[1] = imsic_mrif_atomic_read(mrif, &eix->eie[1]) &
			    imsic_mrif_atomic_read(mrif, &eix->eip[1]);
		if (!eipend[0] && !eipend[1])
#else
		if (!eipend[0])
#endif
			continue;

		imin = ei * BITS_PER_TYPE(u64);
		imax = ((imin + BITS_PER_TYPE(u64)) < max_msi) ?
			imin + BITS_PER_TYPE(u64) : max_msi;
		for (i = (!imin) ? 1 : imin; i < imax; i++) {
			if (test_bit(i - imin, eipend))
				return (i << TOPEI_ID_SHIFT) | i;
		}
	}

	return 0;
}

static int imsic_mrif_isel_check(u32 nr_eix, unsigned long isel)
{
	u32 num = 0;

	switch (isel) {
	case IMSIC_EIDELIVERY:
	case IMSIC_EITHRESHOLD:
		break;
	case IMSIC_EIP0 ... IMSIC_EIP63:
		num = isel - IMSIC_EIP0;
		break;
	case IMSIC_EIE0 ... IMSIC_EIE63:
		num = isel - IMSIC_EIE0;
		break;
	default:
		return -ENOENT;
	}
#ifndef CONFIG_32BIT
	if (num & 0x1)
		return -EINVAL;
#endif
	if ((num / 2) >= nr_eix)
		return -EINVAL;

	return 0;
}

static int imsic_mrif_rmw(struct imsic_mrif *mrif, u32 nr_eix,
			  unsigned long isel, unsigned long *val,
			  unsigned long new_val, unsigned long wr_mask)
{
	bool pend;
	struct imsic_mrif_eix *eix;
	unsigned long *ei, num, old_val = 0;

	switch (isel) {
	case IMSIC_EIDELIVERY:
		old_val = imsic_mrif_atomic_rmw(mrif, &mrif->eidelivery,
						new_val, wr_mask & 0x1);
		break;
	case IMSIC_EITHRESHOLD:
		old_val = imsic_mrif_atomic_rmw(mrif, &mrif->eithreshold,
				new_val, wr_mask & (IMSIC_MAX_ID - 1));
		break;
	case IMSIC_EIP0 ... IMSIC_EIP63:
	case IMSIC_EIE0 ... IMSIC_EIE63:
		if (isel >= IMSIC_EIP0 && isel <= IMSIC_EIP63) {
			pend = true;
			num = isel - IMSIC_EIP0;
		} else {
			pend = false;
			num = isel - IMSIC_EIE0;
		}

		if ((num / 2) >= nr_eix)
			return -EINVAL;
		eix = &mrif->eix[num / 2];

#ifndef CONFIG_32BIT
		if (num & 0x1)
			return -EINVAL;
		ei = (pend) ? &eix->eip[0] : &eix->eie[0];
#else
		ei = (pend) ? &eix->eip[num & 0x1] : &eix->eie[num & 0x1];
#endif

		/* Bit0 of EIP0 or EIE0 is read-only */
		if (!num)
			wr_mask &= ~BIT(0);

		old_val = imsic_mrif_atomic_rmw(mrif, ei, new_val, wr_mask);
		break;
	default:
		return -ENOENT;
	}

	if (val)
		*val = old_val;

	return 0;
}

struct imsic_vsfile_read_data {
	int hgei;
	u32 nr_eix;
	bool clear;
	struct imsic_mrif *mrif;
};

static void imsic_vsfile_local_read(void *data)
{
	u32 i;
	struct imsic_mrif_eix *eix;
	struct imsic_vsfile_read_data *idata = data;
	struct imsic_mrif *mrif = idata->mrif;
	unsigned long new_hstatus, old_hstatus, old_vsiselect;

	old_vsiselect = csr_read(CSR_VSISELECT);
	old_hstatus = csr_read(CSR_HSTATUS);
	new_hstatus = old_hstatus & ~HSTATUS_VGEIN;
	new_hstatus |= ((unsigned long)idata->hgei) << HSTATUS_VGEIN_SHIFT;
	csr_write(CSR_HSTATUS, new_hstatus);

	/*
	 * We don't use imsic_mrif_atomic_xyz() functions to store
	 * values in MRIF because imsic_vsfile_read() is always called
	 * with pointer to temporary MRIF on stack.
	 */

	if (idata->clear) {
		mrif->eidelivery = imsic_vs_csr_swap(IMSIC_EIDELIVERY, 0);
		mrif->eithreshold = imsic_vs_csr_swap(IMSIC_EITHRESHOLD, 0);
		for (i = 0; i < idata->nr_eix; i++) {
			eix = &mrif->eix[i];
			eix->eip[0] = imsic_eix_swap(IMSIC_EIP0 + i * 2, 0);
			eix->eie[0] = imsic_eix_swap(IMSIC_EIE0 + i * 2, 0);
#ifdef CONFIG_32BIT
			eix->eip[1] = imsic_eix_swap(IMSIC_EIP0 + i * 2 + 1, 0);
			eix->eie[1] = imsic_eix_swap(IMSIC_EIE0 + i * 2 + 1, 0);
#endif
		}
	} else {
		mrif->eidelivery = imsic_vs_csr_read(IMSIC_EIDELIVERY);
		mrif->eithreshold = imsic_vs_csr_read(IMSIC_EITHRESHOLD);
		for (i = 0; i < idata->nr_eix; i++) {
			eix = &mrif->eix[i];
			eix->eip[0] = imsic_eix_read(IMSIC_EIP0 + i * 2);
			eix->eie[0] = imsic_eix_read(IMSIC_EIE0 + i * 2);
#ifdef CONFIG_32BIT
			eix->eip[1] = imsic_eix_read(IMSIC_EIP0 + i * 2 + 1);
			eix->eie[1] = imsic_eix_read(IMSIC_EIE0 + i * 2 + 1);
#endif
		}
	}

	csr_write(CSR_HSTATUS, old_hstatus);
	csr_write(CSR_VSISELECT, old_vsiselect);
}

static void imsic_vsfile_read(int vsfile_hgei, int vsfile_cpu, u32 nr_eix,
			      bool clear, struct imsic_mrif *mrif)
{
	struct imsic_vsfile_read_data idata;

	/* We can only read clear if we have a IMSIC VS-file */
	if (vsfile_cpu < 0 || vsfile_hgei <= 0)
		return;

	/* We can only read clear on local CPU */
	idata.hgei = vsfile_hgei;
	idata.nr_eix = nr_eix;
	idata.clear = clear;
	idata.mrif = mrif;
	on_each_cpu_mask(cpumask_of(vsfile_cpu),
			 imsic_vsfile_local_read, &idata, 1);
}

struct imsic_vsfile_rw_data {
	int hgei;
	int isel;
	bool write;
	unsigned long val;
};

static void imsic_vsfile_local_rw(void *data)
{
	struct imsic_vsfile_rw_data *idata = data;
	unsigned long new_hstatus, old_hstatus, old_vsiselect;

	old_vsiselect = csr_read(CSR_VSISELECT);
	old_hstatus = csr_read(CSR_HSTATUS);
	new_hstatus = old_hstatus & ~HSTATUS_VGEIN;
	new_hstatus |= ((unsigned long)idata->hgei) << HSTATUS_VGEIN_SHIFT;
	csr_write(CSR_HSTATUS, new_hstatus);

	switch (idata->isel) {
	case IMSIC_EIDELIVERY:
		if (idata->write)
			imsic_vs_csr_write(IMSIC_EIDELIVERY, idata->val);
		else
			idata->val = imsic_vs_csr_read(IMSIC_EIDELIVERY);
		break;
	case IMSIC_EITHRESHOLD:
		if (idata->write)
			imsic_vs_csr_write(IMSIC_EITHRESHOLD, idata->val);
		else
			idata->val = imsic_vs_csr_read(IMSIC_EITHRESHOLD);
		break;
	case IMSIC_EIP0 ... IMSIC_EIP63:
	case IMSIC_EIE0 ... IMSIC_EIE63:
#ifndef CONFIG_32BIT
		if (idata->isel & 0x1)
			break;
#endif
		if (idata->write)
			imsic_eix_write(idata->isel, idata->val);
		else
			idata->val = imsic_eix_read(idata->isel);
		break;
	default:
		break;
	}

	csr_write(CSR_HSTATUS, old_hstatus);
	csr_write(CSR_VSISELECT, old_vsiselect);
}

static int imsic_vsfile_rw(int vsfile_hgei, int vsfile_cpu, u32 nr_eix,
			   unsigned long isel, bool write,
			   unsigned long *val)
{
	int rc;
	struct imsic_vsfile_rw_data rdata;

	/* We can only access register if we have a IMSIC VS-file */
	if (vsfile_cpu < 0 || vsfile_hgei <= 0)
		return -EINVAL;

	/* Check IMSIC register iselect */
	rc = imsic_mrif_isel_check(nr_eix, isel);
	if (rc)
		return rc;

	/* We can only access register on local CPU */
	rdata.hgei = vsfile_hgei;
	rdata.isel = isel;
	rdata.write = write;
	rdata.val = (write) ? *val : 0;
	on_each_cpu_mask(cpumask_of(vsfile_cpu),
			 imsic_vsfile_local_rw, &rdata, 1);

	if (!write)
		*val = rdata.val;

	return 0;
}

static void imsic_vsfile_local_clear(int vsfile_hgei, u32 nr_eix)
{
	u32 i;
	unsigned long new_hstatus, old_hstatus, old_vsiselect;

	/* We can only zero-out if we have a IMSIC VS-file */
	if (vsfile_hgei <= 0)
		return;

	old_vsiselect = csr_read(CSR_VSISELECT);
	old_hstatus = csr_read(CSR_HSTATUS);
	new_hstatus = old_hstatus & ~HSTATUS_VGEIN;
	new_hstatus |= ((unsigned long)vsfile_hgei) << HSTATUS_VGEIN_SHIFT;
	csr_write(CSR_HSTATUS, new_hstatus);

	imsic_vs_csr_write(IMSIC_EIDELIVERY, 0);
	imsic_vs_csr_write(IMSIC_EITHRESHOLD, 0);
	for (i = 0; i < nr_eix; i++) {
		imsic_eix_write(IMSIC_EIP0 + i * 2, 0);
		imsic_eix_write(IMSIC_EIE0 + i * 2, 0);
#ifdef CONFIG_32BIT
		imsic_eix_write(IMSIC_EIP0 + i * 2 + 1, 0);
		imsic_eix_write(IMSIC_EIE0 + i * 2 + 1, 0);
#endif
	}

	csr_write(CSR_HSTATUS, old_hstatus);
	csr_write(CSR_VSISELECT, old_vsiselect);
}

static void imsic_vsfile_local_update(int vsfile_hgei, u32 nr_eix,
				      struct imsic_mrif *mrif)
{
	u32 i;
	struct imsic_mrif_eix *eix;
	unsigned long new_hstatus, old_hstatus, old_vsiselect;

	/* We can only update if we have a HW IMSIC context */
	if (vsfile_hgei <= 0)
		return;

	/*
	 * We don't use imsic_mrif_atomic_xyz() functions to read values
	 * from MRIF in this function because it is always called with
	 * pointer to temporary MRIF on stack.
	 */

	old_vsiselect = csr_read(CSR_VSISELECT);
	old_hstatus = csr_read(CSR_HSTATUS);
	new_hstatus = old_hstatus & ~HSTATUS_VGEIN;
	new_hstatus |= ((unsigned long)vsfile_hgei) << HSTATUS_VGEIN_SHIFT;
	csr_write(CSR_HSTATUS, new_hstatus);

	for (i = 0; i < nr_eix; i++) {
		eix = &mrif->eix[i];
		imsic_eix_set(IMSIC_EIP0 + i * 2, eix->eip[0]);
		imsic_eix_set(IMSIC_EIE0 + i * 2, eix->eie[0]);
#ifdef CONFIG_32BIT
		imsic_eix_set(IMSIC_EIP0 + i * 2 + 1, eix->eip[1]);
		imsic_eix_set(IMSIC_EIE0 + i * 2 + 1, eix->eie[1]);
#endif
	}
	imsic_vs_csr_write(IMSIC_EITHRESHOLD, mrif->eithreshold);
	imsic_vs_csr_write(IMSIC_EIDELIVERY, mrif->eidelivery);

	csr_write(CSR_HSTATUS, old_hstatus);
	csr_write(CSR_VSISELECT, old_vsiselect);
}

static void imsic_vsfile_set_hgei(struct imsic *imsic, int cpu, int hgei)
{
	unsigned long flags;

	/* Serialize the CPU/HGEI pair with scheduler-out's wakeup setup. */
	raw_spin_lock_irqsave(&imsic->hgei_lock, flags);
	imsic->vsfile_cpu = cpu;
	imsic->vsfile_hgei = hgei;
	raw_spin_unlock_irqrestore(&imsic->hgei_lock, flags);
}

static void imsic_vsfile_cleanup(struct imsic *imsic)
{
	int old_vsfile_hgei, old_vsfile_cpu;
	unsigned long flags;

	/*
	 * We don't use imsic_mrif_atomic_xyz() functions to clear the
	 * SW-file in this function because it is always called when the
	 * VCPU is being destroyed.
	 */

	write_lock_irqsave(&imsic->vsfile_lock, flags);
	old_vsfile_hgei = imsic->vsfile_hgei;
	old_vsfile_cpu = imsic->vsfile_cpu;
	imsic_vsfile_set_hgei(imsic, -1, -1);
	imsic->vsfile_va = NULL;
	imsic->vsfile_pa = 0;
	write_unlock_irqrestore(&imsic->vsfile_lock, flags);

	memset(imsic->swfile, 0, sizeof(*imsic->swfile));

	if (old_vsfile_cpu >= 0)
		kvm_riscv_aia_free_hgei(old_vsfile_cpu, old_vsfile_hgei);
	if (imsic->failed_vsfile_cpu >= 0)
		kvm_riscv_aia_free_hgei(imsic->failed_vsfile_cpu,
				      imsic->failed_vsfile_hgei);
}

static void imsic_swfile_extirq_update(struct kvm_vcpu *vcpu)
{
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
	struct imsic_mrif *mrif = imsic->swfile;
	unsigned long flags;

	/*
	 * The critical section is necessary during external interrupt
	 * updates to avoid the risk of losing interrupts due to potential
	 * interruptions between reading topei and updating pending status.
	 */

	raw_spin_lock_irqsave(&imsic->swfile_extirq_lock, flags);

	if (imsic_mrif_atomic_read(mrif, &mrif->eidelivery) &&
	    imsic_mrif_topei(mrif, imsic->nr_eix, imsic->nr_msis))
		kvm_riscv_vcpu_set_interrupt(vcpu, IRQ_VS_EXT);
	else
		kvm_riscv_vcpu_unset_interrupt(vcpu, IRQ_VS_EXT);

	raw_spin_unlock_irqrestore(&imsic->swfile_extirq_lock, flags);
}

static void imsic_swfile_read(struct kvm_vcpu *vcpu, bool clear,
			      struct imsic_mrif *mrif)
{
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;

	/*
	 * We don't use imsic_mrif_atomic_xyz() functions to read and
	 * write SW-file and MRIF in this function because it is always
	 * called when VCPU is not using SW-file and the MRIF points to
	 * a temporary MRIF on stack.
	 */

	memcpy(mrif, imsic->swfile, sizeof(*mrif));
	if (clear) {
		memset(imsic->swfile, 0, sizeof(*imsic->swfile));
		kvm_riscv_vcpu_unset_interrupt(vcpu, IRQ_VS_EXT);
	}
}

static void imsic_swfile_update(struct kvm_vcpu *vcpu,
				struct imsic_mrif *mrif)
{
	u32 i;
	struct imsic_mrif_eix *seix, *eix;
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
	struct imsic_mrif *smrif = imsic->swfile;

	imsic_mrif_atomic_write(smrif, &smrif->eidelivery, mrif->eidelivery);
	imsic_mrif_atomic_write(smrif, &smrif->eithreshold, mrif->eithreshold);
	for (i = 0; i < imsic->nr_eix; i++) {
		seix = &smrif->eix[i];
		eix = &mrif->eix[i];
		imsic_mrif_atomic_or(smrif, &seix->eip[0], eix->eip[0]);
		imsic_mrif_atomic_or(smrif, &seix->eie[0], eix->eie[0]);
#ifdef CONFIG_32BIT
		imsic_mrif_atomic_or(smrif, &seix->eip[1], eix->eip[1]);
		imsic_mrif_atomic_or(smrif, &seix->eie[1], eix->eie[1]);
#endif
	}

	imsic_swfile_extirq_update(vcpu);
}

bool kvm_riscv_vcpu_aia_imsic_has_interrupt(struct kvm_vcpu *vcpu)
{
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
	unsigned long flags;
	bool ret = false;

	/*
	 * The IMSIC SW-file directly injects interrupt via hvip so
	 * only check for interrupt when IMSIC VS-file is being used.
	 */

	read_lock_irqsave(&imsic->vsfile_lock, flags);
	if (imsic->vsfile_cpu > -1) {
		/*
		 * This function is typically called from kvm_vcpu_block() via
		 * kvm_arch_vcpu_runnable() upon WFI trap. The kvm_vcpu_block()
		 * can be preempted and the blocking VCPU might resume on a
		 * different CPU. This means it is possible that current CPU
		 * does not match the imsic->vsfile_cpu hence this function
		 * must check imsic->vsfile_cpu before accessing HGEIP CSR.
		 */
		if (imsic->vsfile_cpu != vcpu->cpu)
			ret = true;
		else
			ret = !!(csr_read(CSR_HGEIP) & BIT(imsic->vsfile_hgei));
	}
	read_unlock_irqrestore(&imsic->vsfile_lock, flags);

	return ret;
}

void kvm_riscv_vcpu_aia_imsic_load(struct kvm_vcpu *vcpu, int cpu)
{
	/*
	 * No need to explicitly clear HGEIE CSR bits because the
	 * hgei interrupt handler (aka hgei_interrupt()) will always
	 * clear it for us.
	 */
}

void kvm_riscv_vcpu_aia_imsic_put(struct kvm_vcpu *vcpu)
{
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
	unsigned long flags;

	if (!kvm_vcpu_is_blocking(vcpu))
		return;

	raw_spin_lock_irqsave(&imsic->hgei_lock, flags);
	if (imsic->vsfile_cpu > -1)
		csr_set(CSR_HGEIE, BIT(imsic->vsfile_hgei));
	raw_spin_unlock_irqrestore(&imsic->hgei_lock, flags);
}

static int imsic_restore_host_irq(struct kvm_kernel_irqfd *irqfd,
				  struct riscv_iommu_ir_vcpu_info *info)
{
	int ret = irq_set_vcpu_affinity(irqfd->producer->irq, info);

	if (ret == -EHOSTDOWN)
		kvm_riscv_aia_stop_vm(irqfd->kvm, "restore host IRQ delivery", ret);
	return ret;
}

int kvm_riscv_irqfd_unforward(struct kvm_kernel_irqfd *irqfd)
{
	struct kvm *kvm = irqfd->kvm;
	int ret;

	lockdep_assert_held(&kvm->irqfds.lock);

	if (!xa_load(&kvm->arch.aia.irqfd_forwarding, (unsigned long)irqfd))
		return 0;

	ret = imsic_restore_host_irq(irqfd, NULL);
	if (ret)
		return ret;

	xa_erase(&kvm->arch.aia.irqfd_forwarding, (unsigned long)irqfd);
	return 0;
}

static u64 imsic_msi_addr_mask(struct kvm *kvm)
{
	struct kvm_aia *aia = &kvm->arch.aia;
	u64 group_mask = BIT_ULL(aia->nr_group_bits) - 1;

	return (group_mask << (aia->nr_group_shift - IMSIC_MMIO_PAGE_SHIFT)) |
	       (BIT_ULL(aia->nr_hart_bits + aia->nr_guest_bits) - 1);
}

/* irqfds.lock keeps the connected producer alive across the state lookup. */
static bool imsic_irqfd_forwarded(struct kvm_kernel_irqfd *irqfd)
{
	struct irq_data *data = irq_get_irq_data(irqfd->producer->irq);
	struct irq_desc *desc = irq_data_to_desc(data);

	lockdep_assert_held(&irqfd->kvm->irqfds.lock);
	guard(raw_spinlock_irqsave)(&desc->lock);
	return irqd_is_forwarded_to_vcpu(data);
}

/*
 * Every connected producer remains on this list until del_producer, even
 * after irqfd deassignment has removed it from kvm->irqfds.items. A table
 * can cover this vCPU even if its last live vector targets another vCPU.
 */
static int imsic_set_target(struct kvm_vcpu *vcpu, struct riscv_iommu_ir_target next)
{
	struct kvm *kvm = vcpu->kvm;
	struct kvm_aia *aia = &kvm->arch.aia;
	struct riscv_iommu_ir_target *target = &aia->targets[vcpu->vcpu_idx];
	struct riscv_iommu_ir_vcpu_info info = {
		.owner = kvm,
		.msi_addr_mask = imsic_msi_addr_mask(kvm),
	};
	struct kvm_kernel_irqfd *irqfd;
	bool retry = target->type != RISCV_IOMMU_IR_TARGET_IMSIC &&
		     next.type == RISCV_IOMMU_IR_TARGET_IMSIC;
	int ret;

	lockdep_assert_held(&kvm->irqfds.lock);
	next.gpa = target->gpa;
	info.msi_addr_pattern = (next.gpa >> IMSIC_MMIO_PAGE_SHIFT) & ~info.msi_addr_mask;
	info.target = next;

	/*
	 * A guest-stage leaf can be shared by several sources. Redirect all
	 * sources of this vCPU before an update parks the leaf.
	 */
	if (next.type != RISCV_IOMMU_IR_TARGET_IMSIC) {
		info.cmd = RISCV_IOMMU_IR_SUSPEND_S2;
		list_for_each_entry(irqfd, &aia->producers, vcpu_list) {
			if (xa_load(&aia->irqfd_forwarding, (unsigned long)irqfd) != vcpu)
				continue;
			ret = imsic_restore_host_irq(irqfd, &info);
			if (ret)
				return ret;
		}
	}

	list_for_each_entry(irqfd, &aia->producers, vcpu_list) {
		if (!xa_load(&aia->irqfd_forwarding, (unsigned long)irqfd))
			continue;

		info.cmd = RISCV_IOMMU_IR_UPDATE_TARGET;
		ret = irq_set_vcpu_affinity(irqfd->producer->irq, &info);
		if (!ret)
			continue;
		if (ret != -EOPNOTSUPP)
			return ret;

		/* Keep the domain's MSI table installed while VFIO delivers the IRQ. */
		info.cmd = RISCV_IOMMU_IR_SUSPEND;
		ret = imsic_restore_host_irq(irqfd, &info);
		if (ret)
			return ret;
	}

	*target = next;
	/* A flat-only domain may become usable again when all VS-files return. */
	if (retry) {
		list_for_each_entry(irqfd, &aia->producers, vcpu_list) {
			if (!list_empty(&irqfd->list) &&
			    (!xa_load(&aia->irqfd_forwarding, (unsigned long)irqfd) ||
			     !imsic_irqfd_forwarded(irqfd))) {
				ret = kvm_riscv_irqfd_forward(irqfd);
				if (ret && ret != -EOPNOTSUPP)
					pr_warn_ratelimited("KVM: failed to resume bypass for IRQ %d: %d\n",
							    irqfd->producer->irq, ret);
			}
		}
	}
	return 0;
}

static struct riscv_iommu_ir_target imsic_mrif_target(struct imsic *imsic,
						      const struct imsic_mrif_notice *notice)
{
	if (!notice->irq)
		return (struct riscv_iommu_ir_target){ .type = RISCV_IOMMU_IR_TARGET_INVALID };

	return (struct riscv_iommu_ir_target){
		.type = RISCV_IOMMU_IR_TARGET_MRIF,
		.mrif_hpa = imsic->swfile_pa,
		.notice_hpa = notice->addr,
		.notice_id = notice->id,
	};
}

static void imsic_check_notice(struct kvm_vcpu *vcpu)
{
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;

	guard(read_lock_irqsave)(&imsic->vsfile_lock);
	if (imsic->vsfile_cpu < 0) {
		/* Observe the pending bits written before the IOMMU sent this MSI. */
		dma_rmb();
		imsic_swfile_extirq_update(vcpu);
	}
}

static irqreturn_t imsic_notice_handler(int irq, void *data)
{
	imsic_check_notice(data);
	return IRQ_HANDLED;
}

static int imsic_request_notice(struct kvm_vcpu *vcpu, struct imsic_mrif_notice *notice)
{
	struct imsic_mrif_notice new;
	int ret;

	ret = imsic_alloc_mrif_notice(&new);
	if (ret)
		return ret;
	ret = request_irq(new.irq, imsic_notice_handler, IRQF_NOBALANCING | IRQF_NO_THREAD,
			  "kvm-mrif-notice", vcpu);
	if (ret) {
		imsic_free_mrif_notice(&new);
		return ret;
	}
	*notice = new;
	return 0;
}

static void imsic_put_notice(struct kvm_vcpu *vcpu, struct imsic_mrif_notice *notice)
{
	if (notice->irq) {
		free_irq(notice->irq, vcpu);
		imsic_free_mrif_notice(notice);
		notice->irq = 0;
	}
}

void kvm_riscv_aia_prepare_notices(struct kvm *kvm, unsigned int irq)
{
	struct kvm_aia *aia = &kvm->arch.aia;
	struct kvm_vcpu *vcpu;
	unsigned long idx;

	/* Pair with the release after all notice targets have been published. */
	if (!kvm_riscv_aia_initialized(kvm) || smp_load_acquire(&aia->notices_prepared))
		return;
	if (!riscv_iommu_irq_supports_mrif(irq))
		return;

	guard(cpus_read_lock)();
	guard(mutex)(&imsic_notice_lock);
	if (aia->notices_prepared)
		return;

	kvm_for_each_vcpu(idx, vcpu, kvm) {
		struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
		struct riscv_iommu_ir_target *target = &aia->targets[vcpu->vcpu_idx];
		struct imsic_mrif_notice notice;
		int ret = 0;

		if (imsic->notice.irq)
			continue;
		if (imsic_request_notice(vcpu, &notice))
			return;

		list_add(&imsic->notice_node, &imsic_notices);
		scoped_guard(spinlock_irqsave, &kvm->irqfds.lock) {
			imsic->notice = notice;
			/* Other producers may already have an active MSI table. */
			if (target->type == RISCV_IOMMU_IR_TARGET_INVALID)
				ret = imsic_set_target(vcpu, imsic_mrif_target(imsic, &notice));
		}
		if (KVM_BUG(ret, kvm, "Failed to publish MRIF target: %d\n", ret))
			return;
	}
	/* Later producers can skip preparation once every vIMSIC has a notice. */
	smp_store_release(&aia->notices_prepared, true);
}

void kvm_riscv_aia_free_notices(struct kvm *kvm)
{
	struct kvm_vcpu *vcpu;
	unsigned long idx;

	if (!kvm_riscv_aia_initialized(kvm))
		return;

	guard(cpus_read_lock)();
	guard(mutex)(&imsic_notice_lock);
	kvm_for_each_vcpu(idx, vcpu, kvm) {
		struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
		struct riscv_iommu_ir_target *target = &kvm->arch.aia.targets[vcpu->vcpu_idx];
		struct imsic_mrif_notice old;

		if (!imsic || !imsic->notice.irq)
			continue;
		list_del_init(&imsic->notice_node);
		scoped_guard(spinlock_irqsave, &kvm->irqfds.lock) {
			old = imsic->notice;
			imsic->notice.irq = 0;
			if (target->type == RISCV_IOMMU_IR_TARGET_MRIF)
				target->type = RISCV_IOMMU_IR_TARGET_INVALID;
		}
		imsic_put_notice(vcpu, &old);
		imsic_put_notice(vcpu, &imsic->spare);
	}
	WRITE_ONCE(kvm->arch.aia.notices_prepared, false);
}

/* Runs before the dying hart stops accepting interrupts, with CPU hotplug serialized. */
int kvm_riscv_aia_notice_offline(unsigned int cpu)
{
	struct imsic *imsic;

	guard(mutex)(&imsic_notice_lock);
	list_for_each_entry(imsic, &imsic_notices, notice_node) {
		struct kvm_vcpu *vcpu = imsic->vcpu;
		struct kvm *kvm = vcpu->kvm;
		struct riscv_iommu_ir_target *target = &kvm->arch.aia.targets[vcpu->vcpu_idx];
		bool move = imsic->notice.cpu == cpu;
		int ret = 0;

		if (!move && (!imsic->spare.irq || imsic->spare.cpu != cpu))
			continue;
		if (!imsic->spare.irq) {
			ret = imsic_request_notice(vcpu, &imsic->spare);
			if (ret)
				return ret;
		}

		scoped_guard(spinlock_irqsave, &kvm->irqfds.lock) {
			if (target->type == RISCV_IOMMU_IR_TARGET_MRIF)
				ret = imsic_set_target(vcpu, imsic_mrif_target(imsic,
						move ? &imsic->spare : &imsic->notice));
			if (!ret && move)
				swap(imsic->notice, imsic->spare);
		}
		/* On error either endpoint may still be referenced. Keep both live. */
		if (ret)
			return ret;

		imsic_put_notice(vcpu, &imsic->spare);
		/* An unclaimed old EIID may have been cleared during retirement. */
		imsic_check_notice(vcpu);
	}
	return 0;
}

void kvm_riscv_vcpu_aia_imsic_release(struct kvm_vcpu *vcpu, int expected_cpu)
{
	struct imsic_mrif tmrif;
	struct kvm *kvm = vcpu->kvm;
	int old_vsfile_hgei, old_vsfile_cpu;
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;
	int ret;

	if (!imsic)
		return;

	/*
	 * Serialize target and VS-file publication with acquisition and notice
	 * migration. The IRQ descriptor lock must never nest under vsfile_lock.
	 */
	scoped_guard(spinlock_irqsave, &kvm->irqfds.lock) {
		old_vsfile_hgei = imsic->vsfile_hgei;
		old_vsfile_cpu = imsic->vsfile_cpu;
		if (old_vsfile_cpu < 0 || (expected_cpu >= 0 && old_vsfile_cpu != expected_cpu))
			return;

		ret = imsic_set_target(vcpu, imsic_mrif_target(imsic, &imsic->notice));
		if (ret) {
			kvm_riscv_aia_stop_vm(kvm, "release vCPU interrupt target", ret);
			return;
		}

		write_lock(&imsic->vsfile_lock);
		imsic_vsfile_set_hgei(imsic, -1, -1);
		imsic->vsfile_va = NULL;
		imsic->vsfile_pa = 0;
		write_unlock(&imsic->vsfile_lock);
	}

	/* Stop guest MMIO writes to the old VS-file before draining it. */
	kvm_riscv_mmu_iounmap(vcpu->kvm, vcpu->arch.aia_context.imsic_addr,
			      IMSIC_MMIO_PAGE_SZ);

	/*
	 * At this point, all interrupt producers have been re-directed
	 * to somewhere else so we move register state from the old IMSIC
	 * VS-file to the IMSIC SW-file.
	 */

	/*
	 * The remote CPU may be injecting an interrupt and waiting for
	 * vsfile_lock, so do not hold it across the synchronous IPI.
	 */
	memset(&tmrif, 0, sizeof(tmrif));
	imsic_vsfile_read(old_vsfile_hgei, old_vsfile_cpu, imsic->nr_hw_eix,
			  true, &tmrif);

	/* Update register state in IMSIC SW-file */
	imsic_swfile_update(vcpu, &tmrif);

	/* Free-up old IMSIC VS-file */
	kvm_riscv_aia_free_hgei(old_vsfile_cpu, old_vsfile_hgei);
}

static bool imsic_irqfd_is_msix(struct kvm_kernel_irqfd *irqfd)
{
	struct msi_desc *desc = irq_get_msi_desc(irqfd->producer->irq);

	return desc && desc->pci.msi_attrib.is_msix;
}

static struct kvm_vcpu *imsic_irqfd_route_vcpu(struct kvm *kvm,
					       struct kvm_kernel_irq_routing_entry *irq_entry)
{
	struct kvm_vcpu *vcpu;
	unsigned long index;
	gpa_t target;

	target = ((gpa_t)irq_entry->msi.address_hi << 32) | irq_entry->msi.address_lo;
	if (target & (IMSIC_MMIO_PAGE_SZ - 1))
		return NULL;

	kvm_for_each_vcpu(index, vcpu, kvm) {
		if (target == vcpu->arch.aia_context.imsic_addr)
			return vcpu;
	}

	return NULL;
}

static int imsic_irqfd_can_forward(struct kvm *kvm,
				   struct kvm_kernel_irqfd *irqfd,
				   struct kvm_kernel_irq_routing_entry *irq_entry,
				   struct kvm_vcpu **vcpu)
{
	lockdep_assert_held(&kvm->irqfds.lock);

	if (unlikely(READ_ONCE(kvm->vm_dead)) || !kvm_riscv_aia_initialized(kvm) ||
	    irq_entry->type != KVM_IRQ_ROUTING_MSI)
		return -EOPNOTSUPP;

	/*
	 * irqbypass provides no platform MSI-message update interface, so this
	 * direct-message path supports the VFIO PCI producer only. Limit it to
	 * MSI-X because pci_write_msi_msg() masks an MSI-X vector around the
	 * update, which conventional MSI cannot provide.
	 */
	if (kvm->arch.aia.mode == KVM_DEV_RISCV_AIA_MODE_EMUL ||
	    !imsic_irqfd_is_msix(irqfd))
		return -EOPNOTSUPP;

	/* Leave guest messages that name no vIMSIC to software injection. */
	*vcpu = imsic_irqfd_route_vcpu(kvm, irq_entry);
	if (!*vcpu || kvm->arch.aia.targets[(*vcpu)->vcpu_idx].type ==
		      RISCV_IOMMU_IR_TARGET_INVALID)
		return -EOPNOTSUPP;

	return 0;
}

static bool imsic_irqfd_write_guest_msi(struct kvm_kernel_irqfd *irqfd,
					const struct kvm_kernel_irq_routing_entry *entry)
{
	struct irq_data *data = irq_get_irq_data(irqfd->producer->irq);
	struct irq_desc *desc = irq_data_to_desc(data);
	struct msi_msg msg = {
		.address_hi = entry->msi.address_hi,
		.address_lo = entry->msi.address_lo,
		.data = entry->msi.data,
	};

	lockdep_assert_held(&irqfd->kvm->irqfds.lock);

	/* Serialize the entire MSI-X update with IRQ masking and unmasking. */
	guard(raw_spinlock_irqsave)(&desc->lock);
	if (!irqd_is_forwarded_to_vcpu(data))
		return false;

	pci_write_msi_msg(data->irq, &msg);
	return true;
}

static int imsic_irqfd_forward(struct kvm_kernel_irqfd *irqfd,
			       struct kvm_kernel_irq_routing_entry *irq_entry)
{
	struct kvm *kvm = irqfd->kvm;
	struct kvm_aia *aia = &kvm->arch.aia;
	struct riscv_iommu_ir_vcpu_info vcpu_info = {
		.cmd = RISCV_IOMMU_IR_FORWARD,
		.owner = kvm,
		.msi_addr_mask = imsic_msi_addr_mask(kvm),
		.targets = aia->targets,
		.nr_targets = aia->nr_targets,
	};
	struct kvm_vcpu *vcpu;
	int ret;

	lockdep_assert_held(&kvm->irqfds.lock);

	ret = imsic_irqfd_can_forward(kvm, irqfd, irq_entry, &vcpu);
	if (ret)
		return ret;

	vcpu_info.target_index = vcpu->vcpu_idx;
	vcpu_info.msi_addr_pattern = (vcpu->arch.aia_context.imsic_addr >> IMSIC_MMIO_PAGE_SHIFT) &
				     ~vcpu_info.msi_addr_mask;

	/* Reserve before programming the IRQ. A reroute may already own the slot. */
	ret = xa_reserve(&aia->irqfd_forwarding, (unsigned long)irqfd, GFP_ATOMIC);
	if (ret)
		return ret;

	ret = irq_set_vcpu_affinity(irqfd->producer->irq, &vcpu_info);
	/* Keep VFIO irqfd delivery if the IRQ chip lacks a forwarding hook. */
	if (ret == -ENOSYS)
		ret = -EOPNOTSUPP;
	if (!ret && !imsic_irqfd_write_guest_msi(irqfd, irq_entry))
		ret = -EOPNOTSUPP;
	if (ret) {
		/* Release only a new reservation, keeping any previous binding. */
		xa_release(&aia->irqfd_forwarding, (unsigned long)irqfd);
		return ret;
	}

	xa_store(&aia->irqfd_forwarding, (unsigned long)irqfd, vcpu, GFP_NOWAIT);

	return 0;
}

int kvm_riscv_irqfd_forward(struct kvm_kernel_irqfd *irqfd)
{
	return imsic_irqfd_forward(irqfd, &irqfd->irq_entry);
}

bool kvm_arch_irqfd_route_changed(struct kvm_kernel_irq_routing_entry *old,
				  struct kvm_kernel_irq_routing_entry *new)
{
	if (old->type != new->type)
		return true;

	if (old->type == KVM_IRQ_ROUTING_MSI)
		return memcmp(&old->msi, &new->msi, sizeof(new->msi));

	return true;
}

static int imsic_update_irqfd_routing(struct kvm_kernel_irqfd *irqfd, bool set)
{
	struct kvm_kernel_irq_routing_entry *new = &irqfd->irq_entry;
	struct kvm *kvm = irqfd->kvm;
	struct xarray *bindings = &kvm->arch.aia.irqfd_forwarding;
	struct kvm_vcpu *old_vcpu, *vcpu;
	int ret;

	/*
	 * Fast path: the producer stays forwarded and the new routing
	 * still resolves to a vIMSIC. The active MSI page table covers
	 * every vIMSIC page of the VM, so re-pointing the forwarding
	 * vCPU and rewriting the device message is sufficient. No
	 * IOMMU command is issued.
	 */
	old_vcpu = xa_load(bindings, (unsigned long)irqfd);
	if (set && old_vcpu && !imsic_irqfd_can_forward(kvm, irqfd, new, &vcpu) &&
	    (old_vcpu == vcpu ||
	     kvm->arch.aia.targets[vcpu->vcpu_idx].type == RISCV_IOMMU_IR_TARGET_IMSIC) &&
	    imsic_irqfd_write_guest_msi(irqfd, new)) {
		/* irqfds.lock keeps the existing slot allocated. */
		xa_store(bindings, (unsigned long)irqfd, vcpu, GFP_NOWAIT);
		return 0;
	}

	/*
	 * FORWARD on a live binding checks the new destination without
	 * dropping the binding. A flat MSI table can route to another
	 * vCPU's MRIF, while an S2 IMSIC mapping needs a VS-file.
	 */
	ret = imsic_irqfd_forward(irqfd, new);
	if (!ret)
		return 0;

	if (old_vcpu && imsic_irqfd_forwarded(irqfd)) {
		int err = kvm_riscv_irqfd_unforward(irqfd);

		if (err) {
			kvm_riscv_aia_stop_vm(kvm, "restore host IRQ delivery", err);
			return err;
		}
	}
	if (ret != -EOPNOTSUPP)
		kvm_riscv_aia_stop_vm(kvm, "activate IMSIC IRQ bypass", ret);

	return ret == -EOPNOTSUPP ? 0 : ret;
}

int kvm_arch_update_irqfd_routing(struct kvm *kvm, unsigned int host_irq,
				  uint32_t guest_irq, bool set)
{
	struct kvm_kernel_irqfd *irqfd;

	lockdep_assert_held(&kvm->irqfds.lock);
	list_for_each_entry(irqfd, &kvm->irqfds.items, list) {
		if (irqfd->producer && irqfd->producer->irq == host_irq &&
		    irqfd->gsi == guest_irq)
			return imsic_update_irqfd_routing(irqfd, set);
	}

	return 0;
}

int kvm_riscv_vcpu_aia_imsic_update(struct kvm_vcpu *vcpu)
{
	phys_addr_t new_vsfile_pa;
	struct imsic_mrif tmrif;
	void __iomem *new_vsfile_va;
	struct kvm *kvm = vcpu->kvm;
	struct kvm_run *run = vcpu->run;
	struct kvm_vcpu_aia *vaia = &vcpu->arch.aia_context;
	struct imsic *imsic = vaia->imsic_state;
	int ret = 0, new_vsfile_hgei = -1, old_vsfile_hgei, old_vsfile_cpu;

	/* Do nothing for emulation mode */
	if (kvm->arch.aia.mode == KVM_DEV_RISCV_AIA_MODE_EMUL)
		return 1;

	/* IMSIC vCPU state may not be initialized yet */
	if (!imsic)
		return 1;

	scoped_guard(read_lock_irqsave, &imsic->vsfile_lock) {
		if (imsic->failed_vsfile_cpu >= 0)
			return -EIO;
		old_vsfile_hgei = imsic->vsfile_hgei;
		old_vsfile_cpu = imsic->vsfile_cpu;
	}

	/* Do nothing if we are continuing on same CPU */
	if (old_vsfile_cpu == vcpu->cpu)
		return 1;

	/* Allocate new IMSIC VS-file */
	ret = kvm_riscv_aia_alloc_hgei(vcpu->cpu, vcpu,
				       &new_vsfile_va, &new_vsfile_pa);
	if (ret <= 0) {
		/* For HW acceleration mode, we can't continue */
		if (kvm->arch.aia.mode == KVM_DEV_RISCV_AIA_MODE_HWACCEL) {
			run->fail_entry.hardware_entry_failure_reason =
								CSR_HSTATUS;
			run->fail_entry.cpu = vcpu->cpu;
			run->exit_reason = KVM_EXIT_FAIL_ENTRY;
			return 0;
		}

		/* Release old IMSIC VS-file */
		if (old_vsfile_cpu >= 0)
			kvm_riscv_vcpu_aia_imsic_release(vcpu, old_vsfile_cpu);

		/* For automatic mode, we continue */
		goto done;
	}
	new_vsfile_hgei = ret;

	/*
	 * At this point, all interrupt producers are still using
	 * to the old IMSIC VS-file so we first move all interrupt
	 * producers to the new IMSIC VS-file.
	 */

	/* Ensure HGEIE CSR bit is zero before using the new IMSIC VS-file */
	csr_clear(CSR_HGEIE, BIT(new_vsfile_hgei));

	/* Zero-out new IMSIC VS-file */
	imsic_vsfile_local_clear(new_vsfile_hgei, imsic->nr_hw_eix);

	/* Update G-stage mapping for the new IMSIC VS-file */
	ret = kvm_riscv_mmu_ioremap(kvm, vcpu->arch.aia_context.imsic_addr,
				    new_vsfile_pa, IMSIC_MMIO_PAGE_SZ,
				    true, true);
	if (ret)
		goto fail_free_vsfile_hgei;

	/*
	 * Retarget IRQs before taking vsfile_lock. Publish the new
	 * VS-file only after the IOMMU update succeeds.
	 */
	scoped_guard(spinlock_irqsave, &kvm->irqfds.lock) {
		ret = imsic_set_target(vcpu, (struct riscv_iommu_ir_target){
			.type = RISCV_IOMMU_IR_TARGET_IMSIC,
			.hpa = new_vsfile_pa,
		});
		if (ret)
			goto fail_pin_vsfile_hgei;

		write_lock(&imsic->vsfile_lock);
		old_vsfile_cpu = imsic->vsfile_cpu;
		old_vsfile_hgei = imsic->vsfile_hgei;
		imsic_vsfile_set_hgei(imsic, vcpu->cpu, new_vsfile_hgei);
		imsic->vsfile_va = new_vsfile_va;
		imsic->vsfile_pa = new_vsfile_pa;
		write_unlock(&imsic->vsfile_lock);
	}

	/*
	 * At this point, all interrupt producers have been moved
	 * to the new IMSIC VS-file so we move register state from
	 * the old IMSIC VS/SW-file to the new IMSIC VS-file.
	 */

	memset(&tmrif, 0, sizeof(tmrif));
	if (old_vsfile_cpu >= 0) {
		/* The synchronous IPI must run without vsfile_lock held. */
		imsic_vsfile_read(old_vsfile_hgei, old_vsfile_cpu,
				  imsic->nr_hw_eix, true, &tmrif);

		/* Free-up old IMSIC VS-file */
		kvm_riscv_aia_free_hgei(old_vsfile_cpu, old_vsfile_hgei);
	} else {
		/* Read and clear register state from IMSIC SW-file */
		imsic_swfile_read(vcpu, true, &tmrif);
	}

	/* Restore register state in the new IMSIC VS-file */
	imsic_vsfile_local_update(new_vsfile_hgei, imsic->nr_hw_eix, &tmrif);

done:
	/* Set VCPU HSTATUS.VGEIN to new IMSIC VS-file */
	vcpu->arch.guest_context.hstatus &= ~HSTATUS_VGEIN;
	if (new_vsfile_hgei > 0)
		vcpu->arch.guest_context.hstatus |=
			((unsigned long)new_vsfile_hgei) << HSTATUS_VGEIN_SHIFT;

	/* Continue run-loop */
	return 1;

fail_pin_vsfile_hgei:
	/*
	 * Nothing is rolled back: the G-stage mapping and the IOMMU
	 * MSI PTEs already retargeted point at the new VS-file while
	 * vsfile_* still describe the old one. This is only safe
	 * because the VM is marked dead below, so no vCPU re-enters
	 * the guest and the new VS-file stays owned until every
	 * producer is unforwarded by kvm_irqfd_release() and the
	 * vCPU cleanup frees it. Making this failure recoverable
	 * requires undoing both before returning.
	 */
	scoped_guard(write_lock_irqsave, &imsic->vsfile_lock) {
		imsic->failed_vsfile_cpu = vcpu->cpu;
		imsic->failed_vsfile_hgei = new_vsfile_hgei;
	}
	KVM_BUG(ret, kvm, "Failed to retarget forwarded MSIs: %d\n", ret);
	return ret;

fail_free_vsfile_hgei:
	kvm_riscv_aia_free_hgei(vcpu->cpu, new_vsfile_hgei);
	return ret;
}

int kvm_riscv_vcpu_aia_imsic_rmw(struct kvm_vcpu *vcpu, unsigned long isel,
				 unsigned long *val, unsigned long new_val,
				 unsigned long wr_mask)
{
	u32 topei;
	struct imsic_mrif_eix *eix;
	int r, rc = KVM_INSN_CONTINUE_NEXT_SEPC;
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;

	/* If IMSIC vCPU state not initialized then forward to user space */
	if (!imsic)
		return KVM_INSN_EXIT_TO_USER_SPACE;

	if (isel == KVM_RISCV_AIA_IMSIC_TOPEI) {
		/* Read pending and enabled interrupt with highest priority */
		topei = imsic_mrif_topei(imsic->swfile, imsic->nr_eix,
					 imsic->nr_msis);
		if (val)
			*val = topei;

		/* Writes ignore value and clear top pending interrupt */
		if (topei && wr_mask) {
			topei >>= TOPEI_ID_SHIFT;
			if (topei) {
				eix = &imsic->swfile->eix[topei /
							  BITS_PER_TYPE(u64)];
				clear_bit(topei & (BITS_PER_TYPE(u64) - 1),
					  eix->eip);
			}
		}
	} else {
		r = imsic_mrif_rmw(imsic->swfile, imsic->nr_eix, isel,
				   val, new_val, wr_mask);
		/* Forward unknown IMSIC register to user-space */
		if (r)
			rc = (r == -ENOENT) ? 0 : KVM_INSN_ILLEGAL_TRAP;
	}

	if (wr_mask)
		imsic_swfile_extirq_update(vcpu);

	return rc;
}

int kvm_riscv_aia_imsic_rw_attr(struct kvm *kvm, unsigned long type,
				bool write, unsigned long *val)
{
	u32 isel, vcpu_id;
	unsigned long flags;
	struct imsic *imsic;
	struct kvm_vcpu *vcpu;
	int rc, vsfile_hgei, vsfile_cpu;

	if (!kvm_riscv_aia_initialized(kvm))
		return -ENODEV;

	vcpu_id = KVM_DEV_RISCV_AIA_IMSIC_GET_VCPU(type);
	vcpu = kvm_get_vcpu_by_id(kvm, vcpu_id);
	if (!vcpu)
		return -ENODEV;

	if (mutex_lock_killable(&vcpu->mutex))
		return -EINTR;

	imsic = vcpu->arch.aia_context.imsic_state;
	if (!imsic) {
		rc = -ENODEV;
		goto out_unlock;
	}
	isel = KVM_DEV_RISCV_AIA_IMSIC_GET_ISEL(type);

	read_lock_irqsave(&imsic->vsfile_lock, flags);

	rc = 0;
	vsfile_hgei = imsic->vsfile_hgei;
	vsfile_cpu = imsic->vsfile_cpu;
	if (vsfile_cpu < 0) {
		if (write) {
			rc = imsic_mrif_rmw(imsic->swfile, imsic->nr_eix,
					    isel, NULL, *val, -1UL);
			imsic_swfile_extirq_update(vcpu);
		} else
			rc = imsic_mrif_rmw(imsic->swfile, imsic->nr_eix,
					    isel, val, 0, 0);
	}

	read_unlock_irqrestore(&imsic->vsfile_lock, flags);

	if (!rc && vsfile_cpu >= 0)
		rc = imsic_vsfile_rw(vsfile_hgei, vsfile_cpu, imsic->nr_eix,
				     isel, write, val);

out_unlock:
	mutex_unlock(&vcpu->mutex);
	return rc;
}

int kvm_riscv_aia_imsic_has_attr(struct kvm *kvm, unsigned long type)
{
	u32 isel, vcpu_id;
	struct imsic *imsic;
	struct kvm_vcpu *vcpu;

	if (!kvm_riscv_aia_initialized(kvm))
		return -ENODEV;

	vcpu_id = KVM_DEV_RISCV_AIA_IMSIC_GET_VCPU(type);
	vcpu = kvm_get_vcpu_by_id(kvm, vcpu_id);
	if (!vcpu)
		return -ENODEV;

	imsic = vcpu->arch.aia_context.imsic_state;
	if (!imsic)
		return -ENODEV;

	isel = KVM_DEV_RISCV_AIA_IMSIC_GET_ISEL(type);
	return imsic_mrif_isel_check(imsic->nr_eix, isel);
}

void kvm_riscv_vcpu_aia_imsic_reset(struct kvm_vcpu *vcpu)
{
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;

	if (!imsic)
		return;

	kvm_riscv_vcpu_aia_imsic_release(vcpu, -1);

	/* The IOMMU can still set pending bits while the vCPU is in reset. */
	guard(write_lock_irqsave)(&imsic->vsfile_lock);
	imsic->swfile->eidelivery = 0;
	imsic->swfile->eithreshold = 0;
	for (unsigned int i = 0; i < ARRAY_SIZE(imsic->swfile->eix); i++) {
		struct imsic_mrif_eix *eix = &imsic->swfile->eix[i];

		for (unsigned int j = 0; j < ARRAY_SIZE(eix->eip); j++) {
			WRITE_ONCE(eix->eie[j], 0);
			xchg(&eix->eip[j], 0);
		}
	}
	imsic_swfile_extirq_update(vcpu);
}

int kvm_riscv_vcpu_aia_imsic_inject(struct kvm_vcpu *vcpu,
				    u32 guest_index, u32 offset, u32 iid)
{
	unsigned long flags;
	struct imsic_mrif_eix *eix;
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;

	/* We only emulate one IMSIC MMIO page for each Guest VCPU */
	if (!imsic || !iid || guest_index ||
	    (offset != IMSIC_MMIO_SETIPNUM_LE &&
	     offset != IMSIC_MMIO_SETIPNUM_BE))
		return -ENODEV;

	iid = (offset == IMSIC_MMIO_SETIPNUM_BE) ? __swab32(iid) : iid;
	if (imsic->nr_msis <= iid)
		return -EINVAL;

	read_lock_irqsave(&imsic->vsfile_lock, flags);

	if (imsic->vsfile_cpu >= 0) {
		writel(iid, imsic->vsfile_va + IMSIC_MMIO_SETIPNUM_LE);
	} else {
		eix = &imsic->swfile->eix[iid / BITS_PER_TYPE(u64)];
		set_bit(iid & (BITS_PER_TYPE(u64) - 1), eix->eip);
		imsic_swfile_extirq_update(vcpu);
	}

	read_unlock_irqrestore(&imsic->vsfile_lock, flags);

	return 0;
}

static int imsic_mmio_read(struct kvm_vcpu *vcpu, struct kvm_io_device *dev,
			   gpa_t addr, int len, void *val)
{
	if (len != 4 || (addr & 0x3) != 0)
		return -EOPNOTSUPP;

	*((u32 *)val) = 0;

	return 0;
}

static int imsic_mmio_write(struct kvm_vcpu *vcpu, struct kvm_io_device *dev,
			    gpa_t addr, int len, const void *val)
{
	struct kvm_msi msi = { 0 };

	if (len != 4 || (addr & 0x3) != 0)
		return -EOPNOTSUPP;

	msi.address_hi = addr >> 32;
	msi.address_lo = (u32)addr;
	msi.data = *((const u32 *)val);
	kvm_riscv_aia_inject_msi(vcpu->kvm, &msi);

	return 0;
};

static struct kvm_io_device_ops imsic_iodoev_ops = {
	.read = imsic_mmio_read,
	.write = imsic_mmio_write,
};

int kvm_riscv_vcpu_aia_imsic_init(struct kvm_vcpu *vcpu)
{
	int ret = 0;
	struct imsic *imsic;
	struct page *swfile_page;
	struct kvm *kvm = vcpu->kvm;

	/* Fail if we have zero IDs */
	if (!kvm->arch.aia.nr_ids)
		return -EINVAL;

	/* Allocate IMSIC context */
	imsic = kzalloc(sizeof(*imsic), GFP_KERNEL);
	if (!imsic)
		return -ENOMEM;
	vcpu->arch.aia_context.imsic_state = imsic;

	/* Setup IMSIC context  */
	imsic->vcpu = vcpu;
	INIT_LIST_HEAD(&imsic->notice_node);
	imsic->nr_msis = kvm->arch.aia.nr_ids + 1;
	rwlock_init(&imsic->vsfile_lock);
	raw_spin_lock_init(&imsic->hgei_lock);
	imsic->nr_eix = BITS_TO_U64(imsic->nr_msis);
	imsic->nr_hw_eix = BITS_TO_U64(kvm_riscv_aia_max_ids);
	imsic->vsfile_hgei = imsic->vsfile_cpu = -1;
	imsic->failed_vsfile_hgei = imsic->failed_vsfile_cpu = -1;

	/* Setup IMSIC SW-file */
	swfile_page = alloc_pages(GFP_KERNEL | __GFP_ZERO,
				  get_order(sizeof(*imsic->swfile)));
	if (!swfile_page) {
		ret = -ENOMEM;
		goto fail_free_imsic;
	}
	imsic->swfile = page_to_virt(swfile_page);
	imsic->swfile_pa = page_to_phys(swfile_page);
	raw_spin_lock_init(&imsic->swfile_extirq_lock);

	/* Setup IO device */
	kvm_iodevice_init(&imsic->iodev, &imsic_iodoev_ops);
	mutex_lock(&kvm->slots_lock);
	ret = kvm_io_bus_register_dev(kvm, KVM_MMIO_BUS,
				      vcpu->arch.aia_context.imsic_addr,
				      KVM_DEV_RISCV_IMSIC_SIZE,
				      &imsic->iodev);
	mutex_unlock(&kvm->slots_lock);
	if (ret)
		goto fail_free_swfile;

	return 0;

fail_free_swfile:
	free_pages((unsigned long)imsic->swfile,
		   get_order(sizeof(*imsic->swfile)));
fail_free_imsic:
	vcpu->arch.aia_context.imsic_state = NULL;
	kfree(imsic);
	return ret;
}

void kvm_riscv_vcpu_aia_imsic_cleanup(struct kvm_vcpu *vcpu)
{
	struct kvm *kvm = vcpu->kvm;
	struct imsic *imsic = vcpu->arch.aia_context.imsic_state;

	if (!imsic)
		return;

	imsic_vsfile_cleanup(imsic);

	mutex_lock(&kvm->slots_lock);
	kvm_io_bus_unregister_dev(kvm, KVM_MMIO_BUS, &imsic->iodev);
	mutex_unlock(&kvm->slots_lock);

	free_pages((unsigned long)imsic->swfile,
		   get_order(sizeof(*imsic->swfile)));

	vcpu->arch.aia_context.imsic_state = NULL;
	kfree(imsic);
}
