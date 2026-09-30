# dupktext 验证总结（异常场景 12h 轮 + 修复轮 + 放置驱动重验 + 分支覆盖轮 + F 系定向复现轮 + G 轮同步复验）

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

## F 系定向复现轮（2026-09-22/23，基线 c86d394 → 3-commit 修复栈）

背景：T7 修复（c86d394）7.5h 压测零异常后，代码评审发现压测干净
不构成安全证明——`pgd_present()` 在 p4d 折叠进 pgd（sv39/sv48，
含全部压测配置 sv57=off→SV48）时是通用恒真占位符
（pgtable-64.h:361-367），c86d394 的 T7 present-guard 实为死代码。
本轮方法：**boot 参数插桩拉宽窗口**（`dupktext_stall_us=<fill>,<hook>`，
udelay 默认 0）+ 探针 dupmode v3.5 新增 M20/M21 + 修复后同几何归零。

### 结论表

| # | 现象 | 根因 | 处置 |
|---|---|---|---|
| F1 | fill 循环条件 store 无有效守卫：采样-提交间隙内 VMA-lock fault 的 forward 安装可被 stale-none 提交覆盖，表 READY 后该槽永久缺项（后续 fault 只修 mm->pgd，下层全 present 无 alloc 尾无 forward → 理论活锁） | guard 用 pgd_present()（折叠下恒真）+ 提交无条件 `if (n != m) store m` | c263dc76：裸 Valid 位测试 `m.pgd & _PAGE_PRESENT`（用户半 master 槽非 0 即下一级表指针，各折叠模式精确）；20ms/25ms 雨奏几何未抓到活锁实锤（窗口对齐难度高），修复为构造性闭合 |
| F2 | **已实锤复现**：READY node 表持久映射已释放页——munmap 后读该区间**不 fault 且读回数据**（写 0x3333 读回 0x3333，经 node 表走 stale pud） | forward hook（__p*p_alloc 尾，VMA 锁域/mmap 写锁域外）"读 master→写 dup 表"非原子；并发 munmap（mmap 写锁）pgd_clear+free_pgtables 嵌入间隙，stale-present 残存于 sync_pgd_clear 扫描之后 | 815ee4e7：hook store、build fill 每槽提交、sync_pgd_clear 三方全部持 per-node pgd_lock（锁内采样 master），cleared 槽不可能被在途采样复活。**阳性对照**：坏内核+stall 3/3 轮命中（bb_20260923_f2_broken_stall_r11..13）；**修复归零**：同几何 0/8+ 轮（v1/v2/v5/v6/v8-v10/v12-v15/v19/v20/v22/v23/v26-v28） |
| F3 | killed-build 分支 `free_page`+unpublish 与 lockless hook 采样-写窗口构成 UAF | mmap_write_lock_killable 被信号打断时释放半建表；hook 可能已采样旧指针 | c263dc76：killed 分支不 free 不 unpublish，页留作 spare（NONE 期间 hooks 继续维护，唯一 freer 是 mm_exit 且在 cancel_work_sync+mm_users==0 后）——**构造性消除 free**。补充定因：killed 分支实际不可达——mmap_write_lock_killable 的等待者是 kworker（dupktext_build_work），kworker 不受用户信号，killable 唤醒无触发源；F3 属理论暴露。KASAN 验证：修复版内核 + KASAN + M21 40×kill 风暴 + M20 全套 + stall=2000,2000 **全绿零 KASAN 报告**（bb_20260923_kasan_clean_r4）；坏内核+KASAN+M21v2（父进程随机延迟击杀版）同几何阴性（与"killed 分支不可达"分析一致） |
| F4 | kick 单槽 busy 丢弃疑似活性缺口 | — | **判非 bug**：drain 在每个 finish_task_switch 必消费（同 CPU 单消费者），槽 busy 窗口仅一次切换；被丢请求在下次 switch_mm（prev≠next 时 select 必重入 NONE 分支）重记，且 recheck+compensate 兜底 current；T 饿死需"槽永busy且T永为incoming"矛盾条件。未修 |

