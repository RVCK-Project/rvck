// SPDX-License-Identifier: GPL-2.0
/*
 * T-HEAD C900 ACLINT supervisor timer compare register driver
 *
 * The T-HEAD C900 CLINT has a memory-mapped supervisor timer compare
 * register for each hart. The register raises the supervisor timer
 * interrupt, so the kernel can program timer events without an SBI call.
 */

#define pr_fmt(fmt) "thead-c900-stimer: " fmt

#include <linux/clockchips.h>
#include <linux/cpufeature.h>
#include <linux/cpuhotplug.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/percpu.h>
#include <clocksource/timer-riscv.h>
#include <asm/csr.h>
#include <asm/irq.h>
#include <asm/sbi.h>
#include <asm/timex.h>
#include <asm/vendorid_list.h>

#define THEAD_C900_CSR_SXSTATUS		0x5c0
#define THEAD_C900_SXSTATUS_CLINTEE	BIT(17)

static DEFINE_PER_CPU(void __iomem *, stimer_cmp);
static DEFINE_PER_CPU(struct clock_event_device, stimer_clockevent);
static bool stimer_cannot_wake_cpu __ro_after_init;

static void stimer_write(u64 val)
{
	void __iomem *reg = __this_cpu_read(stimer_cmp);

	/*
	 * Set the low word to all ones first. Each intermediate value is then
	 * at least the smaller of the old and the new value, so the update
	 * cannot raise an early interrupt.
	 */
	writel(U32_MAX, reg);
	writel(upper_32_bits(val), reg + 4);
	writel(lower_32_bits(val), reg);

	/* Read back so that the writes complete before the function returns. */
	readl(reg);
}

static int stimer_set_next_event(unsigned long delta,
				 struct clock_event_device *ce)
{
	stimer_write(get_cycles64() + delta);
	return 0;
}

static void stimer_interrupt(void)
{
	struct clock_event_device *ce = this_cpu_ptr(&stimer_clockevent);

	stimer_write(U64_MAX);
	ce->event_handler(ce);
}

/* The device takes the supervisor timer interrupt while it is in use. */
static int stimer_set_oneshot(struct clock_event_device *ce)
{
	return riscv_timer_set_interrupt_handler(stimer_interrupt);
}

static int stimer_oneshot_stopped(struct clock_event_device *ce)
{
	stimer_write(U64_MAX);
	return 0;
}

static int stimer_shutdown(struct clock_event_device *ce)
{
	stimer_write(U64_MAX);
	return riscv_timer_set_interrupt_handler(NULL);
}

static int stimer_starting_cpu(unsigned int cpu)
{
	struct clock_event_device *ce = per_cpu_ptr(&stimer_clockevent, cpu);

	if (!per_cpu(stimer_cmp, cpu))
		return 0;

	/* The compare registers raise interrupts only when CLINTEE is set. */
	if (!(csr_read(THEAD_C900_CSR_SXSTATUS) & THEAD_C900_SXSTATUS_CLINTEE)) {
		pr_warn("CPU%u: CLINTEE is clear, keeping the SBI timer\n", cpu);
		return 0;
	}

	ce->name = "thead_c900_stimer";
	ce->features = CLOCK_EVT_FEAT_ONESHOT | CLOCK_EVT_FEAT_PERCPU;
	if (stimer_cannot_wake_cpu)
		ce->features |= CLOCK_EVT_FEAT_C3STOP;
	ce->rating = 300;
	ce->cpumask = cpumask_of(cpu);
	ce->set_next_event = stimer_set_next_event;
	ce->set_state_oneshot = stimer_set_oneshot;
	ce->set_state_oneshot_stopped = stimer_oneshot_stopped;
	ce->set_state_shutdown = stimer_shutdown;

	stimer_write(U64_MAX);
	clockevents_config_and_register(ce, riscv_timebase, 100, ULONG_MAX);

	return 0;
}

static int __init stimer_map(struct device_node *np)
{
	struct of_phandle_args parent;
	unsigned long hartid;
	struct resource res;
	void __iomem *base;
	unsigned int cpu;
	u32 i, nr;
	int rc;

	nr = of_irq_count(np);
	rc = of_address_to_resource(np, 0, &res);
	if (rc)
		return rc;
	if (!nr || nr > resource_size(&res) / sizeof(u64))
		return -EINVAL;

	base = of_iomap(np, 0);
	if (!base)
		return -ENOMEM;

	for (i = 0; i < nr; i++) {
		rc = of_irq_parse_one(np, i, &parent);
		if (rc)
			goto err_unmap;

		rc = riscv_of_parent_hartid(parent.np, &hartid);
		of_node_put(parent.np);
		if (rc || parent.args_count != 1 ||
		    parent.args[0] != RV_IRQ_TIMER) {
			rc = -EINVAL;
			goto err_unmap;
		}

		rc = riscv_hartid_to_cpuid(hartid);
		if (rc < 0)
			continue;

		cpu = rc;
		if (per_cpu(stimer_cmp, cpu)) {
			rc = -EEXIST;
			goto err_unmap;
		}
		per_cpu(stimer_cmp, cpu) = base + i * sizeof(u64);
	}

	return 0;

err_unmap:
	for_each_possible_cpu(cpu) {
		void __iomem *reg = per_cpu(stimer_cmp, cpu);

		if (reg >= base && reg < base + resource_size(&res))
			per_cpu(stimer_cmp, cpu) = NULL;
	}
	iounmap(base);
	return rc;
}

static int __init stimer_init(struct device_node *unused)
{
	struct device_node *np;
	static bool done;
	int rc;

	/*
	 * TIMER_OF_DECLARE calls this function once for each available node.
	 * The first call maps the registers of all available nodes, so that
	 * the boot CPU can use its register. Later calls do nothing.
	 */
	if (done)
		return 0;
	done = true;

	if (riscv_isa_extension_available(NULL, SSTC) ||
	    sbi_get_mvendorid() != THEAD_VENDOR_ID) {
		pr_info("not used on this system\n");
		return 0;
	}

	np = of_find_compatible_node(NULL, NULL, "riscv,timer");
	if (np) {
		stimer_cannot_wake_cpu =
			of_property_read_bool(np, "riscv,timer-cannot-wake-cpu");
		of_node_put(np);
	}

	for_each_compatible_node(np, NULL, "thead,c900-aclint-stimer") {
		if (!of_device_is_available(np))
			continue;

		rc = stimer_map(np);
		if (rc)
			pr_warn("%pOF: cannot use the compare registers: %d\n",
				np, rc);
	}

	rc = cpuhp_setup_state(CPUHP_AP_THEAD_C900_STIMER_STARTING,
			       "clockevents/thead/c900-stimer:starting",
			       stimer_starting_cpu, NULL);
	if (rc)
		pr_err("cannot set up the CPU hotplug state: %d\n", rc);

	return rc;
}

TIMER_OF_DECLARE(thead_c900_stimer, "thead,c900-aclint-stimer", stimer_init);
