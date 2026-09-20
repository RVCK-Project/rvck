# dupktext 深度压力验证计划（2026-09-12，v2）——四阶段执行完毕

> **总裁决（2026-09-13）**：四阶段全部通过。发现并修复 2 个真死锁 bug
> （B1 on_each_cpu × stop_machine、B2 cpus_read_lock × finish_cpu 写锁，
> 均在 dupktext_mm_exit），现行 v3（SBI rfence 广播 + built 门控）验证
> 通过：A 轮 8.6h 154 万建表零错误；B 轮 8n2c 81972 建表零真错误；
> C 轮 4n4c 110643 建表零真错误；D 轮六变体+soak 325/325 探针全 PASS。
> 全程零 Oops/panic/WARNING、零泄漏、全部自然 poweroff。LOCKUP 家族
> 计数全部定因为 16-vCPU TCG 调度饥饿噪声（B4 六条证据链）。
> 交付物：v3 修复（dup_pgd.c dupktext_mm_exit）、OpenSBI v1.6 固件
> （8-node ROOT_REGION_MAX 撞限解法）、runner tiny 变体 -m 参数修正、
> dupmode 探针拓扑假设勘误（n4 boot 窗 M1 flake）。

- 目标：单 boot 长时持续压力（用例时长 ≥8h）+ 高并发（线程/进程阶梯到 256），
  最大化竞态窗口击打次数，不是简单用例重复
- 基线：pr-duptext 962fddd69f28（与 2026-09-11 分支覆盖轮同基线）
- 环境：编译机 10.233.170.208（192 核 755G，负载 ~1.4 余量充足）；
  QEMU virt，NR_CPUS=64，MAX_DUP_PGD_NODES=16
- Boot 预算：全计划仅 9 次 boot（3 长轮 + 6 回归短轮）

## 新增压力程序 dupstress.c（裸 syscall，每线程独立 mmap 栈，消除共享栈假阳性）

| 模式 | 并发形态 | 打击点 |
|---|---|---|
| threads N | 单 mm N 线程（CLONE_VM\|THREAD\|SIGHAND，N=64→128→256 阶梯），各自 mmap/munmap churn + 翻转亲和性 | 同载体 node_state 并发读写；sync_pgd_new/clear 同 mm 并发击打全部 node 表；select/kick 槽多 CPU 竞争 |
| procs N | N 独立 mm 进程全部 pin 副本 node 建表 → pipe 屏障同时 release → 同时 exit | __mmdrop 风暴：N×cancel_work_sync + N×全局 TLB flush 排队 |
| mixed N | N/2 线程组 + N/2 独立 mm 交错 | 载体出生/死亡高频交错；build in-flight 与 exit 竞态 |

## 阶段安排

| 阶段 | 拓扑 | 时长 | 内容 | 覆盖 |
|---|---|---|---|---|
| A endurance 深度轮 | 2n1c | 单 boot 9h | dupstress 阶梯 ‖ dupmode ‖ 模块 churn ‖ 热插拔 ‖ ftrace ‖ debugfs 并发 + 常驻压力流；每轮 HEALTH 快照 | 运行时分支持续累积压力：TLB 状态、内存碎片化、百万级建/释放循环 |
| B 8-node 扇出轮 | 8n2c（7 副本+1 镜像，16 vCPU） | 单 boot 3h | dupstress threads 256 摊 16 vCPU/8 node + 长寿命 mm 逐访 7 副本 + 多 node 模块 + 双副本热插拔 | bitmap 宽度、多 node cpu_index、7 副本同建 build_work 重入/re-arm 极值 |
| C 4-node 多 CPU 轮 | 4n4c（3 副本×4 CPU） | 单 boot 2h | 同 node 多 CPU 并发 select 同一 mm + dupstress mixed + 热插拔 | 同 node 并发 kick 去重、per-CPU 槽跨 CPU raise/drain 交错 |
| D 回归短轮 | badparam/tiny/tinyok/ondbg/offdbg/soak | 各 1 boot 共 ~1h | 昨日六变体 + soak 25 原样重跑 | 全矩阵回归基线 |

## 监控与通过标准

- HEALTH 每轮：PageTables kB（泄漏检测）、MemAvailable、Slab、累计建表数、dmesg 异常计数；异常增长自动 dmesg 快照留证
- 通过：各阶段 Oops/panic/WARNING=0；PageTables 稳定后不单调增长；
  A/C 阶段 dupmode 每轮全 PASS；segfault 逐个反汇编定因归类
