# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 仓库概况

Linux 6.6.143 RISC-V 内核树（rvck，如意社区云内核，Gerrit 远程 `zf-eco/rvck`）。当前活跃分支 `pr-duptext`，承载 **dupktext 特性**：为每个 NUMA node 在本地内存复制一份内核文本，按 CPU 所在 node 选页表，使内核取指命中本 node 副本，减少跨 node 访存延迟（arm64 同名特性的 RISC-V 移植，但页表策略全新设计）。

`CONFIG_DUPKTEXT`（arch/riscv/Kconfig，`depends on NUMA && 64BIT && MMU`）默认 n；编译进内核但**缺省静止（opt-in）**，须 boot 参数 `dupktext=on` 显式开启（on=放置驱动建表：每进程按**实际到访**的副本 node 逐个建表，无亲和性判定；缺省/`off`=跳过全部预留零内存消耗，运行期不可再开；`auto` 为非法参数，warn 后保持 off）。运行时无开关（standby/enable 模型已删除，单一静态分支 `dupktext_reserved` 门控全部路径）。debugfs `/sys/kernel/debug/dupktext/{layout,satp}` 只读；`addr` 需先 echo 地址再 cat 才输出该地址的页表链。

## 构建与验证（禁止本地 make）

本地主机无交叉工具链，**一切编译/验证在远程编译机 `root@10.233.170.208` 上完成**（免密 SSH：`ssh -o BatchMode=yes root@10.233.170.208`）。本地改完文件 `scp` 推到编译机 `/mnt/home/heyilin/` 再触发构建：

```sh
# 源码树在编译机 /mnt/home/heyilin/rvck（与本地同分支，改动先 scp 过去）
ssh root@10.233.170.208
cd /mnt/home/heyilin/rvck
make CROSS_COMPILE=/tools/riscv64_gcc14.3.0_glibc2.38.0_fp/bin/riscv64-unknown-linux-gnu- ARCH=riscv -j180
# 产物 arch/riscv/boot/Image；日志可写 /tmp/*.log 后 grep "EXIT_CODE="
```

- 通用内核文件改动必须全量 `#ifdef CONFIG_DUPKTEXT` 包裹，且要过**反向编译检查**：`./scripts/config -d DUPKTEXT && make olddefconfig` 后重编（DUPKTEXT=n 零破坏）。
- 无单元测试框架；运行时验证用 QEMU（见下）。

## dupktext 架构（大局观）

设计文档是权威，先读再看代码：
- [docs/riscv-dupktext-permm-design.md](docs/riscv-dupktext-permm-design.md) — **唯一架构文档**（per-mm per-node PGD，放置驱动 + lazy 建表；早期 per-CPU 影子表方案与亲和性判定层均已裁决弃用/删除）

**为什么不能照搬 arm64**：RISC-V 单 SATP、无独立内核 TTBR1，无法按 CPU 切内核页表基址 → 只能按进程（per-mm）持有多张 PGD。

**两层结构**：

1. **数据层**（[arch/riscv/mm/dup_pgd.c](arch/riscv/mm/dup_pgd.c) 前半）：boot 时为每个 node 建 ktext 副本与 dup 子树 `dup_pgt[nid].dup_pgd`（镜像 node 不分配）；text patch 镜像（`dup_patch_kernel_text`，ftrace/static_key 生效到副本）；模块/vmalloc 映射变化经 `arch_sync_kernel_mappings` 按范围限定的 PUD 对齐重放进入各 node 子树（失败记 `resync_pending`，下次 sync 全槽重走；walker 跳过同值写与目标已 none 的 clear）。
2. **per-mm 层**（dup_pgd.c 中段 + 通用文件接线）：`mm->dupktext` 载体（`struct dupktext_mm`，见 [arch/riscv/include/asm/dup_pgd.h](arch/riscv/include/asm/dup_pgd.h)），**随 mm 生**（`mm_init` 尾 `dupktext_mm_init`，~200B，失败=NULL 降级）。建表由**实际落点**驱动，无亲和性判定：select 在"NONE 且有本地副本的非镜像 node"上记 per-CPU kick 槽 → `finish_task_switch` 排空 → workqueue 异步建该 node PGD（内核半=init_mm.pgd 内核半直拷 + ktext 槽指向本 node `dup_pgd` 子树、用户半快照 `mm->pgd`、下层物理页共享）；`switch_mm` 里 `dupktext_select(mm, cpu)` 纯选表零拷贝。槽位状态机 NONE→BUILDING→READY（枚举序保证 `>= READY` 判可用，**不可重排**；镜像 node 无槽位——select 永久回退 `mm->pgd`）。

**接线点分布**（改这些文件时注意 dupktext 路径）：