### 探针资产（dupmode v3.5，编入 rootfs_dupmode.cpio.gz）

- **M20a fill-vs-fwd**：子进程先绑 cpu1 触发建表 kick，等 /proc 槽位出
  `B`（BUILDING）后按 25ms（rdtime 忙等，nanosleep 受 HZ=250 粒度限制
  不可用）节奏对 200 个 1GB 跨度预映射区逐个首触——安装"降雨"覆盖 fill
  光标整个爬行过程（fill 窗口 k=[20k,40k]ms，雨 k=25k ms 恒落窗内）；
  READY 后全量校验哨兵。F1 命中形态=校验读活锁（boot 级可观测）。
- **M20b fwd-vs-clear**：同 mm 双线程（clone VM|FS|FILES）；A 循环
  remap chunk4+chunk8 并首触（hook 触发后被 <hook> stall 挂住）、等
  4ms、读已 munmap 的 chunk6；B 死循环 munmap 两 chunk。**epoch 判别**
  （m20_a/b_epoch 共享计数）：仅当观测读前后 B 的 munmap 对数递增
  （chunk 确在 remap 之后被 B 拆除）才判 F2 HIT——否则 A 自己 remap 的
  新 VMA 合法服务该访问（良性探针竞态，曾致 v22 一轮假阳性）。
- **M21 kill-vs-build**：子进程绑 cpu1 等 READY 后无限首触循环（每次
  触发 forward hook 被 <hook> stall），父进程随机 1-9ms 延迟 SIGKILL；
  40 轮。注：自杀版（旧 M21）结构上打不中 F3（信号在用户态返回点递
  送，进程不可能死在自己的 hook 内）。
- 坑记录：QEMU riscv timebase=10MHz（rdtime 忙等常数按 10^7/s 算）；
  HZ=250 下 msleep 最小粒度 4ms；ko 必须随内核重建（module_layout
  版本失配 → M15/M17/M19 全 FAIL rc=3/fffffff8）；M21 探针绑核必须
  在 poll_slots 之前（否则子进程落在镜像 node 永不建表、静默超时）。

### Kconfig 脆弱点（本轮踩坑）

`HIGHMEM`（riscv Kconfig default y）× `NUMA` × `SPARSEMEM_VMEMMAP`
组合触发 arch/riscv/mm/init.c:194 `#error`；`make olddefconfig` 会把
HIGHMEM 重新拉起并可能丢 `# CONFIG_DUPKTEXT is not set`→CONFIG_DUPKTEXT=y
行。208 的 .config 已固定为 HIGHMEM=n + DUPKTEXT=y；改 config 后**不要
再跑 olddefconfig**，或改完用 python/sed 精确回写再直接 make。

### 修复提交（208 pr-duptext，未 push）

```
3bba2c83ad81 riscv: mm: dupktext: add dupktext_stall_us debug knobs to widen race windows
815ee4e7fa27 riscv: mm: dupktext: serialize forward hooks and build fill under the node pgd_lock
c263dc766bc6 riscv: mm: dupktext: test the raw Valid bit in the fill guard and keep killed-build pages as spares
c86d39428512 riscv: mm: dupktext: fill node tables in one condition-store pass   (基线)
```

交付物（/mnt/home/heyilin/dupktext_repro/）：Image `8fe4c3ab`（prod，
3-commit 栈）+ rootfs `c558897f`（dupmode v3.5 + 匹配 ko），
stall=0/2000/20000 全套 M1-M21 全 PASS（bb_20260923_prod_final_m1m21）。
归档：`bb_20260922_f2_hit`（坏内核首轮 F2 现场）、`bb_20260922_f2fix_v1`
、`bb_20260923_f2_broken_stall_r11..13`（阳性 3/3）、`bb_20260923_f2fix_*
`、`bb_20260923_kasan_clean_r4`（修复版 KASAN 全绿）、`bb_20260923_prod_
final_m1m21`（最终全绿）等 20+ 个 .log.keep。

