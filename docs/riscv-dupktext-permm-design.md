# RISC-V dupktext 设计文档（per-mm per-node PGD · 放置驱动 + lazy 建表）

> 定位：dupktext 的**唯一架构**。早期曾评估过 per-CPU 影子 PGD 形态，已裁决弃用，理由：单 SATP 下影子表需在每次调度时同步用户半，开销与正确性都不可接受。
> 架构：**放置驱动（placement-driven）**——不看亲和性预测，只看**实际运行 node**：每个 mm 出生即带载体（~200B）；首次落到某副本 node 的 CPU 时经 per-CPU 待办槽异步建该 node 的 PGD（内核半=init_mm.pgd 内核半直拷、ktext 槽指向本 node 的 dup 子树，用户半与 `mm->pgd` 同值、下层物理页共享），switch_mm 纯选表零拷贝。镜像 node 与预留失败 node 永不建表（`mm->pgd` 本就最优）。表的存在精确等于"该 mm 实际到访过的副本 node 集合"，零浪费、零预测。
> 原则：最小实现——建表延迟一拍（本次用 `mm->pgd` 安全过渡）；同步 hook 只看"表是否存在"，与任何判定标志解耦；选表/建表触发全部由实际落点驱动，无 best-effort 边界。
> 状态：**已实现**（v3.1）· 数据层、per-mm 载体与建表、switch_mm 选表、通用内核接线、/proc 观测均已落地并通过 QEMU 验证；勘误与缺陷修复记录见 §10/§11。

---

## 1. 开关接口（opt-in 两档——缺省 off，`dupktext=on` 显式开启）

`CONFIG_DUPKTEXT=y` 只是编译进内核；特性**缺省静止**（off），须 boot 参数显式开启：

```
（缺省/off）      跳过全部预留与激活——零内存消耗，全部门控路径静止
dupktext=on      放置驱动建表：每进程按**实际到访**的副本 node 逐个建表（§3）
                  ——跨 node、绑死非镜像、未绑核 alike，首次落地即建
```

判定即落点：无需预测——表只在实际到访的副本 node 诞生（select 触发）、永不回收，因此"哪些进程可能受益"的亲和性分析不省任何东西（进程不会在它从未运行的 node 上触发建表）。**放置驱动天然覆盖全部受益形态**：跨 node 进程、绑死副本 node 的进程（不迁移但取指跨 node）、未绑核进程，都在首次落到副本 node CPU 时建表；绑死镜像 node / 仅涉预留失败 node 的进程则永远不会建表（`mm->pgd` 已是最优）。载体分配与建表 kick 均由实际落点驱动。

**单一静态分支** `dupktext_reserved`（`dupktext_reserve()` 里置位，永不清除）：**所有路径的唯一门控**——选表与建表触发（`dupktext_select`/`kick_drain`/`mm_init`）、用户半同步（`sync_pgd_*`）、patch 镜像（`dup_patch_kernel_text`）、权限重同步（`dup_pgd_sync_perms`）、模块映射重放（`arch_sync_kernel_mappings`）。off 模式下该分支保持关闭，所有门控路径静止、零内存消耗（缺省即 off——避免部署侧无参数启动就吃 ~14MB/node 预留）。

时序保证：`dupktext_build_one` 在建表时逐项对账 `init_mm.pgd`（per-mm 表内核半的唯一对账点——表只在建时快照一次，此后 vmalloc/module 变化经 `arch_sync_kernel_mappings` 直达 dup 子树，per-mm 表的内核半除 ktext 槽外与 swapper 共享）。

观测接口只读：`/proc/<pid>/dupktext`（`S_IRUGO`，输出 `ntables [nid:R|B]*`——已建表计数与各槽位状态（READY=R/BUILDING=B，NONE 不输出）；载体随 mm 生，不再是可观状态）；debugfs `layout`/`satp`（0400）。

实现落点：

```c
/* arch/riscv/mm/dup_pgd.c */
static int dupktext_boot_mode = DUPKTEXT_MODE_OFF;   /* dupktext_setup 写一次 */
/* fs/proc/base.c */
REG("dupktext", S_IRUGO, proc_pid_dupktext_operations) /* 只读观测 */
```

## 2. 数据结构

```c
/* include/linux/mm_types.h — mm_struct 新增 1 个指针字段（NULL = 未启用层） */
struct mm_struct {
    ...
#ifdef CONFIG_DUPKTEXT
    struct dupktext_mm    *dupktext;
#endif
};

/* arch/riscv/include/asm/dup_pgd.h */
struct dupktext_mm {
    pgd_t               *node_pgd[MAX_DUP_PGD_NODES];  /* 下标严格 = node id；NULL = 未建；
                                                    尺寸由 supported_check 门禁背书 */
    atomic_t             node_state[MAX_DUP_PGD_NODES]; /* NONE=0 / BUILDING=1 / READY=2 */
    unsigned long        build_pending[BITS_TO_LONGS(MAX_DUP_PGD_NODES)];  /* 仅 queue_work 去重位图，非状态机；成败皆清 */
    struct work_struct   work;                    /* lazy 建表载体（system_wq，可睡眠） */
    struct mm_struct    *mm;                      /* 回指：work 上下文取用户半快照 */
};
```

