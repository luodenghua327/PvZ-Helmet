#!/usr/bin/env python3
"""godot-assets-build.py —— 从官方 main.pak 重建 Godot 项目所需的 assets/ 目录。

原理：
  1) 扫描 Godot 项目里的文本资源（.gd/.tscn/.tres/.md 等），收集所有
     `res://assets/...` 引用（这是"项目期望的资产清单"，唯一可信来源）。
  2) 解析 main.pak 记录表。
  3) 对每个引用，按 pak 记录做匹配：
       suffix    pak 路径以引用相对路径结尾（最可信）
       basename  仅文件全名一致
       stem      仅去扩展名一致（可能多候选，记录到 CSV 供人工校对）
  4) 把命中的 pak 记录按引用路径落盘到 <project>/assets/...

用法:
  # 先看匹配情况（不写文件）
  python tools/godot-assets-build.py --dry-run
  # 真正落盘
  python tools/godot-assets-build.py
  # 只跑前 20 条（调试）
  python tools/godot-assets-build.py --limit 20
"""

import argparse
import csv
import importlib.util
import io
import os
import re
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
REF_RE = re.compile(r"res://assets/([^\"'\s\)\],;]+)")
TEXT_EXTS = (".gd", ".tscn", ".tres", ".json", ".cfg", ".gdshader", ".md")


def load_pak_module():
    spec = importlib.util.spec_from_file_location("paklist", os.path.join(HERE, "pak-list.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def read_text_any(path):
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


def collect_refs(project, skip_dirs):
    refs = set()
    for root, dirs, files in os.walk(project):
        dirs[:] = [d for d in dirs if d not in skip_dirs]
        for fn in files:
            if not fn.lower().endswith(TEXT_EXTS):
                continue
            path = os.path.join(root, fn)
            try:
                txt = read_text_any(path)
            except OSError:
                continue
            for m in REF_RE.finditer(txt):
                rel = m.group(1).rstrip(".")
                if rel and not rel.startswith("//"):
                    refs.add(rel)
    return sorted(refs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", default=os.path.join("third_party", "PVZ-Godot-Dream"))
    ap.add_argument("--pak", default=os.path.join("officialArchive", "中文年度加强版完整版", "main.pak"))
    ap.add_argument("--out", default=None, help="默认 <project>/assets")
    ap.add_argument("--csv", default=os.path.join("build", "f1", "godot-assets-map.csv"))
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--skip-assets", action="store_true", default=True,
                    help="跳过 project/assets 自身（避免自引用）")
    args = ap.parse_args()

    out_dir = args.out or os.path.join(args.project, "assets")
    skip = {".git", ".godot", "assets", "addons"} if args.skip_assets else {".git", ".godot"}

    refs = collect_refs(args.project, skip)
    paklist = load_pak_module()
    pak = paklist.Pak(args.pak)
    print("refs      : %d" % len(refs))
    print("pak records: %d" % len(pak.records))

    by_suffix = {}
    by_base = defaultdict(list)
    by_stem = defaultdict(list)
    for rec in pak.records:
        name = rec[0].replace("\\", "/")
        low = name.lower()
        by_suffix.setdefault(low, rec)
        base = low.rsplit("/", 1)[-1]
        by_base[base].append(rec)
        by_stem[base.rsplit(".", 1)[0]].append(rec)

    stat = Counter()
    rows = []
    unmatched = []
    todo = refs[: args.limit] if args.limit else refs
    for rel in todo:
        low = rel.lower()
        base = low.rsplit("/", 1)[-1]
        hit = None
        strategy = None
        if low in by_suffix:
            hit, strategy = by_suffix[low], "suffix"
        else:
            cands = by_base.get(base) or []
            if len(cands) == 1:
                hit, strategy = cands[0], "basename"
            else:
                cands = by_stem.get(base.rsplit(".", 1)[0]) or []
                if len(cands) == 1:
                    hit, strategy = cands[0], "stem"
                elif cands:
                    hit, strategy = cands[0], "stem-multi"
        if not hit:
            stat["unmatched"] += 1
            unmatched.append(rel)
            rows.append((rel, "", "unmatched"))
            continue
        stat[strategy] += 1
        rows.append((rel, hit[0], strategy))
        dst = os.path.join(out_dir, rel.replace("/", os.sep))
        if not args.dry_run:
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, "wb") as f:
                f.write(pak.read(hit))

    print("\nby strategy:")
    for k, v in stat.most_common():
        print("  %-12s %d" % (k, v))
    total = len(todo)
    hit_n = total - stat["unmatched"]
    print("\nmatch rate : %d/%d = %.1f%%" % (hit_n, total, 100.0 * hit_n / max(total, 1)))

    ext_unmatched = Counter(u.rsplit(".", 1)[-1].lower() for u in unmatched)
    print("unmatched by ext:", dict(ext_unmatched))
    print("\nunmatched (up to 40):")
    for u in unmatched[:40]:
        print("  " + u)

    os.makedirs(os.path.dirname(args.csv), exist_ok=True)
    with io.open(args.csv, "w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f)
        w.writerow(["res_relative_path", "pak_record", "strategy"])
        w.writerows(rows)
    print("\nwrote %s" % args.csv)
    print("assets dir: %s%s" % (out_dir, " (dry-run, nothing written)" if args.dry_run else ""))


if __name__ == "__main__":
    main()
