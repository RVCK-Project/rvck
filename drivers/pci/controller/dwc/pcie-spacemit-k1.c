// SPDX-License-Identifier: GPL-2.0
/*
 * SpacemiT K1 PCIe host driver
 *
 * Copyright (C) 2025 by RISCstar Solutions Corporation.  All rights reserved.
 * Copyright (c) 2023, spacemit Corporation.
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/gfp.h>
#include <linux/mfd/syscon.h>
#include <linux/mod_devicetable.h>
#include <linux/of.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/regulator/consumer.h>
#include <linux/reset.h>
#include <linux/types.h>

#include "../../pci.h"
#include "pcie-designware.h"

/* Register definitions missing from the 6.6 DesignWare headers. */
#define GEN3_EQ_CTRL			0x8a8
#define GEN3_EQ_CTRL_PSET_REQ_VEC	GENMASK(23, 8)
#define COHERENCY_CTRL3			0x8e8

/* Offsets and field definitions for link management registers */
#define K1_PHY_AHB_IRQ_EN			0x0000
#define PCIE_INTERRUPT_EN		BIT(0)

#define K1_PHY_AHB_LINK_STS			0x0004
#define SMLH_LINK_UP			BIT(1)
#define RDLH_LINK_UP			BIT(12)

#define INTR_STATUS				0x0010

#define INTR_ENABLE				0x0014
#define MSI_CTRL_INT			BIT(11)
#define RDLH_LINK_UP_INT		BIT(20)

#define K3_PHY_AHB_IRQSTATUS_INTX		0x0008

#define K3_ADDR_INTR_STATUS1			0x0018

#define K3_CACHE_MSTR_AWCACHE_MODE	GENMASK(14, 11)
#define K3_CACHE_MSTR_AWCACHE_BEHAVIOR	0xf

/* Some controls require APMU regmap access */
#define SYSCON_APMU			"spacemit,apmu"

/* Offsets and field definitions for APMU registers */
#define PCIE_CLK_RESET_CONTROL			0x0000
#define LTSSM_EN			BIT(6)
#define PCIE_AUX_PWR_DET		BIT(9)
#define PCIE_RC_PERST			BIT(12)	/* 1: assert PERST# */
#define APP_HOLD_PHY_RST		BIT(30)
#define DEVICE_TYPE_RC			BIT(31)	/* 0: endpoint; 1: RC */

#define PCIE_CONTROL_LOGIC			0x0004
#define PCIE_SOFT_RESET			BIT(0)
#define PCIE_PERSTN_OE			BIT(24)
#define PCIE_PERSTN_OUT			BIT(25)
#define PCIE_IGNORE_PERSTN		BIT(31)

struct k1_pcie;

struct k1_pcie_device_data {
	const struct dw_pcie_host_ops *host_ops;
	const struct dw_pcie_ops *ops;
	int (*parse_port)(struct k1_pcie *k1);
	unsigned int max_phy_count;
	unsigned int device_id;
};

struct k1_pcie {
	struct dw_pcie pci;
	const struct k1_pcie_device_data *data;
	struct phy **phys;
	unsigned int phy_count;
	void __iomem *link;
	struct regmap *pmu;	/* Errors ignored; MMIO-backed regmap */
	u32 pmu_off;
};

#define to_k1_pcie(dw_pcie) \
		platform_get_drvdata(to_platform_device((dw_pcie)->dev))

static void k1_pcie_toggle_soft_reset(struct k1_pcie *k1)
{
	u32 offset;
	u32 val;

	/*
	 * Write, then read back to guarantee it has reached the device
	 * before we start the delay.
	 */
	offset = k1->pmu_off + PCIE_CONTROL_LOGIC;
	regmap_set_bits(k1->pmu, offset, PCIE_SOFT_RESET);
	regmap_read(k1->pmu, offset, &val);

	mdelay(2);

	regmap_clear_bits(k1->pmu, offset, PCIE_SOFT_RESET);
}

/* Enable app clocks, deassert resets */
static int k1_pcie_enable_resources(struct k1_pcie *k1)
{
	struct dw_pcie *pci = &k1->pci;
	int ret;

	ret = clk_bulk_prepare_enable(ARRAY_SIZE(pci->app_clks), pci->app_clks);
	if (ret)
		return ret;

	ret = reset_control_bulk_deassert(ARRAY_SIZE(pci->app_rsts),
					  pci->app_rsts);
	if (ret)
		goto err_disable_clks;

	return 0;

err_disable_clks:
	clk_bulk_disable_unprepare(ARRAY_SIZE(pci->app_clks), pci->app_clks);

	return ret;
}