**为什么变量放 mm_struct 而非 task_struct**：node 表与同步状态是 per-mm 资源；同一线程组（CLONE_VM）各线程共享一份。载体在 `mm_init` 尾随 mm 出生（开启且多 node 时每 mm 一个 ~200B；分配失败保持 NULL，该 mm 永无 node 表——纯内核行为），**先于 mm 可见性完成初始化**，因此全代码无需发布协议（cmpxchg/acquire 配对删除）。

**遍历上界** `dup_node_span`：boot 门禁后缓存 `num_online_nodes()`，per-mm 槽位循环与 build 位图以此为界（2-node 系统扫 2 槽而非 16）。必须用 online 而非 `nr_node_ids`/`num_possible_nodes`：前者在 mm_core_init 才计算（调用点仍是 MAX_NUMNODES），后者与 online 在 `arch_numa.c` 同生同灭但只有 online 是门禁约束的集合。

**槽位赋值规则**（建表时定型，运行期不变；**镜像 node 无槽位**——select 对它永久回退 `mm->pgd`，谓词保证永不 kick，无记账无状态）：

| 节点属性 | node_pgd[i] | node_state | 说明 |
|---|---|---|---|
| 副本 node（就绪） | 独立分配的 PGD 页（内核半=init_mm.pgd 内核半直拷，ktext 槽指向本 node dup 子树，用户半=快照） | READY | 真本地化 |
| 未就绪 / 建设中 | NULL / 已填但 select 不选中 | NONE / BUILDING | select 回退 `mm->pgd` |

增量内存 = 每 mm 一个 `dupktext_mm`（~200B，开启即有）+ Σ(各 mm) × 其**实际到访过**的副本 node 数 × 4KB。单 node 服务器全系统为 0（数据层不激活）。绑死镜像 node 的进程只付 200B 载体、零表。

## 3. 触发模型与 lazy 建表

### 3.1 触发：载体随 mm 生，建表随落点生

```c
/* per-node 谓词（boot 后只读）：该 node 有自己的本地副本、值得建表 */
bool dup_node_wants_table(int nid)
{
    /* ktext 已加载且 dup 子树根存在（镜像 node 不分配子树；预留失败 node 无副本） */
    return atomic_read(&dup_pgt[nid].ktext_loaded) && dup_pgt[nid].dup_pgd;
}

/* 载体出生：mm_init 尾（fork/exec/mm_alloc 三路必经，可睡眠，先于 mm 可见） */
void dupktext_mm_init(mm) { mm->dupktext = 开启 ? kzalloc载体 : NULL; }
```

只有两个触发点，全部以**实际落点**为准：

| 触发点 | 动作 | 上下文 |
|---|---|---|
| `mm_init` 尾 | 载体出生（~200B，失败=NULL 降级） | 可睡眠（fork/exec 路径） |
| `switch_mm` → select | 落到"NONE 且 `dup_node_wants_table`"的 node → 记 per-CPU kick 槽 → `finish_task_switch` 排空 → workqueue 建表 | select 原子 / drain 禁睡眠 / work 可睡眠 |

- **无亲和性参与**：亲和掩码的任何变化都不触发任何动作——表只在该进程**实际运行**的副本 node 诞生，而实际运行必然经过 switch_mm；
- 镜像 node / 预留失败 node 永不进 kick（谓词守卫），select 直接回退 `mm->pgd`，零 churn（无记账、无日志）；
- fork/exec 热路径零额外成本（载体分配在 mm_init，本就是冷分配路径；判定遍历已不存在）。

### 3.2 lazy 建表：触发与执行分离

**约束链**（为什么不能在 switch_mm 里同步建表）：`switch_mm` ← `__schedule`（rq->lock + 关中断 + preempt 禁止）；`set_mm_asid` 自身持 `raw_spin_lock_irqsave(&context_lock)`。此处**不可睡眠**——`__get_free_page(GFP_KERNEL)`、`kzalloc`、`mmap_*_lock` 全部非法。**queue_work 也不能在 select 里直接调**：`queue_work → kick_pool → wake_up_process` 需 pi_lock/task_rq_lock，与自身 rq->lock 自死锁（曾实测硬 lockup）。故"第一次切换 CPU 时建表"落地为**延迟一拍 + per-CPU 待办槽**：

