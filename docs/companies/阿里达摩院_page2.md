# 阿里达摩院 贡献详情

<div style="background-color: #F4433620; padding: 15px; border-radius: 8px; border-left: 5px solid #F44336;">
<p><strong>📊 统计信息</strong></p>
<ul>
<li><strong>贡献提交数</strong>: 302</li>
<li><strong>统计时间</strong>: 2026-12-02 22:46:59</li>
<li><strong>主分支</strong>: rvck-6.6</li>
<li><strong>起始标签</strong>: 最近1000个提交</li>
</ul>
</div>

## 📧 识别规则

- **邮箱后缀**: @linux.alibaba.com

## 📋 提交列表

| 提交哈希 | 日期 | 原始作者 | 标题 |
|----------|------|----------|------|
| [579c7c2f](https://github.com/RVCK-Project/rvck/commit/579c7c2fa942035cda3d5458f7c2fc74f96cdfe4) | 2026-04-04 | Zong Li | riscv: cfi: clear CFI lock status in start_thread() |
| [c2aeaa9b](https://github.com/RVCK-Project/rvck/commit/c2aeaa9bab35f4462b263e16188858739faa4f03) | 2026-04-04 | Paul Walmsley | riscv: ptrace: cfi: expand "SS" references to "shadow stack" in uapi headers |
| [0476f614](https://github.com/RVCK-Project/rvck/commit/0476f6146bc70283ac11350d6bcf6d45bdce093e) | 2026-04-04 | Paul Walmsley | prctl: rename branch landing pad implementation functions to be more explicit |
| [d16507bb](https://github.com/RVCK-Project/rvck/commit/d16507bb2cf6c31d632c59df69c8a7ed89e1cb21) | 2026-04-04 | Paul Walmsley | riscv: ptrace: expand "LP" references to "branch landing pads" in uapi headers |
| [592c4c9d](https://github.com/RVCK-Project/rvck/commit/592c4c9d61873d5c0971e813533bfccbf2862cc5) | 2026-04-04 | Paul Walmsley | riscv: ptrace: cfi: fix "PRACE" typo in uapi header |
| [66187136](https://github.com/RVCK-Project/rvck/commit/661871366276e5d132b91f166792e71f2e306aeb) | 2026-04-02 | Paul Walmsley | riscv: use _BITUL macro rather than BIT() in ptrace uapi and kselftests |
| [693a7a01](https://github.com/RVCK-Project/rvck/commit/693a7a01d00ff7dba725ed7898277373b4b7a2e9) | 2026-01-25 | Deepak Gupta | kselftest/riscv: add kselftest for user mode CFI |
| [4f04aeb8](https://github.com/RVCK-Project/rvck/commit/4f04aeb8d9373c09d398ad7d231b4504ebe3641a) | 2026-01-25 | Deepak Gupta | riscv: add documentation for shadow stack |
| [e4320149](https://github.com/RVCK-Project/rvck/commit/e4320149e4d4cbe3d852c471d242663b66c1ef73) | 2026-01-25 | Deepak Gupta | riscv: add documentation for landing pad / indirect branch tracking |
| [a22a9616](https://github.com/RVCK-Project/rvck/commit/a22a961696b4b1f02f3fa8792a77b50f28dc2432) | 2026-01-25 | Deepak Gupta | riscv: create a Kconfig fragment for shadow stack and landing pad support |
| [c717e4bb](https://github.com/RVCK-Project/rvck/commit/c717e4bbe0bf65c9bbed88e2614357fbec1d9517) | 2026-01-25 | Deepak Gupta | arch/riscv: add dual vdso creation logic and select vdso based on hw |
| [9ea9ddc9](https://github.com/RVCK-Project/rvck/commit/9ea9ddc9d13d280b2759596cea548eaa6c7369cf) | 2026-01-25 | Jim Shu | arch/riscv: compile vdso with landing pad and shadow stack note |
| [540cbe2b](https://github.com/RVCK-Project/rvck/commit/540cbe2bc133f8b543da6022a7e58380b2c20919) | 2024-10-16 | Alexandre Ghiti | riscv: Check that vdso does not contain any dynamic relocations |
| [ccc39ebf](https://github.com/RVCK-Project/rvck/commit/ccc39ebff7465f1273daa0094a294f71458a6fc6) | 2026-01-25 | Deepak Gupta | riscv: enable kernel access to shadow stack memory via the FWFT SBI call |
| [d1132ffd](https://github.com/RVCK-Project/rvck/commit/d1132ffd23040cf818cd2b1c0f996cc48acebce7) | 2026-01-25 | Deepak Gupta | riscv: add kernel command line option to opt out of user CFI |
| [4dc5060d](https://github.com/RVCK-Project/rvck/commit/4dc5060d1221693f8c7d933421f79db68d1f5f59) | 2026-01-25 | Deepak Gupta | riscv/hwprobe: add zicfilp / zicfiss enumeration in hwprobe |
| [5bd6e453](https://github.com/RVCK-Project/rvck/commit/5bd6e45341d705be45e15936a045cca0e6416d80) | 2026-01-25 | Paul Walmsley | riscv: hwprobe: add support for RISCV_HWPROBE_KEY_IMA_EXT_1 |
| [e4afbeca](https://github.com/RVCK-Project/rvck/commit/e4afbeca64395f77919dc1aa2a576284ada31e53) | 2026-01-25 | Deepak Gupta | riscv/ptrace: expose riscv CFI status and state via ptrace and in core files |
| [04a59e1c](https://github.com/RVCK-Project/rvck/commit/04a59e1c8cfe67afe34dda69067f2bda08993160) | 2026-01-25 | Deepak Gupta | riscv/kernel: update __show_regs() to print shadow stack register |
| [7d49832d](https://github.com/RVCK-Project/rvck/commit/7d49832d0880ce22cfac1e4e68aa02a657719220) | 2026-01-25 | Deepak Gupta | riscv/signal: save and restore the shadow stack on a signal |
| [a08ff4f0](https://github.com/RVCK-Project/rvck/commit/a08ff4f05a81b84eaee5618cbd408f80e65b5871) | 2026-01-25 | Deepak Gupta | riscv/traps: Introduce software check exception and uprobe handling |
| [ecde40bc](https://github.com/RVCK-Project/rvck/commit/ecde40bcce938352d54837ddb06dff953f85dbfa) | 2026-01-25 | Deepak Gupta | riscv: Implement indirect branch tracking prctls |
| [a439d0fa](https://github.com/RVCK-Project/rvck/commit/a439d0fac8075c4de46503f726d3060d97d5f629) | 2026-01-25 | Deepak Gupta | prctl: add arch-agnostic prctl()s for indirect branch tracking |
| [466adc32](https://github.com/RVCK-Project/rvck/commit/466adc322d6c6ef6808704c23f0761103f8e3b80) | 2024-10-01 | Mark Brown | mman: Add map_shadow_stack() flags |
| [a9648e96](https://github.com/RVCK-Project/rvck/commit/a9648e96579578587f9ac4b540324efd78f059b0) | 2024-10-01 | Mark Brown | prctl: arch-agnostic prctl for shadow stack |
| [21dbcfbb](https://github.com/RVCK-Project/rvck/commit/21dbcfbb885ff15f118fb75c589f8a0b522e5838) | 2026-01-25 | Deepak Gupta | riscv: Implement arch-agnostic shadow stack prctls |
| [9980b2b4](https://github.com/RVCK-Project/rvck/commit/9980b2b416165983387230530435898880e76896) | 2026-01-25 | Deepak Gupta | riscv/shstk: If needed allocate a new shadow stack on clone |
| [28b39063](https://github.com/RVCK-Project/rvck/commit/28b39063572686a70f23ec84d2269eab34c9bd28) | 2026-01-25 | Deepak Gupta | riscv/mm: Implement map_shadow_stack() syscall |
| [87bc8fc0](https://github.com/RVCK-Project/rvck/commit/87bc8fc06f74a4a7590493fe973907f7fab37695) | 2026-01-25 | Deepak Gupta | riscv/mm: update write protect to work on shadow stacks |
| [2bdb9bd8](https://github.com/RVCK-Project/rvck/commit/2bdb9bd876aead62e43eac00854ce05a8959dc24) | 2026-01-25 | Deepak Gupta | riscv/mm: teach pte_mkwrite to manufacture shadow stack PTEs |
| [99bd4ef4](https://github.com/RVCK-Project/rvck/commit/99bd4ef462c7c766856505ca5ac8659f2520a6f0) | 2026-01-25 | Deepak Gupta | riscv/mm: manufacture shadow stack ptes |
| [7ff10c9c](https://github.com/RVCK-Project/rvck/commit/7ff10c9c0e7e54160415c9b8df5e14524879517d) | 2026-01-25 | Deepak Gupta | riscv/mm: ensure PROT_WRITE leads to VM_READ \| VM_WRITE |
| [39144b46](https://github.com/RVCK-Project/rvck/commit/39144b4607b8c90e886839d7441a7dc8dd69c588) | 2026-01-25 | Deepak Gupta | riscv: Add usercfi state for task and save/restore of CSR_SSP on trap entry/exit |
| [e56eb756](https://github.com/RVCK-Project/rvck/commit/e56eb7565a02d1eff8888933404fe7542c143069) | 2026-01-25 | Deepak Gupta | riscv: add Zicfiss / Zicfilp extension CSR and bit definitions |
| [d884b18d](https://github.com/RVCK-Project/rvck/commit/d884b18dfa93e9378c9edd7fee121af3ff9eacc6) | 2026-01-25 | Deepak Gupta | riscv: zicfiss / zicfilp enumeration |
| [75c790ab](https://github.com/RVCK-Project/rvck/commit/75c790abedf16a77c463586a67cc8b99995283d8) | 2026-01-25 | Deepak Gupta | dt-bindings: riscv: document zicfilp and zicfiss in extensions.yaml |
| [7e0bbf05](https://github.com/RVCK-Project/rvck/commit/7e0bbf058ffa31a691e77f13797cf4abcc30ff7a) | 2026-01-25 | Deepak Gupta | mm: add VM_SHADOW_STACK definition for riscv |
| [7c1c03a4](https://github.com/RVCK-Project/rvck/commit/7c1c03a4e3645fb3858870dc759c858dcb2a3f77) | 2024-04-27 | Masahiro Yamada | kbuild: use $(obj)/ instead of $(src)/ for common pattern rules |
| [69d9e2a0](https://github.com/RVCK-Project/rvck/commit/69d9e2a08da585e429456326d191030573006a5b) | 2024-03-13 | Vladimir Isaev | riscv: hwprobe: do not produce frtace relocation |
| [6bcb086c](https://github.com/RVCK-Project/rvck/commit/6bcb086cccc0fd2f22d83730da826354ada0a3c3) | 2025-03-20 | Charlie Jenkins | riscv: entry: Split ret_from_fork() into user and kernel |
| [4e3d9c34](https://github.com/RVCK-Project/rvck/commit/4e3d9c344a461b044161b9d40828d3b924fbfb62) | 2025-03-20 | Charlie Jenkins | riscv: entry: Convert ret_from_fork() to C |
| [fa327c03](https://github.com/RVCK-Project/rvck/commit/fa327c03c1916a90324a794225552f8f351ce9ba) | 2025-04-11 | Xi Ruoyao | RISC-V: vDSO: Wire up getrandom() vDSO implementation |
| [679061bf](https://github.com/RVCK-Project/rvck/commit/679061bf25afc03437cbec9b39458682c254e7cb) | 2024-08-22 | Christophe Leroy | random: vDSO: add missing c-getrandom-y in Makefile |
| [48149ed3](https://github.com/RVCK-Project/rvck/commit/48149ed3ccf93b1108e68fd578bf7aadf9c029ba) | 2025-11-12 | Andy Chiu | riscv: signal: abstract header saving for setup_sigcontext |
| [98a79578](https://github.com/RVCK-Project/rvck/commit/98a795788c6db408a7c127a88a0164601825fc4c) | 2023-09-14 | Sohil Mehta | arch: Reserve map_shadow_stack() syscall number for all architectures |
| [8f6a457c](https://github.com/RVCK-Project/rvck/commit/8f6a457c29549107370b964f8dd97174c39c6112) | 2026-06-04 | ZhenXing Zhu | soc: thead: adapt AON drivers to new th1520-aon protocol API |
| [9fc60aa9](https://github.com/RVCK-Project/rvck/commit/9fc60aa9ef2cddf64adee25df69bd2412afa34de) | 2026-06-04 | ZhenXing Zhu | drivers/soc/event: Add THEAD TH1520 event driver |
| [0985cb3e](https://github.com/RVCK-Project/rvck/commit/0985cb3e7c26d6c93b16a257280f8d952fbf50f5) | 2026-06-04 | ZhenXing Zhu | drivers/watchdog: Add THEAD TH1520 pmic watchdog driver |
| [115c9fd7](https://github.com/RVCK-Project/rvck/commit/115c9fd79f6a82d56aac5e1a49bc150b1ea0eb21) | 2026-06-03 | ZhenXing Zhu | riscv: dts: th1520: add watchdog nodes for reboot support |
| [5c36b54a](https://github.com/RVCK-Project/rvck/commit/5c36b54a882417f89781d652d6568db489e3e13b) | 2026-06-03 | ZhenXing Zhu | riscv: th1520: lpi4a: fix fan not spinning |
| [ca2cd947](https://github.com/RVCK-Project/rvck/commit/ca2cd94729536649aa0c499127e8fe093b6ba2c5) | 2026-06-03 | ZhenXing Zhu | riscv: defconfig: th1520: fix DWMAC config symbol for ethernet |
| [4adf4ef8](https://github.com/RVCK-Project/rvck/commit/4adf4ef85c957e810cd5459d998018816b3f6c45) | 2024-04-19 | Robin Murphy | dma-mapping: Simplify arch_setup_dma_ops() |
| [4fa63bcc](https://github.com/RVCK-Project/rvck/commit/4fa63bcc30ff8ec97c0d05d91c8bdb821a7f4f32) | 2024-04-19 | Robin Murphy | iommu/dma: Centralise iommu_setup_dma_ops() |
| [4503aed3](https://github.com/RVCK-Project/rvck/commit/4503aed3d89efa44464507504626dc7ae5195fa6) | 2024-04-19 | Robin Murphy | iommu/dma: Make limit checks self-contained |
| [385b028a](https://github.com/RVCK-Project/rvck/commit/385b028a50c516ea4f96c633ff03238d0c8fccb9) | 2024-04-19 | Robin Murphy | dma-mapping: Add helpers for dma_range_map bounds |
| [5bb7fc0f](https://github.com/RVCK-Project/rvck/commit/5bb7fc0f28058f8b8bb9470a118bfd9993a41452) | 2024-04-19 | Robin Murphy | ACPI/IORT: Handle memory address size limits as limits |
| [d8eb7e51](https://github.com/RVCK-Project/rvck/commit/d8eb7e51789eac46a2a8327dd6d82fc53683e5bf) | 2024-04-19 | Robin Murphy | OF: Simplify DMA range calculations |
| [402256be](https://github.com/RVCK-Project/rvck/commit/402256be25ba0dd1010028c3c2fa697714fadb0c) | 2024-04-19 | Robin Murphy | OF: Retire dma-ranges mask workaround |
| [b07cf009](https://github.com/RVCK-Project/rvck/commit/b07cf009b72a73dae0b823c42e11bf49119b027c) | 2024-01-22 | Haibo Xu | KVM: selftests: Add CONFIG_64BIT definition for the build |
| [84a68791](https://github.com/RVCK-Project/rvck/commit/84a6879176859a418815ec3b17b4528748ac0256) | 2024-06-03 | Andrew Jones | KVM: selftests: Fix RISC-V compilation |
| [937e6f15](https://github.com/RVCK-Project/rvck/commit/937e6f15b10df344c85a9549fc848dbdaa624130) | 2026-05-29 | ZhenXing Zhu | KVM: riscv: selftests: Move sbi definitions to its own header file |
| [27bdd5e8](https://github.com/RVCK-Project/rvck/commit/27bdd5e81787e60b63612d8713c1241379bbe551) | 2026-05-29 | ZhenXing Zhu | Revert "KVM: riscv: selftests: Move sbi definitions to its own header file" |
| [492ed818](https://github.com/RVCK-Project/rvck/commit/492ed8180955851934893ac84b447d30e5aab91f) | 2025-06-26 | Michal Wilczynski | riscv: dts: thead: th1520: Add GPU clkgen reset to AON node |
| [155f48a1](https://github.com/RVCK-Project/rvck/commit/155f48a1f9d8cbb848ef9060f6050b6993fe3913) | 2025-03-03 | Michal Wilczynski | reset: thead: Add TH1520 reset controller driver |
| [ff58558c](https://github.com/RVCK-Project/rvck/commit/ff58558c4746344d62d6acbf5b2de609a21a9627) | 2025-03-03 | Michal Wilczynski | dt-bindings: reset: Add T-HEAD TH1520 SoC Reset Controller |
| [bda6c388](https://github.com/RVCK-Project/rvck/commit/bda6c388773e0f9dfac4cca11a358de498f83080) | 2026-03-12 | ZhenXing Zhu | Revert "dt-bindings: reset: Document th1520 reset control" |
| [3a677c4d](https://github.com/RVCK-Project/rvck/commit/3a677c4d291c553315771cc62cd4c55d79d2ad4e) | 2026-03-12 | ZhenXing Zhu | Revert "reset: Add th1520 reset driver support" |
| [93b066e9](https://github.com/RVCK-Project/rvck/commit/93b066e9b5765b1721fbb0d2253ee0f75310e5a9) | 2026-03-12 | ZhenXing Zhu | Revert "reset: th1520: to support npu/fce reset feature" |
| [0e204b8a](https://github.com/RVCK-Project/rvck/commit/0e204b8ad3e09d65b8d1066d00aa1a59b85a5665) | 2026-04-20 | ZhenXing Zhu | riscv: dts: thead: Fix aon node for OpenSBI compatibility |
| [1b1a0948](https://github.com/RVCK-Project/rvck/commit/1b1a0948250a69dc6c4406f892f95e612926adfa) | 2026-04-17 | ZhenXing Zhu | clk: Kconfig: Restore thead clock driver Kconfig inclusion |
| [a6d2e569](https://github.com/RVCK-Project/rvck/commit/a6d2e569637e9e165479a2b4d28e3e38dbe66ebb) | 2026-03-12 | ZhenXing Zhu | Revert "riscv:dts:thead: Add TH1520 event and watchdog device node" |
| [06fd6c51](https://github.com/RVCK-Project/rvck/commit/06fd6c51df7546b09f80b9e441f3fe459df18be1) | 2026-03-12 | ZhenXing Zhu | Revert "i2s: add i2s driver for XuanTie TH1520 SoC" |
| [89ba0e82](https://github.com/RVCK-Project/rvck/commit/89ba0e82c3580cd8d3fffb35df84d742eebd9347) | 2026-03-12 | ZhenXing Zhu | Revert "audio: th1520: add tdm driver for XuanTie TH1520 SoC" |
| [8c5fe6d9](https://github.com/RVCK-Project/rvck/commit/8c5fe6d9c9eea75af54105971a7e9942a42e4c83) | 2026-03-12 | ZhenXing Zhu | Revert "dts: audio: to support i2s-8ch feature" |
| [259b32a1](https://github.com/RVCK-Project/rvck/commit/259b32a1d26ebdfa745768f60cb4709b928339b4) | 2026-03-12 | ZhenXing Zhu | Revert "audio: th1520: to support tdm/spdif feature" |
| [ef6833e0](https://github.com/RVCK-Project/rvck/commit/ef6833e067366eef98522a12e21d8ba12538281c) | 2025-02-19 | Michal Wilczynski | riscv: dts: thead: Introduce power domain nodes with aon firmware |
| [bfcca18d](https://github.com/RVCK-Project/rvck/commit/bfcca18d8b5f8396b78e69479dc66cdc54414a88) | 2024-02-08 | Krzysztof Kozlowski | pmdomain: core: constify of_phandle_args in xlate |
| [aeae0e57](https://github.com/RVCK-Project/rvck/commit/aeae0e5794d42b37958cb83ef02145e4a0d03565) | 2025-03-11 | Michal Wilczynski | dt-bindings: power: Add TH1520 SoC power domains |
| [5257aa17](https://github.com/RVCK-Project/rvck/commit/5257aa1785fafcecc817bacca3904ea6d29a4c22) | 2023-09-11 | Ulf Hansson | pmdomain: Prepare to move Kconfig files into the pmdomain subsystem |
| [fcc37349](https://github.com/RVCK-Project/rvck/commit/fcc37349428020039fc387300b749b951f6b8ee8) | 2025-03-14 | Arnd Bergmann | pmdomain: thead: fix TH1520_AON_PROTOCOL dependency |
| [4acf42f8](https://github.com/RVCK-Project/rvck/commit/4acf42f8972dc5c49b07fc4ce702824cb6335994) | 2025-03-11 | Michal Wilczynski | pmdomain: thead: Add power-domain driver for TH1520 |
| [7630da16](https://github.com/RVCK-Project/rvck/commit/7630da169ca881880d4c9dd4a84aac17b0e6fbad) | 2025-03-11 | Michal Wilczynski | firmware: thead: Add AON firmware protocol driver |
| [8b0d0dc4](https://github.com/RVCK-Project/rvck/commit/8b0d0dc49997c9d44a9d639f75d32bd29cf0b913) | 2026-03-11 | ZhenXing Zhu | Revert "regdump:add regdump support for lpi4a and light-a && rename some dts nam... |
| [fd99d586](https://github.com/RVCK-Project/rvck/commit/fd99d586cef196e11a98043d432c7e9d71a0086c) | 2026-03-11 | ZhenXing Zhu | Revert "drivers/soc/event: Add THEAD TH1520 event driver" |
| [1b6172ed](https://github.com/RVCK-Project/rvck/commit/1b6172ed5a13c4b6c45712a774575716cf89e41b) | 2026-03-11 | ZhenXing Zhu | Revert "add c906 audio support" |
| [68aeef23](https://github.com/RVCK-Project/rvck/commit/68aeef235f5c85fc21a00cb53d6801d14dcec27a) | 2026-03-11 | ZhenXing Zhu | Revert "drivers: regulator: add th1520 AON virtual regulator control support." |
| [6754811b](https://github.com/RVCK-Project/rvck/commit/6754811bb57c368b417cc27cbadb804fb15d0479) | 2026-03-10 | ZhenXing Zhu | Revert "drivers/watchdog: Add THEAD TH1520 pmic watchdog driver" |
| [84c2db95](https://github.com/RVCK-Project/rvck/commit/84c2db9589c77fb92759d82d8b084e43b2a1e1e7) | 2026-03-10 | ZhenXing Zhu | Revert "firmware: thead: c910_aon: add th1520 Aon protocol driver" |
| [976b09fc](https://github.com/RVCK-Project/rvck/commit/976b09fc5ed907510e58f618d3ee2c7355dd0f36) | 2026-03-10 | ZhenXing Zhu | Revert "drivers: cpufreq: add cpufreq driver." |
| [a2abd852](https://github.com/RVCK-Project/rvck/commit/a2abd852d6946937f14d87670fbb9f5bb8acae44) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: to modify rvbook dts" |
| [c445a7c0](https://github.com/RVCK-Project/rvck/commit/c445a7c0fa77829bda1ac651807e01c3383ffddf) | 2026-03-10 | ZhenXing Zhu | Revert "audio: th1520: add soundcard dts node of th1520-a-val board" |
| [7acf416b](https://github.com/RVCK-Project/rvck/commit/7acf416b2103b595e9696f280d820b29c673a14f) | 2026-03-10 | ZhenXing Zhu | Revert "dts:th1520-a: add th1520-a-val.dts and th1520-a-val-sec.dts" |
| [dfe303da](https://github.com/RVCK-Project/rvck/commit/dfe303daac636309d515a831890234f7ab9dc9ce) | 2026-03-10 | ZhenXing Zhu | Revert "drivers: pmdomain: support th1520 Power domain control." |
| [052dca39](https://github.com/RVCK-Project/rvck/commit/052dca39025caf55a91e1f86150461400ed95810) | 2026-03-10 | ZhenXing Zhu | Revert "dts: add GPU device node" |
| [8be1fac6](https://github.com/RVCK-Project/rvck/commit/8be1fac63d47321640b77fa362f04ec6097b25b4) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add cpu thermal node and device thermal node" |
| [d298823e](https://github.com/RVCK-Project/rvck/commit/d298823e10188bfcfdb8f9f96ef0a154ad15fd19) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add npu device node" |
| [fa877cbc](https://github.com/RVCK-Project/rvck/commit/fa877cbc77b79b81c4c31055bf105006245723cd) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: to add npu device node" |
| [e4858ce5](https://github.com/RVCK-Project/rvck/commit/e4858ce55f44bb803d91d4d7f69b98d103c871e0) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add th1520-a-val-crash.dts and th1520-lpi4a-product-crash.d... |
| [63825650](https://github.com/RVCK-Project/rvck/commit/6382565054aabf8d051d2ed6f2e0fbf078e6ebd9) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add cpu thermal node and device thermal node" |
| [9e2d5f5e](https://github.com/RVCK-Project/rvck/commit/9e2d5f5ef659a9e0c561866d4b4f32ad536a251a) | 2026-03-10 | ZhenXing Zhu | Revert "dtb:lipi:enable VI module config" |
| [e48861d4](https://github.com/RVCK-Project/rvck/commit/e48861d4c03d5b9b8a82666f49963c2e06e89e34) | 2026-03-10 | ZhenXing Zhu | Revert "dts: th1520: add vdec venc and video mem device node" |
| [8b0d0913](https://github.com/RVCK-Project/rvck/commit/8b0d09133cb0715f59adfbc84c2e8b1ca25bacd8) | 2026-03-10 | ZhenXing Zhu | Revert "chore: use xuantie instead of thead" |
---

**共 302 条提交，显示 201-302**

[1](阿里达摩院.md) **[2]**

[显示全部](阿里达摩院_all.md) | [纯文本视图](阿里达摩院_commits.txt)
## 🔙 返回

[← 返回统计主页](../index.md)

---

*本页面最后更新于 2026-12-02 22:46:59*
*数据来源: 主分支 rvck-6.6@a216a86e*
