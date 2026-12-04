#!/usr/bin/env python3
"""godot-asset-gap.py — 评估 "Godot 项目缺失资产" 与 "官方 main.pak 记录" 的可映射程度。

输入:
  1) Godot 编辑器 headless 导入日志 (--import)。其中形如
     `ERROR: Failed loading resource: res://assets/image/ui/xxx.png.`
     的行给出缺失资产清单。
  2) `tools/pak-list.py --list` 的输出文件（含 "         123  reanim\\..." 记录行）。

输出:
  - 终端: 按大类统计、匹配策略命中率、未命中样例
  - CSV: build/f0/godot-asset-map.csv  (缺资产路径, pak 候选, 策略)

策略定义（从强到弱）:
  suffix  缺资产的 assets/ 后相对路径是 pak 记录的路径后缀（最可信）
  basename 仅文件名(含扩展名)一致
  stem    仅文件名去扩展名一致（可能多候选）
"""

import csv
import io
import os
import re
import sys
from collections import Counter, defaultdict

MISS_RE = re.compile(r"Failed loading resource: (res://assets/\S+)")


def read_text_any(path):
    """读取 UTF-8 / UTF-16(LE/BE, 带 BOM) 文本。PowerShell 的 Tee-Object 会写 UTF-16。"""
    with open(path, "rb") as f:
        raw = f.read()
    if raw.startswith(b"\xff\xfe") or raw.startswith(b"\xfe\xff"):
        return raw.decode("utf-16", errors="replace")
    if raw.startswith(b"\xef\xbb\xbf"):
        return raw.decode("utf-8-sig", errors="replace")
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        return raw.decode("gbk", errors="replace")


def read_missing(log_path):
    paths = set()
    for line in read_text_any(log_path).splitlines():
        m = MISS_RE.search(line)
        if m:
            # Godot 日志里路径末尾带句号（句子结尾），去掉
            paths.add(m.group(1).rstrip(". "))
    return sorted(paths)


def read_pak(pak_path):
    names = []
    rec_re = re.compile(r"^\s+\d+\s+(\S.*)$")
    with io.open(pak_path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            m = rec_re.match(line.rstrip("\n"))
            if m:
                names.append(m.group(1).strip())
    return names


def norm(rel):
    rel = rel.replace("res://assets/", "").replace("\\", "/").lower()
    return rel


def main():
    log = sys.argv[1] if len(sys.argv) > 1 else r"build\logs\godot-import.txt"
    pak = sys.argv[2] if len(sys.argv) > 2 else r"build\f0\pak-records.txt"
    out = sys.argv[3] if len(sys.argv) > 3 else r"build\f0\godot-asset-map.csv"

    missing = read_missing(log)
    names = read_pak(pak)
    print("missing refs : %d" % len(missing))
    print("pak records  : %d" % len(names))

    by_suffix = {}
    by_base = defaultdict(list)
    by_stem = defaultdict(list)
    for n in names:
        p = n.replace("\\", "/").lower()
        by_suffix.setdefault(p, n)
        base = p.rsplit("/", 1)[-1]
        by_base[base].append(n)
        by_stem[base.rsplit(".", 1)[0]].append(n)

    cat = Counter()
    stat = Counter()
    rows = []
    unmatched = []
    for m in missing:
        rel = norm(m)
        top = rel.split("/", 1)[0]
        cat[top] += 1
        found = None
        strategy = None
        if rel in by_suffix:
            found, strategy = by_suffix[rel], "suffix"
        else:
            base = rel.rsplit("/", 1)[-1]
            cands = by_base.get(base) or []
            if len(cands) == 1:
                found, strategy = cands[0], "basename"
            else:
                stem = base.rsplit(".", 1)[0]
                cands = by_stem.get(stem) or []
                if len(cands) == 1:
                    found, strategy = cands[0], "stem"
                elif cands:
                    found, strategy = cands[0], "stem-multi"
        if found:
            stat[strategy] += 1
            rows.append((m, found, strategy))
        else:
            stat["unmatched"] += 1
            unmatched.append(m)

    print("\nby top dir:")
    for k, v in cat.most_common():
        print("  %-10s %d" % (k, v))
    print("\nby strategy:")
    for k, v in stat.most_common():
        print("  %-12s %d" % (k, v))

    total = len(missing)
    hit = total - stat["unmatched"]
    print("\nmatch rate : %d/%d = %.1f%%" % (hit, total, 100.0 * hit / max(total, 1)))

    print("\nunmatched samples (up to 25):")
    for u in unmatched[:25]:
        print("  " + u)

    os.makedirs(os.path.dirname(out), exist_ok=True)
    with io.open(out, "w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f)
        w.writerow(["missing_res_path", "pak_record_candidate", "strategy"])
        w.writerows(rows)
        for u in unmatched:
            w.writerow([u, "", "unmatched"])
    print("\nwrote %s (%d rows)" % (out, len(rows) + len(unmatched)))


if __name__ == "__main__":
    main()
