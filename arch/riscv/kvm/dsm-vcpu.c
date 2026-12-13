// SPDX-License-Identifier: GPL-2.0
/*
 * RISC-V DSM vCPU state forwarding and clock synchronization.
 * RISC-V adaptation: Su Yingze <suyingze@sjtu.edu.cn>
 */

#include <linux/kvm_host.h>
#include <linux/uaccess.h>
#include <asm/delay.h>
#include <asm/kvm_vcpu_sbi.h>
#include <asm/timex.h>

#include "dsm.h"

void kvm_dsm_forward_ipi(struct kvm_vcpu *vcpu, struct kvm_run *run,
			 unsigned long hmask, unsigned long hbase)
{
	vcpu->stat.ecall_exit_stat++;
	run->exit_reason = KVM_EXIT_DSM_SEND_IRQ;
	run->dsm_riscv_ipi.vcpu_id = vcpu->vcpu_id;
	run->dsm_riscv_ipi.hart_mask = hmask;
	run->dsm_riscv_ipi.hart_base = hbase;
	run->dsm_riscv_ipi.pad = 0;
}

void kvm_dsm_forward_hart_start(struct kvm_vcpu *vcpu, struct kvm_run *run)
{
	const struct kvm_cpu_context *cp = &vcpu->arch.guest_context;
	u64 host_cycles = get_cycles64();
	u64 guest_cycles = host_cycles + vcpu->kvm->arch.timer.time_delta;

	pr_info("kvm-riscv-dsm: hsm send source=%u target=%lu host_cycles=%llu guest_cycles=%llu time_delta=%lld\n",
		vcpu->vcpu_id, cp->a0, host_cycles, guest_cycles,
		(s64)vcpu->kvm->arch.timer.time_delta);
	vcpu->stat.ecall_exit_stat++;
	run->exit_reason = KVM_EXIT_DSM_HSM_START;
	run->dsm_riscv_hsm.vcpu_id = vcpu->vcpu_id;
	run->dsm_riscv_hsm.target_vcpu_id = cp->a0;
	run->dsm_riscv_hsm.source_dsm_id = vcpu->kvm->arch.dsm_id;
	run->dsm_riscv_hsm.pad = 0;
	run->dsm_riscv_hsm.start_addr = cp->a1;
	run->dsm_riscv_hsm.opaque = cp->a2;
	/*
	 * A host-local time_delta cannot be reused on another physical
	 * machine because get_cycles64() has a different origin there.
	 * Forward the source guest counter snapshot instead; the target
	 * derives its own local delta from that snapshot.
	 */
	run->dsm_riscv_hsm.guest_cycles = guest_cycles;
}

static int kvm_riscv_dsm_ipi(struct kvm *kvm, struct kvm_dsm_riscv_ipi *params)
{
	int ret = 0;
	unsigned long i;
	unsigned long hmask = params->hart_mask;
	unsigned long hbase = params->hart_base;
	unsigned long hart_bit = 0;
	struct kvm_vcpu *vcpu;

	if (params->hart_base == ~0ULL)
		hbase = -1UL;

	kvm_for_each_vcpu(i, vcpu, kvm) {
		if (hbase != -1UL) {
			if (vcpu->vcpu_id < hbase)
				continue;
			hart_bit = vcpu->vcpu_id - hbase;
			if (hart_bit >= BITS_PER_LONG)
				continue;
			if (!(hmask & BIT(hart_bit)))
				continue;
		}

		ret = kvm_riscv_vcpu_set_interrupt(vcpu, IRQ_VS_SOFT);
		if (ret < 0)
			break;
	}

	return ret;
}

static int kvm_riscv_dsm_hsm_start(struct kvm *kvm,
				   struct kvm_dsm_riscv_hsm *params)
{
	struct kvm_vcpu *target_vcpu;
	u64 old_time_delta;
	u64 new_time_delta;
	u64 host_cycles;
	u64 guest_cycles;
	u64 source_guest_cycles;
	u32 target_delay_cycles = 0;
	bool timer_synced_now = false;
	int ret = 0;

	target_vcpu = kvm_get_vcpu_by_id(kvm, params->target_vcpu_id);
	if (!target_vcpu)
		return -EINVAL;

	ret = kvm_dsm_sync_remote_gpa(kvm, params->opaque,
				      params->source_dsm_id);
	if (ret)
		return ret;

	spin_lock(&target_vcpu->arch.mp_state_lock);

	if (!kvm_riscv_vcpu_stopped(target_vcpu)) {
		ret = -EALREADY;
		goto out;
	}

	host_cycles = get_cycles64();
	source_guest_cycles = params->guest_cycles;
	if (params->pad) {
		/*
		 * Userspace samples the target counter with the source Guest
		 * counter.  Account for time spent synchronizing the remote HSM
		 * page before this ioctl can apply the timer offset.  A u32
		 * subtraction deliberately handles one low-word wrap; this path
		 * is expected to complete far inside that interval.
		 */
		target_delay_cycles = (u32)host_cycles - params->pad;
		source_guest_cycles += target_delay_cycles;
	}
	spin_lock(&kvm->arch.dsm_timer_lock);
	old_time_delta = kvm->arch.timer.time_delta;
	if (!kvm->arch.dsm_timer_synced) {
		/*
		 * The source and target host counters have unrelated origins.
		 * Rebase the source guest-time snapshot onto this host's counter.
		 * Synchronize once per VM so later HSM starts cannot move time
		 * backwards because of network-latency jitter.
		 */
		new_time_delta = source_guest_cycles - host_cycles;
		WRITE_ONCE(kvm->arch.timer.time_delta, new_time_delta);
		kvm->arch.dsm_timer_synced = true;
		timer_synced_now = true;
	}
	guest_cycles = host_cycles + kvm->arch.timer.time_delta;
	spin_unlock(&kvm->arch.dsm_timer_lock);