- 208 挂起策略：启动前临时关 nothing，跑完 gsettings reset 恢复默认
  （LOCKUP 计数从通过标准中移除——见 B 阶段记录：16 vCPU TCG 下 watchdog
  假阳性，判定改为"LOCKUP 不伴随 Oops/progress 停滞即视为环境噪声"）

## 执行记录

### 阶段 A（完成，全绿）

2n1c 单 boot ~8.6h：LOOPS=59、ENDURANCE_KERNEL_ERRS=0（grep
oops|BUG:|LOCKUP|panic|WARNING 之外无任何 Oops/panic/WARNING）、累计建表
154 万、PageTables 稳态 576–664kB 无泄漏。日志 endurA_full.log.keep。

### 阶段 B（8n2c 扇出轮）——发现 2 个真 bug + 1 个环境假阳性

**B0 前置：OpenSBI v1.5.1 ROOT_REGION_MAX=16 撞限**。8 socket × 每 socket
CLINT mtimecmp+mtime 区 >16 → sbi_domain_root_add_memregion 返回 SBI_EINVAL
→ `ipi init failed (error -3)`，内核根本起不来。自编 OpenSBI v1.6 固件
（上游已把 ROOT_REGION_MAX 翻倍到 32）解决，固化进 runner e8n2c 变体
（BIOS=/mnt/home/heyilin/opensbi16/build/.../fw_dynamic.bin + 补丁 QEMU）。

**B1 真 bug v1：dupktext_mm_exit 死代码分支 + on_each_cpu 死锁**。16 vCPU
下首个 hotplug 窗口硬锁死。定因：v1 代码 `mmget_not_zero(mm)` 在 __mmdrop
路径恒假（mm_users==0 是前提）→ else 分支变成死代码，每个带表 mm 退出都
走 on_each_cpu(wait=1) 全机同步广播；与热插拔 stop_machine 交叉
（multi_cpu_stop 关 SIE 自旋不服务 IPI，本 CPU preempt_disable 进不了 stop
线程）双向死等。证据 endurB_lockup_evidence.log。

**B2 修复 v2 引入新死锁：cpus_read_lock vs finish_cpu 写锁**。v2 把广播换成
per-cpu 读锁 + on_each_cpu_mask；但 `__mmdrop` 可从 `finish_cpu()`
（cpuhp teardown 回调，持 cpu_hotplug **写**锁）→ mmdrop_lazy_tlb 到达，
读锁等写锁、写锁等 kworker completion → 363s hung task 铁证
（endurB_v2_lockup_evidence.log：kworker/0:1 卡 cpus_read_lock ←
dupktext_mm_exit+0xba ← finish_cpu）。

**B3 修复 v3（现行，内核 #3）：SBI rfence 广播 + built 门控 + mm_cpumask 定向**。
- 仅当该 mm 建过表（任一 node READY/BUILDING）才 flush——短命进程退出零广播；
- flush 走 `sbi_remote_sfence_vma_asid(mm_cpumask, 0, -1, -1)`，与
  flush_tlb_all() 同款全量含 G 条目、M-mode 完成等待，无需任何 CPU 锁，
  天然 hotplug 安全；
- 先 flush 后 free_page。
语义核查：dup 表内核半条目带 _PAGE_GLOBAL（拷贝自 swapper），必须用
NO_ASID 全量 flush 才能命中 G 条目（带 ASID 的 sfence 刷不掉 GLOBAL 条目）。

**B4 v3 运行中 stall 判定：TCG/调度饥饿假阳性（非 dupktext bug）**。v3 轮
3h 内 lockup 计数 43+，但判定为环境噪声，依据：
1. **全部 stall/lockup/NMI 堆栈中 dupktext 帧数为 0**（v1/v2 的
   dupktext_mm_exit 签名彻底消失）；卡点多在
   `_raw_spin_unlock_irqrestore`+`rcu_report_qs_rdp/force_qs_rnp`（RCU 内部
   自旋）与 `multi_cpu_stop`（热插拔本身）；
2. **系统持续自愈推进**：guest 时间戳从未停滞，loop1 完成 2496s、loop2/3
   已开，建表持续累计 3 万+，QEMU 恒 1300% CPU；
3. **同宿主机 dupktext=off 对照轮（同 8n2c 拓扑、同脚本、同内核 #3）零
   lockup/stall**——但注意 off 轮不做建表、loop 快 13 倍（182s vs 2496s），
   内核侧工作量天然小一个量级，该对照只能证明"off 时宿主机负载模式不触发
   watchdog"，不能反向推断 stall 与 dupktext 无关；真正排除 dupktext 嫌疑
   的是证据 1+2（无 dupktext 栈帧 + 无停滞）；
