# T4（kick 请求永久饥饿）定位与验证全流程 —— 零基础手动复现指南

> 对应 iCenter《验证bug记录》：dupktext 特性 T4 号缺陷。
> 缺陷：绑核到副本 node 的单任务进程，建表请求被丢弃后**永久饥饿**——表现为该 node 上建表全系统冻结（实测 11.4s），直到外来任务迁入才解冻。
> 修复：commit `9f99b7c4d6c1`（修复后 40 连续 boot 零复现；修复前基线 16 轮 4 中 ≈ 25%）。
> 本文档面向**没有内核页表/QEMU 经验**的读者：每条命令标注了在哪台机器执行，每个判断都给出真实日志佐证。

---

## 0. 预备知识（读懂后文所需的最小概念集）

| 概念 | 一句话解释 |
|---|---|
| **mm（mm_struct）** | 进程的"地址空间账本"。每个用户进程一个，内核用它管理页表。 |
| **PGD / 页表** | 虚拟地址→物理地址的多级翻译表，PGD 是最顶层。`mm->pgd` 是这张表的入口。 |
| **SATP** | RISC-V 的"当前页表基址"寄存器。CPU 取指/访存都按它指向的页表翻译。**整个 CPU 只有一个 SATP**（与 arm64 有 TTBR0/TTBR1 两个不同）。 |
| **dupktext 特性** | 把内核文本复制到每个 NUMA node 一份，让进程在本地 node 取指，减少跨 node 延迟。做法：给 mm 挂多张 PGD（每 node 一张），调度时按 CPU 所在 node 选表。 |
| **副本 node / 镜像 node** | boot 时内核镜像落在的 node 叫镜像 node（不用建副本表）；其他 node 是副本 node（要建副本表）。本复现拓扑：node0=镜像，node1=副本。 |
| **建表流水线** | 进程第一次到访某副本 node 时需要建该 node 的 PGD。链路是：`dupktext_select()`（选表，原子上下文）→ 发现没有表 → 记入 **per-CPU kick 槽**（不能当场建，原子上下文禁止睡眠/queue_work）→ 调度器 `finish_task_switch()` 里的 `dupktext_kick_drain()` 取走槽内容 → 丢给 workqueue **异步建表**。 |
| **kick 槽（单槽）** | 每 CPU 一个待办槽位，状态 NONE→BUILDING→READY。槽忙时新请求**直接丢弃**，原设计假设"下次 switch_mm 会重新记上"（本 bug 正是击穿了这个假设）。 |
| **idle 借用 active_mm** | CPU 上没有用户任务时进入 idle，但 SATP 不能乱切，于是 idle "借用"上一个任务（或指定任务）的 mm 当 active_mm——**页表寄存器不动**。 |
| **switch_mm 的 prev==next 短路** | `switch_mm(prev, next)` 若前后 mm 相同就直接 return（上游优化，语义正确：表没变没必要重切）。**select 挂在短路之后**，所以短路时 select 永不执行。 |
| **饥饿（starvation）** | 一个请求永远等不到服务。这里指：建表请求被丢一次后，再也没人重新提交。 |

**本 bug 一句话剧透**：单任务独占 CPU 时，任务每次睡→醒都走 "idle 借用它的 mm" 路径，醒来时 `prev == next` 成立 → `switch_mm` 短路 → select 不跑 → 被丢弃的那次建表请求**永远无人重记**。

---

## 1. 实验环境

| 项 | 值 |
|---|---|
| 定位/复现机 | 远程编译机 `root@10.233.170.208`（下文标注【208】；本地机器只用来改代码，不做任何编译验证） |
| 内核源码树 | 【208】`/mnt/home/heyilin/rvck`（与本地仓库同分支） |
| 复现材料目录 | 【208】`/mnt/home/heyilin/dupktext_repro/`（**持久目录，勿放 /tmp，会被清**） |
| QEMU / opensbi | 【208】`/mnt/home/heyilin/Image_qemu/` |
| 复现拓扑 | 2 NUMA node × 每 node 1 CPU，每 node 2G 内存（node0=镜像、node1=副本） |
| 特性开关 | 内编译进内核（`CONFIG_DUPKTEXT=y`），boot 参数 `dupktext=on` 显式开启 |
| 核心探针 | `dupmode.c`（M1-M13 行为探针，`-nostdlib` 裸 syscall 程序，已编进 `rootfs_dupmode.cpio.gz`） |

