#!/usr/bin/env python3
"""pak-extract-bulk.py —— 按前缀/正则批量导出 main.pak 里的文件（自研工具）。

用法：
  python tools/pak-extract-bulk.py <main.pak> --out <目录> --prefix reanim/
  python tools/pak-extract-bulk.py <main.pak> --out <目录> --grep "reanim/.*\\.png$"
  python tools/pak-extract-bulk.py <main.pak> --out <目录> --prefix reanim/ --flat

说明：
  * 只读 pak，不修改；导出的资源属于 EA/PopCap，**不得入库、不得随发布包分发**，
    仅供本地开发时从玩家自备的 main.pak 重建素材（见 docs/20-asset-pipeline.md）。
  * --flat 时所有文件平铺到 --out（同名冲突会告警）。
"""
import argparse
import importlib.util
import os
import re
import sys


def load_pak_module():
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location("paklist", os.path.join(here, "pak-list.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("pak")
    ap.add_argument("--out", required=True)
    ap.add_argument("--prefix", default=None, help="只导出该前缀开头的记录，例如 reanim/")
    ap.add_argument("--grep", default=None, help="只导出匹配该正则（忽略大小写）的记录")
    ap.add_argument("--flat", action="store_true", help="平铺到输出目录，而不是保留 pak 内目录结构")
    args = ap.parse_args()

    pak_mod = load_pak_module()
    pak = pak_mod.Pak(args.pak)
    pattern = re.compile(args.grep, re.I) if args.grep else None

    picked = []
    for rec in pak.records:
        # pak 内记录名用反斜杠（reanim\PeaShooter.reanim），统一成 "/" 便于匹配与落盘
        name = rec[0].replace("\\", "/")
        if args.prefix and not name.lower().startswith(args.prefix.lower()):
            continue
        if pattern and not pattern.search(name):
            continue
        picked.append((name, rec))

    if not picked:
        print("no record matched")
        return 1

    total = 0
    seen = set()
    for name, rec in picked:
        rel = os.path.basename(name) if args.flat else name
        dest = os.path.join(args.out, rel)
        if dest.lower() in seen:
            print(f"warn: duplicate target {dest}")
            continue
        seen.add(dest.lower())
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        data = pak.read(rec)
        with open(dest, "wb") as f:
            f.write(data)
        total += len(data)

    print(f"extracted {len(seen)} files, {total} bytes -> {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