```c
/* 触发（switch_mm 内，atomic-safe）：本次回退 mm->pgd，把建表意图记入待办 */
static inline pgd_t *dupktext_select(struct mm_struct *mm, unsigned int cpu)
{
    if (!static_branch_unlikely(&dupktext_reserved))
        return mm->pgd;
    d = smp_load_acquire(&mm->dupktext);      /* 载体随 mm 生，见 §2 */
    if (!d)
        return mm->pgd;                       /* 载体分配失败：纯内核 mm */
    idx = cpu_to_node(cpu);                 /* 范围由 supported_check 单一门禁保证 */
    if (atomic_read_acquire(&d->node_state[idx]) >= DUPKTEXT_READY)
        return READ_ONCE(d->node_pgd[idx]);   /* READY → 用表 */
    /* NONE / BUILDING：本次回退 mm->pgd（安全过渡）。对镜像 node 与预留失败
     * node 这是永久答案（谓词守卫，见 §3.1），零 kick churn */
    if (state == NONE && dup_node_wants_table(idx))
        dupktext_kick_raise(mm, idx);   /* per-CPU 待办槽；BUILDING 不记（build 已在飞） */
    return mm->pgd;                      /* 本次安全过渡（远端取指一拍） */
}
```

- **kick 槽**：select 处于原子上下文不能 queue_work（rq->lock 自死锁，曾实测硬 lockup）。修复：select() 把期望的 `(mm, idx)` 记入 **per-CPU 单槽待办**（`dupktext_kick_raise`，本 CPU 专用、槽忙即弃不覆盖、mmgrab 钉住 mm/载体生命周期），同 CPU 的 `finish_task_switch()` 在 `finish_lock_switch()`（rq->lock 已放、中断已开、preempt 仍禁）之后经 `dupktext_kick_drain()` 消费：state 仍为 NONE 时 `dupktext_queue_build`，随后 `mmdrop_sched` 归还引用。生产者/消费者同 CPU 经 `switch_to()`（full barrier）串行，`this_cpu_read/write` 足够，无原子指令。
- **丢弃补偿（自愈环的短路修补）**："槽忙即弃、靠下次 switch_mm 重记"有一个隐藏依赖：select 每次调度都会跑。但 `switch_mm()` 对 `prev == next` 短路（上游优化，SATP 语义正确）——**cpu 上仅剩一个用户任务**时（它睡去/醒来的每次调度都经 idle 借用 active_mm，prev==next 恒成立），被丢弃的请求**永无重记机会** → 永久饥饿（曾实测：绑核单任务进程的建表请求被丢弃后冻结 11 秒直到外来任务迁入才解冻）。修复：raise 槽忙时置 per-CPU sticky 标志 `dupktext_recheck`；drain 见标志对 **current** 的 mm 做迟到补偿（state==NONE 且谓词命中即 queue_build）——补偿点在 finish_task_switch，不受 switch_mm 短路影响，每次调度必达。标志不清除（发生过的丢弃使该 CPU 的后续每次调度多付几次 load 检查，换饥饿不可能）。补偿路径无需 mmgrab：current 正在运行、自身持有 mm_users。
- 同 node 并发触发由 `build_pending` 位图 test_and_set 去重；work 与触发方对同一 node 至多一个构建者。

**执行（workqueue，可睡眠）**：

