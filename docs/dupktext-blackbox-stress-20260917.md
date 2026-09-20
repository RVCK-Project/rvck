# dupktext 黑盒压测总结（2026-09-16 ~ 2026-09-17，黑盒轮）

> **总裁决**：目标达成。被测代码 pr-duptext HEAD `b25c60936cfc`（Image md5
> `88132bfaa687a4fbfc1c9e2a4800375f`），纯黑盒模式（只观察外部行为，不做内核
> 白盒分析，本次不修复）。guest 负载总时长 **~16h**（≥12h 达标）：短轮 6 变体
> （~8min）+ bb1a 2n1c EH=9h + bb1c 8n2c EH=2h + bb1d off 对照 EH=1h +
> bb1b2 4n4c EH=2h（重跑）。**零 Oops/panic/WARNING/unable-to-handle、零
> 非 watchdog BUG、零泄漏**（PageTables 稳态不单调增长），全部自然 poweroff。
> **本黑盒轮未发现新的内核 bug**——全部异常签名要么属既知 TCG 调度饥饿噪声
> （soft-lockup 家族、零 dupktext 栈帧、均匀分布、无停滞），要么属特性外
> 遗留（M7 fetch-ACCERR，off 复现）。遗留问题全部记录在案（见文末）。

- 测试目的：发现更多 bug（黑盒），问题先记录留作遗留，不修复
- 与 0912 白盒四阶段压测（docs/dupktext-stress-plan-20260912.md）互补：
  同一特性、不同代码基线（本次含 switch_commit 彻底版 47221974a7f8 与
  pt-walk 修复 b25c60936cfc）
- 环境：编译机 10.233.170.208，QEMU virt TCG，2n1c/4n4c/8n2c 拓扑
- 编排：bb_chain_20260916.sh / bb2_chain_20260917.sh（208 repro 目录），
  每阶段记录精确 QPID、错误统计一律词边界 `\boops\b` 复核

## 轮次与收割

| 轮 | 拓扑/模式 | 时长 | 建表 | Oops | panic | 非 wd BUG | WARNING | 泄漏 | 结束 |
|---|---|---|---|---|---|---|---|---|---|
| 短轮×6 | on/badparam/off/tiny/tinyok/n4 | ~8min | ~2000/轮 | 0 | 0 | 0 | 0 | 无 | 全自然 |
| bb1a | 2n1c on EH=9 | 9h | **1,624,551** | 0 | 0 | 0 | 0 | 无（432–576kB） | 自然 |
| bb1c | 8n2c on EH=2 | 2h | 48,886 | 0 | 0 | 0 | 0 | 无 | 自然 |
| bb1d | 2n1c off EH=1 | 1h | 0（正确） | 0 | 0 | 0 | 0 | 无 | 自然 |
| bb1b2 | 4n4c on EH=2 | 2h | 58,785 | 0 | 0 | 0 | 0 | 无 | 自然 |

（bb1b 首跑因链脚本 `-smp 4` 笔误与 `cpus=4-7` 冲突被 QEMU 拒启——编排
bug 非内核问题，修正重跑为 bb1b2。）

## 异常签名分类与噪声判定

- **bb1c BUG=69 / bb1b2 BUG=93：100% watchdog soft-lockup 家族**。
  判定证据（同 0912 计划 B4 标准）：① lockup 堆栈中 dupktext/dup_pgd 帧
  = 0（bb1c、bb1b2 两轮独立复核）；② 卡点 CPU 均匀分布无 node 偏置、
  卡点进程多为 swapper/idle tick 饥饿；③ guest 时间戳持续推进、HEALTH
  loop 持续增长、建表持续累计；④ 全部自然 poweroff 无停滞；⑤ 8n2c/16
  vCPU 下 175s 静默周期结构与既往轮一致。按既定标准记环境噪声（TCG
  调度饥饿）。
- **sig11（M7 fetch-ACCERR）：特性外遗留**。bb1a 24634 次、bb1d off 对照
  564 次——**off 同样复现**，与 0916 bisect 结论一致（dupmode 探针 M7
  子进程 mmap(128MB)+touch 块触发，去掉该块即消失；dupktext 特性无关
  嫌疑，未最终定因）。

## 遗留问题清单（本次黑盒轮记录，均未修复）

