# dupktext 验证总结（异常场景 12h 轮 + 修复轮 + 放置驱动重验 + 分支覆盖轮）

- 分支：pr-duptext（内核 6.6.143+，本页最新轮基线 962fddd69f28）
- 环境：QEMU virt 2 node × 1 CPU（附加 4 node 边界轮）、SV48、
  initramfs 裸 syscall 测试程序（dupx2 → dupmode 迭代）+ busybox 混合脚本
- 材料位置（编译机 10.233.170.208）：`/mnt/home/heyilin/dupktext_repro/`
  （dupmode.c、run_dupmode.sh、run_branch.sh、rootfs_dupmode.cpio.gz）
- 架构沿革：v2 判定模型（auto/on 双模式）→ 2026-09-10 修复轮 →
  v3.1 放置驱动模型（auto 删除，唯一模式 on；见设计文档）

## 已发现并修复的 bug（3 + 3 个，均已闭环）

| # | 现象 | 根因 | 修复 commit |
|---|---|---|---|
| T1 | auto 下绑核迁移后目标 node 表永不建（靜默失本地化，100% 复现） | recalc 只 kick 执行 CPU 所在 node，而亲和性触发的 recalc 先于迁移生效执行；select 原子上下文禁 queue_work（rq->lock 自死锁），无任何补 kick 路径 | 4c911c0fd216：select NONE 分支置 per-CPU 单槽待办（mmgrab 钉 mm/载体），finish_task_switch 放 rq->lock 后 drain 消费 queue_build + mmdrop_sched；v3.1 中 select 成为唯一建表触发点，该 kick 槽即 §3.2 机制本身 |
| T2 | 模块 churn 下 insmod 经子树取指 cause 0xc inst fault Oops（4/4 复现） | `module_enable_ro/x` 走 set_memory_* → pageattr 只改 master 表 pte 权限位、不重放 dup 子树 → 子树 pte 冻结在 module_alloc 时的 NX；次因：vmap 地址复用时 pgtbl_mod_mask=0 连 vmap 重放也被跳过 | 50f6ecdbf603：pageattr `__set_memory` 出口对 vmalloc/module 地址补 `arch_sync_kernel_mappings` 重放；波及面同构的 BPF JIT/ftrace trampoline 一并覆盖 |
| T3 | Oops 时 show_dup_pte 打印"子树全 0"，误导排查走向"映射丢失" | 子树根挂 ktext PGD 项下充当**下一级**表（SV48=pud 级），walk 却用 pgd_index 索引；dup_pgd_present（后随死兜底链移除）同款错位 | 8c2ff8bdaa96：两处 walk 改 synthetic root entry，折叠级 offset 链按子树真实级别索引（sv39/48/57 通吃） |
| T5 | 调试内核（PREEMPT_COUNT+DEBUG_ATOMIC_SLEEP）chaos 首轮 boot+3s panic：scheduling-while-atomic WARN 后 U 态 fault 被误判 Fatal exception in interrupt | `__mmdrop` 从 finish_task_switch 的 mmdrop_sched/kick_drain 路径减掉最后 mm_count 时 preempt 仍关，`dupktext_mm_exit` 的 cancel_work_sync（__flush_work 无条件 might_sleep）在该窗口睡眠；prod（PREEMPT_COUNT=n）下 in_atomic() 恒 false 同样睡但不可观测（18h 压测无声通过即为佐证） | fork.c `dupktext_mmdrop_defer()`：__mmdrop 前钩，PREEMPT_COUNT 构建下 atomic 一律经 mm->async_put_work 把整个 __mmdrop 交给 kworker（复用 mmdrop_async 既有车辆）；PREEMPT_COUNT=n 编译期 no-op 保持 prod 行为不变 |
| T6 | 同调试构建 chaos 每轮 2 次 sleeping-function BUG：insmod → module_alloc → vmap 重放（arch_sync_kernel_mappings）持 vmap_area_lock 关中断下 GFP_PGTABLE_KERNEL 分配 | T2 修复的重放点被 vmalloc 原子区（vmap_area_lock + irqs off）调用，dup_pgd_copy 缺页表页时走可睡眠分配；prod 下同样静默 | dup_page_alloc_node 按 preemptible() 选 gfp：atomic 路径 GFP_ATOMIC\|__GFP_ZERO，失败落 arch_sync_kernel_mappings 既有的 failed-replay 契约（warn + 子树 stale 到下次 idempotent 全槽重放补齐；module 加载流程后续可睡眠 set_memory_* 重放必然再补一轮）；!PREEMPT_COUNT 保持 GFP_PGTABLE_KERNEL 不变 |
| T7 | 评审发现（静态论证，未观测现场）：PER_VMA_LOCK=y 下 node 表用户半顶层项可永久丢失——只持 VMA 锁的首触缺页装 `mm->pgd[idx]` 并 forward 进 BUILDING 表，forward 写（set_pgd 单字）恰落进建表 worker memcpy 同字 read→store 间隙时被覆盖；此后该范围经 node 表反复 fault（master 正常、硬件仍走 node 表）活锁。窗口 ns 级（18h 压测未命中），设计文档旧前提"缺页全程持 mmap_read_lock"在 PER_VMA_LOCK=y 下不成立 | 钩子生产者分两类锁域：mmap 读写锁生产者被 `mmap_write_lock` 填充窗口互斥；VMA 锁生产者在写锁域之外，其 forward 写与建表写构成同字双写竞态，输者即永久缺项。根因一句话：**采样与提交解耦**——把"读于安装前的 none"提交到 forward 之后 | 填充改单遍并立铁律：**采样为 none 的 master 值绝不写回**（`pgd_present(m)` 守卫，RVWMO 下 load 观测可乱序，采到 none 只说明 install 未传播到，跳过即让位给 forward 钩子）；present 才写且写值 = 当前 master 项，与 forward 写同值同向、两两可交换，任意交错终态 present+正确，窗口严格闭合；`n≠m` 比较与零页均为优化非承重。内核半由同遍直取 init_mm（权威源），装表后缺失由 vmalloc_fault 按 SATP 直修当前表 |

