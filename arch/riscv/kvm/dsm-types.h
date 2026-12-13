/* SPDX-License-Identifier: GPL-2.0 */
/* RISC-V adaptation: Su Yingze <suyingze@sjtu.edu.cn> */
#ifndef __RISCV_KVM_DSM_TYPES_H__
#define __RISCV_KVM_DSM_TYPES_H__

#include <linux/types.h>

#define DSM_TXID_ANY		(~0U)

/*
 * Metadata carried next to every DSM transaction.  The wire layout matches
 * the ARM TCP/Ivy reference implementation.
 */
typedef struct tx_add {
	u16 inv_copyset;
	u16 version;
	u32 txid;
} tx_add_t;

#endif /* __RISCV_KVM_DSM_TYPES_H__ */