### T5/T6 原始定因记录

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

## G 轮同步复验与探针假挂死排查（2026-09-28，基线 300e37d2abb8 = F 系修复栈）

F 系修复栈整理入本地 pr-duptext（4356e7b5 串行化 + 300e37d2 文档）后，
从本地 HEAD 同步 208 重建（Image md5 `27746c5b`，零插桩纯代码）跑"发现
更多问题"导向的验证矩阵。g3 轮出现 guest 静默挂死，排查定论：**内核零
新问题，挂死与全部 SIGSEGV 均为测试程序 dupmode v3.5 自身缺陷**。

### 验证矩阵

| 轮次 | 内容 | 结果 |
|---|---|---|
| g1 | 纯 HEAD + dupmode v3.5 M1-M21（on 模式） | 全 PASS，0 内核异常 |
| g2chaos | 模块 churn × dupmode 并发 | CHAOS_KERNEL_ERRS=0 |
| g3asid | ASID 压测 runner（fcrunmode_asid.sh：40 dupmode 串行 + 600 taskset ping-pong + 200 CLONE_VM flap） | t=1873.4s 后 guest 静默，vCPU1 TCG 线程满转 49min → 触发排查 |
| g4dbg | 调试构建（T5/T6 十项 config）+ 同 runner | 5.8h 完整通过（概率性未复现，排除内核随机竞态方向） |
| g5 | **dupmode v3.6（探针修复）** + 同 runner | 40 实例 1487s 全部完成，干净 powerdown，ASID_KERNEL_ERRS=0 |

### g3 挂死定因链（探针三缺陷 → v3.6 修复）

1. **M20b 线程 B 标志错误（主因）**：`clone(CLONE_VM|SIGCHLD, ...)` 缺
   CLONE_THREAD——B 是独立进程而非线程；A 死于 SEGV 后 `m20_go` 未清
   零，B 被 init 收养成孤儿**死循环 munmap、pin cpu1、100% CPU**，把
   同 pin cpu1 的 dupmode 主进程挤死 → 后续实例全部停滞（loaded 停在
   50/200）。v3.6：改 `CLONE_VM|CLONE_FS|CLONE_FILES`，A 结束时清
   `m20_go` + 延时自退。
2. **parent 判读折叠丢失信号位**：`st >>= 8` 先于信号判读，child 死于
   SIGSEGV(11) 被静默当 PASS。v3.6：先取 `sig = st & 0x7f` 再右移，
   sig==11 计入 `m20b_segv` 不判 FAIL（观察写撞 munmap 洞是内核正确路径）。
3. **M21 索引越界**：`p[(k & 1023) * 16384]` 最大 128MB > 64MB mmap，
   k≥512 必 OOB SEGV，child 先于父 kill 死亡、kill 窗口失效。v3.6：改
   `k & 511`。

排查方法论：perf 采 vCPU 线程——`riscv_get_tb_cpu_state`+tb_lookup 高
（用户态满转）、csrrw 仅 2.6%、do_interrupt 1%、无 softlockup
（SOFTLOCKUP_DETECTOR=y 未触发）= 非内核态锁死，直指用户态死循环。

SIGSEGV 全量定性（g3 88 次/10 实例 ≈ g5 318 次/40 实例，同量级）：M5
中槽探针（SIGSEGV 即 PASS 判据，epc 0x12516）+ M20b 观察写撞 munmap
洞（epc 0x12938，内核正确递送）。修复前后频率一致，证实均为探针预期
路径而非内核行为。

### G 轮交付与资产分支

- 探针 dupmode v3.6（4 处修复，`m20b_segv` 显式计数）+ 匹配 ko →
  rootfs_dupmode_v36.cpio.gz；v3.5 备份 dupmode.c.v35.bak（md5 f06f8387）。