```c
static void dupktext_build_one(struct dupktext_mm *d, unsigned int nid)
{
    /* 守卫：数据层就绪（ktext_loaded）、槽位仍为 NONE、ktext 子树根存在
     * （dup_pgd——镜像 node 从不分配子树，此守卫连同 select 谓词
     * 双保险保证镜像 node 永不建表） */
    if (!atomic_read(&dup_pgt[nid].ktext_loaded) || !dup_pgt[nid].dup_pgd)
        goto clear;                     /* 不建：下次切换自然重试 */
    if (state != NONE)
        goto clear;

    pgd = (pgd_t *)get_zeroed_page(GFP_KERNEL);  /* 零页承重：使填充写单调，见下 */

    /* 先以 BUILDING 发布指针再填充——select 见 BUILDING 仍回退 mm->pgd 不使用本表，
     * 但 §6 正向 hook 的目标集合（node_pgd 非 NULL）已包含本表，填充窗口内的任何
     * 顶层项安装都会同步写入本表。 */
    atomic_set(&d->node_state[nid], DUPKTEXT_BUILDING);
    smp_store_release(&d->node_pgd[nid], pgd);

    mmap_read_lock_killable(mm);                /* 填充窗口（读锁：只排除写侧顶层拆除，
                                                   安装型并发全部放行，见下条封闭性） */
    /* 单遍分区填充（无 memcpy）：三个区域三个源。
     * 用户半铁律：采样为 none 的 master 值绝不写回（裸 Valid 位守卫）——
     * 它可能比 forward 钩子已提交的项更旧（RVWMO 下两 load 观测可乱序）；
     * 只有新采样且 present 的项才写，其值与 forward 写同值同向、两两可交换，
     * 窗口内无任何写者可覆盖他人（详见下条封闭性）。n≠m 比较仅为省冗余写。 */
    for (i = 0; i < USER_PTRS_PER_PGD; i++) {
        m = READ_ONCE(mm->pgd[i]);  n = READ_ONCE(pgd[i]);
        if (!(m.pgd & _PAGE_PRESENT))
            continue;               /* 未安装：让给 forward 钩子 */
        if (n.pgd != m.pgd) {
            spin_lock_irqsave(&dup_pgt[nid].pgd_lock, flags);
            m = READ_ONCE(mm->pgd[i]);
            set_pgd(pgd + i, m);
            spin_unlock_irqrestore(&dup_pgt[nid].pgd_lock, flags);
        }
    }
    /* 内核半：init_mm 为权威源（mm->pgd 内核半 lazy，含 stale-PRESENT 项），
     * 随后把唯一的 node 特化槽 ktext 指向本 node 的 dup 子树根 */
    for (i = USER_PTRS_PER_PGD; i < PTRS_PER_PGD; i++)
        set_pgd(pgd + i, READ_ONCE(init_mm.pgd[i]));
    set_pgd(pgd + KTEXT_PGD_INDEX,
            __pgd((virt_to_pfn(dup_pgt[nid].dup_pgd) << _PAGE_PFN_SHIFT) |
                  _PAGE_TABLE));
    mmap_read_unlock(mm);
    atomic_set_release(&d->node_state[nid], DUPKTEXT_READY);  /* 此后 select 起用本表 */
clear:
    clear_bit(nid, d->build_pending);  /* 成败皆清：位图只管去重，非状态机 */
}
```

- BUILDING 发布前 select 持续回退 `mm->pgd`；READY 发布后**下一次** switch_mm 起用 node 表（`dup_last_pgd` 检测换表，§5）。丢失的只是建表期间一拍的本地化收益。
- **填充窗口的并发封闭性**（关键不变量：采样为 none 的值绝不写回）：填充持 `mmap_read_lock`——其唯一正确性依赖是"循环期间无顶层拆除"（free_pgtables → pgd_clear 走**写侧**，被读侧排除，这是最小充分排除）。顶层项生产者于是全部与填充并发：**PER_VMA_LOCK 下只持 VMA 锁的首触缺页**（`lock_vma_under_rcu` → `__handle_mm_fault` 顶层 `pXX_alloc`）、以及持读锁的安装型分配（mmap/GUP/持读锁缺页）——两者都只**安装**顶层项（master 单调性不受破坏），加入同一交换集。闭合靠用户半的铁律 **裸 Valid 位守卫**：master 采样为 none 就跳过（把该槽让给 forward 钩子），present 才写、且写值 = 当前 master 项——读锁期间 master 顶层项单调（顶层拆除在写锁域，被读侧排除），该值与 forward 钩子写的**同值同向**，两两可交换（commutative），任意交错终态皆 present+正确。为什么守卫是必要的：采样与提交解耦——`m` 读到 none 可能只是 install 尚未传播到本 CPU（RVWMO 下两次 load 观测顺序不受源序约束），若此时 `n` 已读到 forward 的 V 并把 none 写回，即永久丢项（master 正常、硬件仍走 node 表，该范围反复 fault 活锁）；无条件 memcpy 的原罪正是把这种过期采样提交出去。`n≠m` 比较与 `get_zeroed_page` 零页都不是闭合的承重件：前者省冗余写，后者让未安装槽免写即正确。内核半不参与此纪律：唯一写者是填充循环（源 init_mm 为权威，mm->pgd 内核半 lazy 且含 stale-PRESENT 项），装表后的缺失由 `vmalloc_fault()` 按 SATP 现场修复（fault.c 直取当前表，非 `active_mm->pgd`）。
- 下层物理页**天然共享**：node 表用户半 PGD 项值 = `mm->pgd` 同槽位值，指向同一张 PUD/PMD/PTE 物理页——缺页处理程序在 `mm->pgd` 链上填的任何 PTE，node 表自动可见。只有**顶层 PGD 项**需要同步（§6）。

### 3.3 状态机不变量（关键）

- **选表条件 = "node_state ≥ READY 即使用"**：已建的表持续生效，不撤表、不停同步。
- **同步 hook 条件 = "存在已发布指针的表"**（`node_pgd[i]` 非 NULL，**含 BUILDING**——快照窗口闭合正依赖此）。表在其生命周期内（直至 mm 退出）始终被同步。

## 4. 关闭（缺省即关闭，opt-in 模型）