| 文件 | 作用 |
|---|---|
| arch/riscv/mm/context.c | `set_mm_asid/noasid` 经 `dupktext_select` 选 pgd + `dup_last_pgd` 变化时 flush TLB |
| arch/riscv/mm/fault.c | `die_kernel_fault` 里 `show_dup_pte` 打印出错地址的 dup 页表链（oops 观测） |
| arch/riscv/kernel/setup.c / patch.c | `dupktext_reserve()` 预留 / patch 镜像 |
| kernel/fork.c | `mm_init` 尾 `dupktext_mm_init` 载体出生（dup_mmap 整结构 memcpy 会带父指针，此处覆盖）；`__mmdrop` 前 `dupktext_mm_exit` |
| kernel/sched/core.c | `finish_task_switch` 里 `dupktext_kick_drain()` 排空 per-CPU 建表待办槽（无亲和性 hook） |
| mm/memory.c | `__p4d/pud/pmd_alloc` 尾 `dupktext_sync_pgd_new`；`free_p4d_range` 的 `pgd_clear` 后 `dupktext_sync_pgd_clear`（三个 alloc 尾全插——sv39 运行时折叠下顶层项实际装于 `__pmd_alloc`） |
| fs/proc/base.c | `/proc/<pid>/dupktext` 只读观测（首字段=已建表计数，后跟各槽位状态） |
| include/linux/mm_types.h | `mm_struct` 新增 `dupktext` 指针 |

**关键不变量**：
- `dupktext_select` 在原子上下文——只允许静态分支/acquire 读/READ_ONCE，不可睡眠、不可 queue_work（建表意图记 per-CPU kick 槽，由 `finish_task_switch` 的 `dupktext_kick_drain` 在 rq->lock 释放后排空；槽忙丢弃由 drain 侧 sticky recheck 对 current 补偿——`switch_mm` 对 `prev == next` 短路使"下次 switch_mm 重记"不可依赖，T4 根因）。
- 载体在 `mm_init` 出生、先于 mm 可见，无发布协议；槽位发布唯一内存序配对：`smp_store_release(state)`↔`atomic_read_acquire(state)`。
- 副本叶子 PA 必须与原始叶子**同相位 2MB 对齐**（预留 `round_up(phase + DUP_KTEXT_SIZE, PMD_SIZE)`）——曾因相位偏移硬件 walk 直接 fault。
- dup 子树挂在 ktext PGD 项下，硬件解析**整个 PGD 槽**（512GB），拷贝范围必须 round 到整槽，槽内非 ktext 条目原样共享。

## 运行时验证（QEMU）

验证材料在编译机持久目录 **`/mnt/home/heyilin/dupktext_repro/`**（benchcheck.c、run_topo.sh、rootfs_bench.cpio.gz；放置驱动模型的行为探针 dupmode.c + `run_dupmode.sh <on|off> <tag>` + rootfs_dupmode.cpio.gz——M1-M13：放置/迁移 kick、反向同步（M5 故意 SIGSEGV 自证）、fork/exec/线程 churn、pgd-churn、生灭竞态；冻结猎手 `run_freeze_hunt.sh N` 批量跑并自动留 FROZEN 现场）；QEMU/opensbi 在 `/mnt/home/heyilin/Image_qemu/`。**复现材料绝不放 /tmp**（会被清）。

```sh
# 拓扑 runner：<nodes> <cpuper> <tag>，日志 /tmp/qemu_<tag>.log，boot+bench 约 100s
sh /mnt/home/heyilin/dupktext_repro/run_topo.sh 2 1 2n1c
tr -d '\000' < /tmp/qemu_2n1c.log | grep -aE '^B[12] mode|BENCH_DONE'   # tr 去 \0 必要
tr -d '\000' < /tmp/qemu_2n1c.log | grep -acE 'LOCKUP|Oops|panic'      # 应为 0
```

**裸测试程序坑**（initramfs 注入 `-nostdlib` 裸 syscall 程序）：
- 编译参数 `-nostdlib -nostartfiles -static -O2 -march=rv64imafdc -mabi=lp64d`；**不带 vector**（glibc 静态 memset ifunc 选 vector 版本，内核 RISCV_ISA_V=n 下 SIGILL）；`cannot find entry symbol _start` 告警属预期（入口即 main）。
- 计时用 `rdtime`；**`rdcycle` 是特权 CSR 读，用户态 SIGILL**。
- RISC-V syscall 表是 asm-generic：clone=220、pipe2=59（57 是 close）；syscall 包装必须绑满 a0-a5+a7 六个寄存器（漏绑 a5 会让 mmap fd 参数为垃圾→EINVAL）。
- cpio 打包必须 `cd` 进 rootfs 目录内 `find . | cpio -o -H newc | gzip -9`——目录外 `find <dir>` 归档多一层顶级目录，内核找不到 /init → VFS panic。
- 详细复现流程与数据见 iCenter 页面《多副本性能对比验证》（走 studio-space-manager skill 体系访问）。

## 提交规范

Gerrit（push 目标 `gerrit.zte.com.cn:29418`）。dupktext 提交历史信息密度高：每个 commit 是一个独立可编译的阶段（数据层 → per-mm 载体 → 选表 → 接线 → /proc → 修复），commit message 首行格式 `riscv: mm: dupktext: ...` 或 `dupktext: ...`。