三个关键脚本（都在 `/mnt/home/heyilin/dupktext_repro/`）：

- `run_dupmode.sh <on|off> <tag>` —— 单次 boot 跑 M1-M9 探针，串口日志写 `/tmp/qemu_<tag>.log`；
- `run_freeze_hunt.sh N` —— 连续 N 轮跑上面这个，**自动保留命中 FROZEN 的日志**为 `freeze_hit_<轮次>.log`，汇总写 `freeze_hunt.log`；
- `run_topo.sh <nodes> <cpuper> <tag>` —— 性能基准拓扑 runner（与本 bug 复现关系不大，用于对照）。

---

## 2. 第一步：复现 bug（修复前内核，预期 ~25% 命中）

### 2.1 准备修复前（pre-fix）的内核镜像

bug 在 commit `9f99b7c4d6c1` 被修复，所以复现要用它的**父提交**编译：

```sh
# 【208】
cd /mnt/home/heyilin/rvck
git checkout 9f99b7c4d6c1^          # 即 a9ca9e50b201（修复前最后一个提交）
grep CONFIG_DUPKTEXT .config        # 应看到 CONFIG_DUPKTEXT=y；若无：
#   ./scripts/config -e DUPKTEXT && make olddefconfig

make CROSS_COMPILE=/tools/riscv64_gcc14.3.0_glibc2.38.0_fp/bin/riscv64-unknown-linux-gnu- \
     ARCH=riscv -j180
# 产物：arch/riscv/boot/Image
```

把它放到复现目录并**先备份现有 Image**（runner 写死了用 `/mnt/home/heyilin/dupktext_repro/Image` 这个路径）：

```sh
# 【208】
cp /mnt/home/heyilin/dupktext_repro/Image /mnt/home/heyilin/dupktext_repro/Image.keep
cp /mnt/home/heyilin/rvck/arch/riscv/boot/Image /mnt/home/heyilin/dupktext_repro/Image
```

### 2.2 单轮感受：跑一次 M1 探针

```sh
# 【208】
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh on m1_try
sleep 95                                             # boot + 探针约 95s 自行 poweroff
tr -d '\000' < /tmp/qemu_m1_try.log | grep -aE '^\[M|FROZEN'
```

> **为什么要 `tr -d '\000'`**：串口日志里混有大量 NUL 字节，直接 grep 会漏配，先删掉再看。这是本项目所有日志分析的固定前置动作。

两种结果都属正常（bug 是竞态，命中率约 17%~25%）：

- 命中冻结时：
  ```
  [M1] FROZEN - sysrq dump follows
  [M1] pin-replica: FAIL n=0
  ```
- 正常时（多数轮）：
  ```
  [M1] pin-replica: PASS n=1 1:R
  ```

M1 在干什么（读 dupmode.c 的 `probe_m1`）：**父进程先把自己绑到 cpu1，再 fork**；子进程继承 `{cpu1}` 掩码，是"单任务独占副本 node CPU"的标准目标场景；子进程反复读 `/proc/self/dupktext`，最多等 10 秒，看 node1 的槽位是否出现 `R`（READY，表已建好）。超时即判 FROZEN，并自动打开全量 sysrq、往 `/proc/sysrq-trigger` 写 `w`（阻塞任务）和 `t`（全任务栈），把现场留进串口日志——这正是下一步定位的原料。

### 2.3 批量复现：过夜猎手

单轮碰运气不如批量扫。`run_freeze_hunt.sh` 每轮 95 秒、自动留证：