> **2026-09-18 更新：遗留 ① 已定因并关闭**——M7 fetch-ACCERR 是 dupmode
> 探针自身的用户态 bug（`MAP_PRIV_ANON=0x32` 含 MAP_FIXED + addr=0，把子
> 进程 text 段映射覆盖），与内核/QEMU/dupktext 特性全部无关。证据链：QEMU
> 8.2.2/11.0.0 × on/off 四格矩阵计数不变（7/8/7/8）→ 版本与模式均无关；
> 独立最小复现器 m7mini（off、干净 boot）复现同款 ACCERR 且证实 mmap 成功
> 返回、`mmap_min_addr=4096`；探针去 MAP_FIXED 后 sig11(0x2) 8/轮→0/轮、
> M1-M13 13/13 PASS。修复已入正式 rootfs_dupmode.cpio.gz（详见 208 repro
> 目录 m7-fix-record-20260918.md）。内核与本特性全程零错误、完全洗清。

> **2026-09-18 补充勘误：黑盒轮模块相位静默空转**。各 on 轮 rootfs 内置的
> 模块测试相位（dupmod.ko insmod/read/rmmod）实际**从未加载成功**——
> dupmod.ko 为 0911 构建，对 0916 内核 MODVERSIONS CRC 过期，insmod 报
> `disagrees about version of symbol module_layout`，被脚本 `2>/dev/null`
> 吞掉（bb1a 全日志 `dupmod: loaded` 计数=0；verbose boot 实锤）。因此
> 黑盒轮**不构成**模块文本路径（T2：`set_memory_*` 权限位变更经
> `arch_sync_kernel_mappings` 重放 dup 子树）的运行时复验——该路径的
> 有效验证仍以 T2 修复轮 20/20（commit 50f6ecdbf603 时代）为准。缺陷
> 已修复：dupmod.ko 以 HEAD 同批重建并晋升两个 canonical rootfs
> （dupmode md5 b928474425d1 / n8 md5 b6e10b7225ce）；modcheck2 verbose
> 轮 insmod rc=0、`cpu=1 READ-OK`（副本 node CPU 经 node 表取指模块
> .text 正常执行——`arch_sync_kernel_mappings` 重放生效的运行时实锤）；
> chaos 回归 20/20 加载成功、CHAOS_KERNEL_ERRS=0、sig11 code 0x2=0。
> **教训**：① 内核重编后，随 rootfs 下发的 out-of-tree .ko 必须同批
> 重建（MODVERSIONS CRC 绑定 module_layout）；② 测试脚本禁止用
> `2>/dev/null` 吞 insmod/关键步骤错误——静默失败比失败更危险。

> **2026-09-18 后续：两条验证路径固化为永久探针（M14/M15）**。dupmode
> v3.1→v3.2 新增：**M14 patch-mirror**（dup_patch_kernel_text 运行时
> 实锤——cpu1 等 node1 表 READY 后经 tracefs 注册 kprobe
> `p:dm14 hrtimer_nanosleep`，注册动作走文本补丁漏斗镜像进副本页；
> 探针自身睡 30×100ms 为唯一命中源，trace 中 ≥20 条 dm14 即证明
> cpu1 经 node1 表取指补丁指令；on 轮稳定 hits=30 PASS）；**M15
> module-text**（arch_sync_kernel_mappings 重放实锤——cpu1 READY 后
> init_module 加载 /dupmod.ko（module_enable_x → set_memory_* → T2
> 重放），/proc/misc 解析动态 minor（260）、tmpfs 挂 /dev + mknod
> （new_encode_dev 编码）后 read /dev/dupmod，模块 .text 经 node1 表
> 取指返回 'A'）。两者默认编入套件；`dupmode plain`（runner 第 2 参）
> 跳过，chaos 兼容。**on 轮 M1-M15 15/15 PASS、MODE_KERNEL_ERRS=0；
> off 对照轮 M14/M15 均按设计 notready FAIL；plain 轮 M1-M13 PASS
> 确认跳过路径无回归**。材料：rootfs_dupmode_m1415.cpio.gz +
> run_m1415.sh（208 repro 目录，rootfs md5 5c7752c1）。

