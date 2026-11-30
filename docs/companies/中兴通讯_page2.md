# 中兴通讯 贡献详情

<div style="background-color: #FF980020; padding: 15px; border-radius: 8px; border-left: 5px solid #FF9800;">
<p><strong>📊 统计信息</strong></p>
<ul>
<li><strong>贡献提交数</strong>: 590</li>
<li><strong>统计时间</strong>: 2026-11-30 11:16:49</li>
<li><strong>主分支</strong>: rvck-6.6</li>
<li><strong>起始标签</strong>: v6.6.161</li>
</ul>
</div>

## 📧 识别规则

- **邮箱后缀**: @zte.com.cn

## 📋 提交列表

| 提交哈希 | 日期 | 原始作者 | 标题 |
|----------|------|----------|------|
| [12140ebd](https://github.com/RVCK-Project/rvck/commit/12140ebd2314e029c1675f5e73900bafaf1399ab) | 2025-02-17 | Andrew Jones | riscv: KVM: Fix hart suspend_type use |
| [18b32ea4](https://github.com/RVCK-Project/rvck/commit/18b32ea4ddedb6e400ae0385f338b57d44420401) | 2025-02-21 | BillXiang | riscv: KVM: Remove unnecessary vcpu kick |
| [f39c036f](https://github.com/RVCK-Project/rvck/commit/f39c036ff862e3c853ff2e3df652861935728af5) | 2024-08-15 | Anup Patel | RISC-V: KVM: Don't zero-out PMU snapshot area before freeing data |
| [c16aaa69](https://github.com/RVCK-Project/rvck/commit/c16aaa69270765009092216f374a90dd146a5562) | 2026-02-02 | Jiakai Xu | RISC-V: KVM: Fix use-after-free in kvm_riscv_gstage_get_leaf() |
| [b6911468](https://github.com/RVCK-Project/rvck/commit/b6911468446425acff3ac1722696dab73db42b4f) | 2026-03-30 | Wang Yechao | RISC-V: KVM: Split huge pages during fault handling for dirty logging |
| [c317c09b](https://github.com/RVCK-Project/rvck/commit/c317c09bce0dad03f68a365ab467a6d42c397e4a) | 2026-03-30 | Wang Yechao | RISC-V: KVM: Fix lost write protection on huge pages during dirty logging |
| [aebd7679](https://github.com/RVCK-Project/rvck/commit/aebd7679b30f943930eeca28d28c076f992d417c) | 2026-02-26 | Wang Yechao | RISC-V: KVM: Skip THP support check during dirty logging |
| [0f8b32f6](https://github.com/RVCK-Project/rvck/commit/0f8b32f610f50042feb0ecc79b752ebb0f615a17) | 2025-11-27 | Jessica Liu | RISC-V: KVM: Transparent huge page support |
| [92d3f75a](https://github.com/RVCK-Project/rvck/commit/92d3f75ad7cc9a7e6801d0ae48d4e31aaf1379eb) | 2025-01-08 | Andrew Bresticker | riscv: Support huge pfnmaps |
| [85f232b0](https://github.com/RVCK-Project/rvck/commit/85f232b095a41a0bd548a44535d1f1e069c7b44e) | 2025-06-18 | Anup Patel | RISC-V: KVM: Pass VMID as parameter to kvm_riscv_hfence_xyz() APIs |
| [2c6b0d3b](https://github.com/RVCK-Project/rvck/commit/2c6b0d3b7c31a9e97ac0dbee6c34b085fba36c2b) | 2025-06-18 | Anup Patel | RISC-V: KVM: Factor-out g-stage page table management |
| [ca3f0958](https://github.com/RVCK-Project/rvck/commit/ca3f09588fe29723dd230e2f39831220346afcf8) | 2025-06-18 | Anup Patel | RISC-V: KVM: Add vmid field to struct kvm_riscv_hfence |
| [4b8ff22f](https://github.com/RVCK-Project/rvck/commit/4b8ff22fb412fadae0557226db00df43078bd395) | 2025-06-18 | Anup Patel | RISC-V: KVM: Introduce struct kvm_gstage_mapping |
| [150dde0e](https://github.com/RVCK-Project/rvck/commit/150dde0ef8c6836b1be2441e3541d236a33d39d5) | 2025-06-18 | Anup Patel | RISC-V: KVM: Factor-out MMU related declarations into separate headers |
| [b597288f](https://github.com/RVCK-Project/rvck/commit/b597288fcebdbd3152b57f45c2c150765a9d36cb) | 2025-06-18 | Anup Patel | RISC-V: KVM: Use ncsr_xyz() in kvm_riscv_vcpu_trap_redirect() |
| [340cb0c6](https://github.com/RVCK-Project/rvck/commit/340cb0c6d84735388c68cc6cbd95bf256456b265) | 2025-06-18 | Anup Patel | RISC-V: KVM: Implement kvm_arch_flush_remote_tlbs_range() |
| [d7326196](https://github.com/RVCK-Project/rvck/commit/d7326196754082393b559961eb55765076790480) | 2025-06-18 | Anup Patel | RISC-V: KVM: Don't flush TLB when PTE is unchanged |
| [dc53c99e](https://github.com/RVCK-Project/rvck/commit/dc53c99ef8dbc7ab1a78ef33cdf109312b04586e) | 2025-06-18 | Anup Patel | RISC-V: KVM: Replace KVM_REQ_HFENCE_GVMA_VMID_ALL with KVM_REQ_TLB_FLUSH |
| [6622779c](https://github.com/RVCK-Project/rvck/commit/6622779ca168bacb1efb5468f2225ec06d190fdf) | 2025-06-18 | Anup Patel | RISC-V: KVM: Rename and move kvm_riscv_local_tlb_sanitize() |
| [1c9d235a](https://github.com/RVCK-Project/rvck/commit/1c9d235a80be8baf81805e81b9be22c89a3e61fa) | 2025-06-18 | Anup Patel | RISC-V: KVM: Drop the return value of kvm_riscv_vcpu_aia_init() |
| [4bc195f8](https://github.com/RVCK-Project/rvck/commit/4bc195f83a7ec563296cb155f81ef1d96fb42967) | 2025-06-18 | Anup Patel | RISC-V: KVM: Check kvm_riscv_vcpu_alloc_vector_context() return value |
| [bda6905d](https://github.com/RVCK-Project/rvck/commit/bda6905d1e4ef3422dd9d7a16b6da6f741c5d621) | 2025-06-02 | Cyril Bur | riscv: uaccess: Only restore the CSR_STATUS SUM bit |
| [56d97c9d](https://github.com/RVCK-Project/rvck/commit/56d97c9dfec65688cac1f2a588abb3846244fedd) | 2025-09-03 | Alexandre Ghiti | riscv: Fix sparse warning in __get_user_error() |
| [5c61c1f0](https://github.com/RVCK-Project/rvck/commit/5c61c1f0415d5d747c9ab010e10ffc41c7b088f8) | 2025-06-10 | Palmer Dabbelt | RISC-V: uaccess: Wrap the get_user_8 uaccess macro |
| [5e2a5cac](https://github.com/RVCK-Project/rvck/commit/5e2a5cac5b4bf5b3c9b6bdd374550aca4291c6f4) | 2025-07-25 | Aurelien Jarno | riscv: uaccess: fix __put_user_nocheck for unaligned accesses |
| [d3341938](https://github.com/RVCK-Project/rvck/commit/d3341938f5b73dc984cca06e2c07109b08979a70) | 2025-07-15 | Nathan Chancellor | riscv: uaccess: Fix -Wuninitialized and -Wshadow in __put_user_nocheck |
| [d5959573](https://github.com/RVCK-Project/rvck/commit/d5959573028f4d8d4427380ac709503e235c6cf7) | 2025-09-03 | Alexandre Ghiti | riscv: Fix sparse warning about different address spaces |
| [55cc1717](https://github.com/RVCK-Project/rvck/commit/55cc1717053e926fd0bb5f7a2a67fcf319434c81) | 2025-08-05 | Radim Krčmář | RISC-V: KVM: fix stack overrun when loading vlenb |
| [6bbc7529](https://github.com/RVCK-Project/rvck/commit/6bbc7529f7646ad3efe90c137f27ec7454918ad6) | 2023-12-05 | Daniel Henrique Barboza | RISC-V: KVM: add 'vlenb' Vector CSR |
| [062632d7](https://github.com/RVCK-Project/rvck/commit/062632d734c237c713d99d59a06197bafe9b60e6) | 2023-12-05 | Daniel Henrique Barboza | RISC-V: KVM: set 'vlenb' in kvm_riscv_vcpu_alloc_vector_context() |
| [08824f54](https://github.com/RVCK-Project/rvck/commit/08824f5453be82d9db8f424557bd09bc7f1df85c) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use NACL HFENCEs for KVM request based HFENCEs |
| [96092517](https://github.com/RVCK-Project/rvck/commit/9609251712b23ee79e8524fea30f60e45b799151) | 2024-10-21 | Anup Patel | RISC-V: KVM: Save trap CSRs in kvm_riscv_vcpu_enter_exit() |
| [0049527f](https://github.com/RVCK-Project/rvck/commit/0049527f9fc388bad148e4d25b6d6e308814930b) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use SBI sync SRET call when available |
| [3725ff83](https://github.com/RVCK-Project/rvck/commit/3725ff8384aafefb6c4480a48c5ec02a1927fc48) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use nacl_csr_xyz() for accessing AIA CSRs |
| [c901eee5](https://github.com/RVCK-Project/rvck/commit/c901eee566fb20f2cbdfc0c5033549eb0dc64ed9) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use nacl_csr_xyz() for accessing H-extension CSRs |
| [5a78f561](https://github.com/RVCK-Project/rvck/commit/5a78f56151798183d415a918e2eb381cc703a653) | 2024-10-21 | Anup Patel | RISC-V: KVM: Add common nested acceleration support |
| [8123aadd](https://github.com/RVCK-Project/rvck/commit/8123aaddf362b09acd2584dd0e7ff430427eb7bf) | 2024-10-21 | Anup Patel | RISC-V: Add defines for the SBI nested acceleration extension |
| [be50d7db](https://github.com/RVCK-Project/rvck/commit/be50d7db38df20d228bfc19d431f101fbcf3090e) | 2024-10-21 | Anup Patel | RISC-V: KVM: Don't setup SGEI for zero guest external interrupts |
| [b982696d](https://github.com/RVCK-Project/rvck/commit/b982696d18dbf2363a6edbdc2f7ef7808897ac17) | 2024-10-21 | Anup Patel | RISC-V: KVM: Replace aia_set_hvictl() with aia_hvictl_value() |
| [b4378b91](https://github.com/RVCK-Project/rvck/commit/b4378b91851eaa1744a2e3944f2a21d63d605d4a) | 2024-10-21 | Anup Patel | RISC-V: KVM: Break down the __kvm_riscv_switch_to() into macros |
| [8b24d4ce](https://github.com/RVCK-Project/rvck/commit/8b24d4ce48b0fe1bde1e58a3ae80a622f4cf15f4) | 2024-10-21 | Anup Patel | RISC-V: KVM: Save/restore SCOUNTEREN in C source |
| [8014e9b7](https://github.com/RVCK-Project/rvck/commit/8014e9b70473a3232937685b107c85accc228550) | 2024-10-21 | Anup Patel | RISC-V: KVM: Save/restore HSTATUS in C source |
| [199d5480](https://github.com/RVCK-Project/rvck/commit/199d54801aa1e491355b9a79b32448045a67731d) | 2024-10-21 | Anup Patel | RISC-V: KVM: Order the object files alphabetically |
| [5c48f72f](https://github.com/RVCK-Project/rvck/commit/5c48f72f8f9d7c5d4960936b61dff6c7265298c7) | 2024-10-15 | Quan Zhou | riscv: KVM: add basic support for host vs guest profiling |
| [6c739404](https://github.com/RVCK-Project/rvck/commit/6c739404099d81972e927de311f578f8150ae582) | 2024-10-15 | Quan Zhou | riscv: perf: add guest vs host distinction |
| [4f30b283](https://github.com/RVCK-Project/rvck/commit/4f30b2839c50103a5a61921096b55de5c690177c) | 2024-07-08 | Jinjie Ruan | riscv: stacktrace: Add USER_STACKTRACE support |
| [25596250](https://github.com/RVCK-Project/rvck/commit/255962505f816eb2ff1f489f1664a79920666d70) | 2023-10-24 | Clément Léger | riscv: kvm: use ".L" local labels in assembly when applicable |
| [26d3c29e](https://github.com/RVCK-Project/rvck/commit/26d3c29ef0ddd806a1d67a16c235a0f6dcb90bcf) | 2023-10-24 | Clément Léger | riscv: kvm: Use SYM_*() assembly macros instead of deprecated ones |
| [adf41935](https://github.com/RVCK-Project/rvck/commit/adf419353fc7e371460065dbf17c6d0e15b06a86) | 2025-08-18 | Anup Patel | MAINTAINERS: Add entry for RISC-V RPMI and MPXY drivers |
| [bc9f3acb](https://github.com/RVCK-Project/rvck/commit/bc9f3acb4f0abc2c748479f134e3dbd08599b209) | 2025-08-18 | Anup Patel | RISC-V: Enable GPIO keyboard and event device in RV64 defconfig |
| [e4893a3a](https://github.com/RVCK-Project/rvck/commit/e4893a3a9281a66bb0c74862268d7f9167b7bbe8) | 2025-08-18 | Sunil V L | irqchip/riscv-rpmi-sysmsi: Add ACPI support |
| [6a1b22d0](https://github.com/RVCK-Project/rvck/commit/6a1b22d0f02a6e4c7380f2d208a99f8fbf8dbe1c) | 2025-08-18 | Sunil V L | mailbox/riscv-sbi-mpxy: Add ACPI support |
| [e560df74](https://github.com/RVCK-Project/rvck/commit/e560df74113674bcf653114bc677e7824d7252e4) | 2025-08-18 | Sunil V L | irqchip/irq-riscv-imsic-early: Export imsic_acpi_get_fwnode() |
| [b2256100](https://github.com/RVCK-Project/rvck/commit/b225610026ad857ae8f5527f7794322f18b14ad5) | 2025-08-18 | Sunil V L | ACPI: RISC-V: Add RPMI System MSI to GSI mapping |
| [b9a044b2](https://github.com/RVCK-Project/rvck/commit/b9a044b22d2b98b5fac490e4a862aac66b18bff6) | 2025-08-18 | Sunil V L | ACPI: RISC-V: Add support to update gsi range |
| [8000ba9e](https://github.com/RVCK-Project/rvck/commit/8000ba9e098639a5bba71183ccafaf2ef6d99779) | 2025-08-18 | Sunil V L | ACPI: RISC-V: Create interrupt controller list in sorted order |
| [f6df4af3](https://github.com/RVCK-Project/rvck/commit/f6df4af3b6bcee9971f1e4af55bd7d4d19070f87) | 2025-08-18 | Sunil V L | ACPI: scan: Update honor list for RPMI System MSI |
| [51d26380](https://github.com/RVCK-Project/rvck/commit/51d26380d676dbf66297e2a419b42639a27b0ceb) | 2025-08-18 | Sunil V L | ACPI: Add support for nargs_prop in acpi_fwnode_get_reference_args() |
| [5d25d3a8](https://github.com/RVCK-Project/rvck/commit/5d25d3a8858828f6380132266777129ba60dee91) | 2025-08-18 | Sunil V L | ACPI: property: Refactor acpi_fwnode_get_reference_args() to support nargs_prop |
| [74e571e4](https://github.com/RVCK-Project/rvck/commit/74e571e4c8f1abf97fa7e8001170362ebab23678) | 2025-08-18 | Anup Patel | irqchip: Add driver for the RPMI system MSI service group |
| [bb12df6a](https://github.com/RVCK-Project/rvck/commit/bb12df6a1b03b1355dd2c39ecd6b8f849394942e) | 2025-08-18 | Anup Patel | dt-bindings: Add RPMI system MSI interrupt controller bindings |
| [e0172a4b](https://github.com/RVCK-Project/rvck/commit/e0172a4bce0dcbf3623d11d6e13fb4e5a3d425a2) | 2025-08-18 | Anup Patel | dt-bindings: Add RPMI system MSI message proxy bindings |
| [1c17bb82](https://github.com/RVCK-Project/rvck/commit/1c17bb82f16c6cef367785a7ac313c75d6e40121) | 2025-08-18 | Rahul Pathak | clk: Add clock driver for the RISC-V RPMI clock service group |
| [2af73ec2](https://github.com/RVCK-Project/rvck/commit/2af73ec2f12c0ed48b2fa6c656a6b3d9310ca0d1) | 2025-08-18 | Anup Patel | dt-bindings: clock: Add RPMI clock service controller bindings |
| [68da265f](https://github.com/RVCK-Project/rvck/commit/68da265f4bc13a5b08b2b707d316865de33cf610) | 2025-08-18 | Anup Patel | dt-bindings: clock: Add RPMI clock service message proxy bindings |
| [769a6af9](https://github.com/RVCK-Project/rvck/commit/769a6af91dcb5b6c2dabd3e7627e189be5de9ef5) | 2025-08-18 | Anup Patel | mailbox: Add RISC-V SBI message proxy (MPXY) based mailbox driver |
| [97677c50](https://github.com/RVCK-Project/rvck/commit/97677c504438a1bef99455c13399021fb61f9a47) | 2025-08-18 | Anup Patel | byteorder: Add memcpy_to_le32() and memcpy_from_le32() |
| [394e0113](https://github.com/RVCK-Project/rvck/commit/394e0113ffd897f2a5aa1b979c688c9f3e685d05) | 2025-08-18 | Anup Patel | mailbox: Add common header for RPMI messages sent via mailbox |
| [acdbd398](https://github.com/RVCK-Project/rvck/commit/acdbd398b1bfdd2ddebff0991d3693e77cc5a652) | 2025-08-18 | Anup Patel | RISC-V: Add defines for the SBI message proxy extension |
| [37eb388f](https://github.com/RVCK-Project/rvck/commit/37eb388fa70524ab8136aa565df9e0a90fc76140) | 2025-08-18 | Anup Patel | dt-bindings: mailbox: Add bindings for RISC-V SBI MPXY extension |
| [82e51854](https://github.com/RVCK-Project/rvck/commit/82e51854c283a4b9cae0052f34a745b8fc71ea18) | 2025-08-18 | Anup Patel | dt-bindings: mailbox: Add bindings for RPMI shared memory transport |
| [c4cae936](https://github.com/RVCK-Project/rvck/commit/c4cae936410e9a051787bfcef0cca4e338ea57d4) | 2025-02-12 | Andy Shevchenko | driver core: Split devres APIs to device/devres.h |
| [6619516d](https://github.com/RVCK-Project/rvck/commit/6619516de9b43635a05a426e51f5e47ed1c1f6e9) | 2023-12-26 | Tanzir Hasan | lib/string: shrink lib/string.i via IWYU |
| [5b9d4272](https://github.com/RVCK-Project/rvck/commit/5b9d4272124d372e3efa2ddd5fcf8a4e974c2cf0) | 2023-12-26 | Tanzir Hasan | kernel.h: removed REPEAT_BYTE from kernel.h |
| [335d17b2](https://github.com/RVCK-Project/rvck/commit/335d17b2453b617a8d700acf60857a7dc3b66978) | 2025-04-09 | Sakari Ailus | Documentation: ACPI: Use all-string data node references |
| [13fd5913](https://github.com/RVCK-Project/rvck/commit/13fd59130eeac5715d3b6181b612ded962a1c047) | 2023-11-06 | Rafael J. Wysocki | ACPI: property: Support using strings in reference properties |
| [d8a738d5](https://github.com/RVCK-Project/rvck/commit/d8a738d5eb053a97ae51ec9921bc4cfafa6941d2) | 2025-06-20 | Nam Cao | Revert "riscv: misaligned: fix sleeping function called during misaligned access... |
| [0d330bd6](https://github.com/RVCK-Project/rvck/commit/0d330bd6193dd4725f31917b63dbb50a2eb1994c) | 2025-06-20 | Alexandre Ghiti | riscv: Move all duplicate insn parsing macros into asm/insn.h |
| [ca90c1bc](https://github.com/RVCK-Project/rvck/commit/ca90c1bc499454ebb2b30a4c8dab7f4ca8789447) | 2025-06-20 | Alexandre Ghiti | riscv: Strengthen duplicate and inconsistent definition of RV_X() |
| [ce38170e](https://github.com/RVCK-Project/rvck/commit/ce38170ec8875d526d90de64401ea4a411fb047c) | 2025-06-20 | Alexandre Ghiti | riscv: Fix typo EXRACT -\> EXTRACT |
| [f6cd6a15](https://github.com/RVCK-Project/rvck/commit/f6cd6a1521f895cf28fb6af339f69619bf0029e7) | 2025-07-10 | Andreas Schwab | riscv: traps_misaligned: properly sign extend value in misaligned load handler |
| [285973a7](https://github.com/RVCK-Project/rvck/commit/285973a754f52b66bfc13fca2bc4c65c740b5ab3) | 2025-05-23 | Clément Léger | RISC-V: KVM: add support for SBI_FWFT_MISALIGNED_DELEG |
| [9cbf66e2](https://github.com/RVCK-Project/rvck/commit/9cbf66e24646a384034de1c1235985bb3d130478) | 2025-05-23 | Clément Léger | RISC-V: KVM: add support for FWFT SBI extension |
| [2e198784](https://github.com/RVCK-Project/rvck/commit/2e198784ca7b2508dd0482ea35f7860935de9ead) | 2025-05-23 | Clément Léger | RISC-V: KVM: add SBI extension reset callback |
| [999631cc](https://github.com/RVCK-Project/rvck/commit/999631cce04ea3aa56beea09841bc8622681ff64) | 2025-05-23 | Clément Léger | RISC-V: KVM: add SBI extension init()/deinit() functions |
| [fe218b18](https://github.com/RVCK-Project/rvck/commit/fe218b183c3280573429951982c14732c2b6acdd) | 2025-05-23 | Clément Léger | riscv: misaligned: add a function to check misalign trap delegability |
| [568d9de0](https://github.com/RVCK-Project/rvck/commit/568d9de090f8d31599033346916cf7d422db2e61) | 2025-05-23 | Clément Léger | riscv: misaligned: move emulated access uniformity check in a function |
| [641b7c6b](https://github.com/RVCK-Project/rvck/commit/641b7c6bdbd0dee8cd03113fb1aee33206f43b48) | 2025-05-23 | Clément Léger | riscv: misaligned: declare misaligned_access_speed under CONFIG_RISCV_MISALIGNED |
| [7d9cac07](https://github.com/RVCK-Project/rvck/commit/7d9cac07e035ecfab23ab33d21923b5a665a63ea) | 2025-05-23 | Clément Léger | riscv: misaligned: use on_each_cpu() for scalar misaligned access probing |
| [62df8bbd](https://github.com/RVCK-Project/rvck/commit/62df8bbdb38e4c82bfe661e1dd0249e629d055b9) | 2025-05-23 | Clément Léger | riscv: misaligned: request misaligned exception from SBI |
| [201ad104](https://github.com/RVCK-Project/rvck/commit/201ad104702338d02664e36f1ea63762470a0d3c) | 2025-05-23 | Clément Léger | riscv: sbi: add SBI FWFT extension calls |
| [29376357](https://github.com/RVCK-Project/rvck/commit/29376357e87239d003a434e77535777059aac314) | 2025-05-23 | Clément Léger | riscv: sbi: add FWFT extension interface |
| [1be452e6](https://github.com/RVCK-Project/rvck/commit/1be452e6b24f2aabe2d41cbbfb121f6f55e84d41) | 2025-05-23 | Clément Léger | riscv: sbi: add new SBI error mappings |
| [990bbbbf](https://github.com/RVCK-Project/rvck/commit/990bbbbf59b0ed898c466e621494036b3f92fa8c) | 2025-05-23 | Clément Léger | riscv: sbi: remove useless parenthesis |
| [16f28f6f](https://github.com/RVCK-Project/rvck/commit/16f28f6f76f29a5894179bf1e70abb1464b2c890) | 2025-05-23 | Clément Léger | riscv: sbi: add Firmware Feature (FWFT) SBI extensions definitions |
| [79340928](https://github.com/RVCK-Project/rvck/commit/793409282e2379fe2c219379723897fec060a211) | 2024-04-02 | Chao Du | RISC-V: KVM: selftests: Add ebreak test support |
| [232df47b](https://github.com/RVCK-Project/rvck/commit/232df47bbe1d052ecd36ad4f54516fb298255f2d) | 2024-04-02 | Chao Du | RISC-V: KVM: Handle breakpoint exits for VCPU |
| [f27b678d](https://github.com/RVCK-Project/rvck/commit/f27b678da8a89e3805c854ad8245ea5fbf3f5ded) | 2024-04-02 | Chao Du | RISC-V: KVM: Implement kvm_arch_vcpu_ioctl_set_guest_debug() |
| [270af701](https://github.com/RVCK-Project/rvck/commit/270af701f4ed619b5fbc0486485049262fd5961c) | 2024-01-11 | Paolo Bonzini | KVM: define __KVM_HAVE_GUEST_DEBUG unconditionally |
| [e9b82711](https://github.com/RVCK-Project/rvck/commit/e9b82711b03042a3ae4085bbaefb0d51722ed4e6) | 2025-04-09 | Andrew Jones | riscv: Fix unaligned access info messages |
| [d8913eaf](https://github.com/RVCK-Project/rvck/commit/d8913eaf765a2b8bed63f5cdfad4b7449410a6c1) | 2024-08-29 | Alexandre Ghiti | riscv: Fix RISCV_ALTERNATIVE_EARLY |
| [0695eed7](https://github.com/RVCK-Project/rvck/commit/0695eed71fa293082ed1736b201d0c96216eca14) | 2024-03-22 | Alexandre Ghiti | riscv: Improve sbi_ecall() code generation by reordering arguments |
| [f1d48c63](https://github.com/RVCK-Project/rvck/commit/f1d48c637de5eb1917602bab5872b9740890d382) | 2024-03-21 | Samuel Holland | riscv: Add tracepoints for SBI calls and returns |
| [47e7d02e](https://github.com/RVCK-Project/rvck/commit/47e7d02e4c12c9a23046a2d5353b82a1aff17ebd) | 2025-04-22 | Clément Léger | riscv: misaligned: use get_user() instead of __get_user() |
| [1465948a](https://github.com/RVCK-Project/rvck/commit/1465948af6b8159a8a72222737005adeed73420f) | 2025-04-22 | Clément Léger | riscv: misaligned: enable IRQs while handling misaligned accesses |
| [bf1262ba](https://github.com/RVCK-Project/rvck/commit/bf1262ba111500f42a1805eb531592e92105600c) | 2025-04-22 | Clément Léger | riscv: misaligned: factorize trap handling |
| [96f23a1d](https://github.com/RVCK-Project/rvck/commit/96f23a1dc053aaf63f14f380c668a66ea6428591) | 2025-04-11 | Nylon Chen | riscv: misaligned: Add handling for ZCB instructions |
| [f05cac31](https://github.com/RVCK-Project/rvck/commit/f05cac3156486bfb1e39d03095b36816aacb3dbf) | 2025-04-11 | Nylon Chen | riscv: misaligned: fix sleeping function called during misaligned access handlin... |
| [4a57312f](https://github.com/RVCK-Project/rvck/commit/4a57312fca3122861da94cb56a80cdd35cba446c) | 2025-02-28 | Alexandre Ghiti | riscv: Fix missing __free_pages() in check_vector_unaligned_access() |
| [42cbda00](https://github.com/RVCK-Project/rvck/commit/42cbda00d326b1293141da37d21f52c3febe7306) | 2025-02-28 | Tingbo Liao | riscv: Fix the __riscv_copy_vec_words_unaligned implementation |
| [12e8356b](https://github.com/RVCK-Project/rvck/commit/12e8356ba60b1112bedf3b415d8e075de7009259) | 2025-10-20 | Xu Lu | RISC-V: KVM: Allow Zalasr extensions for Guest/VM |
| [11b2f92c](https://github.com/RVCK-Project/rvck/commit/11b2f92c9673117d0da316c1b46f6ca03ea0d2a3) | 2025-08-08 | Quan Zhou | KVM: riscv: selftests: Add Zicbop extension to get-reg-list test |
| [34a2a720](https://github.com/RVCK-Project/rvck/commit/34a2a7207a21a6e60b53bc79822dabbf5bfefa6d) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Allow bfloat16 extension for Guest/VM |
| [c58d71a0](https://github.com/RVCK-Project/rvck/commit/c58d71a02051d1b0d2eb204754dab2c933a3b412) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Allow Zicbop extension for Guest/VM |
| [6d28287e](https://github.com/RVCK-Project/rvck/commit/6d28287e52badaf4e0e0e270b1c0161088557346) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Provide UAPI for Zicbop block size |
| [b94971d2](https://github.com/RVCK-Project/rvck/commit/b94971d2e820323812cb8cd6b8bef69629f4800d) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Change zicbom/zicboz block size to depend on the host isa |
| [6dcc0a32](https://github.com/RVCK-Project/rvck/commit/6dcc0a3240ec064a0aa355b6d7758d4fe84a5d80) | 2025-11-19 | Yao Zihong | riscv: hwprobe: Expose Zicbop extension and its block size |
| [1ccd0031](https://github.com/RVCK-Project/rvck/commit/1ccd00314169fbd2b97f243b7d9da45e624f55cc) | 2025-07-24 | Aleksa Paunovic | riscv: hwprobe: Add MIPS vendor extension probing |
| [e6a2383d](https://github.com/RVCK-Project/rvck/commit/e6a2383d26eced56bfad213f14e55bb4da887e60) | 2025-04-18 | Cyan Yang | riscv: hwprobe: Add SiFive vendor extension support and probe for xsfqmaccdod an... |
| [b3e938ab](https://github.com/RVCK-Project/rvck/commit/b3e938ab9b908a32409f6ed366a49f191786f9b2) | 2025-04-18 | Cyan Yang | riscv: hwprobe: Document SiFive xsfvqmaccdod and xsfvqmaccqoq vendor extensions |
| [31fe5a66](https://github.com/RVCK-Project/rvck/commit/31fe5a663422426fa27e6a93836a2fbef774a668) | 2024-11-13 | Charlie Jenkins | riscv: hwprobe: Add thead vendor extension probing |
| [60549f41](https://github.com/RVCK-Project/rvck/commit/60549f4160473991bbdf45808872ca3f7df79855) | 2025-10-20 | Xu Lu | riscv: Introduce Zalasr instructions |
| [f560cb51](https://github.com/RVCK-Project/rvck/commit/f560cb51f20a246693261da84b1c8e3df9a4311f) | 2025-10-20 | Xu Lu | riscv: hwprobe: Export Zalasr extension |
| [e51a66d1](https://github.com/RVCK-Project/rvck/commit/e51a66d15e98667084839d11cfa9188090886f99) | 2025-10-20 | Xu Lu | dt-bindings: riscv: Add Zalasr ISA extension description |
| [4e7b2669](https://github.com/RVCK-Project/rvck/commit/4e7b26698b800b90d29268dd63f5ad312086663f) | 2025-10-20 | Xu Lu | riscv: Add ISA extension parsing for Zalasr |
| [9838a5b5](https://github.com/RVCK-Project/rvck/commit/9838a5b5b90986c3f59cfd9e178e2adfce2a9898) | 2025-04-21 | Alexandre Ghiti | riscv: hwprobe: export Zabha extension |
| [e17b57c5](https://github.com/RVCK-Project/rvck/commit/e17b57c5eb5c3471d6e2313fd87e097ab2bdcb67) | 2024-03-01 | Samuel Holland | riscv: mm: Fix prototype to avoid discarding const |
| [cee30293](https://github.com/RVCK-Project/rvck/commit/cee30293470a41963ed9504e734c95169b7df356) | 2024-01-30 | Alexandre Ghiti | riscv: Fix arch_tlbbatch_flush() by clearing the batch cpumask |
| [3e454683](https://github.com/RVCK-Project/rvck/commit/3e454683359f91397a2e5cc28cb50d26f9c15df5) | 2024-01-08 | Alexandre Ghiti | riscv: Add support for BATCHED_UNMAP_TLB_FLUSH |
| [0642ea7b](https://github.com/RVCK-Project/rvck/commit/0642ea7ba46caf925e9a993433d5073ff735b286) | 2023-10-30 | Alexandre Ghiti | riscv: Improve flush_tlb_range() for hugetlb pages |
| [3ad6fb23](https://github.com/RVCK-Project/rvck/commit/3ad6fb235ca8b92113da7874e411b52ca7863180) | 2026-02-05 | shenlin | perf vendor events riscv: fix lrw core PMU event mapping |
| [53af9278](https://github.com/RVCK-Project/rvck/commit/53af92782e1eecebfd5d3a4536e9ecc5087cabd7) | 2024-06-05 | Björn Töpel | riscv: Enable DAX VMEMMAP optimization |
| [59eb1223](https://github.com/RVCK-Project/rvck/commit/59eb1223e1a1d31f98beeb616ea840d8fa4816b6) | 2024-06-05 | Björn Töpel | riscv: mm: Add support for ZONE_DEVICE |
| [b705774e](https://github.com/RVCK-Project/rvck/commit/b705774edfdc9300ced40a38db424761f6bb4409) | 2024-06-05 | Björn Töpel | virtio-mem: Enable virtio-mem for RISC-V |
| [233f371a](https://github.com/RVCK-Project/rvck/commit/233f371a2c63664bd290d0b893946bd44f2fefe5) | 2024-06-05 | Björn Töpel | riscv: Enable memory hotplugging for RISC-V |
| [427a5271](https://github.com/RVCK-Project/rvck/commit/427a5271c7eeb65cb97643f63bdb01d071a8c6de) | 2024-06-05 | Björn Töpel | riscv: mm: Take memory hotplug read-lock during kernel page table dump |
| [b845e56c](https://github.com/RVCK-Project/rvck/commit/b845e56cd9544f6cf796c63ba97947d162fe1541) | 2024-06-05 | Björn Töpel | riscv: mm: Add memory hotplugging support |
| [33f597dc](https://github.com/RVCK-Project/rvck/commit/33f597dc11e46dcf3e6272b6830ed33359bc4e00) | 2024-06-05 | Björn Töpel | riscv: mm: Add pfn_to_kaddr() implementation |
| [7f093985](https://github.com/RVCK-Project/rvck/commit/7f0939851808a239837e33d2d283104e60c6f9ff) | 2024-06-05 | Björn Töpel | riscv: mm: Refactor create_linear_mapping_range() for memory hot add |
| [f4111851](https://github.com/RVCK-Project/rvck/commit/f4111851ae97b8d7457dcd71bb6faeed962fe55b) | 2024-06-05 | Björn Töpel | riscv: mm: Change attribute from __init to __meminit for page functions |
| [bdbddeba](https://github.com/RVCK-Project/rvck/commit/bdbddebac12f96ce5932411ac90daaf3d3b15001) | 2024-06-05 | Björn Töpel | riscv: mm: Pre-allocate vmemmap/direct map/kasan PGD entries |
| [797e170c](https://github.com/RVCK-Project/rvck/commit/797e170c2f45eb17a63052059bd116d58c8970b2) | 2024-06-05 | Björn Töpel | riscv: mm: Properly forward vmemmap_populate() altmap parameter |
| [8b8edb7a](https://github.com/RVCK-Project/rvck/commit/8b8edb7a19d371ac818d333047f54ab4a84871a9) | 2023-12-14 | Alexandre Ghiti | riscv: Use hugepage mappings for vmemmap |
| [63e46ab9](https://github.com/RVCK-Project/rvck/commit/63e46ab9c93f2f8d938fd55d27356173a198a749) | 2023-11-06 | Evan Green | RISC-V: Probe misaligned access speed in parallel |
| [9f987d7d](https://github.com/RVCK-Project/rvck/commit/9f987d7d4517264dc17b611e73cf34db325301eb) | 2023-11-06 | Evan Green | RISC-V: Remove __init on unaligned_emulation_finish() |
| [3817aa7b](https://github.com/RVCK-Project/rvck/commit/3817aa7b6e7754c5f5a529b86f476e5590ab3f3f) | 2023-10-04 | Clément Léger | riscv: add support for PR_SET_UNALIGN and PR_GET_UNALIGN |
| [c5754ce4](https://github.com/RVCK-Project/rvck/commit/c5754ce41592b22835000862093109d2d8de7adf) | 2023-10-04 | Clément Léger | riscv: report misaligned accesses emulation to hwprobe |
| [b6af86e2](https://github.com/RVCK-Project/rvck/commit/b6af86e203a9f1c921fabcd56e20b7b7f2284de3) | 2023-10-04 | Clément Léger | riscv: add support for sysctl unaligned_enabled control |
| [92a98de0](https://github.com/RVCK-Project/rvck/commit/92a98de0638eed5a765fb0ef8f4ec4c3bdb7e11f) | 2023-10-04 | Clément Léger | riscv: add floating point insn support to misaligned access emulation |
| [ce1a11a5](https://github.com/RVCK-Project/rvck/commit/ce1a11a5587803c8dba53e568bcf2f9c33a54aa8) | 2023-10-04 | Clément Léger | riscv: report perf event for misaligned fault |
| [2f579c4d](https://github.com/RVCK-Project/rvck/commit/2f579c4d87791bdefcbcd106b96bf84589cbbf63) | 2023-10-04 | Clément Léger | riscv: add support for misaligned trap handling in S-mode |
| [2e75096a](https://github.com/RVCK-Project/rvck/commit/2e75096a087ae990aa0d3c0ee608bcf4fd823ada) | 2026-01-17 | Lu Peng | riscv: defconfig: Enable more ACPI_APEI configs |
| [7edbb366](https://github.com/RVCK-Project/rvck/commit/7edbb3664e5db85fad9302aca79991cae112d4c7) | 2025-07-23 | Ignacio Encinas | riscv: introduce asm/swab.h |
| [4fa3def1](https://github.com/RVCK-Project/rvck/commit/4fa3def163240bd3f7b46cdb10229b015cf01c4e) | 2026-01-07 | hu.yuye | riscv:defconfig:Enable PCIE_EDR |
| [d35664f9](https://github.com/RVCK-Project/rvck/commit/d35664f972dba2409d7985e9ee9c9f1f54bb4583) | 2025-12-31 | Yunhui Cui | arch_topology: move parse_acpi_topology() to common code |
| [7bed797e](https://github.com/RVCK-Project/rvck/commit/7bed797e0bf045c0ccee7278b295511e1a3b89ca) | 2025-12-31 | Yicong Yang | arm64: topology: Support SMT control on ACPI based system |
| [d6b41a90](https://github.com/RVCK-Project/rvck/commit/d6b41a90346824ff1ef94b4ce15edb1662403e71) | 2025-12-31 | Yicong Yang | arch_topology: Support SMT control for OF based system |
| [856a872c](https://github.com/RVCK-Project/rvck/commit/856a872c54e05a11b38b97079b2885ceadef698f) | 2025-12-31 | Yicong Yang | cpu/SMT: Provide a default topology_is_primary_thread() |
| [e94132e2](https://github.com/RVCK-Project/rvck/commit/e94132e233e66af2c638051464cc9a0f0aa74021) | 2025-01-24 | Andy Shevchenko | serial: 8250_core: Remove unneeded -\>iotype assignment |
| [97ba784b](https://github.com/RVCK-Project/rvck/commit/97ba784b556f75cfef2c96c017c6c5ac33aaef4c) | 2025-12-30 | hu.yuye | Revert "mango pci hack:broadcast when no MSI source known" |
| [4ade6444](https://github.com/RVCK-Project/rvck/commit/4ade6444ad7647609a76aaa4f885e030e0203a79) | 2025-12-22 | Clément Léger | riscv: uaccess: do not do misaligned accesses in get/put_user() |
| [7820fd83](https://github.com/RVCK-Project/rvck/commit/7820fd831eb7261384f19864d0c3056babb651ee) | 2025-12-22 | Alexandre Ghiti | riscv: make unsafe user copy routines use existing assembly routines |
| [ab4a71ab](https://github.com/RVCK-Project/rvck/commit/ab4a71ab4d46eb17e19594a7442346ddc146ebb9) | 2025-12-22 | Jisheng Zhang | riscv: uaccess: use 'asm_goto_output' for get_user() |
| [7b830482](https://github.com/RVCK-Project/rvck/commit/7b830482c394d53c8dd8a2c1c7046956e251db59) | 2025-12-22 | Jisheng Zhang | riscv: uaccess: use 'asm goto' for put_user() |
| [6f6b9565](https://github.com/RVCK-Project/rvck/commit/6f6b956580a3f6f4981a4d2e3d403e84da27259b) | 2025-12-22 | Jisheng Zhang | riscv: uaccess: use input constraints for ptr of __put_user() |
| [c6a4d089](https://github.com/RVCK-Project/rvck/commit/c6a4d08931437bc309dc5c578632b009e71e81a0) | 2025-12-22 | Jisheng Zhang | riscv: implement user_access_begin() and families |
| [80116131](https://github.com/RVCK-Project/rvck/commit/80116131a6e69ef9e81f0fa15141255c36e0a7d2) | 2011-12-08 | Tejun Heo | Revert "mm: Modify __find_max_addr for memory hole" |
| [6711dc1a](https://github.com/RVCK-Project/rvck/commit/6711dc1ac312c60da99f67e9c81b9aebef41fe5d) | 2021-12-06 | Alexandre Ghiti | Revert "riscv: mm: Clear compilation warning about last_cpupid" |
| [5a944440](https://github.com/RVCK-Project/rvck/commit/5a94444020bbe62327de4b836da24c35a9bb132e) | 2025-11-12 | shenlin | perf vendor events riscv: add lrw core JSON file with metric support |
| [606fe60e](https://github.com/RVCK-Project/rvck/commit/606fe60e423dd1e985912d1520691898947122da) | 2025-11-11 | Fei Liu | i2c: Add driver for the LRW I2C |
| [72b7caa3](https://github.com/RVCK-Project/rvck/commit/72b7caa3a2f685ce999dad18e21bce31b0be8a44) | 2025-09-29 | Fei Liu | dt-bindings: i2c: Add binding for LRW I2C |
| [e851d966](https://github.com/RVCK-Project/rvck/commit/e851d966530436f5481f563c82c54c9cc2b3dd4d) | 2025-11-12 | Jie Feng | drivers/perf: add LRW DDR PMU support |
| [29039f69](https://github.com/RVCK-Project/rvck/commit/29039f69726686a4130f3124ba5201fcfec62d73) | 2025-09-04 | Wenhong Liu | serial: Add driver for the LRW UART |
| [87c3ebf5](https://github.com/RVCK-Project/rvck/commit/87c3ebf56a764e8c7a66ccd89baa7daeeb356d7f) | 2025-09-04 | Wenhong Liu | dt-bindings: serial: Add binding for LRW UART |
| [b3e11487](https://github.com/RVCK-Project/rvck/commit/b3e114877886770672e357e280ba9d699e1fbdc1) | 2025-10-16 | Wenhong Liu | riscv: defconfig: remove CONFIG_CMDLINE and CONFIG_CMDLINE_EXTEND as mainline do... |
| [f592938d](https://github.com/RVCK-Project/rvck/commit/f592938df2818528f9fd067dae1cb592b2ac48bb) | 2025-08-27 | Himanshu Chauhan | riscv: Enable APEI and NMI safe cmpxchg options required for RAS |
| [33b41128](https://github.com/RVCK-Project/rvck/commit/33b411287553675a389b560af8575d9bb7cedcdf) | 2025-08-27 | Himanshu Chauhan | riscv: Add config option to enable APEI SSE handler |
| [40c3e43f](https://github.com/RVCK-Project/rvck/commit/40c3e43ff1c9d7ba04ea770a0ffcc2c97285c54e) | 2025-08-27 | Himanshu Chauhan | riscv: Introduce HEST SSE notification handlers |
| [933a5ade](https://github.com/RVCK-Project/rvck/commit/933a5adedee14d2cd257978c11d65a00cd458091) | 2025-08-27 | Himanshu Chauhan | riscv: Add RISC-V entries in processor type and ISA strings |
| [1a861dd6](https://github.com/RVCK-Project/rvck/commit/1a861dd6c218070e91c6bda2401fc487b1ccaeb9) | 2025-08-27 | Himanshu Chauhan | riscv: Add functions to register ghes having SSE notification |
| [036dbae0](https://github.com/RVCK-Project/rvck/commit/036dbae038013892ac3df5dd5b83c70a8a667a70) | 2025-08-27 | Himanshu Chauhan | riscv: conditionally compile GHES NMI spool function |
| [784e89ef](https://github.com/RVCK-Project/rvck/commit/784e89efb019f41a498fb34a8f360ff200e7bbb5) | 2025-08-27 | Himanshu Chauhan | riscv: Add fixmap indices for GHES IRQ and SSE contexts |
| [349f54c3](https://github.com/RVCK-Project/rvck/commit/349f54c308532c7ce652c655c7ae76acc6d24c11) | 2025-08-27 | Himanshu Chauhan | acpi: Introduce SSE in HEST notification types |
| [7f449702](https://github.com/RVCK-Project/rvck/commit/7f4497028c20cc7312badcde1896633ee65e9367) | 2025-08-27 | Himanshu Chauhan | riscv: Define arch_apei_get_mem_attribute for RISC-V |
| [577b1be5](https://github.com/RVCK-Project/rvck/commit/577b1be53125d28ecea4cecf5182ba39c6ec5a72) | 2025-08-27 | Himanshu Chauhan | riscv: Define ioremap_cache for RISC-V |
| [b5fb6e15](https://github.com/RVCK-Project/rvck/commit/b5fb6e15e4beac4a495b10aea8c2fab786149d7e) | 2025-08-27 | Clément Léger | selftests/riscv: add SSE test module |
| [9e64f43e](https://github.com/RVCK-Project/rvck/commit/9e64f43e9906f5b98542928f5ed20e571bb3b2ea) | 2025-08-27 | Clément Léger | perf: RISC-V: add support for SSE event |
| [58372562](https://github.com/RVCK-Project/rvck/commit/583725624badfd21d250dd68d41b7ca520003eb6) | 2025-08-27 | Clément Léger | drivers: firmware: add riscv SSE support |
| [93b7d75c](https://github.com/RVCK-Project/rvck/commit/93b7d75ca36fa299364a5228b19fb78bbeff0837) | 2025-08-27 | Clément Léger | riscv: add support for SBI Supervisor Software Events extension |
| [8f5dd9af](https://github.com/RVCK-Project/rvck/commit/8f5dd9afff8f9cd77300c03b38eb13f494f70897) | 2025-08-08 | Clément Léger | riscv: add SBI SSE extension definitions |
| [e5ca69dc](https://github.com/RVCK-Project/rvck/commit/e5ca69dc77b622288ed9ba984abf48e1278477f5) | 2025-10-14 | Sunil V L | iommu/riscv: Add ACPI support |
| [09de26e7](https://github.com/RVCK-Project/rvck/commit/09de26e7a756a699196517949b56c9903a97b333) | 2025-10-14 | Sunil V L | ACPI: scan: Add support for RISC-V in acpi_iommu_configure_id() |
| [35567c29](https://github.com/RVCK-Project/rvck/commit/35567c29f90cea3ca8a8e14c894bc7c02fa28367) | 2025-10-14 | Sunil V L | ACPI: RISC-V: Add support for RIMT |
| [3bf81504](https://github.com/RVCK-Project/rvck/commit/3bf815049b80b95566b13ac32a8a5b0df39d0519) | 2025-10-13 | Sunil V L | ACPICA: actbl2: Add definitions for RIMT |
| [5ee30c45](https://github.com/RVCK-Project/rvck/commit/5ee30c456b5e22d3321d7f37808000a3b0acfd53) | 2025-09-20 | shenlin | perf vendor events riscv: add lrw core JSON file |
| [b47fadbb](https://github.com/RVCK-Project/rvck/commit/b47fadbbc1e0556b8f03a9adb61529e498d9b83b) | 2025-04-21 | Guo Ren | riscv: xchg: Prefetch the destination word for sc.w |
| [3300dff5](https://github.com/RVCK-Project/rvck/commit/3300dff55c9adcdcfcc98aad2a1ceeb974a86cf7) | 2025-04-21 | Guo Ren | riscv: Add ARCH_HAS_PREFETCH[W] support with Zicbop |
| [84b3020b](https://github.com/RVCK-Project/rvck/commit/84b3020b33637120b606eae9ad98088ac3d5919c) | 2025-04-21 | Alexandre Ghiti | riscv: Add support for Zicbop |
| [341840a4](https://github.com/RVCK-Project/rvck/commit/341840a4334289228cf3012f97657cff5bf200d7) | 2025-04-21 | Alexandre Ghiti | riscv: Introduce Zicbop instructions |
| [8dd04a61](https://github.com/RVCK-Project/rvck/commit/8dd04a61ac349285da9b494595e5cadae9a5c651) | 2025-02-26 | Yunhui Cui | RISC-V: Enable cbo.clean/flush in usermode |
---

**共 590 条提交，显示 201-400**

[1](中兴通讯.md) **[2]** [3](中兴通讯_page3.md)

[显示全部](中兴通讯_all.md) | [纯文本视图](中兴通讯_commits.txt)
## 🔙 返回

[← 返回统计主页](../index.md)

---

*本页面最后更新于 2026-11-30 11:16:49*
*数据来源: 主分支 rvck-6.6@ddd55de2*
