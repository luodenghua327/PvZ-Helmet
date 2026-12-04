#!/usr/bin/env python3
"""r2ga-parts-normalize.py —— 把 reanim 零件图文件名规范成 R2Ga 期望的大小写。

R2Ga（PVZ_reanim2godot_animation）生成贴图路径时按
`IMAGE_REANIM_<NAME>` -> `<Name_first_upper_rest_lower>.png` 的规则拼名字
（见其 FileIO.c:179），而 pak 里的零件图是 CamelCase（PeaShooter_head.png）。
Windows 文件系统大小写不敏感，所以 Godot 能打开但一直刷 "Case mismatch" 警告，
导出到 Android/鸿蒙 这类大小写敏感平台会真的丢图。本脚本统一改名。

注意：必须用「目录真实文件名集合」判断是否冲突，不能用 os.path.exists
——Windows 上存在性检查是大小写不敏感的，会把同一个文件误判成"目标已存在"
进而删掉源文件（这个坑已经踩过一次）。

用法：
  python tools/r2ga-parts-normalize.py <parts_dir> [--dry-run]
"""
import argparse
import os
import sys


def canonical(name: str) -> str:
    """按 R2Ga 规则算期望文件名：首字母大写、其余小写。"""
    if not name:
        return name
    return name[0].upper() + name[1:].lower()


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("parts_dir")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args(argv)

    # 真实文件名集合（大小写敏感，来自 os.listdir 的原始字符串）
    entries = [f for f in os.listdir(args.parts_dir) if f.lower().endswith(".png")]
    existing = set(entries)
    lower_map = {}
    for f in entries:
        lower_map.setdefault(f.lower(), []).append(f)

    renamed = 0
    deduped = 0
    conflicts = []
    for f in sorted(entries):
        want = canonical(f)
        if want == f:
            continue
        src = os.path.join(args.parts_dir, f)
        if want in existing:
            # 真正的两个不同文件：内容一致则删重复，否则保留原名并记录冲突
            dst = os.path.join(args.parts_dir, want)
            with open(src, "rb") as a, open(dst, "rb") as b:
                same = a.read() == b.read()
            if same:
                if not args.dry_run:
                    os.remove(src)
                print("DEDUP  " + f + " == " + want)
                deduped += 1
            else:
                conflicts.append((f, want))
            continue
        # 先改名到临时名，避免与后续文件互相踩（大小写不敏感的 FS）
        tmp = os.path.join(args.parts_dir, "_norm_tmp_" + str(renamed) + ".png")
        if not args.dry_run:
            os.rename(src, tmp)
            os.rename(tmp, os.path.join(args.parts_dir, want))
        existing.discard(f)
        existing.add(want)
        print(("DRY    " if args.dry_run else "RENAME ") + f + " -> " + want)
        renamed += 1

    # .import 文件跟着改名（同样的临时名两步走）
    for f in list(os.listdir(args.parts_dir)):
        if not f.lower().endswith(".png.import"):
            continue
        base = f[: -len(".png.import")]
        want = canonical(base) + ".png.import"
        if want == f:
            continue
        if want in set(os.listdir(args.parts_dir)):
            continue
        src = os.path.join(args.parts_dir, f)
        tmp = os.path.join(args.parts_dir, "_norm_tmp_" + base + ".import")
        if not args.dry_run:
            os.rename(src, tmp)
            os.rename(tmp, os.path.join(args.parts_dir, want))
        print("IMPORT " + f + " -> " + want)

    print(f"done: renamed={renamed} deduped={deduped} conflicts={len(conflicts)}")
    for f, want in conflicts:
        print("  CONFLICT", f, "vs", want)
    return 0


if __name__ == "__main__":
    sys.exit(main())