特性编译进内核但缺省静止（off）；须 boot 参数 `dupktext=on` 显式开启（`auto` 为非法参数：warn 并保持 off）。无运行时关闭接口——关闭手段就是不传参数（或显式 off）后重启：预留必须发生在 memblock 窗口内（副本 PA 的 2MB 相位对齐连续内存在 memblock 交给 buddy 后不可再得，见 §10），运行期必然开不了也关不掉。`mm` 退出时 `dupktext_mm_exit` 释放其全部表页是唯一的表生命周期终点；数据层（副本/子树）开启后常驻。

## 5. switch_mm 快路径（波及 [context.c](../arch/riscv/mm/context.c)）

选表逻辑内嵌在 `set_mm_asid`/`set_mm_noasid` 的 PGD 源头处，**纯选表零拷贝**：

```c
/* 换表检测：返回 true 表示调用方需要整表 local flush。
 * 条件 = “根变了 且 至少一侧是 node 表”。裸 mm->pgd ↔ mm->pgd 不刷。 */
static inline bool dupktext_switch_commit(struct mm_struct *next, pgd_t *pgd)
{
    bool is_dup, was_dup;
    pgd_t *was;

    if (!static_branch_unlikely(&dupktext_reserved))
        return false;                      /* 编译进但 off：零开销 */

    is_dup  = (pgd != next->pgd);          /* 选中的是不是 node 表 */
    was     = this_cpu_read(dup_last_pgd);
    was_dup = this_cpu_read(dup_last_is_dup);
    if (was == pgd && was_dup == is_dup)
        return false;                      /* 同表重入：零开销 */

    this_cpu_write(dup_last_pgd, pgd);
    this_cpu_write(dup_last_is_dup, is_dup);
    return is_dup || was_dup;              /* 只有涉 node 表才需要刷 global */
}
```

- 快路径成本：DUPKTEXT=n 时 0 成本（代码不编译）；y 但 off 时 1 条 static branch（patch 成 nop）→ false；y 且 on 时未启用进程 1 次指针 acquire 读 + 1 分支（`mm->dupktext == NULL`）；启用进程多 1 次下标取与 state 判断。同表重入零开销。
- `dup_last_pgd` + `dup_last_is_dup`（per-CPU）：**一个检测覆盖两类过渡**——首次建表生效、进程跨 node 迁移；并排除 `mm->pgd ↔ mm->pgd` 的假换表。
- **为什么必须带 `is_dup`**：所有裸 `mm->pgd` 的内核半都是 `pgd_alloc()` 从 `init_mm.pgd` memcpy 的同一份（[pgalloc.h](../arch/riscv/include/asm/pgalloc.h) `sync_kernel_mappings`），用户半由 ASID 区分——换 mm 不改任何 GLOBAL 项。只看根指针会把每次跨进程切换误判成换表，于是每次 `switch_mm` 都 `local_flush_tlb_all()`，ASID 优化被完全抵消。
- ASID 不变：仍走 `set_mm_asid` 的 current_version/active_context 逻辑，mm 一个 ASID。
- 内核线程借 active_mm 的路径（`enter_lazy_tlb`，不调 switch_mm）**零波及**——SATP 不动，node 表继续有效。

## 6. 用户半同步（4 个冷路径 hook）

只有**顶层 PGD 项**会变（下层共享）。两个方向：

| 方向 | 事件 | 不同步的后果 | hook 落点 | 开销 |
|---|---|---|---|---|
| 正向（新增项） | mmap/缺页使顶层 `mm->pgd[i]` 从 0 变为指向下层页 | node 表该槽仍为 0 → 访存永远缺页 → **fault 死循环** | **三个 `__*_alloc` 尾全插**：`__p4d_alloc` / `__pud_alloc` / `__pmd_alloc`（[mm/memory.c](../mm/memory.c)）成功路径尾 | 仅新建顶层项时，冷路径 |
| 反向（清除项） | munmap/exit 清 `mm->pgd[i]` 并释放下层页 | node 表该槽**悬空 PFN** → MMU 走已释放页 → 数据损坏 | [mm/memory.c](../mm/memory.c) `free_p4d_range` 的 `pgd_clear` 之后（floor/ceiling 守卫已过；hugetlb 走通用 `free_pgd_range` 同点覆盖） | 仅整 PGD 项区间被卸载时，冷路径 |

**为什么三个 `__*_alloc` 都要挂**：RISC-V 页表层级是**运行时**折叠（`pgtable_l4/l5_enabled`），顶层 PGD 项的实际安装点随配置漂移，编译期无法挑拣：