```sh
# 【208】后台跑 16 轮（约 25 分钟）
setsid sh -c 'sh /mnt/home/heyilin/dupktext_repro/run_freeze_hunt.sh 16' &
```

结束后看汇总：

```sh
# 【208】
cat /mnt/home/heyilin/dupktext_repro/freeze_hunt.log
# 本次定位时的真实读数：
#   0914-21:23 DONE rounds=16 hits=4
ls /mnt/home/heyilin/dupktext_repro/freeze_hit_*.log
#   freeze_hit_8.log  freeze_hit_11.log  freeze_hit_13.log  freeze_hit_16.log
```

**判读**：16 轮中 4 轮 FROZEN（25%）→ 稳定可复现，可以进入定位。历史上还出现过部分探针版本 20 连不中的情况——**竞态窗口对二进制布局/时序敏感，"没中"不等于"没有"**。

> ⚠️ 排除"慢"假设：M1 的等待上限是 10s。最初曾把 FAIL 误判成"建表慢/抖动"，用"10s 超时后继续观察到 11.4s 仍无表"的判别实验证明不是慢，是**彻底没人建**，才转向饥饿方向。

---

## 3. 第二步：定位（三步法，每步都有数据）

定位思路：先排除"执行体卡死"（sysrq 全栈），再用**流水线分段计数器**钉死断点在哪一级，最后回源码闭环。

### 3.1 第一步：sysrq 全栈 —— 排除 worker 卡死

**做什么**：2.2 节的 FROZEN 日志尾部已经带了探针自动触发的 sysrq dump（`w`=列出阻塞任务、`t`=dump 全部 68 个任务栈）。

```sh
# 【208】分析 FROZEN 日志的任务栈部分
tr -d '\000' < freeze_hit_16.log | grep -aA3 'SysRq' | head -40
tr -d '\000' < freeze_hit_16.log | grep -aE 'kworker|build|mmap_write|queue_work' | head
```

**看什么 / 结论**：冻结时刻 dump 了 68 个任务，**没有任何栈帧处于 build / mmap_write / queue_work 路径，没有 worker 持有阻塞锁**。
→ **排除 workqueue 饿死/死锁方向**。即：不是"有人想建但建不动"，而是"压根没人提交建表请求"。同时冻结期 `cat /proc/<pid>/dupktext` 的槽位一直是 `1:N`（NONE），旁证请求从未进入流水线。

### 3.2 第二步：五级流水线计数器 —— 钉死断点（本案例的决胜手段）

**做什么**：在内核里打**临时诊断补丁**（定位用，不随修复提交），沿流水线埋 5 个原子计数器，每 3 秒把读数打点到 dmesg：

```
raise  = dupktext_kick_raise 入口     ← select 调用，请求进入流水线的唯一入口
drop   = 槽忙被丢弃
drain  = finish_task_switch 消费槽
queue  = 递交 workqueue
build  = 表真正建成
```

补丁形态（示意，加在 `arch/riscv/mm/dup_pgd.c`，另需一个 3s 定时打印点）：

```c
static atomic_t dbg_raise, dbg_drop, dbg_drain, dbg_queue, dbg_build;
/* raise():   atomic_inc(&dbg_raise); 槽忙分支里 atomic_inc(&dbg_drop); */
/* drain():   atomic_inc(&dbg_drain); queue_build 成功后 atomic_inc(&dbg_queue); */
/* build_one() 成功返回前: atomic_inc(&dbg_build); */
/* 打点（3s 周期，如 timer/workqueue）:
   pr_info("dbg:R=%d D=%d N=%d Q=%d B=%d", ...各计数器差值或累计...); */
```

重编 pre-fix 内核后再跑 2.2，抓一次命中样本，dmesg 时间线（真实数据）：

```
 4.8s / 7.9s / 11.0s / 14.1s:   R=6    D=1  N=5    Q=5    B=5     ← 冻结期 R 纹丝不动
17.1s（解冻后）:                R=517  D=1  N=516  Q=516  B=498   ← 井喷
```