T5/T6 定因背景：2026-09-20 调试构建轮（用户批准的置信度提升动作）。
调试 config = prod config + DEBUG_ATOMIC_SLEEP/DEBUG_SG/SCHED_STACK_END_
CHECK/DEBUG_TIMEKEEPING/DEBUG_OBJECTS(+FREE)/DEBUG_CREDENTIALS/DEBUG_
NOTIFIERS/FORTIFY_SOURCE/PREEMPT_COUNT（diff 全集即此 10 项；RISCV_USER_
CFI/GCC_PLUGINS prod 也有，非 confound）。r2 调试内核 chaos r0 即触发
T5 panic（现场留档 bb_20260920_dbg_r0_panic.log.keep）；T5 修复后 r3 内核
panic 消失但暴露 T6（每轮 7→2 次签名收敛，堆栈换轨）；T6 修复后 r5 内核
6 轮 chaos 全绿（CHAOS_KERNEL_ERRS=0、loads=20/轮、pgdready~5400/轮、
零 sleeping-BUG/零 Oops/panic）。两个 bug 均为"prod 构建下不可观测、调试
构建首轮现形"的睡眠违规——验证了调试构建这步动作的价值。

T2 定因证据链：AUDIT 插桩证明子树 pud 全程 present（排除映射丢失）→
无条件 vmap 重放仍 fault（排除 mask 门控单因）→ master pte 现场 X 位在
（实锤权限位失同步）→ 修复后 20/20 轮归零。

## 12h 轮通过项（v2 判定模型时期，dupx2 T 系探针）

munmap 反向同步精度（外槽 RW/中槽 SIGSEGV）、fork/exit churn + 亲和性翻转、
SIGKILL 与建表 work 竞态（无 UAF）、madvise(DONTNEED) churn、PGD 槽位高频
map/unmap、exec 链跨 node、4-node 边界（MAX_DUP_PGD_NODES=16 内）、CPU
hotplug、模块双 node 执行、ftrace patch 镜像（cpu0/cpu1 条数正常）、
soak 20 轮单 boot、OOM（init 被杀 panic 属通用行为）、反向编译。

排除的假阳性：CLONE_THREAD 线程栈首写 SIGSEGV 系测试程序自身竞态
（wait4(-1,__WCLONE) 不能 reap CLONE_THREAD 子线程，leader 提前 munmap
线程栈）。

## v3.1 放置驱动重验（2026-09-10，dupmode M 系探针）