| 配置 | 顶层项安装点 | 推导 |
|---|---|---|
| sv39（默认） | **`__pmd_alloc`** | `pgd_none`/`p4d_none` 恒返 0 → generic `p4d_alloc`/`pud_alloc` 直通，`p4d_offset`/`pud_offset` 折叠返回上级指针 → `__pmd_alloc` 的 `pud_populate` 写穿到 PGD 槽 |
| sv48 | `__pud_alloc` | `pgd_none` 恒假 → `p4d_alloc` 直通；`p4d_none` 真实判定触发 `__pud_alloc`，`p4d_populate` 写穿 |
| sv57 | `__p4d_alloc` | `pgd_none` 真实判定触发，`pgd_populate` 直写 |

只挂单点（如仅 `__pud_alloc`）在 sv39 下是**死代码**：hook 永不执行，进程 mmap 落新 1GB 区必死循环（`handle_mm_fault` 在 `mm->pgd` 链上填好 PTE，取指却走 node 表空槽）。

**反向落点为什么在 `pgd_clear` 之后而非 `free_pgtables` 出口**：`free_pgtables` 的 floor/ceiling 只是"是否清**共享** PGD 项"的判定输入，不是实际释放区间——直接拿它们当同步范围会过度清零邻接 VMA 仍共享的顶层项（→ node 表空槽 → fault 死循环）。`pgd_clear` 处 floor/ceiling 守卫已过，清的是真正要卸载的项。

```c
/* dup_pgd.c 提供两个 helper；三个 __*_alloc 尾各插 ~5 行、free_p4d_range 的
 * pgd_clear 后插 ~6 行（按实际清除项逐个同步） */
void dupktext_sync_pgd_new(struct mm_struct *mm, unsigned long addr);  /* 拷 mm->pgd[idx] → 所有已发布指针的表 */
void dupktext_sync_pgd_clear(struct mm_struct *mm, unsigned long start, unsigned long end);
```

- `__*_alloc` 尾调用**幂等**（重拷同槽同值无害）：更深层的新建（如 sv48 下 PUD 级表新建触发 `__pmd_alloc`）也会重拷已同步的 PGD 项，代价可忽略。
- 短路首查：`mm->dupktext == NULL`（从未分配载体）→ 立即返回，未启用进程零开销；载体存在但全部 `node_pgd[i] == NULL` 同样短路。**存在任一已发布指针（含 BUILDING）即继续同步**（§3.3 解耦不变量；快照窗口闭合依赖 BUILDING 入集）。
- TLB 无需额外处理：正向是新项（原为空）；反向由 munmap 既有的 `tlb_finish_mmu` ASID 刷覆盖。

> fork/COW 不需要 hook：COW 发生在 PTE 层（下层共享）；子进程在 mm_init 得到全新载体，表不继承——首个到访的副本 node 触发自己的建表（§3.1）。

## 7. 生命周期

| 事件 | 行为 | 落点 |
|---|---|---|
| **mm 出生**（fork/exec/mm_alloc） | `mm_init` 尾安装载体（~200B；`dup_mmap` 的整结构 memcpy 带入的父指针在此覆盖；分配失败=NULL 降级） | [kernel/fork.c](../kernel/fork.c) `mm_init` 尾 |
| **首次落到副本 node** | select 发现 NONE 且谓词命中 → kick 槽 → workqueue 建表（§3.2） | select / finish_task_switch |
| **亲和性变更** | **无动作**：实际落点变化必然经过 switch_mm，由 select 统一触发；已建表不撤（§3.3） | —（无 hook） |
| **mm 退出** | `cancel_work_sync` 排空飞行中的建表 work → 全 vm_cpumask TLB flush（node 表内核半是 GLOBAL 项，远端 CPU 可能仍缓存，直接 free 会让 buddy 复用并弄脏陈旧 G 项）→ 释放 READY/BUILDING 槽的表页 → 释放载体 | [kernel/fork.c](../kernel/fork.c) `__mmdrop` 释放 `mm->pgd` 的同一处 |
| 表上仍有 CPU 时 | 不存在此窗口：释放点保证 `mm_users==0` 且借表 kthread 的 active_mm 引用（mmgrab）也已归还 | — |

## 8. 波及矩阵（全部改动）