**怎么读**（零基础版）：

1. `D=1`：整个生命周期只有一笔请求被丢弃——就是 M1 那个进程 boot 期槽位竞争时被丢的那笔；
2. 冻结期（4.8s~14.1s）**R 死在 6**：连"请求到达入口"这件事都不再发生。断点在 `select → kick_raise` 之前，且**不是下游积压**（下游 N/Q/B 一致，无落差）；
3. 17.1s 的井喷（3 秒内 R +511、B +498）：说明需求一直在积压，一旦入口恢复立刻洪泛——**入口被系统性短路**，而不是负载消失；
4. 解冻时刻与串口日志里的跨 CPU 迁移事件（M4 探针从 cpu0 迁入 cpu1）**逐样本重合**——外来任务迁入使 CPU 上出现 `prev != next` 的真切换，select 恢复执行。

→ 结论收敛到：**kick_raise 不再被调用 = select 不再被调用 = switch_mm 不再走到 select**。

### 3.3 第三步：源码闭环 —— 找到短路点

打开 `arch/riscv/mm/context.c`（当前分支约 400 行，定位时为 375 行附近）：

```c
void switch_mm(struct mm_struct *prev, struct mm_struct *next, ...)
{
	...
	if (unlikely(prev == next))     /* ← 上游优化：同一 mm 直接返回 */
		return;
	...                              /* set_mm → dupktext_select() 挂在短路之后 */
}
```

而单任务独占 CPU 的调度轨迹是（**为什么单任务场景 prev 恒等于 next**）：

```
任务 T 睡去 → CPU 进入 idle，idle 借用 T 的 mm 作 active_mm（SATP 不动，页表没换）
任务 T 醒来 → switch_mm_irqs_off(idle->active_mm == T->mm, T->mm)
            → prev == next → 短路 return → select 永不执行 → 被丢的请求永不重记
```

三步证据链闭合：sysrq 排除执行体卡死 → 计数器钉死"入口没流量" → 源码指出入口被 `prev==next` 短路挡死。

---

## 4. 根因（写进 commit message 的版本）

**跨层未成文契约失效**。per-CPU 单槽的"丢弃-自愈"模型隐含假设："select 每次调度都会执行，被丢的请求必然被重记"。`switch_mm` 的 `prev == next` 短路（本身完全正确的上游优化）使该假设失效。

**触发三条件，缺一不可**：
1. boot 期槽竞争使 T 的**唯一一次**真实 raise 被丢弃（计数器里那笔 `D=1`）；
2. 此后该 CPU 仅剩 T 一个用户 mm（永远走 idle 借用路径）；
3. 无外来任务迁入。

①+②+③ ⇒ 永久饥饿。

**两个关键观感疑问**：
- *为什么表现为"全系统冻结"？* 镜像 node（node0）本来就不建表，所以"cpu1 的建表停了"在 `/proc` 观测上等价于"全系统没动静"。实测冻结 11.4s，直到一次跨 CPU 迁移才解冻。
- *为什么藏了这么久？* 命中窗口 ~25% 且对二进制布局敏感，普通回归时好时坏，极易被当成"抖动"放过（本次最初也被误判）。

---

## 5. 修复（commit `9f99b7c4d6c1`）

**核心思想**：自愈点从 `switch_mm`（会被短路跳过）搬到 `finish_task_switch`（每次调度**无条件到达**）。`arch/riscv/mm/dup_pgd.c` 三处改动：

