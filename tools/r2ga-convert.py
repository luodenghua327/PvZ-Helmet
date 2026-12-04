#!/usr/bin/env python3
"""r2ga-convert.py —— 用 R2Ga（PVZ_reanim2godot_animation）把 pak 的 reanim 批量转成 Godot 动画资源。

背景：R2Ga 是作者的 C 转换器（见 third_party/PVZ_reanim2godot_animation），
命令行用法：r2ga.exe <input.reanim> <anim_godot_path> <resource_godot_path> auto
  * 会生成 `<Name>.tscn`（每个轨道一个 Sprite2D 节点 + AnimationPlayer）
  * 以及若干 `<Name>_<anim>.tres`（各段动画）
  * 贴图路径写成 `<resource_godot_path><PartName>.png`，其中 PartName 由
    `IMAGE_REANIM_PEASHOOTER_HEAD` → `Peashooter_head.png` 规则生成（首字母保留，其余小写）

素材目录规范（2026-11-20 起）：贴图、tscn、tres 按类别放在
`game2/mods/assets/art/<类别>/<场景>/` 同一个目录里（plants / zombies / characters /
props / effects / scenes / misc）。所以本脚本会把 R2Ga 写出的贴图路径重写成
"该零件在 art 树里实际所在的路径"，不存在的零件才复制进场景目录。

用法：
  python tools/r2ga-convert.py --reanim-src build/f8/reanim-src/reanim \
      --r2ga build/f8/r2ga/r2ga.exe --only PeaShooter,Zombie

  只想试跑、不覆盖正式产物时：
  python tools/r2ga-convert.py ... --only PeaShooterSingle --out-override build/f33/convtest

注意：产物全部是官方美术的再加工，落在 `game2/mods/assets/`（.gitignore 已忽略），
不得入库、不得随发布包分发。
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ART_ROOT_DEFAULT = "game2/mods/assets/art"

# 非植物场景 → art 下的子目录
SCENE_SUBDIR = {
    "Zombie": "zombies/Zombie",
    "CrazyDave": "characters/CrazyDave",
    "LawnMower": "props/LawnMower",
    "Sun": "effects/Sun",
    "SelectorScreen": "scenes/SelectorScreen",
    "LoadBar_sprout": "scenes/LoadBar",
    "LoadBar_Zombiehead": "scenes/LoadBar",
}


def scene_subdir(name: str, art_root: str) -> str:
    """场景名 → art 下的子目录（与 game2/scripts/battle/battle.gd 的 SCENE_ASSET_SUBDIR 对齐）。"""
    if name in SCENE_SUBDIR:
        return SCENE_SUBDIR[name]
    if name.startswith("Zombie_"):
        # Zombie_charred3 / Zombie_head2 这类变体，按 art/zombies 下已存在的目录做最长前缀匹配
        zombies = os.path.join(art_root, "zombies")
        best = "Zombie"
        if os.path.isdir(zombies):
            low = name.lower()
            for entry in os.listdir(zombies):
                if not os.path.isdir(os.path.join(zombies, entry)):
                    continue
                if low.startswith(entry.lower()) and len(entry) > len(best):
                    best = entry
        return f"zombies/{best}"
    return f"plants/{name}"


def build_part_index(art_root: str) -> dict:
    """文件名（小写）→ art 树里的真实路径（同名的取第一个）。"""
    index = {}
    for dirpath, _dirnames, filenames in os.walk(art_root):
        for fname in filenames:
            if fname.lower().endswith((".png", ".jpg")):
                index.setdefault(fname.lower(), os.path.join(dirpath, fname))
    return index


def run_r2ga(exe: str, reanim_path: str, staging: str, anim_godot_path: str,
             res_godot_path: str) -> list:
    """在 staging 目录里跑一次 R2Ga，返回生成的文件名列表。"""
    local = os.path.join(staging, os.path.basename(reanim_path))
    shutil.copyfile(reanim_path, local)
    cmd = [exe, os.path.basename(reanim_path), anim_godot_path, res_godot_path, "auto"]
    subprocess.run(cmd, cwd=staging, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return [n for n in os.listdir(staging) if n.endswith((".tscn", ".tres"))]


def rewrite_parts(text: str, res_godot_path: str, part_index: dict, scene_dir: str,
                  art_root: str) -> tuple:
    """把 R2Ga 写的贴图路径换成 part_index 里的真实路径；返回 (新文本, 缺失零件列表)。"""
    pattern = re.compile(r'path="' + re.escape(res_godot_path) + r'([^"]+)"')
    missing = []

    def repl(match: "re.Match") -> str:
        part = match.group(1)
        real = part_index.get(part.lower())
        if real is not None:
            rel = os.path.relpath(real, art_root).replace(os.sep, "/")
            return 'path="res://mods/assets/art/' + rel + '"'
        if os.path.exists(os.path.join(scene_dir, part)):
            return match.group(0)
        missing.append(part)
        return match.group(0)

    return pattern.sub(repl, text), missing


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--reanim-src", required=True, help="解包出来的 reanim 目录")
    ap.add_argument("--art-root", default=ART_ROOT_DEFAULT,
                    help="素材根目录（默认 game2/mods/assets/art）")
    ap.add_argument("--r2ga", required=True, help="r2ga.exe 路径")
    ap.add_argument("--only", default=None, help="只转这些名字（逗号分隔），默认全转")
    ap.add_argument("--out-override", default=None,
                    help="把所有产物写到这个目录（试跑用，不碰正式素材）")
    ap.add_argument("--report", default=None, help="JSON 报告输出路径")
    args = ap.parse_args()

    art_root = os.path.abspath(args.art_root)
    part_index = build_part_index(art_root)
    exe = os.path.abspath(args.r2ga)

    names = sorted(n[:-len(".reanim")] for n in os.listdir(args.reanim_src)
                   if n.lower().endswith(".reanim"))
    if args.only:
        wanted = {s.strip() for s in args.only.split(",") if s.strip()}
        names = [n for n in names if n in wanted]

    report = {"converted": [], "failed": [], "missing_parts": {}}
    for name in names:
        src = os.path.join(args.reanim_src, name + ".reanim")
        subdir = scene_subdir(name, art_root)
        scene_dir = os.path.join(art_root, subdir)
        out_dir = args.out_override or scene_dir
        os.makedirs(out_dir, exist_ok=True)
        # R2Ga 的 resource 路径指向"场景目录"；真实文件不一定在那里，稍后逐条改写。
        res_godot_path = f"res://mods/assets/art/{subdir}/"
        anim_godot_path = res_godot_path
        with tempfile.TemporaryDirectory() as staging:
            try:
                produced = run_r2ga(exe, src, staging, anim_godot_path, res_godot_path)
            except subprocess.CalledProcessError as exc:
                report["failed"].append({"name": name, "error": str(exc)})
                continue
            missing_seen = []
            for fname in produced:
                out_name = fname[1:] if fname.startswith(".") else fname
                with open(os.path.join(staging, fname), "r", encoding="utf-8",
                          errors="replace") as f:
                    text = f.read()
                text, missing = rewrite_parts(text, res_godot_path, part_index, scene_dir,
                                              art_root)
                missing_seen.extend(missing)
                with open(os.path.join(out_dir, out_name), "w", encoding="utf-8",
                          newline="\n") as f:
                    f.write(text)
            if missing_seen:
                report["missing_parts"][name] = sorted(set(missing_seen))
            report["converted"].append({"name": name, "files": len(produced), "dir": subdir})
        print(f"converted {name}: {report['converted'][-1]['files']} files -> {subdir}")

    if args.report:
        os.makedirs(os.path.dirname(os.path.abspath(args.report)), exist_ok=True)
        with open(args.report, "w", encoding="utf-8") as f:
            json.dump(report, f, ensure_ascii=False, indent=2)
    print(f"done: {len(report['converted'])} converted, {len(report['failed'])} failed, "
          f"missing-part groups {len(report['missing_parts'])}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