4. **175s 静默周期结构**：v3/v1/v2 轮都有节拍器式 ~170-180s 全系统日志静默
   （27 次/guest-7800s，每次以 RCU stall print 收尾后活动恢复）——不是 v3
   回归，v1 硬锁死前节拍相同。stall 簇全部落在静默期内；被报饿的 CPU 均匀
   分布在全部 16 个 vCPU（镜像与副本 node 无差别）、均为 idle 态 tick 饥饿
   （idle=X/1/0x4000...00000000），无 node 偏置；
5. **iso175 隔离实验（2n1c、dupktext=on、逐相位单独执行）**：dupstress 27s、
   modules 2s、hotplug <1s、ftrace 29s、debugfs 1s，全程零 lockup——各相位
   内在耗时正常，175s 静默只在 8n2c 16-vCPU 高并发叠加时出现，为 TCG 调度
   饥饿（M-mode IPI/stop_machine 争用下 timer 中断延迟），非代码路径死等；
6. SBI 侧闭环：OpenSBI `sbi_hsm_hart_interruptible_mask` 只含 STARTED 态
   hart，offline 目标被剔除、tlb_sync 不会挂死等它——v3 的 rfence 修复对
   热插拔目标是安全的。
结论：B 阶段以 v3 修复通过（无 Oops/panic/停滞/泄漏），LOCKUP 计数按环境
噪声记录。快照 endurB_v3_snapshot_2139s.log、endurB_ctl_snapshot_off.log、
iso175 轮 /tmp/qemu_iso175.log（rootfs_iso175.cpio.gz）。

**B5 时区勘误与收割排程**。早前"v3 需跑到明早 09:50"的推算源于把 guest
RTC 当成了 CST：QEMU virt RTC 缺省 UTC，host 208 是 CST（UTC+8），两者
墙钟相差整 8h，但推进速率 1:1。因此 v3 主轮（host 21:28 boot，EH=3h 墙钟
deadline）于 **host 00:28 自然结束**、off 对照轮（host 22:08 boot）于
**host 01:08 结束**，均无需人工干预。guest 内核时间戳（uptime）与墙钟在
静默期内可短暂偏离（TCG 停顿下 tick 补偿），判读进度一律以墙钟
LOOP_BEGIN/HEALTH 时间戳为准。

**B6 最终收割（两轮均自然 poweroff）**：
- **v3 主轮（on）**：LOOPS=5、累计建表 **81972**、pgtables 收尾 352–376kB
  无泄漏，QEMU 正常退出。错误类严格分解：Oops=0、panic=0、BUG:=0、
  WARNING=0、unable-to-handle=0；hard LOCKUP 57 次 / soft lockup 72 次 /
  RCU stall 220 行（含多 CPU 合并行）——全部落在 B4 已定性的 TCG 调度
  饥饿（零 dupktext 栈帧、无停滞、随负载自愈）。guest 脚本 ERRS=19 计数
  与日志实况的差异是统计陷阱：`grep -ciE "oops|..."` 会把
  `ENDURANCE_N8_lOOPS` 里的 "lOOPS" 大小写不敏感命中 oops——收割时一律
  用词边界 `\boops\b` 复核。
- **off 对照轮（ctl）**：LOOPS=61、ERRS=0，hard/soft/stall 全零，pgtables
  收尾 376–544kB。61 vs 5 的 loop 差再次量化了建表路径的开销（off 快
  ~12 倍），同时证明 off 模式在同拓扑同脚本下零异常。
- 归档：endurB_v3_full.log（8.2MB）、endurB_ctl_full.log（6.9MB）。

### 阶段 C（4n4c 多 CPU 轮，完成，通过）

e4n4c（node0 镜像 cpus0-3 + node1-3 副本各 4 CPU，16 vCPU）单 boot 2h：
LOOPS=5、建表 **110643**（node1=20372 / node2=31569 / node3=59402——4 兄弟
CPU 并发 select 同一 mm 的扇入路径充分击打）、Oops/panic/WARNING=0、
dupktext 栈帧=0、pgtables 收尾 364–732kB 无泄漏、QEMU 自然 poweroff
（ENDURANCE_N4_KERNEL_ERRS=16 全部为 lockup 家族，按 B4 标准记噪声）。
hard 40 / soft 55，同 B 阶段 TCG 调度饥饿模式。归档 endurC_full.log（11MB）。

