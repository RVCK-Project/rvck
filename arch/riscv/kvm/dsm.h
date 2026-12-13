/* RISC-V adaptation: Su Yingze <suyingze@sjtu.edu.cn> */
#ifndef ARCH_RISCV_KVM_DSM_H
#define ARCH_RISCV_KVM_DSM_H

#include <linux/kvm_host.h>
#include "dsm-types.h"

#include "dsm-util.h"

#include "ivy.h"

#ifdef CONFIG_KVM_DSM
int kvm_dsm_acquire_page(struct kvm *kvm, struct kvm_memory_slot **slot,
		gfn_t gfn, bool write);
int kvm_dsm_vcpu_acquire_page(struct kvm_vcpu *vcpu,
		struct kvm_memory_slot **slot, gfn_t gfn, bool write);
void kvm_dsm_release_page(struct kvm *kvm, struct kvm_memory_slot *slot,
		gfn_t gfn);
void kvm_dsm_vcpu_release_page(struct kvm_vcpu *vcpu,
		struct kvm_memory_slot *slot, gfn_t gfn);
int kvm_dsm_acquire(struct kvm *kvm, struct kvm_memslots **slots, gpa_t gpa,
		unsigned long len, bool write);
int kvm_dsm_vcpu_acquire(struct kvm_vcpu *vcpu, struct kvm_memslots **slots,
		gpa_t gpa, unsigned long len, bool write);
void kvm_dsm_release(struct kvm *kvm, struct kvm_memslots *slot, gpa_t gpa,
		unsigned long len);
void kvm_dsm_vcpu_release(struct kvm_vcpu *vcpu, struct kvm_memslots *slots,
		gpa_t gpa, unsigned long len);

int kvm_dsm_sync_remote_gpa(struct kvm *kvm, gpa_t gpa, u32 owner);

void kvm_dsm_stop(struct kvm *kvm);
void kvm_dsm_free(struct kvm *kvm);
long kvm_vm_ioctl_dsm(struct kvm *kvm, unsigned ioctl, unsigned long arg);

void kvm_dsm_commit_memory_region(struct kvm *kvm,
				  struct kvm_memory_slot *old,
				  const struct kvm_memory_slot *new,
				  enum kvm_mr_change change);

#ifdef CONFIG_KVM_DSM_IRQ_FORWARD
void kvm_dsm_forward_ipi(struct kvm_vcpu *vcpu, struct kvm_run *run,
			 unsigned long hmask, unsigned long hbase);
void kvm_dsm_forward_hart_start(struct kvm_vcpu *vcpu, struct kvm_run *run);
long kvm_dsm_vcpu_ioctl(struct kvm *kvm, unsigned int ioctl, unsigned long arg);
#endif

#else
static inline int kvm_dsm_acquire_page(struct kvm *kvm,
		struct kvm_memory_slot **slot, gfn_t gfn, bool write)
{
	return KVM_DSM_ACCESS_RW;
}

static inline int kvm_dsm_vcpu_acquire_page(struct kvm_vcpu *vcpu,
		struct kvm_memory_slot **slot, gfn_t gfn, bool write)
{
	return KVM_DSM_ACCESS_RW;
}

static inline void kvm_dsm_release_page(struct kvm *kvm,
		struct kvm_memory_slot *slot, gfn_t gfn)
{
}

static inline void kvm_dsm_vcpu_release_page(struct kvm_vcpu *vcpu,
		struct kvm_memory_slot *slot, gfn_t gfn)
{
}

static inline int kvm_dsm_acquire(struct kvm *kvm,
		struct kvm_memslots **slots, gpa_t gpa, unsigned long len,
		bool write)
{
	return KVM_DSM_ACCESS_RW;
}

static inline int kvm_dsm_vcpu_acquire(struct kvm_vcpu *vcpu,
		struct kvm_memslots **slots, gpa_t gpa, unsigned long len,
		bool write)
{
	return KVM_DSM_ACCESS_RW;
}

static inline void kvm_dsm_release(struct kvm *kvm, struct kvm_memslots *slot,
		gpa_t gpa, unsigned long len)
{
}

static inline void kvm_dsm_vcpu_release(struct kvm_vcpu *vcpu,
		struct kvm_memslots *slots, gpa_t gpa, unsigned long len)
{
}

static inline int kvm_dsm_sync_remote_gpa(struct kvm *kvm, gpa_t gpa,
					  u32 owner)
{
	return 0;
}

static inline void kvm_dsm_free(struct kvm *kvm)
{
}

static inline long kvm_vm_ioctl_dsm(struct kvm *kvm, unsigned ioctl,
		unsigned long arg)
{
	return -ENOTTY;
}

#endif /* CONFIG_KVM_DSM */

#endif /* ARCH_RISCV_KVM_DSM_H */