/* Assert resets, disable app clocks */
static void k1_pcie_disable_resources(struct k1_pcie *k1)
{
	struct dw_pcie *pci = &k1->pci;

	reset_control_bulk_assert(ARRAY_SIZE(pci->app_rsts), pci->app_rsts);
	clk_bulk_disable_unprepare(ARRAY_SIZE(pci->app_clks), pci->app_clks);
}

static int k1_pcie_get_phy_handle(struct k1_pcie *k1, struct device_node *node)
{
	const struct k1_pcie_device_data *data = k1->data;
	struct device *dev = k1->pci.dev;
	int count, i;

	count = of_count_phandle_with_args(node, "phys", "#phy-cells");
	if (count < 0)
		return count;
	if (!count)
		return -ENOENT;
	if (count > data->max_phy_count)
		return -EINVAL;

	k1->phys = devm_kcalloc(dev, count, sizeof(*k1->phys), GFP_KERNEL);
	if (!k1->phys)
		return -ENOMEM;

	for (i = 0; i < count; i++) {
		k1->phys[i] = devm_of_phy_get_by_index(dev, node, i);
		if (IS_ERR(k1->phys[i]))
			return PTR_ERR(k1->phys[i]);
	}

	k1->phy_count = count;

	return 0;
}

/* Keep the PHY bulk operations local to the driver on Linux 6.6. */
static int k1_pcie_init_phys(struct k1_pcie *k1)
{
	int i, ret;

	for (i = 0; i < k1->phy_count; i++) {
		ret = phy_init(k1->phys[i]);
		if (ret)
			goto err_exit;
	}

	return 0;

err_exit:
	while (i--)
		phy_exit(k1->phys[i]);

	return ret;
}

static void k1_pcie_exit_phys(struct k1_pcie *k1)
{
	int i;

	for (i = k1->phy_count - 1; i >= 0; i--)
		phy_exit(k1->phys[i]);
}

static int k1_pcie_power_on_phys(struct k1_pcie *k1)
{
	int i, ret;

	for (i = 0; i < k1->phy_count; i++) {
		ret = phy_power_on(k1->phys[i]);
		if (ret)
			goto err_power_off;
	}

	return 0;

err_power_off:
	while (i--)
		phy_power_off(k1->phys[i]);

	return ret;
}

static void k1_pcie_power_off_phys(struct k1_pcie *k1)
{
	int i;

	for (i = k1->phy_count - 1; i >= 0; i--)
		phy_power_off(k1->phys[i]);
}

/* FIXME: Disable ASPM L1 to avoid errors reported on some NVMe drives */
static void k1_pcie_disable_aspm_l1(struct k1_pcie *k1)
{
	struct dw_pcie *pci = &k1->pci;
	u8 offset;
	u32 val;

	offset = dw_pcie_find_capability(pci, PCI_CAP_ID_EXP);
	offset += PCI_EXP_LNKCAP;

	dw_pcie_dbi_ro_wr_en(pci);
	val = dw_pcie_readl_dbi(pci, offset);
	val &= ~PCI_EXP_LNKCAP_ASPM_L1;
	dw_pcie_writel_dbi(pci, offset, val);
	dw_pcie_dbi_ro_wr_dis(pci);
}

static void k1_pcie_set_device_id(struct k1_pcie *k1)
{
	struct dw_pcie *pci = &k1->pci;

	dw_pcie_dbi_ro_wr_en(pci);
	dw_pcie_writew_dbi(pci, PCI_VENDOR_ID, PCI_VENDOR_ID_SPACEMIT);
	dw_pcie_writew_dbi(pci, PCI_DEVICE_ID, k1->data->device_id);
	dw_pcie_dbi_ro_wr_dis(pci);
}