| 文件:位置 | 改动 | 性质 |
|---|---|---|
| [fs/proc/base.c](../fs/proc/base.c) `tgid_base_stuff` | `REG("dupktext")` show（只读观测） | 新增 |
| [include/linux/mm_types.h](../include/linux/mm_types.h) | mm_struct + `dupktext` 指针 | 新增 |
| [kernel/fork.c](../kernel/fork.c) `mm_init` 尾 / `__mmdrop` | 载体出生 / 表页释放 | 插入 |
| [kernel/sched/core.c](../kernel/sched/core.c) `finish_task_switch` | kick 槽排空（§3.2） | 插入 |
| [mm/memory.c](../mm/memory.c) `__p4d_alloc`/`__pud_alloc`/`__pmd_alloc` 尾 ×3、`free_p4d_range` 的 `pgd_clear` 后 | 用户半顶层项正/反向同步 | 插入 |
| [arch/riscv/mm/context.c](../arch/riscv/mm/context.c) | 选表 + `dup_last_pgd` per-CPU | 改写 |
| [arch/riscv/mm/fault.c](../arch/riscv/mm/fault.c) `die_kernel_fault` | `show_dup_pte` 打印出错地址的 dup 页表链（oops 观测，静态分支门控） | 插入 |
| [arch/riscv/kernel/patch.c](../arch/riscv/kernel/patch.c) | `dup_patch_kernel_text` 镜像调用 | 插入 |
| [arch/riscv/mm/dup_pgd.c](../arch/riscv/mm/dup_pgd.c) | 数据层 + per-mm 层全套（载体/建表/选表/sync/退出/kick 槽） | 新增 |
| [arch/riscv/include/asm/dup_pgd.h](../arch/riscv/include/asm/dup_pgd.h) | `struct dupktext_mm`、声明 | 新增 |

**不波及**：缺页热路径、数据层内部（reserve/副本/子树/维测均在 dup_pgd.c 内闭环）。

## 9. 明确不做的事

- **不在 switch_mm 同步建表**：atomic 上下文（rq->lock + context_lock raw spin）禁止 GFP_KERNEL/mmap 锁；延迟一拍的代价只是单次调度窗口的非本地取指。
- **不精确追踪全部 `cpus_mask` 写点**：判定 best-effort（边界见 §3.1），漏判/误判均非正确性问题。
- **不撤已建的表**：亲和性收紧只影响选表与后续建表，表保留至 mm 退出（避免 SATP 悬空释放竞态，亦保同步不变量）。
- **不 IPI 切换**：一切变更（建表/判定翻转）生效于目标进程下次 switch_mm（表有效期内安全）。
- **不在 fault 热路径做自愈检测**：正向同步用 `__*_alloc` 精确冷 hook，代替每-fault 检查。
- **不改 ASID 方案**：mm 单 ASID 复用（N 表用户半值一致 → TLB 等价）。
- **表不在 reuse node 重复建设**：镜像所在 node 直接指针复用 `mm->pgd`（该 node 的内核半本就指向本地镜像）。

---

## 10. 数据层实现状态（已完成）

数据层与本设计的接口全部就绪：

- `dup_pgt[nid].dup_pgd`：per-node ktext 子树根（`create_dup_pgd` 分配，镜像 node 不分配）。per-mm 表内核半在 build 时直接拷贝 `init_mm.pgd`，仅 `KTEXT_PGD_INDEX` 槽安装指向本 node 子树的表项；per-node 内核半模板（`kernel_pgd`）已删除。
- `dup_pgt[nid].ktext_loaded / reuse`：槽位赋值规则（§2）与建表前提的判定输入。
- patch 镜像（`dup_patch_kernel_text`）、debugfs 维测：不感知表形态，per-mm 表自动受益。
- **模块文本不做本地化**（既定裁剪）：arm64 原版的 `dup_load_module_text` 未移植——代价是模块取指不走 node 本地副本。
- **模块/vmalloc 映射必须同步进 dup 子树**（勘误记录）："ktext/vmalloc/modules 各占独立 PGD 项"的假设**仅在 SV57 成立**；SV48 下模块区（`MODULES_VADDR = _end-2G`，即 `0xffffffff00000000`..`_end`）与 ktext 同在最后一个 PGD 项（index 511）。dup 子树整槽接管且下层为私有拷贝，boot 后 insmod/rmmod 的映射变化只进 swapper 不进子树 → node CPU 走陈旧条目（残留 present 项不 fault，`vmalloc_fault()` 自愈链对子树无效）→ 读到已回收物理页（module_put WARN、嵌套 Oops、死锁）。修复三件套：① `ARCH_PAGE_TABLE_SYNC_MASK`（asm/pgtable.h）+ `arch_sync_kernel_mappings()`（dup_pgd.c，vmalloc map/unmap 路径现成汇聚点）→ `dup_pgd_sync_kernel_range()`/`dup_pgd_copy_range()`：只重放调用范围（钳到 ktext PGD 槽并向外对齐 PUD 边界，避免大页拆分只重放半个叶子）触及的 PUD 项到各 node 子树，失败记 `resync_pending`，下次 sync 全槽重走；replay walker（`dup_p4d/pmd/pud/pte`）跳过同值写、目标已 none 时跳过 clear，目标为 huge leaf 而源为表时仍拆分；② dup walker 补**清除方向**（源条目 vunmap 消失时同步清拷贝）；③ per-mm node 表内核半在 build 时对账 `init_mm.pgd`（`mm->pgd` 内核半本身是 lazy 的，只能以 init_mm 为权威源）。
- **副本相位约束（硬约束）**：副本叶子 PA 必须与原始叶子**同相位 2MB 对齐**（预留 `round_up(phase + DUP_KTEXT_SIZE, PMD_SIZE)`，头部 pad 一并镜像）——相位偏移会使硬件 walk 直接 fault；这也是 §4"运行期开不了"的根因（memblock 窗口一过，2MB 对齐连续内存不可再得）。