	if (timer_synced_now)
		pr_info("kvm-riscv-dsm: timer sync source_guest_cycles=%llu adjusted_guest_cycles=%llu target_delay_cycles=%u old_time_delta=%lld new_time_delta=%lld\n",
			params->guest_cycles, source_guest_cycles,
			target_delay_cycles, (s64)old_time_delta,
			(s64)kvm->arch.timer.time_delta);

	pr_info("kvm-riscv-dsm: hsm receive source=%u target=%u host_cycles=%llu guest_cycles=%llu source_guest_cycles=%llu adjusted_guest_cycles=%llu target_delay_cycles=%u time_delta=%lld synced_now=%u\n",
		params->vcpu_id, params->target_vcpu_id, host_cycles,
		guest_cycles, params->guest_cycles,
		source_guest_cycles, target_delay_cycles,
		(s64)kvm->arch.timer.time_delta, timer_synced_now);

	kvm_riscv_vcpu_sbi_request_reset(target_vcpu, params->start_addr,
					params->opaque);

	__kvm_riscv_vcpu_power_on(target_vcpu);

out:
	spin_unlock(&target_vcpu->arch.mp_state_lock);
	return ret;
}

static void kvm_riscv_dsm_clock_get(struct kvm *kvm,
				    struct kvm_dsm_riscv_clock *params)
{
	u64 host_cycles = get_cycles64();

	spin_lock(&kvm->arch.dsm_timer_lock);
	params->guest_cycles = host_cycles + kvm->arch.timer.time_delta;
	spin_unlock(&kvm->arch.dsm_timer_lock);
	params->frequency = riscv_timebase;
	params->target_host_cycles_low = 0;
	params->flags = 0;
	params->error_cycles = 0;
	params->applied_cycles = 0;
}

static int kvm_riscv_dsm_clock_sync(struct kvm *kvm,
				     struct kvm_dsm_riscv_clock *params)
{
	u64 source_guest_cycles;
	u64 target_guest_cycles;
	u64 max_step;
	u64 applied_cycles = 0;
	u64 host_cycles;
	s64 error_cycles;
	u32 target_delay_cycles;

	if (!params->frequency || params->frequency != riscv_timebase)
		return -EINVAL;

	host_cycles = get_cycles64();
	target_delay_cycles = (u32)host_cycles -
		params->target_host_cycles_low;
	source_guest_cycles = params->guest_cycles + target_delay_cycles;

	spin_lock(&kvm->arch.dsm_timer_lock);
	target_guest_cycles = host_cycles + kvm->arch.timer.time_delta;
	error_cycles = (s64)(source_guest_cycles - target_guest_cycles);
	/*
	 * Never move a running Guest clock backwards.  The current two-node
	 * deployment uses the faster host as its clock master, so normal drift
	 * corrections are small forward steps.  Bound a single step to 10 ms to
	 * keep a delayed or corrupt control message from causing a large jump.
	 */
	if (error_cycles > 0) {
		max_step = max_t(u64, 1, riscv_timebase / 100);
		applied_cycles = min_t(u64, error_cycles, max_step);
		kvm->arch.timer.time_delta += applied_cycles;
		params->flags |= KVM_DSM_RISCV_CLOCK_APPLIED;
	} else {
		params->flags &= ~KVM_DSM_RISCV_CLOCK_APPLIED;
	}
	spin_unlock(&kvm->arch.dsm_timer_lock);

	params->error_cycles = error_cycles;
	params->applied_cycles = applied_cycles;
	if (applied_cycles)
		kvm_make_all_cpus_request(kvm, KVM_REQ_DSM_TIMER_UPDATE);

	pr_info("kvm-riscv-dsm: periodic clock sync source_guest_cycles=%llu target_guest_cycles=%llu target_delay_cycles=%u error_cycles=%lld applied_cycles=%llu\n",
		source_guest_cycles, target_guest_cycles, target_delay_cycles,
		error_cycles, applied_cycles);
	return 0;
}

long kvm_dsm_vcpu_ioctl(struct kvm *kvm, unsigned int ioctl, unsigned long arg)
{
	void __user *argp = (void __user *)arg;

	if (!kvm_riscv_dsm_enabled(&kvm->arch))
		return -EINVAL;

	switch (ioctl) {
	case KVM_DSM_IPI: {
		struct kvm_dsm_riscv_ipi params;

		if (copy_from_user(&params, argp, sizeof(params)))
			return -EFAULT;
		return kvm_riscv_dsm_ipi(kvm, &params);
	}
	case KVM_DSM_HSM_START: {
		struct kvm_dsm_riscv_hsm params;

		if (copy_from_user(&params, argp, sizeof(params)))
			return -EFAULT;
		return kvm_riscv_dsm_hsm_start(kvm, &params);
	}
	case KVM_DSM_CLOCK_GET: {
		struct kvm_dsm_riscv_clock params = {};

		kvm_riscv_dsm_clock_get(kvm, &params);
		if (copy_to_user(argp, &params, sizeof(params)))
			return -EFAULT;
		return 0;
	}
	case KVM_DSM_CLOCK_SYNC: {
		struct kvm_dsm_riscv_clock params;
		int ret;

		if (copy_from_user(&params, argp, sizeof(params)))
			return -EFAULT;
		ret = kvm_riscv_dsm_clock_sync(kvm, &params);
		if (ret)
			return ret;
		if (copy_to_user(argp, &params, sizeof(params)))
			return -EFAULT;
		return 0;
	}
	default:
		return -EINVAL;
	}
}