static int k1_pcie_init(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	struct k1_pcie *k1 = to_k1_pcie(pci);
	u32 reset_ctrl;
	u32 val;
	int ret;

	k1_pcie_toggle_soft_reset(k1);

	ret = k1_pcie_enable_resources(k1);
	if (ret)
		return ret;

	/* Set the PCI vendor and device ID */
	k1_pcie_set_device_id(k1);

	/*
	 * Start by asserting fundamental reset (drive PERST# low).  The
	 * PCI CEM spec says that PERST# should be deasserted at least
	 * 100ms after the power becomes stable, so we'll insert that
	 * delay first.  Write, then read it back to guarantee the write
	 * reaches the device before we start the delay.
	 */
	reset_ctrl = k1->pmu_off + PCIE_CLK_RESET_CONTROL;
	regmap_set_bits(k1->pmu, reset_ctrl, PCIE_RC_PERST);
	regmap_read(k1->pmu, reset_ctrl, &val);
	mdelay(PCIE_T_PVPERL_MS);

	/*
	 * Put the controller in root complex mode, and indicate that
	 * Vaux (3.3v) is present.
	 */
	regmap_set_bits(k1->pmu, reset_ctrl, DEVICE_TYPE_RC | PCIE_AUX_PWR_DET);

	ret = k1_pcie_init_phys(k1);
	if (ret)
		goto failed_phy_init;

	ret = k1_pcie_power_on_phys(k1);
	if (ret)
		goto failed_phy_power_on;

	/* Deassert fundamental reset (drive PERST# high) */
	regmap_clear_bits(k1->pmu, reset_ctrl, PCIE_RC_PERST);

	/* Finally, as a workaround, disable ASPM L1 */
	k1_pcie_disable_aspm_l1(k1);

	return 0;

failed_phy_power_on:
	k1_pcie_exit_phys(k1);
failed_phy_init:
	k1_pcie_disable_resources(k1);

	return ret;
}

static void k1_pcie_deinit(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	struct k1_pcie *k1 = to_k1_pcie(pci);

	/* Assert fundamental reset (drive PERST# low) */
	regmap_set_bits(k1->pmu, k1->pmu_off + PCIE_CLK_RESET_CONTROL,
			PCIE_RC_PERST);

	k1_pcie_power_off_phys(k1);
	k1_pcie_exit_phys(k1);

	k1_pcie_disable_resources(k1);
}

static const struct dw_pcie_host_ops k1_pcie_host_ops = {
	.host_init	= k1_pcie_init,
	.host_deinit	= k1_pcie_deinit,
};

static int k1_pcie_link_up(struct dw_pcie *pci)
{
	struct k1_pcie *k1 = to_k1_pcie(pci);
	u32 val;

	val = readl_relaxed(k1->link + K1_PHY_AHB_LINK_STS);

	return (val & RDLH_LINK_UP) && (val & SMLH_LINK_UP);
}

static int k1_pcie_start_link(struct dw_pcie *pci)
{
	struct k1_pcie *k1 = to_k1_pcie(pci);
	u32 val;

	/* Stop holding the PHY in reset, and enable link training */
	regmap_update_bits(k1->pmu, k1->pmu_off + PCIE_CLK_RESET_CONTROL,
			   APP_HOLD_PHY_RST | LTSSM_EN, LTSSM_EN);

	/* Enable the MSI interrupt */
	writel_relaxed(MSI_CTRL_INT, k1->link + INTR_ENABLE);

	/* Top-level interrupt enable */
	val = readl_relaxed(k1->link + K1_PHY_AHB_IRQ_EN);
	val |= PCIE_INTERRUPT_EN;
	writel_relaxed(val, k1->link + K1_PHY_AHB_IRQ_EN);

	return 0;
}

static void k1_pcie_stop_link(struct dw_pcie *pci)
{
	struct k1_pcie *k1 = to_k1_pcie(pci);
	u32 val;

	/* Disable interrupts */
	val = readl_relaxed(k1->link + K1_PHY_AHB_IRQ_EN);
	val &= ~PCIE_INTERRUPT_EN;
	writel_relaxed(val, k1->link + K1_PHY_AHB_IRQ_EN);

	writel_relaxed(0, k1->link + INTR_ENABLE);

	/* Disable the link and hold the PHY in reset */
	regmap_update_bits(k1->pmu, k1->pmu_off + PCIE_CLK_RESET_CONTROL,
			   APP_HOLD_PHY_RST | LTSSM_EN, APP_HOLD_PHY_RST);
}

static const struct dw_pcie_ops k1_pcie_ops = {
	.link_up	= k1_pcie_link_up,
	.start_link	= k1_pcie_start_link,
	.stop_link	= k1_pcie_stop_link,
};

