#!/usr/bin/env python3
"""
贡献统计脚本
运行在 contrib-stats 分支，从主开发分支 rvck-6.6 获取数据进行分析
默认数据统计范围是最新提交至向后找到的第一个 tag 节点
"""

import subprocess
import re
import os
import sys
import json
import argparse
import tempfile
import urllib.parse
import shutil
from datetime import datetime, timedelta
from collections import defaultdict
from pathlib import Path

DEBUG = os.getenv("DEBUG", "0") == "1"
# DISPLAY_CONTRIB 环境变量用于控制在打印统计数据时，是按提交数方式显示还是按贡献度方式
# 0: 采用提交数方式
# 1: 采用贡献度方式(默认)
DISPLAY_CONTRIB = os.getenv("DISPLAY_CONTRIB", "1") == "1"

def dprint(*args, **kwargs):
    if DEBUG:
        print("[DEBUG] ===>", *args, **kwargs)

def beijing_timestamp():
    """返回北京时间字符串"""

    # 获取当前UTC时间
    utc_now = datetime.utcnow()
    # 转换为北京时间
    bj_time = utc_now + timedelta(hours=8)
    return bj_time.strftime("%Y-%m-%d %H:%M:%S")

MAX_CLONE_DEPTH = 3000  # 最大克隆深度，RVCK 贡献量超过该数值时需要增大该值
MAX_CLONE_MARGIN = 100  # 最大值与阈值之间的 “安全空间”
MAX_CLONE_THRESHOLD = MAX_CLONE_DEPTH - MAX_CLONE_MARGIN  # 最大克隆阈值，超过该数值时需要告警并增大 MAX_CLONE_DEPTH
MAX_FALLBACK_CLONE_DEPTH = 1000  # 未找到 tag 时的默认统计数量