commit ba6532db8206（放置驱动重构）当轮已验：M1 pin-replica / M2
pin-mirror / M3 both-mask / M4 migrate-kick 全 PASS，off 全 inert，
`dupktext=auto` 报 unknown mode 保持关闭，正反向构建干净。

dupmode v2（本次测试链路整合）追加压力探针 M5-M9（反向同步精度 /
fork-churn / kill-in-flight / madvise-churn / pgd-churn），四轮验证
（2026-09-10，2n1c QEMU）：

| 轮次 | 结果 |
|---|---|
| on（M1-M9） | 全 PASS，MODE_KERNEL_ERRS=0 |
| off（M1-M9） | M1/M3/M4 FAIL（0 建表，符合预期）、压力项 PASS，0 异常 |
| chaos（模块 churn 20 轮 × dupmode 8 遍并发） | CHAOS_KERNEL_ERRS=0 |
| soak（M1-M9 × 20 遍单 boot） | SOAK_KERNEL_ERRS=0，Oops/LOCKUP/panic 计数 0 |

## 对抗轮（2026-09-10 夜，静态审计驱动，2n1c QEMU）

静态审计识别 4 个可疑窗口（kthread_use_mm 借表钉 kick 槽、exec 与
build 竞态、hotplug 后 per-CPU 残留、ftrace patch 副本原子性），
对应新增 dupmode M10-M13 探针 + 两个复合场景脚本；编译机 22:15-08:10
整夜断网，恢复后完成三轮：

| 轮次 | 内容 | 结果 |
|---|---|---|
| md_adv（M1-M13） | M10 生死 churn×200、M11 exec 竞态×40、M12 CLONE_VM 线程组双 CPU flap、M13 /proc 读取与建表并发 | 全 PASS，MODE_KERNEL_ERRS=0 |
| md_hpch | dupmode×4 ‖ 模块 churn×15 ‖ cpu1 热插拔×12 ‖ ftrace function/nop 开关×10 | HPCHAOS_KERNEL_ERRS=0 |
| md_exec | dupmode×3 ‖ taskset 绑核 exec 链×60（true/sync 交替） | EXECSTORM_KERNEL_ERRS=0 |

审计结论：4 个可疑窗口运行时均未复现异常。理论复核：
- kick 槽钉住风险被"槽忙即弃 + select 重进 NONE 分支自愈"吸收；
- exec 竞态由 mmgrab 引用钉住载体 + `__mmdrop` 的 `cancel_work_sync` 兜底；
- hotplug 后 `dup_last_pgd` 残留最坏后果是多发一次 local_flush_tlb_all（安全方向）；
- ftrace 副本写入在 text_mutex + preempt_disable 下，与 master patch 同序。

## 分支覆盖轮（2026-09-11 夜，基线 962fddd69f28，run_branch.sh 六变体 + ASID 轮）

针对当轮 8 个新 commit（kick 谓词收紧 `kernel_pgd` 门控、`create_dup_pgd`
的 `ktext_paddr` 早退、ASID/noasid flush 合一、`build_work` 尾部
`bitmap_empty` re-arm、REUSE 状态删除）逐分支构造场景：

| 轮次 | 拓扑/参数 | 覆盖分支 | 结果 |
|---|---|---|---|
| br_n4 | 4 node × 1 cpu（node0 镜像 + 3 副本） | 多槽扇出、bitmap re-arm、 多 node、4 < 16 边界 | 0 异常；M1-M4 FAIL 系探针写死 cpu1=node1 假设（4n 下 cpu1 仍是 node1，但 M1 轮询前漂到 node2 → 测试假设问题非内核）；2915 次建表 |
| br_tiny | node1 仅 64M（副本 ~192M 放不下） | `dupktext_reserve_replicas`（时名 reserve_dupktext）失败→`memblock_alloc_range_nid` fallback（exact_nid=false）→ 副本落在 node 范围外、`ktext_loaded` 仍置位、node1 照常建表（副本物理在远端，功能正确性不破坏） | 0 异常；M1-M7/M9-M13 全 PASS |
| br_tinyok | node1 256M（本地预留成功但紧张） | 本地预留成功路径 + 内存压力下建表 | 0 异常 |
| br_badparam | `dupktext=garbage` | `dupktext_setup` unknown-mode 分支：warn 后保持 off；off 下 debugfs 目录不创建（`dupktext_init` 早退） | 符合预期；0 异常 |
| br_ondbg | on + debugfs 深度 | layout/satp/addr 三文件：内核地址 walk（Node 1 pgd 指向本 node 子树模板）、用户地址 walk、`addr` 写端 EINVAL/E2BIG、并发读者 × dupmode | 全 PASS；0 异常 |
| br_offdbg | `dupktext=off` 显式 | off 路径 debugfs/探针全 inert | 符合预期；0 异常 |
| br_asid | 2n1c + ASID 16bit | flush 合一（17142b09b002/5a7ae5a85319）：25298 次建表 + 600 次 taskset 换根 + CLONE_VM 线程，`need_flush_tlb || commit()` 单次 flush 覆盖双需求 | 0 异常、0 lockup/stall |