static int k1_pcie_parse_port(struct k1_pcie *k1)
{
	struct device *dev = k1->pci.dev;
	struct device_node *root_port;
	int ret;

	/* We assume only one root port */
	root_port = of_get_next_available_child(dev_of_node(dev), NULL);
	if (!root_port)
		return -EINVAL;

	ret = k1_pcie_get_phy_handle(k1, root_port);

	of_node_put(root_port);

	return ret;
}

static int k3_pcie_init(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	struct k1_pcie *k1 = to_k1_pcie(pci);
	u32 reset_ctrl = k1->pmu_off + PCIE_CLK_RESET_CONTROL;
	u32 val;
	int ret;

	regmap_clear_bits(k1->pmu, reset_ctrl, LTSSM_EN);

	k1_pcie_toggle_soft_reset(k1);

	/* K3: Set IGNORE_PERSTN and drive PERSTN_OE high (assert reset) */
	regmap_update_bits(k1->pmu, k1->pmu_off + PCIE_CONTROL_LOGIC,
			   PCIE_IGNORE_PERSTN | PCIE_PERSTN_OE |
			   PCIE_PERSTN_OUT,
			   PCIE_IGNORE_PERSTN | PCIE_PERSTN_OE);

	ret = k1_pcie_enable_resources(k1);
	if (ret)
		goto failed_resources;

	regmap_set_bits(k1->pmu, reset_ctrl, PCIE_AUX_PWR_DET);
	regmap_clear_bits(k1->pmu, reset_ctrl, APP_HOLD_PHY_RST);

	ret = k1_pcie_init_phys(k1);
	if (ret)
		goto failed_phy_init;

	ret = k1_pcie_power_on_phys(k1);
	if (ret)
		goto failed_phy_power_on;

	msleep(PCIE_T_PVPERL_MS);

	regmap_set_bits(k1->pmu, k1->pmu_off + PCIE_CONTROL_LOGIC,
			PCIE_PERSTN_OUT | PCIE_PERSTN_OE);

	val = dw_pcie_readl_dbi(pci, GEN3_EQ_CTRL);
	val = u32_replace_bits(val, BIT(7), GEN3_EQ_CTRL_PSET_REQ_VEC);
	dw_pcie_writel_dbi(pci, GEN3_EQ_CTRL, val);

	k1_pcie_set_device_id(k1);

	/* Finally, as a workaround, disable ASPM L1 */
	k1_pcie_disable_aspm_l1(k1);

	return 0;

failed_phy_power_on:
	k1_pcie_exit_phys(k1);
failed_phy_init:
	k1_pcie_disable_resources(k1);
failed_resources:
	regmap_update_bits(k1->pmu, k1->pmu_off + PCIE_CONTROL_LOGIC,
			   PCIE_PERSTN_OUT | PCIE_PERSTN_OE, PCIE_PERSTN_OE);

	return ret;
}

static void k3_pcie_deinit(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	struct k1_pcie *k1 = to_k1_pcie(pci);

	/* Assert fundamental reset (drive PERST# low) */
	regmap_update_bits(k1->pmu, k1->pmu_off + PCIE_CONTROL_LOGIC,
			   PCIE_PERSTN_OUT | PCIE_PERSTN_OE, PCIE_PERSTN_OE);

	k1_pcie_power_off_phys(k1);
	k1_pcie_exit_phys(k1);

	k1_pcie_disable_resources(k1);
}

static int k3_pcie_msi_host_init(struct dw_pcie_rp *pp)
{
	struct dw_pcie *pci = to_dw_pcie_from_pp(pp);
	u32 val;

	dw_pcie_dbi_ro_wr_en(pci);

	/* For IMSIC interrupt */
	val = dw_pcie_readl_dbi(pci, COHERENCY_CTRL3);
	val = u32_replace_bits(val, K3_CACHE_MSTR_AWCACHE_BEHAVIOR,
			       K3_CACHE_MSTR_AWCACHE_MODE);
	dw_pcie_writel_dbi(pci, COHERENCY_CTRL3, val);

	dw_pcie_dbi_ro_wr_dis(pci);

	return 0;
}

static const struct dw_pcie_host_ops k3_pcie_host_ops = {
	.host_init	= k3_pcie_init,
	.host_deinit	= k3_pcie_deinit,
	.msi_host_init	= k3_pcie_msi_host_init,
};