> **2026-09-19 收官：用例固化后 18h 压测链（chain_18h_20260918）**。
> canonical rootfs 晋升 v3.2（md5 2b8e9723：新 dupmode + 同批
> dupmod.ko），三阶段：**P1 on 18h endurance**（19:07→13:16，65280s，
> **123 轮 / 861,798 建表 / 5,147 次模块加载成功 / 内核错误=0 /
> sig11 6,004 次全为 M5 设计自证 code 0x1、code 0x2=0 / PageTables
> 460→436kB 无增长 / avail 稳定 3.76-3.81G / slab 8.7→33MB 后趋平，
> ENDURANCE_DONE + 自然 power down**）；**P2 off 对照 1h**（5 轮、
> **零建表**、错误=0，正确不作为）；**P3 plain 1h**（6 轮、38,683
> 建表、208 次模块加载、错误=0、M14/M15 跳过路径无回归；链在
> 2640s 处按超时护栏 kill，尾部仍在正常建表无异常）。gdm 挂起
> 已按约 reset。08:05 每日重启已取消（本链为取消后首个跨 08:05
> 长跑，P1 于次日 08:05 窗口无感通过）。

> **2026-09-20 补充：热补丁反向场景探针固化（dupmode v3.3，M16/M17）**。
> M14/M15 只断言了热补丁的"安装"方向；v3.3 补齐两个反向场景：
> **M16 patch-unmirror**（补丁还原镜像——注册 kprobe 断言命中后移除，
> 清 trace 再睡断言 0 新命中：`arch_disarm_kprobe`→`patch_text` 的
> 还原写必须经 `dup_patch_kernel_text` 镜像回副本，漏还原则 ebreak
> 残留、cpu1 一睡即 trap）；**M17 module-reload**（模块卸载→重载往返
> ——两轮背靠背 insmod/read/rmmod，第二轮读回 'A' 证明 vunmap 清
> 条目 + 二次 set_memory_* 重放重装都正确，stale PRESENT 条目喂垃圾
> 即第二轮 FAIL；18h 链的 5,147 次加载是统计性覆盖，M17 逐项断言）。
> 重构出共享 kprobe_round/mod_round/count_hits。验证：on 轮 **17/17
> PASS**（M14 hits=30、M16 pre=10/post=0、M17 rc1=rc2=0）、off 轮
> M14-M17 按设计 notready FAIL、plain 轮 M1-M13 PASS 正确跳过。
> **canonical rootfs 晋升 v3.3（md5 73bfe751，旧 v3.2 备份
> rootfs_dupmode_v32.cpio.gz.bak）**；归档 bb_20260920_m1617_{on,off,
> plain}.log.keep。调试轮 3 个编排/探针坑：① v3.3 二进制首打包只放
> /init 没放 /bin/dupmode（fcrunmode.sh 调后者）；② mount_tracing()
> 非幂等（同目录二次 mount EBUSY）→ M16 Phase B 须复用 caller 的
> tracing mount；③ plain 轮启动 `&` 分割丢 cd → `./qemu-system-riscv64:
> not found`（编排笔误非内核问题）。

> **2026-09-20 用例验证（soak/chaos/off 回归）+ mount_tracing 幂等修复**。
> soak 5 连首轮即暴露探针基建 bug：pass 0 全 PASS、pass 1-4 的 M14/M16
> 稳定 `notracefs` FAIL（M15/M17 正常）——mount_tracing() 首遍把 tracefs
> 挂在 /tmp/tracing 后，后续遍重挂 EBUSY、debugfs 回退无 kprobe_events。
> v3.2 起即有此隐患（当时 soak 只跑 M1-M13 未暴露），v3.3 将 M14-M17
> 断言带入每遍 soak 才现形。修复 = mount 前先探测 /kprobe_events 是否
> 可读（已挂好直接返回），探针侧非内核问题（两轮 SOAK_KERNEL_ERRS=0）。
> 修复后全绿：**soak 5×5 全 PASS**（每遍 M14 hits=30 / M16 pre=10·
> post=0 / M17 rc=0、SOAK_KERNEL_ERRS=0）、chaos CHAOS_KERNEL_ERRS=0、
> off 轮 M1/M14-M17 按设计 notready FAIL + 自然 power down。canonical
> rootfs 复晋升（md5 1766dcba7fa884c499beb29d4594af14；dupmode 源
> 785410011a30c4161e70918a9cf5b1f6、二进制 69775c886df3517d91bb2bad7e6c31d7）。
> 归档 bb_20260920_m1617_{soak_
> broken,soak5x,chaos,off_v33fix}.log.keep（soak_broken 保留失败现场
> 供回溯）。