## 11. 历史缺陷记录：缺页兜底（已随死路径一并移除）

早期从 arm64 移植了一条 ktext 缺页兜底（`no_context` 里 `is_dup_satp_ktext() && !do_dup_page_fault()`：从 swapper 拷贝缺失映射并校验叶链），其自身曾有"返回 0 被当作已修复、把 Oops 变 fault 死循环"的缺陷，修复记录见 git 历史。

**放置驱动设计下该兜底整链不可达，已删除**：全内核没有任何路径把 SATP 写成 `dup_pgt[].dup_pgd`（子树根）——per-mm 时代的 SATP 要么是 `mm->pgd` 要么是 per-mm node 表页，`is_dup_satp_ktext()` 恒为假，兜底从不触发。它服务的场景（SATP 直接指向 dup 表）是 arm64 形态的遗产，RISC-V per-mm 设计从未给过它入口。随删内容：`do_dup_page_fault` 挂点、`is_dup_satp_ktext`、`dup_pgd_copy_verify`、`dup_pgd_present` walker（fault.c 仅保留 `die_kernel_fault` 里的 `show_dup_pte` oops 观测调用）。

## 12. 历史缺陷记录：debugfs/oops 页表走链几何错误（已修复）

`dup_pte_walk()` 对**真 PGD 根**（`swapper_pg_dir`；per-mm 表内核半现已直接取自 `init_mm.pgd`，仅 ktext 槽合成走 dup 子树根）误用了"合成根项"技巧（根项指向被走根页自身）。该技巧的几何只对 **dup 子树根**成立——子树根挂在 ktext PGD 项下当**下一级表**（SV57=p4d / SV48=pud / SV39=pmd），按那一级的 index 寻址；对真根它把根页当成下一级表索引：SV48 下读根页[510]（第 510 个 PGD 槽，空）而非沿根页[511]下链 → pud/pmd/pte 恒 0，且打印的 pgd/p4d=根页自身 PFN（看似合法 PA，具误导性）。QEMU 时代 ondbg 探针只测了 addr write 错误路径（EINVAL/E2BIG），从未校验正链，故一直未暴露。受影响观测面：debugfs `addr` 两行 + oops `show_dup_pte` 的 master 行（node 行走子树根，本就正确）。debugfs `dupktext_addr_show` 现按 `pgd_index(addr) == KTEXT_PGD_INDEX` 选择 dup 子树根（合成根几何），其余地址走 `swapper_pg_dir` 标准链（真根几何）。

修复：`dup_pte_walk(pgt, subtree, addr, ...)` 显式区分几何——真根走标准 `pgd_offset_pgd`→`p4d/pud_offset` 链（SV39/48/57 的运行时折叠由 `pgtable_l4/l5_enabled` 处理），子树根保留合成根项。连带修 layout `Linear` 行：原代码打 `[PAGE_OFFSET, VMALLOC_END]`（SV48 下二者相等 → 退化区间），改为 `[PAGE_OFFSET, PAGE_OFFSET + max_pfn<<PAGE_SHIFT]`。

修复后 `_text` 走链首次可见特征量：Node1 与 Master 的 **pmd 叶子 PA 不同**（副本 vs 原版，`0xeb`=V|R|X|A|D|G，2MB 相位一致）——SV48 下 pud_index(_text)=510 槽即 ktext 槽，副本侧叶子落 node1 内存。QEMU sv48 验证：walk 正链 + M1-M13 全 PASS + 0 内核异常。

---

*文档版本：2026-12-17 v3.4（现行设计）· v3.4 配合 `152acb893ab1`：range-limited replay（PUD 对齐 + `resync_pending` 回退）、replay walker skip same-value/redundant clear、删除 per-node `kernel_pgd` 模板（§3/§10/§12 同步） · 本文档是 dupktext 唯一主设计 · v3.0 精简为现行架构+bug 记录 → v3.1 判定层删除：载体随 mm 生（mm_init）、建表由实际落点驱动（select→kick 槽，唯一触发）、cross_node/recalc/亲和性 hook 全删 → v3.2 code-review 轮：死缺页兜底链移除（§11）、cpu_index 包装内联、`dup_node_span` 遍历上界（§2）、T4 丢弃补偿（§3.2）→ v3.3 观测修复：dup_pte_walk 真根/子树根几何区分（§12）、Linear 行实端、/proc 观测格式注记（R|B）· 勘误与缺陷修复记录见 §10/§11/§12*