static int k3_pcie_parse_port(struct k1_pcie *k1)
{
	u32 status0, status1, status2;

	/* Clear the status registers */
	status0 = readl_relaxed(k1->link + K3_PHY_AHB_IRQSTATUS_INTX);
	status1 = readl_relaxed(k1->link + INTR_STATUS);
	status2 = readl_relaxed(k1->link + K3_ADDR_INTR_STATUS1);

	writel_relaxed(status0, k1->link + K3_PHY_AHB_IRQSTATUS_INTX);
	writel_relaxed(status1, k1->link + INTR_STATUS);
	writel_relaxed(status2, k1->link + K3_ADDR_INTR_STATUS1);

	return k1_pcie_parse_port(k1);
}

static int k1_pcie_probe(struct platform_device *pdev)
{
	const struct k1_pcie_device_data *data;
	struct device *dev = &pdev->dev;
	struct k1_pcie *k1;
	int ret;

	data = device_get_match_data(dev);
	if (!data)
		return -ENODATA;

	k1 = devm_kzalloc(dev, sizeof(*k1), GFP_KERNEL);
	if (!k1)
		return -ENOMEM;

	k1->data = data;

	k1->pmu = syscon_regmap_lookup_by_phandle_args(dev_of_node(dev),
						       SYSCON_APMU, 1,
						       &k1->pmu_off);
	if (IS_ERR(k1->pmu))
		return dev_err_probe(dev, PTR_ERR(k1->pmu),
				     "failed to lookup PMU registers\n");

	k1->link = devm_platform_ioremap_resource_byname(pdev, "link");
	if (IS_ERR(k1->link))
		return dev_err_probe(dev, PTR_ERR(k1->link),
				     "failed to map \"link\" registers\n");

	k1->pci.dev = dev;
	k1->pci.ops = data->ops;
	k1->pci.pp.num_vectors = MAX_MSI_IRQS;
	dw_pcie_cap_set(&k1->pci, REQ_RES);

	k1->pci.pp.ops = data->host_ops;

	/* Hold the PHY in reset until we start the link */
	regmap_set_bits(k1->pmu, k1->pmu_off + PCIE_CLK_RESET_CONTROL,
			APP_HOLD_PHY_RST);

	ret = devm_regulator_get_enable(dev, "vpcie3v3");
	if (ret)
		return dev_err_probe(dev, ret,
				     "failed to get \"vpcie3v3\" supply\n");

	pm_runtime_set_active(dev);
	pm_runtime_no_callbacks(dev);
	devm_pm_runtime_enable(dev);

	platform_set_drvdata(pdev, k1);

	ret = data->parse_port(k1);
	if (ret)
		return dev_err_probe(dev, ret, "failed to parse root port\n");

	ret = dw_pcie_host_init(&k1->pci.pp);
	if (ret)
		return dev_err_probe(dev, ret, "failed to initialize host\n");

	return 0;
}

static void k1_pcie_remove(struct platform_device *pdev)
{
	struct k1_pcie *k1 = platform_get_drvdata(pdev);

	dw_pcie_host_deinit(&k1->pci.pp);
}

static const struct k1_pcie_device_data k1_pcie_device_data = {
	.host_ops	= &k1_pcie_host_ops,
	.ops		= &k1_pcie_ops,
	.parse_port	= k1_pcie_parse_port,
	.max_phy_count	= 1,
	.device_id	= PCI_DEVICE_ID_SPACEMIT_K1,
};

static const struct k1_pcie_device_data k3_pcie_device_data = {
	.host_ops	= &k3_pcie_host_ops,
	.ops		= &k1_pcie_ops,
	.parse_port	= k3_pcie_parse_port,
	.max_phy_count	= 6,
	.device_id	= PCI_DEVICE_ID_SPACEMIT_K3,
};

static const struct of_device_id k1_pcie_of_match_table[] = {
	{ .compatible = "spacemit,k1-pcie", .data = &k1_pcie_device_data },
	{ .compatible = "spacemit,k3-pcie", .data = &k3_pcie_device_data },
	{ }
};
MODULE_DEVICE_TABLE(of, k1_pcie_of_match_table);

static struct platform_driver k1_pcie_driver = {
	.probe	= k1_pcie_probe,
	.remove_new = k1_pcie_remove,
	.driver = {
		.name			= "spacemit-k1-pcie",
		.of_match_table		= k1_pcie_of_match_table,
		.probe_type		= PROBE_PREFER_ASYNCHRONOUS,
	},
};
module_platform_driver(k1_pcie_driver);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SpacemiT K1 PCIe host driver");