```c
static DEFINE_PER_CPU(bool, dupktext_recheck);          /* ① sticky 标志 */

static void dupktext_kick_raise(struct mm_struct *mm, int idx)
{
	if (this_cpu_read(dupktext_kick.mm)) {
		this_cpu_write(dupktext_recheck, true);  /* ② 丢弃时留痕，不再纯丢 */
		return;
	}
	...
}

void dupktext_kick_drain(void)                           /* ③ 挂在 finish_task_switch，
                                                            不受 switch_mm 短路影响 */
{
	...
	if (!mm) {
		if (unlikely(this_cpu_read(dupktext_recheck)))
			dupktext_kick_compensate();      /* 见标志 → 对 current 迟到补偿 */
		return;
	}
	...
}

static void dupktext_kick_compensate(void)
{
	struct mm_struct *mm = current->mm;
	if (!mm) return;                                 /* kthread 无可服务 */
	idx = cpu_to_node(smp_processor_id());
	d = READ_ONCE(mm->dupktext);
	if (d && atomic_read(&d->node_state[idx]) == DUPKTEXT_NONE &&
	    dup_node_wants_table(idx))
		dupktext_queue_build(d, idx);            /* 槽位仍 NONE 且谓词命中才补 */
}
```

四个设计要点（零基础解释）：

| 要点 | 为什么 |
|---|---|
| 补偿目标是 **current 的 mm** | 谁在跑补谁：正在运行的任务自己持有 `mm_users`，**无需 mmgrab/mmdrop 额外引用计数**，不引入新的生命周期风险。 |
| 补偿是**幂等**的 | `queue_build` 内部用 `node_state` 的 `test_and_set` 去重，同一 node 至多一个构建者；标志不清除导致每次调度重复进来，也只是白查几个 load。 |
| 标志**永不清除**（sticky） | 有意的权衡：发生过丢弃的 CPU 此后每次调度多付几次 load 检查，换取"饥饿在结构上不可能"；从未丢弃的系统零开销。 |
| 谓词照常把关 | `ktext_loaded && kernel_pgd` 等条件不放松，镜像 node、非法状态一律不补。 |

---

## 6. 验证修复（三条独立证据）

### 6.1 编译双向干净

```sh
# 【208】正向（DUPKTEXT=y）
cd /mnt/home/heyilin/rvck && git checkout 9f99b7c4d6c1
make CROSS_COMPILE=/tools/riscv64_gcc14.3.0_glibc2.38.0_fp/bin/riscv64-unknown-linux-gnu- ARCH=riscv -j180

# 【208】反向（DUPKTEXT=n 零破坏检查，通用内核改动必须过这一关）
./scripts/config -d DUPKTEXT && make olddefconfig
make CROSS_COMPILE=/tools/riscv64_gcc14.3.0_glibc2.38.0_fp/bin/riscv64-unknown-linux-gnu- ARCH=riscv -j180
# 完成后记得恢复：./scripts/config -e DUPKTEXT && make olddefconfig
```

### 6.2 修复版镜像 → 40 连续 boot 零冻结

```sh
# 【208】把修复版 Image 放进复现目录
cp arch/riscv/boot/Image /mnt/home/heyilin/dupktext_repro/Image

setsid sh -c 'sh /mnt/home/heyilin/dupktext_repro/run_freeze_hunt.sh 40' &
# 约 65 分钟后：
cat /mnt/home/heyilin/dupktext_repro/freeze_hunt.log
# 预期： DONE rounds=40 hits=0     （修复前基线：rounds=16 hits=4）
ls freeze_hit_*.log                        # 预期：无新增文件
```

### 6.3 M1-M13 全套行为探针 PASS + on/off 对照

```sh
# 【208】on 模式（特性开，M1-M9 + 对抗组 M10-M13）
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh on fixcheck && sleep 95
tr -d '\000' < /tmp/qemu_fixcheck.log | grep -aE 'PASS|FAIL|FROZEN'
# 预期：M1..M13 全 PASS，无 FROZEN；M5 是故意 SIGSEGV 的反向自证用例，按脚本口径判

# 【208】off 模式（特性关，确认缺省静止路径不受影响）
sh /mnt/home/heyilin/dupktext_repro/run_dupmode.sh off fixoff && sleep 95
tr -d '\000' < /tmp/qemu_fixoff.log | grep -aE 'PASS|FAIL|FROZEN|BUG|Oops'
```