> **2026-09-20 边界/异常探针（dupmode v3.4，M18/M19 + dupmod v4 双
> minor）**。E1-E5 攻击面分析后新增：**M18 patch-edge**（(a) 同名重复
> 注册 kprobe 必须被 -EEXIST 拒绝——漏斗绝不被二次喂同一地址；(b)
> disarm-without-arm（"-:dm18x" 从未注册的名字）必须被 ENOENT 拒绝——
> 还原漏斗绝不吃到伪造地址；(c) fork-lifecycle：探针挂起期间 fork 的
 >子进程（新 mm、补丁后才建 node1 表）必须经副本取指到补丁指令
> （child hits=10））；**M19 mod-alias**（dupmod init 即注册 dupmod/
> dupmod2 两个动态 minor 共享 fops：双 minor 解析、主设备读 'A'/别名
> 读 'B'（counter 跨 minor 共享证明同一 .text）、一次 rmmod 双设备
> 拆除、立即重载回收 minor——stale PRESENT 类断言扩展到双设备）。
> 过程中抓到并修掉 **dupmod v3 自身的真 bug**：防御性
> misc_deregister(&dupmod2_dev) 在 alias 未注册时走未初始化 list 节点
> → lib/list_debug BUG → 内核 panic（bb_20260920_m1819_on_panic 现场留
> 档）——加 dupmod2_registered 标志守卫；后为消除 ioctl(2) 注册路径的
> -EFAULT（misc_register 内部来源未最终定因，探针侧已用 init 时注册
> 等价替代）改为 v4 init 双注册。验证：on 轮 **19/19 PASS**（M18
> child hits=10、M19 minor 104/105 + 'A'/'B'）、off 轮 M1/M14-M19 按
> 设计 notready FAIL + 自然 power down、plain 轮 M1-M13 正确跳过、
> soak 3 连全 PASS 且 SOAK_KERNEL_ERRS=0。**canonical rootfs 晋升
> v3.4**（md5 ba1fd3b4；dupmode 二进制 990fdf06、dupmod.ko
> e9594dcf，三件套同批）。归档 bb_20260920_m1819_{on,off,plain,soak3x,
> on_panic}.log.keep。

1. **[已关闭 2026-09-18] M7 子进程 fetch-ACCERR SIGSEGV**：探针 bug，
   修复 = `MAP_PRIV_ANON & ~0x10`（probe_m7 一行），修复后 13/13 PASS。
2. **[已失效 2026-09-19] 208 宿主机每天 08:05 外部强制重启**（IT 策略，
   本机无对应 cron/timer；journal volatile 无法回查前次 boot）。
   0916 夜首轮链曾被腰斩；**2026-09-18 用户确认该策略已取消**，
   chain_18h_20260918（19:07 起跑 18h+）跨 08:05 无感通过为实证。
   /tmp 仍不保证普通重启后持久，产物照旧落 /mnt/home/heyilin/。
3. **bb1b 编排笔误**（-smp 4 vs cpus=4-7）：链脚本作者失误，已修正重跑
   （bb1b2 收割干净）；提醒后续 runner 变体改拓扑时 -smp 必须同步。
4. 既往遗留顺延：n4 boot 窗 M1 flake（探针时序敏感——M1 已有 10s poll
   窗，2026-09-18 复核后决定不放大窗口以免掩盖真实回归；soak 25 连 PASS
   与修复后 13/13 PASS 反证内核无缺陷）；LOCKUP 家族计数在 16-vCPU TCG
   下为环境噪声（0912 计划 B4 六条证据链）；真机 off 态上下文切换收益
   计时未做（需 FPGA/emu）。

## 交付物

- 11 份归档日志：bb_20260916_sb_*.keep ×6、bb_20260916_bb1a/bb1b/bb1c/
  bb1d.keep、bb_20260917_bb1b2.keep（208 /mnt/home/heyilin/dupktext_repro/）
- 链日志 bb2_chain_20260917.log（各阶段 START/HARVEST/QPID 全记录）
- 208 gdm 挂起策略已 reset 恢复默认（'suspend' ×2，已验证）