class ContribStats:
    def __init__(self, main_branch="rvck-6.6", stats_branch="contrib-stats", remote_url=None):
        self.main_branch = main_branch
        self.stats_branch = stats_branch
        self.remote_url = remote_url or f"https://github.com/{os.environ.get('GITHUB_REPOSITORY', '')}.git"
        self.repo_path = Path(".").absolute()

        # 配置参数
        self.clone_depth = MAX_CLONE_DEPTH
        self.fallback_count = MAX_FALLBACK_CLONE_DEPTH

        # 机构配置
        self.companies = {
            "超睿科技": {
                "suffixes": ["@ultrarisc.com"],
                "specific_emails": [],
                "color": "#4CAF50"
            },
            "进迭时空": {
                "suffixes": ["@spacemit.com", "@linux.spacemit.com"],
                "specific_emails": [],
                "color": "#2196F3"
            },
            "中兴通讯": {
                "suffixes": ["@zte.com.cn"],
                "specific_emails": [],
                "color": "#FF9800"
            },
            "阿里达摩院": {
                "suffixes": ["@linux.alibaba.com"],
                "specific_emails": [],
                "color": "#F44336"
            },
            "算能": {
                "suffixes": ["@sophgo.com"],
                "specific_emails": [],
                "color": "#9C27B0"
            },
            "软件所": {
                "suffixes": ["@iscas.ac.cn", "@isrc.iscas.ac.cn"],
                "specific_emails": ["Weihao Li <ieiao@outlook.com>"],
                "color": "#FF9800"
            },
            "蓝芯算力": {
                "suffixes": ["@lanxincomputing.com"],
                "specific_emails": [],
                "color": "#00BCD4"
            }
        }

        self.maintainer_emails = ("siyanteng@iscas.ac.cn",)

        # 输出目录
        self.docs_dir = self.repo_path / "docs"
        self.companies_dir = self.docs_dir / "companies"
        self.data_dir = self.docs_dir / "data"

        # 创建目录
        self.docs_dir.mkdir(parents=True, exist_ok=True)
        self.companies_dir.mkdir(parents=True, exist_ok=True)
        self.data_dir.mkdir(parents=True, exist_ok=True)

        # 时间戳
        self.timestamp = beijing_timestamp()

        # 主分支信息
        self.main_commit = self.get_main_branch_commit()

    def run_git(self, cmd, cwd=None, check_error=True):
        """运行git命令"""
        dprint(f"run_git: {cmd} (cwd={cwd})")

        if cwd is None:
            cwd = self.repo_path

        result = subprocess.run(
            cmd,
            shell=True,
            cwd=cwd,
            capture_output=True,
            text=True,
            encoding='utf-8'
        )

        if check_error and result.returncode != 0:
            print(f"Git命令失败: {cmd}")
            print(f"错误输出: {result.stderr}")

        return result.stdout.strip(), result.stderr.strip(), result.returncode

    def get_main_branch_commit(self):
        """获取主分支的最新提交哈希"""

        # 获取主开发分支的最新提交
        stdout, stderr, code = self.run_git(f"git ls-remote {self.remote_url} {self.main_branch}")
        if code == 0 and stdout:
            parts = stdout.split()
            if len(parts) >= 1:
                return parts[0][:8]

        return "unknown"

    def clone_shallow_repo(self, tmp_dir):
        """创建浅克隆仓库，返回凭证文件路径以便后续清理"""

        print(f"创建浅克隆（深度: {self.clone_depth}）...")

        # 1. 访问原始 URL（可能适用于公共仓库）
        clone_cmd = (
            f"git clone "
            f"--branch {self.main_branch} --single-branch "
            f"--depth={self.clone_depth} "
            f"{self.remote_url} "
            f"{tmp_dir}"
        )

        stdout, stderr, code = self.run_git(clone_cmd, check_error=False)

        if code == 0:
            print(f"✓ 浅克隆创建完成（原始 URL）")
            return True, None  # 成功，没有凭证文件

        # 2. 原始 URL 失败，尝试使用GitHub Token
        github_token = os.environ.get('GITHUB_TOKEN', '')
        if not github_token:
            print(f"❌ 原始URL克隆失败且无GITHUB_TOKEN: {stderr[:100]}")
            return False, None

        print("原始 URL 克隆失败，尝试使用 GitHub Token...")

        # 清理目标目录
        if os.path.exists(tmp_dir):
            print(f"清理目录以进行Token认证尝试: {tmp_dir}")
            shutil.rmtree(tmp_dir, ignore_errors=True)

        # 创建临时凭据文件
        parsed_url = urllib.parse.urlparse(self.remote_url)
        cred_content = f"https://x-access-token:{github_token}@{parsed_url.netloc}"
        cred_file = f"{tmp_dir}.git-credentials"

        try:
            with open(cred_file, 'w') as f:
                f.write(cred_content)

            # 配置git使用凭据文件
            self.run_git(f"git config --global credential.helper 'store --file={cred_file}'", check_error=False)

            # 再次尝试克隆
            stdout, stderr, code = self.run_git(clone_cmd, check_error=False)

            if code == 0:
                print(f"✓ 浅克隆创建完成（使用Token）")
                return True, cred_file
            else:
                print(f"❌ Token认证也失败: {stderr[:200]}")
                return False, cred_file

        except Exception as e:
            print(f"❌ 设置凭据失败: {e}")
            return False, None

    def parse_dropped_patches(self,file_path):
        with open(file_path, "r", encoding="utf-8") as f:
            content = f.read()

        blocks = content.split("<begin>")[1:]
        commands = []

        for block in blocks:
            block = block.split("<end>")[0]

            author_match = re.search(r"^Author:(.*)$", block, re.MULTILINE)
            author = author_match.group(1).strip() if author_match else ""

            subject_match = re.search(r"^Subject:(.*)$", block, re.MULTILINE)
            subject = subject_match.group(1).strip() if subject_match else ""

            body_match = re.search(r"^Body:[ \t]*\n(.*)\Z", block, re.MULTILINE | re.DOTALL)
            body = body_match.group(1).rstrip("\n") if body_match else ""

            subject = "[DROPPED] " + subject

            message = subject + "\n\n" + body if body else subject

            def shell_quote(s):
                return "'" + s.replace("'", "'\\''") + "'"

            cmd = (
                f"git commit --allow-empty "
                f"--author={shell_quote(author)} "
                f"-m {shell_quote(message)}"
            )
            commands.append(cmd)

        return commands

    def apply_dropped_patches(self, tmp_dir):
        """应用 dropped-patches.db 中的补丁信息"""

        script_dir = os.path.dirname(os.path.abspath(__file__))
        file_path = os.path.join(script_dir, "dropped-patches.db")

        if not os.path.exists(file_path):
            print(f"dropped-patches.db 文件不存在: {file_path}")
            return

        print(f"应用 dropped-patches.db 中的补丁信息...")

        cmds = self.parse_dropped_patches(file_path)

        for cmd in cmds:
            stdout, stderr, code = self.run_git(cmd, cwd=tmp_dir, check_error=False)
            if code != 0:
                print(f"应用补丁失败: {stderr[:200]}")
            else:
                print(f"✓ 应用第 {cmds.index(cmd) + 1} 个丢弃的补丁成功")

    def cleanup_credentials(self, cred_file):
        """清理凭证文件"""

        try:
            if cred_file and os.path.exists(cred_file):
                os.remove(cred_file)
            self.run_git("git config --global --unset credential.helper", check_error=False)
            print("✓ 凭证已清理")
        except Exception as e:
            print(f"⚠️ 清理凭据时出错: {e}")

    def find_tag_in_clone(self, tmp_dir):
        """在克隆的仓库中查找主线分支的基线 tag"""

        print("在克隆的仓库中查找主线分支的基线 tag...")

        log_cmd = f"git describe --abbrev=0"
        stdout, stderr, code = self.run_git(log_cmd, cwd=tmp_dir)

        if code != 0:
            print(f"获取 tag 失败: {stderr}")
            return None

        tag = stdout.strip();
        print(f"找到 tag: {tag}")
        return tag

    def get_commits_from_clone(self, tmp_dir, tag):
        """从克隆中获取提交列表"""

        # 确定统计范围
        if tag:
            range_spec = f"{tag}..HEAD"
            log_cmd = f"git log {range_spec} --no-merges --format='%H|%an|%ae|%ad|%s' --date=iso"
            print(f"统计范围: {tag}..HEAD")
        else:
            range_spec = f"-{self.fallback_count}"
            log_cmd = f"git log {range_spec} --no-merges --format='%H|%an|%ae|%ad|%s' --date=iso"
            print(f"统计范围: 最近{self.fallback_count}个提交")

        stdout, stderr, code = self.run_git(log_cmd, cwd=tmp_dir)

        if code != 0:
            print(f"获取提交失败: {stderr}")
            return None

        # 解析提交数据
        commits = []
        for line in stdout.split('\n'):
            if '|' not in line:
                continue
            parts = line.split('|', 4)
            if len(parts) == 5:
                commits.append({
                    'hash': parts[0],
                    'author_name': parts[1],
                    'author_email': parts[2],
                    'date': parts[3],
                    'subject': parts[4]
                })

        print(f"获取到 {len(commits)} 个提交")
        return commits

    def get_commit_signatures(self, tmp_dir, commit_hash):
        """从克隆中获取提交的签名信息"""

        show_cmd = f"git show --no-patch --format=%B {commit_hash}"
        stdout, stderr, code = self.run_git(show_cmd, cwd=tmp_dir)

        if code != 0:
            return []

        signatures = []
        for line in stdout.split('\n'):
            if line.strip().lower().startswith('signed-off-by:'):
                signatures.append(line.strip())

        return signatures

    def get_company_by_email(self, email):
        """根据邮箱判断机构归属"""

        if not email:
            return None

        email_lower = email.lower()

        for company, info in self.companies.items():
            # 检查邮箱后缀
            for suffix in info["suffixes"]:
                if suffix.lower() in email_lower:
                    return company

            # 检查特定邮箱
            for specific_email in info["specific_emails"]:
                email_match = re.search(r'<([^>]+)>', specific_email)
                if email_match:
                    specific_email_addr = email_match.group(1).lower()
                    if specific_email_addr in email_lower:
                        return company

        return None

    def get_commit_stats(self, clone_dir, commit_hash):
        """获取提交的代码修改统计（insert/delete行数）"""
        cmd = f"git -C {clone_dir} show --stat --format='' {commit_hash} | tail -1"
        stdout, stderr, returncode = self.run_git(cmd, check_error=False)

        if returncode != 0 or not stdout:
            return {'insertions': 0, 'deletions': 0}

        line = stdout
        insertions = 0
        deletions = 0

        insert_match = re.search(r'(\d+) insertion', line)
        if insert_match:
            insertions = int(insert_match.group(1))

        delete_match = re.search(r'(\d+) deletion', line)
        if delete_match:
            deletions = int(delete_match.group(1))

        return {'insertions': insertions, 'deletions': deletions}

    def analyze_commits(self):
        """分析提交数据"""

        print("开始分析提交...")

        with tempfile.TemporaryDirectory() as tmp_dir:
            cred_file = None
            try:
                # 1. 创建浅克隆
                clone_success, cred_file = self.clone_shallow_repo(tmp_dir)
                if not clone_success:
                    return None

                # 2. 查找tag
                start_tag = self.find_tag_in_clone(tmp_dir)

                # 补充 drop 的提交信息
                self.apply_dropped_patches(tmp_dir)

                # 3. 获取提交列表
                commits = self.get_commits_from_clone(tmp_dir, start_tag)
                if not commits:
                    return None
                if len(commits) >= MAX_CLONE_THRESHOLD:
                    print(f"注意: 获取的提交数为 {len(commits)}，接近最大克隆深度 {MAX_CLONE_DEPTH}，为避免出现缓存不足问题，请考虑增加 MAX_CLONE_DEPTH 值后再试。")
                    return None

                # 4. 初始化统计数据结构
                stats = {
                    # 提交统计
                    'total_commits': len(commits),
                    'commits_with_company': 0,
                    'total_insertions': 0,
                    'total_deletions': 0,
                    'companies': {company: {'count': 0, 'insertions': 0, 'deletions': 0, 'commits': []} for company in self.companies},
                    'no_company_commits': [],
                    # 贡献统计
                    'total_contribution': 0,
                    'companies_contribution': {company: {'count': 0, 'insertions': 0, 'deletions': 0, 'commits': []} for company in self.companies},
                    # 其他统计数据
                    'generated_at': self.timestamp,
                    'main_branch': self.main_branch,
                    'main_commit': self.main_commit,
                    'start_tag': start_tag or f'最近{self.fallback_count}个提交'
                }

                # 5. 分析每个提交
                for i, commit in enumerate(commits):
                    if (i + 1) % 50 == 0:
                        print(f"已分析 {i + 1}/{len(commits)} 个提交")

                    # 获取代码修改统计
                    commit_stats = self.get_commit_stats(tmp_dir, commit['hash'])
                    commit['insertions'] = commit_stats['insertions']
                    commit['deletions'] = commit_stats['deletions']

                    # 累加到总体统计
                    stats['total_insertions'] += commit_stats['insertions']
                    stats['total_deletions'] += commit_stats['deletions']

                    # 获取签名信息
                    signatures = self.get_commit_signatures(tmp_dir, commit['hash'])
                    commit['signatures'] = signatures
                    dprint(f"该提交的 SOB 列表信息：{commit['signatures']}")

                    # 对 SOB 列表进行过滤，排除掉一些 RCVK 维护人员在 rebase
                    # 过程中添加在末尾的签名，这些 RVCK 维护人员的签名仅仅用于
                    # 标识他们的维护工作而非提交贡献，所以删除掉不参与统计
                    for i in range(len(signatures) - 1, -1, -1):
                        if any(email in signatures[i] for email in self.maintainer_emails):
                            del signatures[i]
                            break
                    filtered_signatures = signatures
                    dprint(f"排除掉 RVCK 维护人员签名的 SOB 列表信息：{filtered_signatures}")

                    dprint(f"按 “提交” 的思路进行统计 =======================")
                    # 从后往前遍历过滤后的签名列表，找到第一个匹配的可识别机构就退出
                    signature_companies = set()
                    for sig in reversed(filtered_signatures):
                        # 从签名中提取邮箱
                        email_match = re.search(r'<([^>]+)>', sig)
                        if email_match:
                            email = email_match.group(1)
                            company = self.get_company_by_email(email)
                            if company:
                                signature_companies.add(company)
                                break

                    dprint(f"针对该提交的 SOB 检测匹配公司结果：{signature_companies}")
                    # 此时要么找到；要么没有找到任何我们统计范围内的机构
                    if signature_companies:
                        # 统计所有出现的机构
                        stats['commits_with_company'] += 1
                        for company in signature_companies:
                            dprint(f"统计机构匹配成功: {company} ...")
                            stats['companies'][company]['count'] += 1
                            stats['companies'][company]['insertions'] += commit_stats['insertions']
                            stats['companies'][company]['deletions'] += commit_stats['deletions']
                            stats['companies'][company]['commits'].append(commit)
                    else:
                        # 再看看 author 是不是 RVCK 的维护人员邮箱，如果是的话
                        # 则按照维护人员所在公司统计（目前应该就是 iscas）
                        dprint(f"针对该提交的 SOB 检测匹配公司结果为空，继续检查 author 是否是维护人员邮箱: {commit['author_email']}")
                        if commit['author_email'] in self.maintainer_emails:
                            dprint(f"该提交的 author 是维护人员邮箱，尝试归入维护人员所在机构...")
                            maintainer_company = self.get_company_by_email(commit['author_email'])
                            if maintainer_company:
                                dprint(f"统计机构匹配成功（维护人员邮箱）: {maintainer_company} ...")
                                stats['commits_with_company'] += 1
                                stats['companies'][maintainer_company]['count'] += 1
                                stats['companies'][maintainer_company]['insertions'] += commit_stats['insertions']
                                stats['companies'][maintainer_company]['deletions'] += commit_stats['deletions']
                                stats['companies'][maintainer_company]['commits'].append(commit)
                            else:
                                # 没有机构相关签名
                                dprint(f"该提交的 author 邮箱不属于我们可识别的公司: 归入其他 ...")
                                stats['no_company_commits'].append(commit)
                        else:
                            # 没有机构相关签名
                            dprint(f"该提交的 author 不是维护人员邮箱: 归入其他 ...")
                            stats['no_company_commits'].append(commit)

                    dprint(f"按照 “贡献” 的定义进行统计 (只要有 SOB 匹配到机构就算贡献) =======================")
                    filtered_signatures.append(commit['author_name'] + " <" + commit['author_email'] + ">")
                    dprint(f"补充作者后的 SOB 列表信息：{filtered_signatures}")
                    signature_companies = set()
                    for sig in filtered_signatures:
                    # 从签名中提取邮箱
                        email_match = re.search(r'<([^>]+)>', sig)
                        if email_match:
                            email = email_match.group(1)
                            company = self.get_company_by_email(email)
                            if company:
                               signature_companies.add(company)
                    dprint(f"针对该提交的 SOB 检测参与贡献的公司结果：{signature_companies}")
                    if signature_companies:
                        # 统计所有出现的机构
                        for company in signature_companies:
                            stats['total_contribution'] += 1
                            stats['companies_contribution'][company]['count'] += 1
                            stats['companies_contribution'][company]['insertions'] += commit_stats['insertions']
                            stats['companies_contribution'][company]['deletions'] += commit_stats['deletions']
                            stats['companies_contribution'][company]['commits'].append(commit)

                return stats

            finally:
                # 确保凭证被清理
                self.cleanup_credentials(cred_file)

    def generate_main_page(self, stats):
        """生成统计主页"""

        # 按 “贡献” 所做的统计 ======
        # 按贡献数排序
        sorted_companies_contribution = sorted(
            [(company, stats['companies_contribution'][company]['count']) for company in self.companies],
            key=lambda x: x[1],
            reverse=True
        )

        # 生成概览段落中的机构列表
        company_contribution_details = []
        for company, count in sorted_companies_contribution:
            if count > 0 and stats['total_contribution'] > 0:
                percentage = (count / stats['total_contribution'] * 100)
                company_contribution_details.append(f"{company} {count} 条 ({percentage:.1f}%)")

        overview_text_contribution = "，".join(company_contribution_details) if company_contribution_details else "暂无机构贡献数据"

        # 按 "提交" 所做的统计 ======
        # 按提交数排序
        sorted_companies = sorted(
            [(company, stats['companies'][company]['count']) for company in self.companies],
            key=lambda x: x[1],
            reverse=True
        )

        # 生成概览段落中的机构列表
        company_details = []
        for company, count in sorted_companies:
            if count > 0 and stats['total_commits'] > 0:
                percentage = (count / stats['total_commits'] * 100)
                company_details.append(f"{company} {count} 个提交 ({percentage:.1f}%)")

        overview_text = "，".join(company_details) if company_details else "暂无机构贡献数据"

        # 生成 Markdown 内容
        content = f"""# 📊 内核贡献统计报告

**最后更新时间**: {stats['generated_at']}
**主分支**: `{stats['main_branch']}`
**主分支提交**: {stats['main_commit']}
**统计起始点**: `{stats['start_tag']}`

---

## 总体统计

### 📌 累计贡献概览
"""

        if DISPLAY_CONTRIB:
            content += f"""
目前 RVCK 基于统计起始点 `{stats['start_tag']}`，各机构累计有参与贡献工作量为 {stats['total_contribution']} 条记录（截至 {stats['generated_at'][:10]}），其中，{overview_text_contribution}。
累计合入的提交涉及代码修改：insert 🟢 +{stats.get('total_insertions', 0)} delete 🔴 -{stats.get('total_deletions', 0)} （截至 {stats['generated_at'][:10]}）。

## 各机构参与贡献统计

| 机构 | 贡献数 | 占比 | 可视化占比 | 参与贡献代码修改行数 |
|------|--------|------|------------|----------------------|
"""

            for company, count in sorted_companies_contribution:
                company_stat = stats['companies_contribution'][company]
                insertions = company_stat.get('insertions', 0)
                deletions = company_stat.get('deletions', 0)
                total_lines = insertions + deletions
                if stats['total_contribution'] > 0:
                    percentage = (count / stats['total_contribution'] * 100)
                    # 生成简单的进度条
                    bar_length = int(percentage / 2)  # 50个字符对应100%
                    bar = "█" * bar_length + "░" * (50 - bar_length)
                    content += f"| [{company}](companies/{company}.md) | {count} | {percentage:.1f}% | `{bar}` | +{insertions}/-{deletions} ({total_lines}) |\n"
                else:
                    content += f"| [{company}](companies/{company}.md) | {count} | 0.0% | `░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░` | +{insertions}/-{deletions} ({total_lines}) |\n"

        else:
            content += f"""
目前 RVCK 基于统计起始点 `{stats['start_tag']}`，已累计合入 {stats['total_commits']} 个提交（截至 {stats['generated_at'][:10]}），其中，{overview_text}。
累计合入的提交涉及代码修改：insert 🟢 +{stats.get('total_insertions', 0)} delete 🔴 -{stats.get('total_deletions', 0)} （截至 {stats['generated_at'][:10]}）。

## 各机构参与贡献统计

| 机构 | 提交数 | 占比 | 可视化占比 | 代码修改行数 |
|------|--------|------|------------|--------------|
"""

            for company, count in sorted_companies:
                company_stat = stats['companies'][company]
                insertions = company_stat.get('insertions', 0)
                deletions = company_stat.get('deletions', 0)
                total_lines = insertions + deletions
                if stats['total_commits'] > 0:
                    percentage = (count / stats['total_commits'] * 100)
                    # 生成简单的进度条
                    bar_length = int(percentage / 2)  # 50个字符对应100%
                    bar = "█" * bar_length + "░" * (50 - bar_length)
                    content += f"| [{company}](companies/{company}.md) | {count} | {percentage:.1f}% | `{bar}` | +{insertions}/-{deletions} ({total_lines}) |\n"
                else:
                    content += f"| [{company}](companies/{company}.md) | {count} | 0.0% | `░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░` | +{insertions}/-{deletions} ({total_lines}) |\n"

        content += f"""
## 📈 可视化图表

```mermaid
pie title 各机构贡献占比
"""

        # 添加Mermaid饼图数据
        if DISPLAY_CONTRIB:
            for company, count in sorted_companies_contribution:
                if count > 0 and stats['total_contribution'] > 0:
                    # 计算百分比
                    percentage = (count / stats['total_contribution'] * 100)
                    content += f'    "{company} ({count}, {percentage:.1f}%)" : {count}\n'
        else:
            for company, count in sorted_companies:
                if count > 0 and stats['total_commits'] > 0:
                    # 计算百分比
                    percentage = (count / stats['total_commits'] * 100)
                    content += f'    "{company} ({count}, {percentage:.1f}%)" : {count}\n'

            # 添加无机构贡献的部分
            if len(stats['no_company_commits']) > 0 and stats['total_commits'] > 0:
                no_company_percentage = (len(stats['no_company_commits']) / stats['total_commits'] * 100)
                content += f'    "其他 ({len(stats["no_company_commits"])}, {no_company_percentage:.1f}%)" : {len(stats["no_company_commits"])}\n'

        content += """```

## 📋 统计规则说明

### 1. 机构识别规则
"""

        for company, info in self.companies.items():
            content += f"- **{company}**: {', '.join(info['suffixes'])}"
            if info['specific_emails']:
                content += f"，特定签名：{', '.join(info['specific_emails'])}"
            content += "\n"

        if DISPLAY_CONTRIB:
            content += f"""
### 2.贡献归属规则

贡献统计目前只面向对 RVCK 仓库有贡献的参与机构。

在 RVCK 贡献机构范围中，贡献归属统计基于以下规则：

1. 如果提交的 Author 邮箱属于某机构，则该机构的贡献数量增加 1
2. 如果提交的签名列表中出现的签名邮箱属于某机构，则该机构的贡献数量增加 1
3. 针对每个提交，同一个机构的贡献如果出现多次则最多计 1 次
"""
        else:
            content += f"""
### 2.贡献归属规则

贡献统计目前只面向对 RVCK 仓库有贡献的参与机构。

在 RVCK 贡献机构范围中，贡献归属统计基于以下规则：

1. 如果提交的签名列表中出现的签名邮箱属于某机构，则该机构的提交数量增加 1
2. 针对每个提交，同一个机构的签名如果出现多次则最多计 1 次
"""
        content += f"""
### 3. 统计范围
- 主分支: `{stats['main_branch']}`
- 起始点: {stats['start_tag']}
- 结束点: 统计时的最新提交

---

## 🔧 技术说明

- **统计分支**: `contrib-stats`
- **统计脚本**: [scripts/contrib_stats/](scripts/contrib_stats/)
- **更新方式**: `contrib-stats` 分支有更新时自动触发统计脚本执行。
- **原始数据**: [data/latest.json](data/latest.json)

---

*最后更新: {stats['generated_at']}*
*生成自主分支提交: {stats['main_commit']}*
"""

        return content

    def _generate_page_header(self, company, info, stats):
        """生成页面头部（公共部分）"""
        company_stats = stats['companies'][company]

        content = f"""# {company} 贡献详情

<div style="background-color: {info['color']}20; padding: 15px; border-radius: 8px; border-left: 5px solid {info['color']};">
<p><strong>📊 统计信息</strong></p>
<ul>
<li><strong>贡献提交数</strong>: {company_stats['count']}</li>
<li><strong>统计时间</strong>: {stats['generated_at']}</li>
<li><strong>主分支</strong>: {stats['main_branch']}</li>
<li><strong>起始标签</strong>: {stats['start_tag']}</li>
</ul>
</div>

## 📧 识别规则

- **邮箱后缀**: {', '.join(info['suffixes'])}
"""
        if info['specific_emails']:
            content += f"- **特定签名**: {', '.join(info['specific_emails'])}\n"

        return content

    def _generate_commits_table(self, company, commits, repo):
        """生成 Markdown 格式的提交表格"""
        lines = ["| 提交哈希 | 日期 | 原始作者 | 标题 |", "|----------|------|----------|------|"]

        for commit in commits:
            date_short = commit['date'][:10] if 'T' in commit['date'] else commit['date'][:10]
            subject = commit['subject'][:80] + "..." if len(commit['subject']) > 80 else commit['subject']
            subject = subject.replace('|', '\\|').replace('<', '\\<').replace('>', '\\>')
            author = commit['author_name'].replace('|', '\\|')
            lines.append(f"| [{commit['hash'][:8]}](https://github.com/{repo}/commit/{commit['hash']}) | {date_short} | {author} | {subject} |")

        return '\n'.join(lines)

    def _generate_pagination_nav(self, company, current_page, total_pages, total_commits, page_size, is_all=False):
        """生成分页导航"""
        nav_lines = []
        nav_lines.append("")
        nav_lines.append("---")
        nav_lines.append("")

        if is_all:
            nav_lines.append(f"**共 {total_commits} 条提交（显示全部）**")
            nav_lines.append("")
            nav_lines.append(f"[分页显示]({company}.md) | [纯文本视图]({company}_commits.txt)")
        else:
            start_idx = (current_page - 1) * page_size + 1
            end_idx = min(current_page * page_size, total_commits)
            nav_lines.append(f"**共 {total_commits} 条提交，显示 {start_idx}-{end_idx}**")
            nav_lines.append("")

            # 页码链接
            page_links = []
            for i in range(1, total_pages + 1):
                if i == current_page:
                    page_links.append(f"**[{i}]**")
                elif i == 1:
                    page_links.append(f"[{i}]({company}.md)")
                else:
                    page_links.append(f"[{i}]({company}_page{i}.md)")

            nav_lines.append(" ".join(page_links))
            nav_lines.append("")
            nav_lines.append(f"[显示全部]({company}_all.md) | [纯文本视图]({company}_commits.txt)")

        return '\n'.join(nav_lines)

    def _generate_page_footer(self, stats):
        """生成页面底部"""
        return f"""
## 🔙 返回

[← 返回统计主页](../index.md)

---

*本页面最后更新于 {stats['generated_at']}*
*数据来源: 主分支 {stats['main_branch']}@{stats['main_commit']}*
"""

    def generate_company_page(self, company, info, stats, page=1, is_all=False):
        """生成单个机构的详情页（分页版本）"""

        company_stats = stats['companies'][company]
        commits = company_stats['commits']
        total = len(commits)
        page_size = 200
        repo = os.environ.get('GITHUB_REPOSITORY', 'your/repo')

        # 计算总页数
        total_pages = (total + page_size - 1) // page_size if total > 0 else 1

        # 确定要显示的提交
        if is_all:
            display_commits = commits
        else:
            start = (page - 1) * page_size
            end = start + page_size
            display_commits = commits[start:end]

        # 组装页面内容
        content = self._generate_page_header(company, info, stats)
        content += "\n## 📋 提交列表\n\n"
        content += self._generate_commits_table(company, display_commits, repo)
        content += self._generate_pagination_nav(company, page, total_pages, total, page_size, is_all)
        content += self._generate_page_footer(stats)

        return content

    def generate_company_text_view(self, company, stats):
        """生成纯文本视图文件"""

        company_stats = stats['companies'][company]
        commits = company_stats['commits']

        lines = [
            f"# {company} 提交列表（纯文本视图）",
            f"# 共 {len(commits)} 个提交",
            f"# 生成时间: {stats['generated_at']}",
            "#",
            "# 格式: 提交哈希 | 日期 | 原始作者 | 标题",
            "-" * 120,
        ]

        for commit in commits:
            date_short = commit['date'][:10] if 'T' in commit['date'] else commit['date'][:10]
            subject = commit['subject']
            lines.append(f"{commit['hash'][:8]} | {date_short} | {commit['author_name']} | {subject}")

        return "\n".join(lines)

    def save_statistics(self, stats):
        """保存所有统计数据"""

        print("正在保存统计数据...")
        # 1. 保存原始数据
        latest_file = self.data_dir / "latest.json"
        timestamp_file = self.data_dir / f"stats_{beijing_timestamp().replace('-', '').replace(' ', '_').replace(':', '')}.json"

        with open(latest_file, 'w', encoding='utf-8') as f:
            json.dump(stats, f, ensure_ascii=False, indent=2)

        with open(timestamp_file, 'w', encoding='utf-8') as f:
            json.dump(stats, f, ensure_ascii=False, indent=2)

        print(f"✓ 原始数据已保存: {latest_file}")

        # 2. 生成并保存主页面
        main_page = self.generate_main_page(stats)
        main_page_file = self.docs_dir / "index.md"

        with open(main_page_file, 'w', encoding='utf-8') as f:
            f.write(main_page)

        print(f"✓ 统计主页已生成: {main_page_file}")

        # 3. 生成并保存各机构页面
        for company, info in self.companies.items():
            count = stats['companies'][company]['count']
            if count > 0:
                page_size = 200
                total_pages = (count + page_size - 1) // page_size

                # 生成分页文件
                for page in range(1, total_pages + 1):
                    company_page = self.generate_company_page(company, info, stats, page=page)
                    if page == 1:
                        company_file = self.companies_dir / f"{company}.md"
                    else:
                        company_file = self.companies_dir / f"{company}_page{page}.md"

                    with open(company_file, 'w', encoding='utf-8') as f:
                        f.write(company_page)

                    print(f"✓ 机构页面已生成: {company_file}")

                # 生成"显示全部"页面
                if total_pages > 1:
                    all_page = self.generate_company_page(company, info, stats, is_all=True)
                    all_file = self.companies_dir / f"{company}_all.md"

                    with open(all_file, 'w', encoding='utf-8') as f:
                        f.write(all_page)

                    print(f"✓ 全部提交页面已生成: {all_file}")

                # 生成纯文本视图
                text_view = self.generate_company_text_view(company, stats)
                text_file = self.companies_dir / f"{company}_commits.txt"

                with open(text_file, 'w', encoding='utf-8') as f:
                    f.write(text_view)

                print(f"✓ 纯文本视图已生成: {text_file}")

        return True

    def run(self):
        """运行完整统计流程"""

        print("=" * 60)
        print("贡献统计系统")
        print("=" * 60)
        print(f"主分支: {self.main_branch}")
        print(f"统计分支: {self.stats_branch}")
        print(f"远程仓库: {self.remote_url}")
        print(f"克隆深度: {self.clone_depth}")
        print()

        # 分析提交数据
        stats = self.analyze_commits()
        if not stats:
            return False

        print(f"\n统计完成:")
        print(f"- 总提交数: {stats['total_commits']}")
        print(f"- 有机构贡献的提交: {stats['commits_with_company']}")
        print(f"- 无机构贡献的提交: {len(stats['no_company_commits'])}")

        # 输出各机构统计
        print(f"\n各机构贡献:")
        for company in self.companies:
            count = stats['companies'][company]['count']
            if count > 0:
                print(f"  - {company}: {count} 个提交")

        # 保存统计数据
        success = self.save_statistics(stats)

        if success:
            print(f"\n✓ 统计报告已生成:")
            print(f"  - 统计主页: docs/index.md")
            print(f"  - 机构详情: docs/companies/")
            print(f"  - 原始数据: docs/data/")
            print(f"  - 分支说明: README.md")

        return success

def main():
    parser = argparse.ArgumentParser(description='贡献统计')
    parser.add_argument('--main-branch', default='rvck-6.6', help='主开发分支')
    parser.add_argument('--stats-branch', default='contrib-stats', help='统计分支')
    parser.add_argument('--remote-url', help='远程仓库URL')

    args = parser.parse_args()

    print("开始贡献统计...")
    print("注意: 此脚本运行在统计分支，从远程仓库获取数据进行分析")
    print()

    stats = ContribStats(
        main_branch=args.main_branch,
        stats_branch=args.stats_branch,
        remote_url=args.remote_url
    )

    success = stats.run()

    if success:
        print("\n" + "=" * 60)
        print("✓ 统计流程成功完成!")
        print("=" * 60)
        return 0
    else:
        print("\n✗ 统计流程失败!")
        return 1

if __name__ == "__main__":
    sys.exit(main())