本次修复验证的真实结果：**40 连续 boot 零冻结；M1-M13 全 PASS；正反双向编译干净**。

---

## 7. 踩坑清单（复现时大概率会撞上的坑）

| 坑 | 症状 | 正确姿势 |
|---|---|---|
| 串口日志含 NUL | grep 匹配不到明明存在的内容 | 一律先 `tr -d '\000' < log \| grep ...` |
| 共享编译机误杀 | 编译机是多用户共享的，**严禁** `pkill qemu` 类 blanket kill | 只杀自己启动的实例：按启动时记下的 PID 或自己的唯一日志路径精确匹配 |
| 材料放 /tmp | 复现脚本/镜像莫名消失 | 一切复现材料放 `/mnt/home/heyilin/dupktext_repro/`（持久），/tmp 只放可丢弃日志 |
| cpio 多层目录 | boot 报 VFS 找不到 /init → panic | 打包必须 `cd rootfs目录内` 再 `find . \| cpio -o -H newc \| gzip -9` |
| 裸 syscall 程序编译 | 用户态 SIGILL / syscall 参数错乱 | `-nostdlib -nostartfiles -static -O2 -march=rv64imafdc -mabi=lp64d`（**不带 vector**）；计时用 `rdtime`（`rdcycle` 是特权指令会 SIGILL）；syscall 包装绑满 a0-a5+a7 六寄存器 |
| **诊断工具语法碰撞** | 探针假阳性、掩盖 FROZEN | 本例中 `/proc` 调试尾巴 `dbg:R=5` 的大写 R 与槽位字母语法（`:+大写 RUB`）**撞了**，造成探针误判。教训：**工具的输出语法必须与被观测系统的解析语法做冲突审查**（改用小写/前缀隔离后 FROZEN 立刻显形） |
| 把饥饿误判成慢 | FAIL 被当成"抖动"放过 | 用"超时后继续观测仍无表"的判别实验区分"慢"与"没人做"；竞态 bug 必须批量扫（freeze hunt）而非单轮碰运气 |

---

## 8. 方法论沉淀（为什么这么做有效）

1. **"重试自愈"设计的审查铁律**：其正确性依赖"重试点必然再执行"。合入这类设计时必须逐条审查上游是否存在**跳过重试点的合法路径**——本例的上游短路语义完全正确，却踢翻了下游的自愈前提。修复手法是给自愈环找一个**不可被绕过的执行点**（finish_task_switch 每次调度必达）。
2. **分级计数器 + 周期打点 = 流水线断点定位的性价比之王**：一次命中样本即指认断点级（"入口没流量"），远胜全栈 dump（只能排除、不能指认）与纯源码推演（状态空间太大）。
3. **诊断工具自身会引入 bug**：输出语法与被观测系统的解析语法必须做冲突审查（大写 R 碰撞事件）。
4. **竞态缺陷必须批量留证**：25% 命中率的缺陷靠单轮回归永远"时好时坏"；`run_freeze_hunt.sh` 这种"批量跑 + 命中现场自动落盘"的模式，是拿得上台面的回归门禁形态。

---

## 附：材料索引

| 材料 | 位置 |
|---|---|
| 修复 commit | `9f99b7c4d6c1`（分支 pr-duptext），父提交 `a9ca9e50b201` |
| 架构文档 | `docs/riscv-dupktext-permm-design.md`（"丢弃补偿"小节即本 case 沉淀） |
| 探针源码 | 【208】`/mnt/home/heyilin/dupktext_repro/dupmode.c`（M1 见 `probe_m1`） |
| 复现脚本 | 【208】同目录 `run_dupmode.sh` / `run_freeze_hunt.sh` / `run_topo.sh` |
| 冻结命中现场 | 【208】同目录 `freeze_hit_{8,11,13,16}.log`（16 轮 4 中的原始证据） |
| 汇总 | 【208】同目录 `freeze_hunt.log`（`0914-21:23 DONE rounds=16 hits=4`） |
