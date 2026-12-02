# 中兴通讯 贡献详情

<div style="background-color: #FF980020; padding: 15px; border-radius: 8px; border-left: 5px solid #FF9800;">
<p><strong>📊 统计信息</strong></p>
<ul>
<li><strong>贡献提交数</strong>: 328</li>
<li><strong>统计时间</strong>: 2026-12-02 22:46:59</li>
<li><strong>主分支</strong>: rvck-6.6</li>
<li><strong>起始标签</strong>: 最近1000个提交</li>
</ul>
</div>

## 📧 识别规则

- **邮箱后缀**: @zte.com.cn

## 📋 提交列表

| 提交哈希 | 日期 | 原始作者 | 标题 |
|----------|------|----------|------|
| [38c747b3](https://github.com/RVCK-Project/rvck/commit/38c747b314b9ebefefc4fbc24d95772fd8083169) | 2025-02-17 | Andrew Jones | riscv: KVM: Fix hart suspend_type use |
| [50582862](https://github.com/RVCK-Project/rvck/commit/5058286265c7d2389889528ba1b69f09385ce2cf) | 2025-02-21 | BillXiang | riscv: KVM: Remove unnecessary vcpu kick |
| [7faadc91](https://github.com/RVCK-Project/rvck/commit/7faadc91baf4fd228110f58eddf118d29153edbe) | 2024-08-15 | Anup Patel | RISC-V: KVM: Don't zero-out PMU snapshot area before freeing data |
| [880c8414](https://github.com/RVCK-Project/rvck/commit/880c84149360d13ecb42443489697b97d562935c) | 2026-02-02 | Jiakai Xu | RISC-V: KVM: Fix use-after-free in kvm_riscv_gstage_get_leaf() |
| [71e0cf75](https://github.com/RVCK-Project/rvck/commit/71e0cf75cac6987532ff063a30ff0f103e5817e4) | 2026-03-30 | Wang Yechao | RISC-V: KVM: Split huge pages during fault handling for dirty logging |
| [1fe84742](https://github.com/RVCK-Project/rvck/commit/1fe847424c4a0ff60e4c32b950e2c2a754c55a93) | 2026-03-30 | Wang Yechao | RISC-V: KVM: Fix lost write protection on huge pages during dirty logging |
| [9270b746](https://github.com/RVCK-Project/rvck/commit/9270b74650d4bb0c46b29cfbcfdbc0bf3ff151ee) | 2026-02-26 | Wang Yechao | RISC-V: KVM: Skip THP support check during dirty logging |
| [49e4dc3b](https://github.com/RVCK-Project/rvck/commit/49e4dc3ba1e5df7e64b41cc87cb8917ce474ea47) | 2025-11-27 | Jessica Liu | RISC-V: KVM: Transparent huge page support |
| [1ed3e1eb](https://github.com/RVCK-Project/rvck/commit/1ed3e1eb48a5fc2a7c1a1df2898291fa66b6d833) | 2025-01-08 | Andrew Bresticker | riscv: Support huge pfnmaps |
| [c786bdb4](https://github.com/RVCK-Project/rvck/commit/c786bdb4046221816d5be4826bc3bb48785ace9a) | 2025-06-18 | Anup Patel | RISC-V: KVM: Pass VMID as parameter to kvm_riscv_hfence_xyz() APIs |
| [5a9eb46f](https://github.com/RVCK-Project/rvck/commit/5a9eb46fe397c4fe917518f24b507053206c69d0) | 2025-06-18 | Anup Patel | RISC-V: KVM: Factor-out g-stage page table management |
| [7c656e66](https://github.com/RVCK-Project/rvck/commit/7c656e66d288904bf10747e30df2ab15d28dcba3) | 2025-06-18 | Anup Patel | RISC-V: KVM: Add vmid field to struct kvm_riscv_hfence |
| [1943baf8](https://github.com/RVCK-Project/rvck/commit/1943baf8f451edfef477de5d650419f0a95df1d2) | 2025-06-18 | Anup Patel | RISC-V: KVM: Introduce struct kvm_gstage_mapping |
| [7dc77874](https://github.com/RVCK-Project/rvck/commit/7dc77874f7ea59107b9d8472821028c932f150ff) | 2025-06-18 | Anup Patel | RISC-V: KVM: Factor-out MMU related declarations into separate headers |
| [a4fe47b3](https://github.com/RVCK-Project/rvck/commit/a4fe47b3d6d36e633984336fed4cbfaf1de54953) | 2025-06-18 | Anup Patel | RISC-V: KVM: Use ncsr_xyz() in kvm_riscv_vcpu_trap_redirect() |
| [610116a3](https://github.com/RVCK-Project/rvck/commit/610116a3166ee703adf4d67817f9d46e763a0da9) | 2025-06-18 | Anup Patel | RISC-V: KVM: Implement kvm_arch_flush_remote_tlbs_range() |
| [7f9db145](https://github.com/RVCK-Project/rvck/commit/7f9db14527fb2f3b999c04bb7cc804354aa5113f) | 2025-06-18 | Anup Patel | RISC-V: KVM: Don't flush TLB when PTE is unchanged |
| [bae2c041](https://github.com/RVCK-Project/rvck/commit/bae2c04105ecc6357a148859456e1a2f39d50f2b) | 2025-06-18 | Anup Patel | RISC-V: KVM: Replace KVM_REQ_HFENCE_GVMA_VMID_ALL with KVM_REQ_TLB_FLUSH |
| [49d57a39](https://github.com/RVCK-Project/rvck/commit/49d57a39b54964bdb176e96309a1459c0733853f) | 2025-06-18 | Anup Patel | RISC-V: KVM: Rename and move kvm_riscv_local_tlb_sanitize() |
| [083c1d39](https://github.com/RVCK-Project/rvck/commit/083c1d39a0bd0129e69e4397c6c6569dfc032d90) | 2025-06-18 | Anup Patel | RISC-V: KVM: Drop the return value of kvm_riscv_vcpu_aia_init() |
| [ec3d8c90](https://github.com/RVCK-Project/rvck/commit/ec3d8c900cd18d5659b773949518d257aa896440) | 2025-06-18 | Anup Patel | RISC-V: KVM: Check kvm_riscv_vcpu_alloc_vector_context() return value |
| [ab694865](https://github.com/RVCK-Project/rvck/commit/ab694865e1d434be6328e3310dd6078522d7005c) | 2025-06-02 | Cyril Bur | riscv: uaccess: Only restore the CSR_STATUS SUM bit |
| [cf7c3b56](https://github.com/RVCK-Project/rvck/commit/cf7c3b5677dc5d7478f736f25d08cdee11936266) | 2025-09-03 | Alexandre Ghiti | riscv: Fix sparse warning in __get_user_error() |
| [86d8dce0](https://github.com/RVCK-Project/rvck/commit/86d8dce0b08723c7e2914cb6749030923f29bfcc) | 2025-06-10 | Palmer Dabbelt | RISC-V: uaccess: Wrap the get_user_8 uaccess macro |
| [0f2b274c](https://github.com/RVCK-Project/rvck/commit/0f2b274c326cb42a856e59de705c41c0ba77c947) | 2025-07-25 | Aurelien Jarno | riscv: uaccess: fix __put_user_nocheck for unaligned accesses |
| [1d416e91](https://github.com/RVCK-Project/rvck/commit/1d416e91e66dcaa1e589b29acee3597d93e9a7c3) | 2025-07-15 | Nathan Chancellor | riscv: uaccess: Fix -Wuninitialized and -Wshadow in __put_user_nocheck |
| [54925f24](https://github.com/RVCK-Project/rvck/commit/54925f247a7b096fab1a1f520493f40348b40c9a) | 2025-09-03 | Alexandre Ghiti | riscv: Fix sparse warning about different address spaces |
| [b61ecc7f](https://github.com/RVCK-Project/rvck/commit/b61ecc7fe44f13f9983bb469020333488d34cd37) | 2025-08-05 | Radim Krčmář | RISC-V: KVM: fix stack overrun when loading vlenb |
| [c4b0cd66](https://github.com/RVCK-Project/rvck/commit/c4b0cd663ab46afae17d9b56530d49b6ed0ed627) | 2023-12-05 | Daniel Henrique Barboza | RISC-V: KVM: add 'vlenb' Vector CSR |
| [de4ba710](https://github.com/RVCK-Project/rvck/commit/de4ba7100914b197d8192bc515d659acdb9f2418) | 2023-12-05 | Daniel Henrique Barboza | RISC-V: KVM: set 'vlenb' in kvm_riscv_vcpu_alloc_vector_context() |
| [8114dcb0](https://github.com/RVCK-Project/rvck/commit/8114dcb07d1e4906b4e31dfeff8218774909f9c9) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use NACL HFENCEs for KVM request based HFENCEs |
| [65fe7b7f](https://github.com/RVCK-Project/rvck/commit/65fe7b7ffff05902653989ef2566cad1740c337c) | 2024-10-21 | Anup Patel | RISC-V: KVM: Save trap CSRs in kvm_riscv_vcpu_enter_exit() |
| [4f36723b](https://github.com/RVCK-Project/rvck/commit/4f36723b360967af4c1c64f56ef4500513b3162b) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use SBI sync SRET call when available |
| [d0c6e2ee](https://github.com/RVCK-Project/rvck/commit/d0c6e2ee561ab53a00a267dceadefcdd5af5abbe) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use nacl_csr_xyz() for accessing AIA CSRs |
| [e2c9cd7a](https://github.com/RVCK-Project/rvck/commit/e2c9cd7a5a3330a0f2aa87e296b5a38c679b2d6d) | 2024-10-21 | Anup Patel | RISC-V: KVM: Use nacl_csr_xyz() for accessing H-extension CSRs |
| [4d362e63](https://github.com/RVCK-Project/rvck/commit/4d362e63fc6d42f719733c912d0e3ad58ad00a25) | 2024-10-21 | Anup Patel | RISC-V: KVM: Add common nested acceleration support |
| [7c096eaf](https://github.com/RVCK-Project/rvck/commit/7c096eaf39f70d1623078d9059ed594e65bfc9eb) | 2024-10-21 | Anup Patel | RISC-V: Add defines for the SBI nested acceleration extension |
| [20853ce9](https://github.com/RVCK-Project/rvck/commit/20853ce95673bf263f8e1e2885227f00be03cdcb) | 2024-10-21 | Anup Patel | RISC-V: KVM: Don't setup SGEI for zero guest external interrupts |
| [5fde519a](https://github.com/RVCK-Project/rvck/commit/5fde519ab00f1b3ab090ab1f2e4dd04ec91c0a58) | 2024-10-21 | Anup Patel | RISC-V: KVM: Replace aia_set_hvictl() with aia_hvictl_value() |
| [48fa3a90](https://github.com/RVCK-Project/rvck/commit/48fa3a900fce39489bdc5ed60064b5b2178b6757) | 2024-10-21 | Anup Patel | RISC-V: KVM: Break down the __kvm_riscv_switch_to() into macros |
| [55225672](https://github.com/RVCK-Project/rvck/commit/55225672fbc208a4ced6689429fc776749e87a0c) | 2024-10-21 | Anup Patel | RISC-V: KVM: Save/restore SCOUNTEREN in C source |
| [a3bf8fe1](https://github.com/RVCK-Project/rvck/commit/a3bf8fe1be294a9ca955bf5510a72ada1c0bdb7b) | 2024-10-21 | Anup Patel | RISC-V: KVM: Save/restore HSTATUS in C source |
| [1db47f62](https://github.com/RVCK-Project/rvck/commit/1db47f62b5cb75be1b0399a2557732a78a188379) | 2024-10-21 | Anup Patel | RISC-V: KVM: Order the object files alphabetically |
| [8ef7b36a](https://github.com/RVCK-Project/rvck/commit/8ef7b36a107738ef29678a6bb1825a32c20d52d5) | 2024-10-15 | Quan Zhou | riscv: KVM: add basic support for host vs guest profiling |
| [e258783b](https://github.com/RVCK-Project/rvck/commit/e258783ba1f094f93a56a7fd01b77e4861f17577) | 2024-10-15 | Quan Zhou | riscv: perf: add guest vs host distinction |
| [160620cd](https://github.com/RVCK-Project/rvck/commit/160620cdcc00fd4e43c18ba3520a731abdc59c40) | 2024-07-08 | Jinjie Ruan | riscv: stacktrace: Add USER_STACKTRACE support |
| [3a56b7b3](https://github.com/RVCK-Project/rvck/commit/3a56b7b3102fc911b0535664c398f35c0a764f64) | 2023-10-24 | Clément Léger | riscv: kvm: use ".L" local labels in assembly when applicable |
| [c461e2fe](https://github.com/RVCK-Project/rvck/commit/c461e2fef1a56f279bed02c0444447dabc76670d) | 2023-10-24 | Clément Léger | riscv: kvm: Use SYM_*() assembly macros instead of deprecated ones |
| [4b9c93b8](https://github.com/RVCK-Project/rvck/commit/4b9c93b8d9d690849907076398c583c82e9af983) | 2025-08-18 | Anup Patel | MAINTAINERS: Add entry for RISC-V RPMI and MPXY drivers |
| [4a5a2245](https://github.com/RVCK-Project/rvck/commit/4a5a2245fcfe3870d8180910304556baa75b56bd) | 2025-08-18 | Anup Patel | RISC-V: Enable GPIO keyboard and event device in RV64 defconfig |
| [830d8f60](https://github.com/RVCK-Project/rvck/commit/830d8f60dd95f0e1200a175d767852c07979e53e) | 2025-08-18 | Sunil V L | irqchip/riscv-rpmi-sysmsi: Add ACPI support |
| [b6cfd6e0](https://github.com/RVCK-Project/rvck/commit/b6cfd6e03c7396803790bd5d9663a9898e77a257) | 2025-08-18 | Sunil V L | mailbox/riscv-sbi-mpxy: Add ACPI support |
| [2b1012de](https://github.com/RVCK-Project/rvck/commit/2b1012de7f4b4453f1efc2f8747bfcb4348e5e9f) | 2025-08-18 | Sunil V L | irqchip/irq-riscv-imsic-early: Export imsic_acpi_get_fwnode() |
| [73f64222](https://github.com/RVCK-Project/rvck/commit/73f64222d07ef852b2a5a1d0b40523c0cf848099) | 2025-08-18 | Sunil V L | ACPI: RISC-V: Add RPMI System MSI to GSI mapping |
| [2539338d](https://github.com/RVCK-Project/rvck/commit/2539338da05ff567969f0388e55903460c3a61f7) | 2025-08-18 | Sunil V L | ACPI: RISC-V: Add support to update gsi range |
| [22fdeb23](https://github.com/RVCK-Project/rvck/commit/22fdeb2361a0b69e0ffa90e090af8f86f0b38059) | 2025-08-18 | Sunil V L | ACPI: RISC-V: Create interrupt controller list in sorted order |
| [962f2454](https://github.com/RVCK-Project/rvck/commit/962f245491cd979aa165a07ba73bce79ab480570) | 2025-08-18 | Sunil V L | ACPI: scan: Update honor list for RPMI System MSI |
| [fbd5429d](https://github.com/RVCK-Project/rvck/commit/fbd5429d4e151be37a93c54dd9af802441b707db) | 2025-08-18 | Sunil V L | ACPI: Add support for nargs_prop in acpi_fwnode_get_reference_args() |
| [a92fe44c](https://github.com/RVCK-Project/rvck/commit/a92fe44c280b6ec6e342cf8f9c50403ebcab7af4) | 2025-08-18 | Sunil V L | ACPI: property: Refactor acpi_fwnode_get_reference_args() to support nargs_prop |
| [28ec3001](https://github.com/RVCK-Project/rvck/commit/28ec300148168bb4166df79b1064a99bf9acc356) | 2025-08-18 | Anup Patel | irqchip: Add driver for the RPMI system MSI service group |
| [53df4d13](https://github.com/RVCK-Project/rvck/commit/53df4d13edd9c99c372a31ea3391b4343cc68e0a) | 2025-08-18 | Anup Patel | dt-bindings: Add RPMI system MSI interrupt controller bindings |
| [9f0a918b](https://github.com/RVCK-Project/rvck/commit/9f0a918be2b9f5f6e5fd3850db608bc76017fb97) | 2025-08-18 | Anup Patel | dt-bindings: Add RPMI system MSI message proxy bindings |
| [fd4250a8](https://github.com/RVCK-Project/rvck/commit/fd4250a82af356e888cb17de0a63098d10333f16) | 2025-08-18 | Rahul Pathak | clk: Add clock driver for the RISC-V RPMI clock service group |
| [bc7b64d8](https://github.com/RVCK-Project/rvck/commit/bc7b64d8250fa4f43730bb5ad0edfd6a05dab3a5) | 2025-08-18 | Anup Patel | dt-bindings: clock: Add RPMI clock service controller bindings |
| [86cba0a7](https://github.com/RVCK-Project/rvck/commit/86cba0a77133a494e3137c839eac08bb3e8c93d1) | 2025-08-18 | Anup Patel | dt-bindings: clock: Add RPMI clock service message proxy bindings |
| [6224e3f0](https://github.com/RVCK-Project/rvck/commit/6224e3f01d5bedfc60bf1b209b9cac7fe3d82947) | 2025-08-18 | Anup Patel | mailbox: Add RISC-V SBI message proxy (MPXY) based mailbox driver |
| [e7135e48](https://github.com/RVCK-Project/rvck/commit/e7135e48a12b677ee5bba50a009bb9a11b14628b) | 2025-08-18 | Anup Patel | byteorder: Add memcpy_to_le32() and memcpy_from_le32() |
| [cd6ffb12](https://github.com/RVCK-Project/rvck/commit/cd6ffb1275a207b1e20f9e5ed3041d0bd042ae78) | 2025-08-18 | Anup Patel | mailbox: Add common header for RPMI messages sent via mailbox |
| [9f823470](https://github.com/RVCK-Project/rvck/commit/9f82347000e1f4e1ec771a3cd5a239b74d80ae7f) | 2025-08-18 | Anup Patel | RISC-V: Add defines for the SBI message proxy extension |
| [9337a4cd](https://github.com/RVCK-Project/rvck/commit/9337a4cddd0120cbf43a1e0e645ac0f770701064) | 2025-08-18 | Anup Patel | dt-bindings: mailbox: Add bindings for RISC-V SBI MPXY extension |
| [48605146](https://github.com/RVCK-Project/rvck/commit/48605146289436fbbcd104b7c2eb2fed0c0cc53f) | 2025-08-18 | Anup Patel | dt-bindings: mailbox: Add bindings for RPMI shared memory transport |
| [97899ab1](https://github.com/RVCK-Project/rvck/commit/97899ab1eb36c29f941bf567705ccb839c20bcfe) | 2025-02-12 | Andy Shevchenko | driver core: Split devres APIs to device/devres.h |
| [d8741e51](https://github.com/RVCK-Project/rvck/commit/d8741e51c82b5314672e65998ff5c988ec6848ce) | 2023-12-26 | Tanzir Hasan | lib/string: shrink lib/string.i via IWYU |
| [cf3a4c54](https://github.com/RVCK-Project/rvck/commit/cf3a4c5403cd102f95aaaa1369bce329fd2b664f) | 2023-12-26 | Tanzir Hasan | kernel.h: removed REPEAT_BYTE from kernel.h |
| [a6b7e12c](https://github.com/RVCK-Project/rvck/commit/a6b7e12cb83a09eb2ce3c8bf0494b332fb5eecde) | 2025-04-09 | Sakari Ailus | Documentation: ACPI: Use all-string data node references |
| [3de1ac82](https://github.com/RVCK-Project/rvck/commit/3de1ac82a7bed79a6037b25204b30b062fef128d) | 2023-11-06 | Rafael J. Wysocki | ACPI: property: Support using strings in reference properties |
| [d2504bf1](https://github.com/RVCK-Project/rvck/commit/d2504bf1289367ea4dc136164bae6ca3aba67725) | 2025-06-20 | Nam Cao | Revert "riscv: misaligned: fix sleeping function called during misaligned access... |
| [c4011005](https://github.com/RVCK-Project/rvck/commit/c4011005e10a420dff1acb83c838308799603612) | 2025-06-20 | Alexandre Ghiti | riscv: Move all duplicate insn parsing macros into asm/insn.h |
| [5664b916](https://github.com/RVCK-Project/rvck/commit/5664b91604d6acfe106743b03dd93f15969b58e9) | 2025-06-20 | Alexandre Ghiti | riscv: Strengthen duplicate and inconsistent definition of RV_X() |
| [cc80618f](https://github.com/RVCK-Project/rvck/commit/cc80618f8694110067ef8b41766752ac87ef88cc) | 2025-06-20 | Alexandre Ghiti | riscv: Fix typo EXRACT -\> EXTRACT |
| [8a87f1a6](https://github.com/RVCK-Project/rvck/commit/8a87f1a678be589857f7cf84b4f6b6adec9bc3f4) | 2025-07-10 | Andreas Schwab | riscv: traps_misaligned: properly sign extend value in misaligned load handler |
| [92c8f4c4](https://github.com/RVCK-Project/rvck/commit/92c8f4c4b0e23c24ba8ae06bcda4eb6e59001713) | 2025-05-23 | Clément Léger | RISC-V: KVM: add support for SBI_FWFT_MISALIGNED_DELEG |
| [6346c38b](https://github.com/RVCK-Project/rvck/commit/6346c38b2d141c217ad670404285e1b270cc3fe9) | 2025-05-23 | Clément Léger | RISC-V: KVM: add support for FWFT SBI extension |
| [e5350695](https://github.com/RVCK-Project/rvck/commit/e5350695cffe0d4e18058a9a91a40445ee898a88) | 2025-05-23 | Clément Léger | RISC-V: KVM: add SBI extension reset callback |
| [8fac1384](https://github.com/RVCK-Project/rvck/commit/8fac1384c86ea6447fcb44fe5fc0af80b14ca137) | 2025-05-23 | Clément Léger | RISC-V: KVM: add SBI extension init()/deinit() functions |
| [e8a4f28f](https://github.com/RVCK-Project/rvck/commit/e8a4f28f2bec641fd73b62561655762de9ab2f36) | 2025-05-23 | Clément Léger | riscv: misaligned: add a function to check misalign trap delegability |
| [7ad9c295](https://github.com/RVCK-Project/rvck/commit/7ad9c29516c263c5fc2391d10e3a36ef92ce04ea) | 2025-05-23 | Clément Léger | riscv: misaligned: move emulated access uniformity check in a function |
| [b6a00a3e](https://github.com/RVCK-Project/rvck/commit/b6a00a3e097394118e1e1c408ba773ec2aa93854) | 2025-05-23 | Clément Léger | riscv: misaligned: declare misaligned_access_speed under CONFIG_RISCV_MISALIGNED |
| [aacfc77a](https://github.com/RVCK-Project/rvck/commit/aacfc77a07ca62dabca27ad5d0728a0a592445bd) | 2025-05-23 | Clément Léger | riscv: misaligned: use on_each_cpu() for scalar misaligned access probing |
| [a10d8983](https://github.com/RVCK-Project/rvck/commit/a10d8983cf68c38943974eb90801fc21fe817c53) | 2025-05-23 | Clément Léger | riscv: misaligned: request misaligned exception from SBI |
| [02921dd9](https://github.com/RVCK-Project/rvck/commit/02921dd9999e2efe5aac302ce6d74af1e9f90898) | 2025-05-23 | Clément Léger | riscv: sbi: add SBI FWFT extension calls |
| [e41d37a4](https://github.com/RVCK-Project/rvck/commit/e41d37a489061e119dee43537825eeefd2448cc0) | 2025-05-23 | Clément Léger | riscv: sbi: add FWFT extension interface |
| [0d2f313b](https://github.com/RVCK-Project/rvck/commit/0d2f313b1eab6f07588b5149d3f801ac01263e09) | 2025-05-23 | Clément Léger | riscv: sbi: add new SBI error mappings |
| [2c52a967](https://github.com/RVCK-Project/rvck/commit/2c52a9674fe4f721025eb201ff4ea0eaa61d6837) | 2025-05-23 | Clément Léger | riscv: sbi: remove useless parenthesis |
| [2c27e0af](https://github.com/RVCK-Project/rvck/commit/2c27e0affd461d46414fcac556374b26be731145) | 2025-05-23 | Clément Léger | riscv: sbi: add Firmware Feature (FWFT) SBI extensions definitions |
| [b53e6e43](https://github.com/RVCK-Project/rvck/commit/b53e6e43ac904745dec8c60790226db712534585) | 2024-04-02 | Chao Du | RISC-V: KVM: selftests: Add ebreak test support |
| [0e5de479](https://github.com/RVCK-Project/rvck/commit/0e5de4790e5d24b917a6efc7415cd496efed7139) | 2024-04-02 | Chao Du | RISC-V: KVM: Handle breakpoint exits for VCPU |
| [f44b39d2](https://github.com/RVCK-Project/rvck/commit/f44b39d2c3625b9e3d6bfd5e6f2e9e32e741a421) | 2024-04-02 | Chao Du | RISC-V: KVM: Implement kvm_arch_vcpu_ioctl_set_guest_debug() |
| [2b72994d](https://github.com/RVCK-Project/rvck/commit/2b72994d0dd0a8276df18f02d9d534f04fb541c2) | 2024-01-11 | Paolo Bonzini | KVM: define __KVM_HAVE_GUEST_DEBUG unconditionally |
| [710b7c9d](https://github.com/RVCK-Project/rvck/commit/710b7c9d25d6c8879cf8f2dd7ef185f39fe8ba19) | 2025-04-09 | Andrew Jones | riscv: Fix unaligned access info messages |
| [dddaff83](https://github.com/RVCK-Project/rvck/commit/dddaff83fb7ce5bdd9ef4543c20177f8394c33ba) | 2024-08-29 | Alexandre Ghiti | riscv: Fix RISCV_ALTERNATIVE_EARLY |
| [43363a70](https://github.com/RVCK-Project/rvck/commit/43363a70b19a46d3e5865e477b23134af66b34b0) | 2024-03-22 | Alexandre Ghiti | riscv: Improve sbi_ecall() code generation by reordering arguments |
| [c11fc24c](https://github.com/RVCK-Project/rvck/commit/c11fc24ccf3207b1c55b331a0a1847f1e88bc52d) | 2024-03-21 | Samuel Holland | riscv: Add tracepoints for SBI calls and returns |
| [a62d0ec6](https://github.com/RVCK-Project/rvck/commit/a62d0ec64e99d9cd87c1c2db0d60a8aa8eb1275c) | 2025-04-22 | Clément Léger | riscv: misaligned: use get_user() instead of __get_user() |
| [97952d7a](https://github.com/RVCK-Project/rvck/commit/97952d7aaa5b9c153c2eb3cefe72a555af1c4110) | 2025-04-22 | Clément Léger | riscv: misaligned: enable IRQs while handling misaligned accesses |
| [dd4e57e3](https://github.com/RVCK-Project/rvck/commit/dd4e57e300f89c1173be0516343b8dfd8c8d1dc1) | 2025-04-22 | Clément Léger | riscv: misaligned: factorize trap handling |
| [98170c61](https://github.com/RVCK-Project/rvck/commit/98170c61c287b4953f5a4b209aa90b70b9b71de4) | 2025-04-11 | Nylon Chen | riscv: misaligned: Add handling for ZCB instructions |
| [4afd4f3c](https://github.com/RVCK-Project/rvck/commit/4afd4f3c7dd4c8928358fd39f3c96d65131d3d6e) | 2025-04-11 | Nylon Chen | riscv: misaligned: fix sleeping function called during misaligned access handlin... |
| [afac4a35](https://github.com/RVCK-Project/rvck/commit/afac4a35bc50e577faf90832feb9af7043e29f4c) | 2025-02-28 | Alexandre Ghiti | riscv: Fix missing __free_pages() in check_vector_unaligned_access() |
| [4748bbc7](https://github.com/RVCK-Project/rvck/commit/4748bbc7bdce6005261e65641eb6f9797127e1c7) | 2025-02-28 | Tingbo Liao | riscv: Fix the __riscv_copy_vec_words_unaligned implementation |
| [2e957ec9](https://github.com/RVCK-Project/rvck/commit/2e957ec9dc5cb83e271928a926f028c20e164996) | 2025-10-20 | Xu Lu | RISC-V: KVM: Allow Zalasr extensions for Guest/VM |
| [31a0b553](https://github.com/RVCK-Project/rvck/commit/31a0b553127b75c7820a12af141262d3e5d42cbc) | 2025-08-08 | Quan Zhou | KVM: riscv: selftests: Add Zicbop extension to get-reg-list test |
| [2bbcf8e8](https://github.com/RVCK-Project/rvck/commit/2bbcf8e8fb99273417ba7aafd8c68d8a3d4ba085) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Allow bfloat16 extension for Guest/VM |
| [5cd5255d](https://github.com/RVCK-Project/rvck/commit/5cd5255d2ac1ee8ba83c5abb5e87df84b3e3123b) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Allow Zicbop extension for Guest/VM |
| [5a1a44f1](https://github.com/RVCK-Project/rvck/commit/5a1a44f1d1fee20a8ff6939037959626c9f22fd3) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Provide UAPI for Zicbop block size |
| [d2abef2b](https://github.com/RVCK-Project/rvck/commit/d2abef2b0d425e32f70abbd6e902068b468ec0c6) | 2025-08-08 | Quan Zhou | RISC-V: KVM: Change zicbom/zicboz block size to depend on the host isa |
| [7e3b79dc](https://github.com/RVCK-Project/rvck/commit/7e3b79dcabc3e2af31534b51a9c330c41f472cf8) | 2025-11-19 | Yao Zihong | riscv: hwprobe: Expose Zicbop extension and its block size |
| [163547f1](https://github.com/RVCK-Project/rvck/commit/163547f1a689f0ed4c4f6a57a355c58d979fd3aa) | 2025-07-24 | Aleksa Paunovic | riscv: hwprobe: Add MIPS vendor extension probing |
| [3732ac43](https://github.com/RVCK-Project/rvck/commit/3732ac430333624f815bc279c18ccc998b0ce025) | 2025-04-18 | Cyan Yang | riscv: hwprobe: Add SiFive vendor extension support and probe for xsfqmaccdod an... |
| [79712ca0](https://github.com/RVCK-Project/rvck/commit/79712ca002f329127acadd230ff094313c810885) | 2025-04-18 | Cyan Yang | riscv: hwprobe: Document SiFive xsfvqmaccdod and xsfvqmaccqoq vendor extensions |
| [8aaa084f](https://github.com/RVCK-Project/rvck/commit/8aaa084f99acd3bf1adba151371b767fc41db130) | 2024-11-13 | Charlie Jenkins | riscv: hwprobe: Add thead vendor extension probing |
| [d730b164](https://github.com/RVCK-Project/rvck/commit/d730b1647cb310af291fc11d07b71bb282ea9498) | 2025-10-20 | Xu Lu | riscv: Introduce Zalasr instructions |
| [9ab05339](https://github.com/RVCK-Project/rvck/commit/9ab0533974e71c96fb661e3b02163bccccaa9403) | 2025-10-20 | Xu Lu | riscv: hwprobe: Export Zalasr extension |
| [6a363719](https://github.com/RVCK-Project/rvck/commit/6a363719ba526b8d3da23674f65a8e7b7942efef) | 2025-10-20 | Xu Lu | dt-bindings: riscv: Add Zalasr ISA extension description |
| [a486c5d5](https://github.com/RVCK-Project/rvck/commit/a486c5d5156077e99b9949e6a8f1c2ff2167ca54) | 2025-10-20 | Xu Lu | riscv: Add ISA extension parsing for Zalasr |
| [e5048596](https://github.com/RVCK-Project/rvck/commit/e5048596e5da280047acb1cb3b4a78a2502eff26) | 2025-04-21 | Alexandre Ghiti | riscv: hwprobe: export Zabha extension |
| [1bb2be2d](https://github.com/RVCK-Project/rvck/commit/1bb2be2d5598b8950c72a4cb22648deda1864e72) | 2024-03-01 | Samuel Holland | riscv: mm: Fix prototype to avoid discarding const |
| [557c28c8](https://github.com/RVCK-Project/rvck/commit/557c28c8864902e1083c2b1caf0a629d5a9973df) | 2024-01-30 | Alexandre Ghiti | riscv: Fix arch_tlbbatch_flush() by clearing the batch cpumask |
---

**共 328 条提交，显示 201-328**

[1](中兴通讯.md) **[2]**

[显示全部](中兴通讯_all.md) | [纯文本视图](中兴通讯_commits.txt)
## 🔙 返回

[← 返回统计主页](../index.md)

---

*本页面最后更新于 2026-12-02 22:46:59*
*数据来源: 主分支 rvck-6.6@a216a86e*