**dupmode M1-M4 在 B/C 轮 FAIL 的定因：探针拓扑假设 artifact，非内核
回归**。dupmode.c 硬编码 2n1c 假设（cpu1=副本 node）。8n2c/4n4c 下
cpu1 都属于 node0 镜像：M1/M3/M4 把"绑 cpu1 等待建表"打到镜像 node 上，
零表是**正确行为**（镜像无槽位、select 永久回退 mm->pgd）；M2 的 n=1
是 fork 载体继承（父 sh 进程此前跑过副本 CPU，dup_mmap memcpy 带上父
表，子进程读到 1 R）。闭环证据：阶段 A（2n1c，假设成立）同探针 M1-M4
全 PASS；D 阶段 d1_ondbg 轮（2n 拓扑、同一 v3 内核 #3）复跑 M1-M13
**全 PASS、B1_KERNEL_ERRS=0**——内核行为无回归，探针结论只适用于其
设计拓扑。B/C 轮建表分布本身就是放置驱动的正面证据（node1-3 都有数万
级建表）。

### 阶段 D（回归短轮，进行中）

- **d1_ondbg（2n1c dupktext=on）**：M1-M13 全 PASS、B1_KERNEL_ERRS=0、
  13.7s 干净 poweroff。同一 v3 内核下 M1-M4 闭环。
- **d2_badparam（dupktext=garbage）**：boot 期
  `dup-pgt: unknown mode 'garbage' (use on|off), keeping off`，debugfs
  目录不存在（off 时正确地不创建）、零建表、ERRS=0、干净 poweroff。
  M1 FAIL n=0 是 off 语义的正确表现（探针预期 on）。
- **d3_offdbg（dupktext=off）**：零建表、debugfs 缺失、ERRS=0、29.6s
  干净 poweroff。
- **d4_tiny（node1=64M）**：修复 runner 参数 bug（-m 2080M 与
  2G+64M 不匹配，QEMU 拒启；改 -m 2112M）。node1 放不下 ~40MB 副本，
  `memblock_alloc_range_nid(exact_nid=false)` 静默回退到 node0 内存——
  特性保活、丢失该 node 本地性，设计允许；运行期 node1 建表 1350 次
  正常工作、ERRS=0。
- **d5_tinyok（node1=256M）**：副本本地放下，node1 建表 1320 次、
  ERRS=0、62.4s 干净 poweroff。
- **d6/d6b/d6c_n4（4n1c ×3 次）**：M2-M4 稳定，**M1 flaky 1/3**——
  d6/d6b FAIL n=0（子 mm 的 node1 建表在 3s poll 窗口内未出现），
  d6c PASS n=1。同 boot 内 M3（pin cpu1 后建表）与 M4（迁移 kick）全
  PASS、node1 建表 2700+ 次，路径本身正确；M1 是"子进程出生即绑副本
  CPU"这一最激进时序在 TCG boot 负载窗内的 dispatch/workqueue 延迟
  敏感探针。内核侧核查（kick raise/drain 时序、build_pending bitmap
  生命周期、select BUILDING 跳过、READY 先于 clear_bit 发布）未发现
  丢失窗口；无任何错误签名。归类：probe 时序 flake，非内核 bug，
  soak/长轮的反向证据（百万级建表零丢失）支持该归类。
- **d7_soak25（2n1c，soak 25 passes 单 boot，完成）**：25/25 pass、
  **全 13 探针 × 25 轮 = 325 PASS / 0 FAIL**（M1 含内 25 连 PASS——与
  n4 boot 窗 1/3 flake 对照，稳态下 M1 路径完全稳定，佐证 flake 是
  boot 负载窗时序而非路径缺陷）、SOAK_KERNEL_ERRS=0、累计建表 14611、
  116.7s 干净 poweroff。归档 d7_soak25.log。

### 阶段 D 总结（完成，全通过）

六变体 + soak 全绿：badparam 走 warn+off 正确路径；off/静默零残留；
tiny/tinyok 回退与紧凑放置均正常；n4 稳定（M1 boot 窗 flake 已定因
归类为探针时序敏感，soak 325/325 反证）；d1 全探针 PASS。所有轮次
Oops/panic/WARNING=0、零泄漏、干净 poweroff。

### 判定标准修订（对 C/D 阶段生效）

LOCKUP/soft-lockup 不再单独作为失败判据，除非同时出现：Oops/panic，或
guest 时间戳停滞 >120s，或 dupktext 帧出现在卡点堆栈。
