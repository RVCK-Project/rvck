# SPDX-License-Identifier: GPL-2.0-only
obj-$(CONFIG_RISCV_IOMMU) += iommu.o iommu-platform.o
obj-$(CONFIG_RISCV_IOMMU_PCI) += iommu-pci.o
ifeq ($(CONFIG_RISCV_IOMMU),y)
obj-$(CONFIG_RISCV_IMSIC) += iommu-ir.o
endif