反向编译检查：`./scripts/config -d DUPKTEXT && make olddefconfig` 全量
重编 EXIT_CODE=0（build-off）。

### 分支覆盖轮的 segfault 噪声定因（全部为测试程序自身竞态，非内核 bug）

七轮用户态 SIGSEGV 按地址精确归类（反汇编定因，dupmode.dis）：
- `0x10040000000`：M5 中槽探针——内存压力下 mmap 失败返回负 errno 假指针；
  该探针本就以 SIGSEGV 为 PASS 判据，M5 仍 PASS；
- `0x2`（sp=0x2）：M7 内层 `clone(SIGCHLD, 1<<1)` child_stack=0 共享父栈，
  父先于子行进覆盖返回帧，kill(q,9) 竞态下子在线程帧错位处取指——
  内核正确递送 SIGSEGV；
- `0x1111c`：同 M7，wait4 返回点写 st 的 sd 被共享栈冲掉；
- `0x639ce`（cause=c 指令 fault，epc==ra）：M12 的 0x20900 CLONE_THREAD
  兄弟线程在 leader 退出后跑飞（wait4 不能 reap CLONE_THREAD，dupx2 时期
  已记录的假阳性类别）。
CPU 分布两 node 均匀（57:66），与 node 表无关联；七轮内核侧
Oops/LOCKUP/panic/WARNING 计数均为 0。

## 测试链路（现役）

```sh
# 编译机 10.233.170.208，Image 为当前分支内核
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh on <tag>                    # M1-M13
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh off <tag>                   # off 应全 FAIL（0 建表）且 0 异常
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh on <tag> /bin/fcrunmode_chaos.sh     # 模块 churn 并发
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh on <tag> "/bin/fcrunmode_soak.sh 20" # soak
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh on <tag> /bin/fcrunmode_asid.sh      # ASID/fold flush 压力
# 分支覆盖六变体（run_branch.sh）：
sh /mnt/home/heyilin/dupktext_repro/run_branch.sh n4       <tag>  # 4 node 拓扑
sh /mnt/home/heyilin/dupktext_repro/run_branch.sh tiny     <tag>  # node1=64M 预留 fallback
sh /mnt/home/heyilin/dupktext_repro/run_branch.sh tinyok   <tag>  # node1=256M 本地预留紧
sh /mnt/home/heyilin/dupktext_repro/run_branch.sh badparam <tag>  # dupktext=garbage
sh /mnt/home/heyilin/dupktext_repro/run_branch.sh ondbg    <tag>  # debugfs 深度 + ASID churn
sh /mnt/home/heyilin/dupktext_repro/run_branch.sh offdbg   <tag>  # dupktext=off 显式
tr -d '\000' < /tmp/qemu_<tag>.log | grep -aE '\[M[0-9]+\]|MODE_DONE|KERNEL_ERRS|BRANCH.*DONE'
tr -d '\000' < /tmp/qemu_<tag>.log | grep -acE 'LOCKUP|Oops|panic'   # 应为 0
```

dupmode 拓扑假设：2 node × 1 CPU，cpu0=node0=镜像（内核镜像所在），
cpu1=node1=副本 node；`/proc/self/dupktext` 首字段为表计数。
裸程序坑（沿自 dupx2 时期）：`-nostdlib -nostartfiles -static -O2
-march=rv64imafdc -mabi=lp64d` 不带 vector（RISCV_ISA_V=n 下 ifunc 选
vector 版会 SIGILL）；`rdcycle` 特权态读用户态 SIGILL，计时用 `rdtime`；
syscall 包装绑满 a0-a5+a7；cpio 必须在 rootfs 目录内打包。