- **测试代码分支 `dupktext-tests`**（自 300e37d2abb8 分出，不进 Gerrit
  代码线）：probes/{dupmode.c, benchcheck.c}、modules/{dupmod.c,
  dupdiag.c, Makefile}、runners/{run_dupmode.sh, run_topo.sh,
  run_branch.sh, run_freeze_hunt.sh, fcrunmode_asid.sh}、patches/（F 系
  stall 插桩 0001-0003 备份）+ README。
- 归档：bb_20260928_{resync_g1, resync_g2chaos, g3asid_sigsegv,
  g4dbg_full_5p8h, g5_v36_clean}.log.keep。

## H 轮填充窗口锁降级复验（2026-09-29，基线 2cf50e600ac6 + 读锁改动）

改动：`dupktext_build_one` 填充窗口 `mmap_write_lock_killable` →
`mmap_read_lock_killable`（`mmap_write_unlock` → `mmap_read_unlock`）。
依据：填充对 mmap 锁的唯一正确性依赖是"循环期间无顶层拆除"——
free_pgtables → pgd_clear 走写侧，读侧即最小充分排除；持读锁的安装型
分配（mmap/GUP/持读锁缺页）与 VMA 锁 fault 一样只安装顶层项（master
单调性不破坏），加入同一交换集（裸 Valid 位守卫 + pgd_lock 串行化不变）。
killed 分支 spare 页语义不变（down_read_killable 同样可被信号打断）；
锁序 mmap_lock → pgd_lock 单向、无反向嵌套；填充不碰 VMA 无需
vma_end_write_all 配对。

| 轮次 | 内容 | 结果 |
|---|---|---|
| h1 | on 全套 M1-M21（stall=0） | 27 项全 PASS，MODE_KERNEL_ERRS=0，LOCKUP/Oops/panic=0 |
| h2 | asid 压测 runner × 5.8h（stall=0 回归，stall 插桩 Image） | ASID_DONE + 干净 powerdown；320 SIGSEGV 全为 M5/M20b 已知探针路径；0 内核异常；9198 次建表 |
| h3 | **F2/F1 定向窗口**：dupktext_stall_us=2000,2000 + M20a/M20b/M21 | 全 PASS（fill/hook 窗口各拉宽到 2ms 仍归零）——读锁下 pgd_lock 串行化 + 裸 Valid 位守卫继续闭合；8 SIGSEGV 均为已知路径 |
| h3b | off 模式回归 | 建表类 M1/M3/M4/M7 等按预期 FAIL（0 建表）、压力项 PASS；0 异常 |
| h4 | chaos（模块 churn × dupmode 并发，纯读锁 Image） | CHAOS_KERNEL_ERRS=0；1647 次建表；64 SIGSEGV 均为已知路径；0 内核异常 |
| h5 | asid 压测 runner × 5.9h（纯读锁 Image） | 首跑因 208 整机断连维护窗口丢失（/tmp 清空），重发 h5r：ASID_DONE + 干净 powerdown（21211s）；320 SIGSEGV 已知路径；9346 次建表；0 内核异常 |
| h6 | 反向编译（DUPKTEXT=n 全量重编） | EXIT_CODE=0（首次失败系 olddefconfig 拉回 HIGHMEM 撞 init.c:194 #error 的已知 Kconfig 坑，与改动无关；恢复 HIGHMEM=n 后通过，零 error） |
| h6b | config 往返后 on 全套复跑（ko 随内核重编后） | 27 项全 PASS，MODE_KERNEL_ERRS=0（首轮 M15/M17/M19 FAIL 系 ko module_layout 失配已知坑，ko 重编 + rootfs 重打后归零） |

结论：**填充窗口写锁 → 读锁降级验证通过**。安装型并发（读锁分配器 + VMA 锁
fault）与填充并发的交换集论证在 stall=2000,2000 放大与 12h 级 asid/chaos
压测下均未破。归档：bb_20260929_h{2,3,3b,4}_readlock_*.log.keep、
bb_20260930_h5r_readlock_asid / h6_config_roundtrip / h6b_final_smoke.log.keep。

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
