# 阿里达摩院 贡献详情

<div style="background-color: #F4433620; padding: 15px; border-radius: 8px; border-left: 5px solid #F44336;">
<p><strong>📊 统计信息</strong></p>
<ul>
<li><strong>贡献提交数</strong>: 484</li>
<li><strong>统计时间</strong>: 2026-11-30 15:36:22</li>
<li><strong>主分支</strong>: rvck-6.6</li>
<li><strong>起始标签</strong>: v6.6.161</li>
</ul>
</div>

## 📧 识别规则

- **邮箱后缀**: @linux.alibaba.com

## 📋 提交列表

| 提交哈希 | 日期 | 原始作者 | 标题 |
|----------|------|----------|------|
| [b43eb2f6](https://github.com/RVCK-Project/rvck/commit/b43eb2f6b8a569a47d68ab6432394a7865073714) | 2026-04-04 | Zong Li | riscv: cfi: clear CFI lock status in start_thread() |
| [4f548c93](https://github.com/RVCK-Project/rvck/commit/4f548c9395f660c998ea8a1f4a0b9b4565750ece) | 2026-04-04 | Paul Walmsley | riscv: ptrace: cfi: expand "SS" references to "shadow stack" in uapi headers |
| [8ca4b5b1](https://github.com/RVCK-Project/rvck/commit/8ca4b5b1497fbbfaee60cb3499ca0c63a56ae882) | 2026-04-04 | Paul Walmsley | prctl: rename branch landing pad implementation functions to be more explicit |
| [0008f04f](https://github.com/RVCK-Project/rvck/commit/0008f04f4dca1d87ec3fa3457991e8a42abd92fb) | 2026-04-04 | Paul Walmsley | riscv: ptrace: expand "LP" references to "branch landing pads" in uapi headers |
| [f41c38b9](https://github.com/RVCK-Project/rvck/commit/f41c38b9ecd2ae1fdbcec3caf701c9fe89ecac6e) | 2026-04-04 | Paul Walmsley | riscv: ptrace: cfi: fix "PRACE" typo in uapi header |
| [b24ba0f3](https://github.com/RVCK-Project/rvck/commit/b24ba0f3877025918ea514f1237f0a30f1efeb35) | 2026-04-02 | Paul Walmsley | riscv: use _BITUL macro rather than BIT() in ptrace uapi and kselftests |
| [a832e88e](https://github.com/RVCK-Project/rvck/commit/a832e88e5c392e929aa9157a10c9aeecfc210e48) | 2026-01-25 | Deepak Gupta | kselftest/riscv: add kselftest for user mode CFI |
| [c62fdc19](https://github.com/RVCK-Project/rvck/commit/c62fdc1947709e75df3c126ae5d85d95f1f0e5cd) | 2026-01-25 | Deepak Gupta | riscv: add documentation for shadow stack |
| [d3d398ac](https://github.com/RVCK-Project/rvck/commit/d3d398acc080d2cbc6a70375a1cfaaad4815240d) | 2026-01-25 | Deepak Gupta | riscv: add documentation for landing pad / indirect branch tracking |
| [19e86700](https://github.com/RVCK-Project/rvck/commit/19e8670006e5f869b6a316860adc28b0db673c62) | 2026-01-25 | Deepak Gupta | riscv: create a Kconfig fragment for shadow stack and landing pad support |
| [1b328e72](https://github.com/RVCK-Project/rvck/commit/1b328e721f4d655b2b0fcbd1b5727d7dc52b5b6b) | 2026-01-25 | Deepak Gupta | arch/riscv: add dual vdso creation logic and select vdso based on hw |
| [5b08fd45](https://github.com/RVCK-Project/rvck/commit/5b08fd45eaa3a5e7696ac18df785a8a3d66b4fe8) | 2026-01-25 | Jim Shu | arch/riscv: compile vdso with landing pad and shadow stack note |
| [54d77d96](https://github.com/RVCK-Project/rvck/commit/54d77d967230a0c39a1d880d54ed48af8466d10e) | 2024-10-16 | Alexandre Ghiti | riscv: Check that vdso does not contain any dynamic relocations |
| [2807467e](https://github.com/RVCK-Project/rvck/commit/2807467ed1df8fa5fd35f8be8e390e62c519784c) | 2026-01-25 | Deepak Gupta | riscv: enable kernel access to shadow stack memory via the FWFT SBI call |
| [c2a44b95](https://github.com/RVCK-Project/rvck/commit/c2a44b95c85aebee86117cce85d671e5305bf4d7) | 2026-01-25 | Deepak Gupta | riscv: add kernel command line option to opt out of user CFI |
| [ac831700](https://github.com/RVCK-Project/rvck/commit/ac831700ecfe0a67b6e25afe712d25cf4dff439b) | 2026-01-25 | Deepak Gupta | riscv/hwprobe: add zicfilp / zicfiss enumeration in hwprobe |
| [bbb63fe3](https://github.com/RVCK-Project/rvck/commit/bbb63fe32b0e52b328db82b7e0b4ef9139c24e06) | 2026-01-25 | Paul Walmsley | riscv: hwprobe: add support for RISCV_HWPROBE_KEY_IMA_EXT_1 |
| [839d88aa](https://github.com/RVCK-Project/rvck/commit/839d88aac4df4cecbc23b15eaae27888fa7460b9) | 2026-01-25 | Deepak Gupta | riscv/ptrace: expose riscv CFI status and state via ptrace and in core files |
| [a234100c](https://github.com/RVCK-Project/rvck/commit/a234100c605081e900bca1d3832a876f12ea2cff) | 2026-01-25 | Deepak Gupta | riscv/kernel: update __show_regs() to print shadow stack register |
| [32912f04](https://github.com/RVCK-Project/rvck/commit/32912f049690617043693448c31b77a6a7088327) | 2026-01-25 | Deepak Gupta | riscv/signal: save and restore the shadow stack on a signal |
| [68c37e0c](https://github.com/RVCK-Project/rvck/commit/68c37e0c99ab90d1f2f94d608d69bfc67bee1d4c) | 2026-01-25 | Deepak Gupta | riscv/traps: Introduce software check exception and uprobe handling |
| [c375b6d8](https://github.com/RVCK-Project/rvck/commit/c375b6d8fa14c5a7c89924a2391ffcda8940281d) | 2026-01-25 | Deepak Gupta | riscv: Implement indirect branch tracking prctls |
| [2b040465](https://github.com/RVCK-Project/rvck/commit/2b040465069ee8a31cf33dcd950fa0452f91e5b4) | 2026-01-25 | Deepak Gupta | prctl: add arch-agnostic prctl()s for indirect branch tracking |
| [b6093d8a](https://github.com/RVCK-Project/rvck/commit/b6093d8a824296cf83bba5ad5be83c819578a9bc) | 2024-10-01 | Mark Brown | mman: Add map_shadow_stack() flags |
| [f53e9f59](https://github.com/RVCK-Project/rvck/commit/f53e9f59b69f011287516b94bcd13652fc9f09b9) | 2024-10-01 | Mark Brown | prctl: arch-agnostic prctl for shadow stack |
| [5bbfe50f](https://github.com/RVCK-Project/rvck/commit/5bbfe50fc8b2d9465ff93f2c5b83e749c7f1a117) | 2026-01-25 | Deepak Gupta | riscv: Implement arch-agnostic shadow stack prctls |
| [299ef157](https://github.com/RVCK-Project/rvck/commit/299ef1572e663b36b4c1b5677f881773451814d5) | 2026-01-25 | Deepak Gupta | riscv/shstk: If needed allocate a new shadow stack on clone |
| [4ecc589f](https://github.com/RVCK-Project/rvck/commit/4ecc589fad533c458bb91af51d757ca2ee308a5a) | 2026-01-25 | Deepak Gupta | riscv/mm: Implement map_shadow_stack() syscall |
| [822d7e73](https://github.com/RVCK-Project/rvck/commit/822d7e73407b48130aac63ddfd51765bad992fdd) | 2026-01-25 | Deepak Gupta | riscv/mm: update write protect to work on shadow stacks |
| [4d8215a1](https://github.com/RVCK-Project/rvck/commit/4d8215a17da8569bce8ede2ed390efa948968c89) | 2026-01-25 | Deepak Gupta | riscv/mm: teach pte_mkwrite to manufacture shadow stack PTEs |
| [cf461e59](https://github.com/RVCK-Project/rvck/commit/cf461e59148fad5e71a87616a43d82143cd8710d) | 2026-01-25 | Deepak Gupta | riscv/mm: manufacture shadow stack ptes |
| [385275f6](https://github.com/RVCK-Project/rvck/commit/385275f6ed700fe607281ecc69444098db28e2fc) | 2026-01-25 | Deepak Gupta | riscv/mm: ensure PROT_WRITE leads to VM_READ \| VM_WRITE |
| [86de9132](https://github.com/RVCK-Project/rvck/commit/86de9132512a4309256292d52980be43d36065d3) | 2026-01-25 | Deepak Gupta | riscv: Add usercfi state for task and save/restore of CSR_SSP on trap entry/exit |
| [3b4a67ce](https://github.com/RVCK-Project/rvck/commit/3b4a67ce0e0c39674dddc152ff8f427c40c74963) | 2026-01-25 | Deepak Gupta | riscv: add Zicfiss / Zicfilp extension CSR and bit definitions |
| [8fa5b531](https://github.com/RVCK-Project/rvck/commit/8fa5b531d8de52a86c1315359b37fe9d7e821cc7) | 2026-01-25 | Deepak Gupta | riscv: zicfiss / zicfilp enumeration |
| [48849cea](https://github.com/RVCK-Project/rvck/commit/48849cea8e2198f63da4d05d7ff1a872b74c7cf7) | 2026-01-25 | Deepak Gupta | dt-bindings: riscv: document zicfilp and zicfiss in extensions.yaml |
| [a721a1fc](https://github.com/RVCK-Project/rvck/commit/a721a1fcc429b7e6911b7477bdbb19122c63f86d) | 2026-01-25 | Deepak Gupta | mm: add VM_SHADOW_STACK definition for riscv |
| [f24367b2](https://github.com/RVCK-Project/rvck/commit/f24367b2719b927db53a8c322dbc349570b585ff) | 2024-04-27 | Masahiro Yamada | kbuild: use $(obj)/ instead of $(src)/ for common pattern rules |
| [5be628d8](https://github.com/RVCK-Project/rvck/commit/5be628d81ca517deb575683d1d7512f23ec26005) | 2024-03-13 | Vladimir Isaev | riscv: hwprobe: do not produce frtace relocation |
| [17334ad9](https://github.com/RVCK-Project/rvck/commit/17334ad91c0a98301c2f66cd7ae01038e117a000) | 2025-03-20 | Charlie Jenkins | riscv: entry: Split ret_from_fork() into user and kernel |
| [1bce3b9c](https://github.com/RVCK-Project/rvck/commit/1bce3b9c7afbdee79943cf8f90fa8f8e3f6aea5e) | 2025-03-20 | Charlie Jenkins | riscv: entry: Convert ret_from_fork() to C |
| [7c7438ec](https://github.com/RVCK-Project/rvck/commit/7c7438ec4bb3aadb1d2b0a90931bf8e0d139cdba) | 2025-04-11 | Xi Ruoyao | RISC-V: vDSO: Wire up getrandom() vDSO implementation |
| [3f3601d6](https://github.com/RVCK-Project/rvck/commit/3f3601d642ccac119bb3cf61a0ffff6838dda907) | 2024-08-22 | Christophe Leroy | random: vDSO: add missing c-getrandom-y in Makefile |
| [b2d8cd15](https://github.com/RVCK-Project/rvck/commit/b2d8cd15c0d64a3fc8411a0b25a6023f57bf526d) | 2025-11-12 | Andy Chiu | riscv: signal: abstract header saving for setup_sigcontext |
| [b0efd4ec](https://github.com/RVCK-Project/rvck/commit/b0efd4ec1ee9ee698f86de95391e8b2662d6bcb7) | 2023-09-14 | Sohil Mehta | arch: Reserve map_shadow_stack() syscall number for all architectures |
| [0cfa1113](https://github.com/RVCK-Project/rvck/commit/0cfa1113a425cc28bfd1db76b65594e87763f466) | 2026-06-04 | ZhenXing Zhu | soc: thead: adapt AON drivers to new th1520-aon protocol API |
| [9a3c82d3](https://github.com/RVCK-Project/rvck/commit/9a3c82d3ad7ad53f362a38643bf5ba5aa11af1e3) | 2026-06-04 | ZhenXing Zhu | drivers/soc/event: Add THEAD TH1520 event driver |
| [4dd41266](https://github.com/RVCK-Project/rvck/commit/4dd41266c702b70505f8ee3522f534023955fb64) | 2026-06-04 | ZhenXing Zhu | drivers/watchdog: Add THEAD TH1520 pmic watchdog driver |
| [eeb52343](https://github.com/RVCK-Project/rvck/commit/eeb5234339fe25e5b43f02a74bf5215625a93495) | 2026-06-03 | ZhenXing Zhu | riscv: dts: th1520: add watchdog nodes for reboot support |
| [fdf3c69d](https://github.com/RVCK-Project/rvck/commit/fdf3c69d1bc038db23bb1d6059bafc97d582ce47) | 2026-06-03 | ZhenXing Zhu | riscv: th1520: lpi4a: fix fan not spinning |
| [d11f34d3](https://github.com/RVCK-Project/rvck/commit/d11f34d3ebedb3ea40cb8680252978105f9d675b) | 2026-06-03 | ZhenXing Zhu | riscv: defconfig: th1520: fix DWMAC config symbol for ethernet |
| [79f52bdb](https://github.com/RVCK-Project/rvck/commit/79f52bdb477ee3ec86358d6da0793640aef6c5f3) | 2024-04-19 | Robin Murphy | dma-mapping: Simplify arch_setup_dma_ops() |
| [0fa825f7](https://github.com/RVCK-Project/rvck/commit/0fa825f71de14aa8e68c2cec506231b9e752d12c) | 2024-04-19 | Robin Murphy | iommu/dma: Centralise iommu_setup_dma_ops() |
| [9ffe6e5e](https://github.com/RVCK-Project/rvck/commit/9ffe6e5e431c7864b2b5d2b2c008d9804b51a4bb) | 2024-04-19 | Robin Murphy | iommu/dma: Make limit checks self-contained |
| [520cd6d9](https://github.com/RVCK-Project/rvck/commit/520cd6d90b33fb5e4573be2441345a44dbcabff9) | 2024-04-19 | Robin Murphy | dma-mapping: Add helpers for dma_range_map bounds |
| [65c88671](https://github.com/RVCK-Project/rvck/commit/65c886713256b6d659554462ee3d06c8064b5d99) | 2024-04-19 | Robin Murphy | ACPI/IORT: Handle memory address size limits as limits |
| [2c62fd42](https://github.com/RVCK-Project/rvck/commit/2c62fd4273a311d25157b7ae75c8b749dec98489) | 2024-04-19 | Robin Murphy | OF: Simplify DMA range calculations |
| [4fa6351b](https://github.com/RVCK-Project/rvck/commit/4fa6351b9aee5ca5a3b3aca291f7720aeac415ad) | 2024-04-19 | Robin Murphy | OF: Retire dma-ranges mask workaround |
| [125c8c72](https://github.com/RVCK-Project/rvck/commit/125c8c72416bc872bbadd307ba79ab7a3d2eb510) | 2024-01-22 | Haibo Xu | KVM: selftests: Add CONFIG_64BIT definition for the build |
| [a4f18f52](https://github.com/RVCK-Project/rvck/commit/a4f18f524996c1fae99fdde333391fba4b6f09f1) | 2024-06-03 | Andrew Jones | KVM: selftests: Fix RISC-V compilation |
| [63568675](https://github.com/RVCK-Project/rvck/commit/63568675a680c99e9a7ef427d20e09a98ee7e378) | 2026-05-29 | ZhenXing Zhu | KVM: riscv: selftests: Move sbi definitions to its own header file |
| [c9b87b21](https://github.com/RVCK-Project/rvck/commit/c9b87b21abb5196ffce358b29240b00f3cff692c) | 2026-05-29 | ZhenXing Zhu | Revert "KVM: riscv: selftests: Move sbi definitions to its own header file" |
| [2ca2bf8f](https://github.com/RVCK-Project/rvck/commit/2ca2bf8f7960077da6fc2fe85abb13ad7f903f90) | 2025-06-26 | Michal Wilczynski | riscv: dts: thead: th1520: Add GPU clkgen reset to AON node |
| [ad80ceba](https://github.com/RVCK-Project/rvck/commit/ad80cebadd42a3a343ec80e3e3444e434de7de11) | 2025-03-03 | Michal Wilczynski | reset: thead: Add TH1520 reset controller driver |
| [6b347e3d](https://github.com/RVCK-Project/rvck/commit/6b347e3daf3932cecb5bfbbade1c5c2477c73cfe) | 2025-03-03 | Michal Wilczynski | dt-bindings: reset: Add T-HEAD TH1520 SoC Reset Controller |
| [2779f758](https://github.com/RVCK-Project/rvck/commit/2779f758cf478cede9908f0341018963966aac9a) | 2026-03-12 | ZhenXing Zhu | Revert "dt-bindings: reset: Document th1520 reset control" |
| [011fab6c](https://github.com/RVCK-Project/rvck/commit/011fab6ca1ad3ef83bcc3203ac0f045c9940fb57) | 2026-03-12 | ZhenXing Zhu | Revert "reset: Add th1520 reset driver support" |
| [5ce82e9d](https://github.com/RVCK-Project/rvck/commit/5ce82e9d7fe8548d15cee3736eedae58f17b6369) | 2026-03-12 | ZhenXing Zhu | Revert "reset: th1520: to support npu/fce reset feature" |
| [42c9d438](https://github.com/RVCK-Project/rvck/commit/42c9d438305e922edb02611be030ede23d7fd273) | 2026-04-20 | ZhenXing Zhu | riscv: dts: thead: Fix aon node for OpenSBI compatibility |
| [52468098](https://github.com/RVCK-Project/rvck/commit/5246809881ed33f5d600840aad86aa1eb50a5e93) | 2026-04-17 | ZhenXing Zhu | clk: Kconfig: Restore thead clock driver Kconfig inclusion |
| [7fa7a52b](https://github.com/RVCK-Project/rvck/commit/7fa7a52bd94c99f516df689cf177a64e461401da) | 2026-03-12 | ZhenXing Zhu | Revert "riscv:dts:thead: Add TH1520 event and watchdog device node" |
| [4a9603cb](https://github.com/RVCK-Project/rvck/commit/4a9603cbefe283007b3ad326f8bcc5e732d38fce) | 2026-03-12 | ZhenXing Zhu | Revert "i2s: add i2s driver for XuanTie TH1520 SoC" |
| [9490b2ec](https://github.com/RVCK-Project/rvck/commit/9490b2ece8e535c328e5849540ac371d9fc7eca7) | 2026-03-12 | ZhenXing Zhu | Revert "audio: th1520: add tdm driver for XuanTie TH1520 SoC" |
| [724d8c7e](https://github.com/RVCK-Project/rvck/commit/724d8c7eecbb23b34be7047c5f6966fc3c950fca) | 2026-03-12 | ZhenXing Zhu | Revert "dts: audio: to support i2s-8ch feature" |
| [bbcd890a](https://github.com/RVCK-Project/rvck/commit/bbcd890ab774319aecfd792eefe4a35f918dbc5a) | 2026-03-12 | ZhenXing Zhu | Revert "audio: th1520: to support tdm/spdif feature" |
| [fe0ffd84](https://github.com/RVCK-Project/rvck/commit/fe0ffd842e9f754586f232d9fd553ceb8c847e68) | 2025-02-19 | Michal Wilczynski | riscv: dts: thead: Introduce power domain nodes with aon firmware |
| [f00c5970](https://github.com/RVCK-Project/rvck/commit/f00c59701fe0b1d80808eded5eae7ca19879d83e) | 2024-02-08 | Krzysztof Kozlowski | pmdomain: core: constify of_phandle_args in xlate |
| [b894cee1](https://github.com/RVCK-Project/rvck/commit/b894cee143cb3e07529163f21b4fb462949f2cf0) | 2025-03-11 | Michal Wilczynski | dt-bindings: power: Add TH1520 SoC power domains |
| [e1b0c756](https://github.com/RVCK-Project/rvck/commit/e1b0c7569244bbada676152de62a303c821cc0d8) | 2023-09-11 | Ulf Hansson | pmdomain: Prepare to move Kconfig files into the pmdomain subsystem |
| [5a71072e](https://github.com/RVCK-Project/rvck/commit/5a71072ecef367555ba840cbcb0fcd7832c68942) | 2025-03-14 | Arnd Bergmann | pmdomain: thead: fix TH1520_AON_PROTOCOL dependency |
| [636fe297](https://github.com/RVCK-Project/rvck/commit/636fe2975dcba2c4f4dfd5ae6ebb42621a8d229a) | 2025-03-11 | Michal Wilczynski | pmdomain: thead: Add power-domain driver for TH1520 |
| [e40eed8b](https://github.com/RVCK-Project/rvck/commit/e40eed8ba5c9dc27fbfa75cd31d0dea112c3e455) | 2025-03-11 | Michal Wilczynski | firmware: thead: Add AON firmware protocol driver |
| [d8776ea6](https://github.com/RVCK-Project/rvck/commit/d8776ea6c01850c970c658583849d03c1ce3a4e2) | 2026-03-11 | ZhenXing Zhu | Revert "regdump:add regdump support for lpi4a and light-a && rename some dts nam... |
| [5298d117](https://github.com/RVCK-Project/rvck/commit/5298d11702a105644fa89ba6fd037b9f39058645) | 2026-03-11 | ZhenXing Zhu | Revert "drivers/soc/event: Add THEAD TH1520 event driver" |
| [c1f17a98](https://github.com/RVCK-Project/rvck/commit/c1f17a9816c6b2d55547ee0feff309eb3d07c73e) | 2026-03-11 | ZhenXing Zhu | Revert "add c906 audio support" |
| [9f19ba4f](https://github.com/RVCK-Project/rvck/commit/9f19ba4f1105fe5aac6c996b6ec831f9f9faed4d) | 2026-03-11 | ZhenXing Zhu | Revert "drivers: regulator: add th1520 AON virtual regulator control support." |
| [fad7b6ed](https://github.com/RVCK-Project/rvck/commit/fad7b6edaec7ba93992b62dca4f7e0d1ace9d137) | 2026-03-10 | ZhenXing Zhu | Revert "drivers/watchdog: Add THEAD TH1520 pmic watchdog driver" |
| [8254e00f](https://github.com/RVCK-Project/rvck/commit/8254e00fc9f83c639b3d18067625b21d1053b23e) | 2026-03-10 | ZhenXing Zhu | Revert "firmware: thead: c910_aon: add th1520 Aon protocol driver" |
| [663c0d70](https://github.com/RVCK-Project/rvck/commit/663c0d70a3e4be96cfdeb37595ab5b59ff1a25ae) | 2026-03-10 | ZhenXing Zhu | Revert "drivers: cpufreq: add cpufreq driver." |
| [13ba43db](https://github.com/RVCK-Project/rvck/commit/13ba43db2717dd74435c7af5c7f2bf34176416a1) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: to modify rvbook dts" |
| [96960edd](https://github.com/RVCK-Project/rvck/commit/96960edd2b6dba11fcdd830f6ab0de134f3f1e62) | 2026-03-10 | ZhenXing Zhu | Revert "audio: th1520: add soundcard dts node of th1520-a-val board" |
| [3c016017](https://github.com/RVCK-Project/rvck/commit/3c016017f974b736652b68e5117b7210f01a2984) | 2026-03-10 | ZhenXing Zhu | Revert "dts:th1520-a: add th1520-a-val.dts and th1520-a-val-sec.dts" |
| [120d3e33](https://github.com/RVCK-Project/rvck/commit/120d3e338bf0c3a491e74633964f18913f0be13b) | 2026-03-10 | ZhenXing Zhu | Revert "drivers: pmdomain: support th1520 Power domain control." |
| [98e08ac6](https://github.com/RVCK-Project/rvck/commit/98e08ac6dcce435ee16c163226c19cccb0975ab8) | 2026-03-10 | ZhenXing Zhu | Revert "dts: add GPU device node" |
| [b4e7a59b](https://github.com/RVCK-Project/rvck/commit/b4e7a59bfa6ba324bbb60d4f469aff2fcba12908) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add cpu thermal node and device thermal node" |
| [90c6a1bf](https://github.com/RVCK-Project/rvck/commit/90c6a1bf8bff24fcdbbe4971f65f198e47e3421c) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add npu device node" |
| [570db731](https://github.com/RVCK-Project/rvck/commit/570db7318bac7c21783ead718ec23794da124da6) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: to add npu device node" |
| [c5b9f5bb](https://github.com/RVCK-Project/rvck/commit/c5b9f5bb309a46bd6cc7a1397273d73e3d675a7b) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add th1520-a-val-crash.dts and th1520-lpi4a-product-crash.d... |
| [ee3d8e62](https://github.com/RVCK-Project/rvck/commit/ee3d8e62196aea77255810938dca0e8f61848068) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add cpu thermal node and device thermal node" |
| [fe1520eb](https://github.com/RVCK-Project/rvck/commit/fe1520eb5af9f85d345933d2c732a90f056c69fa) | 2026-03-10 | ZhenXing Zhu | Revert "dtb:lipi:enable VI module config" |
| [9a57af18](https://github.com/RVCK-Project/rvck/commit/9a57af1804bf58cb53ff187545980c239a114e47) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add vdec venc and video mem device node" |
| [6a3c9a6f](https://github.com/RVCK-Project/rvck/commit/6a3c9a6f586185953e4867f4fbc37045002ca286) | 2026-03-10 | ZhenXing Zhu | Revert "chore: use xuantie instead of thead" |
| [cfd5ec92](https://github.com/RVCK-Project/rvck/commit/cfd5ec92eac8aa16b4e2ad4db2a146ce1b90d12a) | 2023-09-21 | Yu Chien Peter Lin | riscv: Introduce NAPOT field to PTDUMP |
| [1fd210c4](https://github.com/RVCK-Project/rvck/commit/1fd210c4e8ebb7e1570cfc33057291f7bd27d1f9) | 2023-09-21 | Yu Chien Peter Lin | riscv: Introduce PBMT field to PTDUMP |
| [a69933ce](https://github.com/RVCK-Project/rvck/commit/a69933ce825217de40783212aad9c91e465daa2f) | 2023-09-21 | Yu Chien Peter Lin | riscv: Improve PTDUMP to show RSW with non-zero value |
| [ad1d93ff](https://github.com/RVCK-Project/rvck/commit/ad1d93ff68a4995661b7b80573886dd635a41a0e) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add commandline option for SBI PMU test |
| [70da6bc0](https://github.com/RVCK-Project/rvck/commit/70da6bc048a68ed276e962640e8622250033e3a5) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add a test for counter overflow |
| [b8f98dea](https://github.com/RVCK-Project/rvck/commit/b8f98deae533b0765da2fcc196b1b8b2558dd4dd) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add a test for PMU snapshot functionality |
| [55232ea3](https://github.com/RVCK-Project/rvck/commit/55232ea315faef24af8ef124982af471d103c441) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add SBI PMU selftest |
| [35b99727](https://github.com/RVCK-Project/rvck/commit/35b99727756696599780b4a9b2502617e17f4bb7) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add SBI PMU extension definitions |
| [f0e268ca](https://github.com/RVCK-Project/rvck/commit/f0e268cafb40ca0a6f48a6da2f968f65df90ffe9) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add Sscofpmf to get-reg-list test |
| [5ce5c7cc](https://github.com/RVCK-Project/rvck/commit/5ce5c7cce6b39ace4a4e167784a55ac2bb032fbd) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Add helper functions for extension checks |
| [891788a1](https://github.com/RVCK-Project/rvck/commit/891788a1f31a74656b7404546e208dfb58323bfe) | 2024-04-20 | Atish Patra | KVM: riscv: selftests: Move sbi definitions to its own header file |
| [588b2fda](https://github.com/RVCK-Project/rvck/commit/588b2fdaf5d82aec553d3b682a0fd4462b6f128a) | 2024-01-22 | Haibo Xu | KVM: riscv: selftests: Add sstc timer test |
| [2068a4e8](https://github.com/RVCK-Project/rvck/commit/2068a4e8b027a26d08399bf3fb4a18f5b2ce0065) | 2024-01-22 | Haibo Xu | KVM: riscv: selftests: Change vcpu_has_ext to a common function |
| [377bd016](https://github.com/RVCK-Project/rvck/commit/377bd0167b77a81819cc50bc34a11a26f8137909) | 2024-01-22 | Haibo Xu | KVM: riscv: selftests: Add guest helper to get vcpu id |
| [a43adb5b](https://github.com/RVCK-Project/rvck/commit/a43adb5bbd70cffdc829913c9586270f33f1860d) | 2024-01-22 | Haibo Xu | KVM: riscv: selftests: Add exception handling support |
| [40bef847](https://github.com/RVCK-Project/rvck/commit/40bef847f81295b5487ea4009e7aa36f32abace2) | 2024-01-22 | Haibo Xu | KVM: arm64: selftests: Split arch_timer test code |
| [c9a60f15](https://github.com/RVCK-Project/rvck/commit/c9a60f15fc558526205cb962acf3d69c41d08706) | 2024-01-22 | Paolo Bonzini | selftests/kvm: Fix issues with $(SPLIT_TESTS) |
| [db448c6c](https://github.com/RVCK-Project/rvck/commit/db448c6c72d9b5aefed4eebdf804247eecc157ba) | 2024-04-20 | Atish Patra | RISC-V: KVM: Improve firmware counter read function |
| [55b9f75a](https://github.com/RVCK-Project/rvck/commit/55b9f75a773e3ecaff5216935b52af23a244cf68) | 2024-04-20 | Atish Patra | RISC-V: KVM: Support 64 bit firmware counters on RV32 |
| [49d59957](https://github.com/RVCK-Project/rvck/commit/49d599575b95455d5012f2cd28c6fb5281083df7) | 2024-04-20 | Atish Patra | RISC-V: KVM: Add perf sampling support for guests |
| [563eed61](https://github.com/RVCK-Project/rvck/commit/563eed610633e238ff6b319fd109dd3b56fb61ef) | 2024-04-20 | Atish Patra | RISC-V: KVM: Implement SBI PMU Snapshot feature |
| [b38537a8](https://github.com/RVCK-Project/rvck/commit/b38537a8df7f5e563b72f0ab8ef65426e566051c) | 2024-04-20 | Atish Patra | RISC-V: KVM: No need to exit to the user space if perf event failed |
| [8ae0fa22](https://github.com/RVCK-Project/rvck/commit/8ae0fa2235b94e69a55746337e18ea863f27bb63) | 2024-04-20 | Atish Patra | RISC-V: KVM: No need to update the counter value during reset |
| [3f065af9](https://github.com/RVCK-Project/rvck/commit/3f065af96ed51bcc0770cc400d960936558e8ec9) | 2024-04-20 | Atish Patra | drivers/perf: riscv: Implement SBI PMU snapshot function |
| [0c75e50f](https://github.com/RVCK-Project/rvck/commit/0c75e50f2251343edb2f5ceb517236b955d113a1) | 2024-04-20 | Atish Patra | drivers/perf: riscv: Fix counter mask iteration for RV32 |
| [ee6faed1](https://github.com/RVCK-Project/rvck/commit/ee6faed10ff1cf35f1efdbac487291246f2ddc1a) | 2024-04-20 | Atish Patra | RISC-V: Use the minor version mask while computing sbi version |
| [eb7e8bbc](https://github.com/RVCK-Project/rvck/commit/eb7e8bbc72053b3c428dbd2385a48ce5d9a2e30e) | 2024-04-20 | Atish Patra | RISC-V: KVM: Rename the SBI_STA_SHMEM_DISABLE to a generic name |
| [1dea6c99](https://github.com/RVCK-Project/rvck/commit/1dea6c995dbc86968c51bba6f8085eb6940cb1bd) | 2024-04-20 | Atish Patra | RISC-V: Add SBI PMU snapshot definitions |
| [ebd5a8ae](https://github.com/RVCK-Project/rvck/commit/ebd5a8aeccfad39e1d35511bd5bc0e5828cf1b56) | 2024-04-20 | Atish Patra | drivers/perf: riscv: Use BIT macro for shifting operations |
| [b150e995](https://github.com/RVCK-Project/rvck/commit/b150e995835ccd0007c361da6f19d8f23908619e) | 2024-04-20 | Atish Patra | drivers/perf: riscv: Read upper bits of a firmware counter |
| [d841b53e](https://github.com/RVCK-Project/rvck/commit/d841b53e64e61dee9053145239d5914199771fa9) | 2024-04-20 | Atish Patra | RISC-V: Add FIRMWARE_READ_HI definition |
| [e4d273c8](https://github.com/RVCK-Project/rvck/commit/e4d273c802df21a62c969ab7f67c42db758eec2e) | 2024-04-20 | Atish Patra | RISC-V: Fix the typo in Scountovf CSR name |
| [a29ea96c](https://github.com/RVCK-Project/rvck/commit/a29ea96ce45de5b5e35c46c6d4bbf1eb9aa896c3) | 2023-12-20 | Andrew Jones | RISC-V: KVM: selftests: Add get-reg-list test for STA registers |
| [7c145869](https://github.com/RVCK-Project/rvck/commit/7c1458695dc3a83f963ceaeff679827e84fd6207) | 2023-12-20 | Andrew Jones | RISC-V: KVM: selftests: Add steal_time test support |
| [cae81950](https://github.com/RVCK-Project/rvck/commit/cae81950a2b80b148e489f5eb6c4e56164a3a2e5) | 2023-12-20 | Andrew Jones | RISC-V: KVM: selftests: Add guest_sbi_probe_extension |
| [0ba9e45b](https://github.com/RVCK-Project/rvck/commit/0ba9e45b7d79d0a71874387c17435cdeaf62f597) | 2023-12-20 | Andrew Jones | RISC-V: KVM: selftests: Move sbi_ecall to processor.c |
| [c6dc39ec](https://github.com/RVCK-Project/rvck/commit/c6dc39ecdcbfaa26d9bbd1b79b9b4ce08e0967e7) | 2023-12-20 | Andrew Jones | RISC-V: KVM: Implement SBI STA extension |
| [907e8886](https://github.com/RVCK-Project/rvck/commit/907e88862cc35d090d3e936f6cd22d38b17510bd) | 2023-12-20 | Andrew Jones | RISC-V: KVM: Add support for SBI STA registers |
| [e0bbf4c5](https://github.com/RVCK-Project/rvck/commit/e0bbf4c5a7d1af9509a6b2aff3fb7027a1d6ce82) | 2023-12-20 | Andrew Jones | RISC-V: KVM: Add support for SBI extension registers |
| [c9dc3bd2](https://github.com/RVCK-Project/rvck/commit/c9dc3bd2581a8ea42b91fb9bf6079a3d0f17d261) | 2023-12-20 | Andrew Jones | RISC-V: KVM: Add SBI STA info to vcpu_arch |
| [6a046d90](https://github.com/RVCK-Project/rvck/commit/6a046d90c73a7f79b62a8132ad15c2144e55d307) | 2023-12-20 | Andrew Jones | RISC-V: KVM: Add steal-update vcpu request |
| [94d9492b](https://github.com/RVCK-Project/rvck/commit/94d9492bb6993a4982908f0e4804ffb16492eb3d) | 2023-12-20 | Andrew Jones | RISC-V: KVM: Add SBI STA extension skeleton |
| [c4c858ba](https://github.com/RVCK-Project/rvck/commit/c4c858ba93dd0db85960f020009e22d02c210d26) | 2023-12-20 | Andrew Jones | RISC-V: paravirt: Implement steal-time support |
| [79a54f4a](https://github.com/RVCK-Project/rvck/commit/79a54f4ac81eec9020c5f584260b0f89ce385af9) | 2023-12-20 | Andrew Jones | RISC-V: Add SBI STA extension definitions |
| [374c8bf3](https://github.com/RVCK-Project/rvck/commit/374c8bf32b4da06f53c8862631f87186d48709d7) | 2023-12-20 | Andrew Jones | RISC-V: paravirt: Add skeleton for pv-time support |
| [fd45228f](https://github.com/RVCK-Project/rvck/commit/fd45228fb0a365ada6642671435d13bfb0bd4afd) | 2023-12-13 | Andrew Jones | KVM: riscv: selftests: Add RISCV_SBI_EXT_REG |
| [be470cfb](https://github.com/RVCK-Project/rvck/commit/be470cfba6caa4fb5e549f0ec273b1b56b92b3f8) | 2023-12-13 | Andrew Jones | RISC-V: KVM: Make SBI uapi consistent with ISA uapi |
| [88f01730](https://github.com/RVCK-Project/rvck/commit/88f01730fef08510bfdb717a1706fb1e96245cb0) | 2023-11-28 | Anup Patel | KVM: riscv: selftests: Generate ISA extension reg_list using macros |
| [809f65d8](https://github.com/RVCK-Project/rvck/commit/809f65d8da4738864ee7dfe44165fc9bdc880c07) | 2023-10-19 | Thomas Huth | KVM: selftests: Use TAP in the steal_time test |
| [e499d838](https://github.com/RVCK-Project/rvck/commit/e499d838d20f8e28e494feedc5e58a53e365defb) | 2023-09-20 | Andrew Jones | KVM: riscv: selftests: get-reg-list print_reg should never fail |
| [3e8d0e67](https://github.com/RVCK-Project/rvck/commit/3e8d0e679fd928676ab7bb7802f72a6d93ffeef4) | 2023-08-17 | Andrew Jones | KVM: selftests: Add array order helpers to riscv get-reg-list |
| [95be4472](https://github.com/RVCK-Project/rvck/commit/95be44726e6db4e316f71693d2eae42711c34ee0) | 2024-01-22 | Haibo Xu | KVM: riscv: selftests: Switch to use macro from csr.h |
| [8e663349](https://github.com/RVCK-Project/rvck/commit/8e663349ac6e067c8021783dec525fb72d637d89) | 2024-01-22 | Haibo Xu | tools: riscv: Add header file vdso/processor.h |
| [0c27522b](https://github.com/RVCK-Project/rvck/commit/0c27522b306dbfa1c0e1fc3eac543661b65852d4) | 2024-01-22 | Haibo Xu | tools: riscv: Add header file csr.h |
| [f4e9f973](https://github.com/RVCK-Project/rvck/commit/f4e9f97308c7c4a03aae610c3bb15f4ef289ad5b) | 2024-11-08 | Charlie Jenkins | riscv: Fix default misaligned access trap |
| [f1b928a4](https://github.com/RVCK-Project/rvck/commit/f1b928a406ff48aa3d459b1ff7cf1e81db1b5e26) | 2025-12-06 | Eric Biggers | lib/crypto: riscv: Depend on RISCV_EFFICIENT_VECTOR_UNALIGNED_ACCESS |
| [fb66e8d1](https://github.com/RVCK-Project/rvck/commit/fb66e8d15e7da93fb38f2761d299a80054dd7c9f) | 2025-03-04 | Andrew Jones | Documentation/kernel-parameters: Add riscv unaligned speed parameters |
| [a7982e94](https://github.com/RVCK-Project/rvck/commit/a7982e9447a0f419da19d1a6b12e329a01cbfa98) | 2025-03-04 | Andrew Jones | riscv: Add parameter for skipping access speed tests |
| [1344dfe9](https://github.com/RVCK-Project/rvck/commit/1344dfe9185fc052c5a595804fff923e7d0c7eff) | 2025-03-04 | Andrew Jones | riscv: Fix set up of vector cpu hotplug callback |
| [58957838](https://github.com/RVCK-Project/rvck/commit/589578386cbda92a7d373e912faa050c064b4c4b) | 2025-03-04 | Andrew Jones | riscv: Fix set up of cpu hotplug callbacks |
| [751be7c0](https://github.com/RVCK-Project/rvck/commit/751be7c0b58873667507612f17d0594134dc5b64) | 2025-03-04 | Andrew Jones | riscv: Change check_unaligned_access_speed_all_cpus to void |
| [aff7b549](https://github.com/RVCK-Project/rvck/commit/aff7b549354777265d7c5c91af71e589c004fdd0) | 2025-03-04 | Andrew Jones | riscv: Fix check_unaligned_access_all_cpus |
| [9844c618](https://github.com/RVCK-Project/rvck/commit/9844c618187e29e3c593ac6398a8a28ef8c041cf) | 2025-03-04 | Andrew Jones | riscv: Fix riscv_online_cpu_vec |
| [edc59fce](https://github.com/RVCK-Project/rvck/commit/edc59fcec4a614bcc1e895a1d62d8436cc165879) | 2025-03-04 | Andrew Jones | riscv: Annotate unaligned access init functions |
| [a13e98b0](https://github.com/RVCK-Project/rvck/commit/a13e98b090ad0b803222aef9959f43268c105d4a) | 2024-10-17 | Jesse Taube | RISC-V: hwprobe: Document unaligned vector perf key |
| [7f2c8f07](https://github.com/RVCK-Project/rvck/commit/7f2c8f07395732f58ef02488ab0f71cc17e07e09) | 2024-10-17 | Jesse Taube | RISC-V: Report vector unaligned access speed hwprobe |
| [096dc32f](https://github.com/RVCK-Project/rvck/commit/096dc32fa7c2b2865229c744128883fc4400413f) | 2024-10-17 | Jesse Taube | RISC-V: Detect unaligned vector accesses supported |
| [46bac190](https://github.com/RVCK-Project/rvck/commit/46bac1904dfd5636e90328f67129ca529e936ad3) | 2024-10-17 | Jesse Taube | RISC-V: Replace RISCV_MISALIGNED with RISCV_SCALAR_MISALIGNED |
| [c4f0c400](https://github.com/RVCK-Project/rvck/commit/c4f0c400d42c6a867b694beed76af5a76b2e59de) | 2024-10-17 | Jesse Taube | RISC-V: Scalar unaligned access emulated on hotplug CPUs |
| [5153997f](https://github.com/RVCK-Project/rvck/commit/5153997f1d0cd052ab75671d820449ef13ec7adc) | 2024-10-17 | Jesse Taube | RISC-V: Check scalar unaligned access on all CPUs |
| [06c27bb5](https://github.com/RVCK-Project/rvck/commit/06c27bb5f6d3950a39ba3725c8c7982c6fc1b800) | 2024-08-14 | Samuel Holland | riscv: misaligned: Restrict user access to kernel memory |
| [2de90f00](https://github.com/RVCK-Project/rvck/commit/2de90f007b82e517d72ab2efd43cc1854109cce4) | 2024-08-09 | Evan Green | RISC-V: hwprobe: Add SCALAR to misaligned perf defines |
| [276d67ea](https://github.com/RVCK-Project/rvck/commit/276d67eae4b88c4729e09bcddc2a8886424b47a9) | 2024-08-09 | Evan Green | RISC-V: hwprobe: Add MISALIGNED_PERF key |
| [f19ab1a2](https://github.com/RVCK-Project/rvck/commit/f19ab1a2d2d431fa2903453abd3a283c0a56bfd1) | 2024-03-17 | Xingyou Chen | riscv: typo in comment for get_f64_reg |
| [cb3f9f49](https://github.com/RVCK-Project/rvck/commit/cb3f9f498108ea720071c54359a56576c43cd2d1) | 2024-03-08 | Charlie Jenkins | riscv: Set unaligned access speed at compile time |
| [c3b14694](https://github.com/RVCK-Project/rvck/commit/c3b1469464b77dbdb376901b96b222eb47b4f5a3) | 2024-03-08 | Charlie Jenkins | riscv: Decouple emulated unaligned accesses from access speed |
| [801b4f8b](https://github.com/RVCK-Project/rvck/commit/801b4f8b62dbe676f0ad5b83e885754b32da3d5a) | 2024-03-08 | Charlie Jenkins | riscv: Only check online cpus for emulated accesses |
| [35a04067](https://github.com/RVCK-Project/rvck/commit/35a040679bd948a19252d24e9c74232a4bad4d5e) | 2024-03-08 | Charlie Jenkins | riscv: lib: Introduce has_fast_unaligned_access() |
| [4814bdcb](https://github.com/RVCK-Project/rvck/commit/4814bdcb9ab5097e30f5eeb8c1e963eba85454f7) | 2024-02-12 | Eric Biggers | crypto: riscv - add vector crypto accelerated AES-CBC-CTS |
| [f7f7388e](https://github.com/RVCK-Project/rvck/commit/f7f7388e1e698a4d1a2a2f5018df8ebff461b66b) | 2024-02-06 | Clément Léger | riscv: misaligned: remove CONFIG_RISCV_M_MODE specific code |
| [298ee403](https://github.com/RVCK-Project/rvck/commit/298ee403f3c062496d81759432625abe586a32a4) | 2024-01-08 | Charlie Jenkins | kunit: Add tests for csum_ipv6_magic and ip_fast_csum |
| [13a04389](https://github.com/RVCK-Project/rvck/commit/13a0438963b4a835e821a071ff19482f899c6673) | 2024-01-08 | Charlie Jenkins | riscv: Add checksum library |
| [563d0db0](https://github.com/RVCK-Project/rvck/commit/563d0db083bcba4e0c81c8241b1bbea742e78519) | 2024-01-08 | Charlie Jenkins | riscv: Add checksum header |
| [1d3e9e16](https://github.com/RVCK-Project/rvck/commit/1d3e9e16c6c0965580ef1890b020b46d82efe234) | 2024-01-08 | Charlie Jenkins | riscv: Add static key for misaligned accesses |
| [9a7c8669](https://github.com/RVCK-Project/rvck/commit/9a7c86690e28b63c4d1c7a39da951016642b2682) | 2024-01-08 | Charlie Jenkins | asm-generic: Improve csum_fold |
| [0f15f7c5](https://github.com/RVCK-Project/rvck/commit/0f15f7c565e9d240d639b38c907a9d08793babd0) | 2023-12-25 | Jisheng Zhang | riscv: select DCACHE_WORD_ACCESS for efficient unaligned access HW |
| [de3fecfe](https://github.com/RVCK-Project/rvck/commit/de3fecfe745bfe12148646386f7926802bd3733b) | 2023-12-25 | Jisheng Zhang | riscv: introduce RISCV_EFFICIENT_UNALIGNED_ACCESS |
| [cfe4a8ea](https://github.com/RVCK-Project/rvck/commit/cfe4a8eae520d7f8f10a6d98c505a12e6594ad50) | 2023-11-23 | Ben Dooks | riscv; fix __user annotation in save_v_state() |
| [680200b3](https://github.com/RVCK-Project/rvck/commit/680200b3c9a11e6d198d2adf5746a78109cd0c2b) | 2023-11-23 | Ben Dooks | riscv: fix __user annotation in traps_misaligned.c |
| [66be17de](https://github.com/RVCK-Project/rvck/commit/66be17dec2f35300a870fe6e84af5e92aab30fa0) | 2023-11-06 | Evan Green | RISC-V: Show accurate per-hart isa in /proc/cpuinfo |
| [2250e509](https://github.com/RVCK-Project/rvck/commit/2250e509b913702dcdf0cf8fa2f1db901c94867d) | 2026-02-02 | Chen Pei | Revert "riscv:uprobe: fix flush_icache to ensure that instructions are refreshed... |
| [6fd8b07d](https://github.com/RVCK-Project/rvck/commit/6fd8b07dd451ce5cbeecc46a07ed0d30b19c9990) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated SM4 |
| [e71fefdc](https://github.com/RVCK-Project/rvck/commit/e71fefdc49e0efa59486e203dc9aba37a5d47c54) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated SM3 |
| [3accb695](https://github.com/RVCK-Project/rvck/commit/3accb69568e23eed4e95d483aa340214af3561fc) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated SHA-{512,384} |
| [35179420](https://github.com/RVCK-Project/rvck/commit/351794202443e14fb062acf6ffa842bd979958a2) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated SHA-{256,224} |
| [829267e9](https://github.com/RVCK-Project/rvck/commit/829267e9d825f943442988462782cd2967d709da) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated GHASH |
| [754a7e98](https://github.com/RVCK-Project/rvck/commit/754a7e9899ef7c2e19a7f941edc43830fcaf6b16) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated ChaCha20 |
| [0c7f75e6](https://github.com/RVCK-Project/rvck/commit/0c7f75e67e6bb786360bfa52c1994360b52667f3) | 2024-01-21 | Jerry Shih | crypto: riscv - add vector crypto accelerated AES-{ECB,CBC,CTR,XTS} |
---

**共 484 条提交，显示 201-400**

[1](阿里达摩院.md) **[2]** [3](阿里达摩院_page3.md)

[显示全部](阿里达摩院_all.md) | [纯文本视图](阿里达摩院_commits.txt)
## 🔙 返回

[← 返回统计主页](../index.md)

---

*本页面最后更新于 2026-11-30 15:36:22*
*数据来源: 主分支 rvck-6.6@4f5e8817*
