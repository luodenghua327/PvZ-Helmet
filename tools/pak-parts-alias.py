#!/usr/bin/env python3
"""pak-parts-alias.py —— 从 main.pak 取 reanim 零件图并按 R2Ga 期望的文件名落盘。

背景：R2Ga 转换器把图片 id 统一成“首字母大写、其余小写”的形式
（IMAGE_REANIM_SELECTORSCREEN_BG -> Selectorscreen_bg.png），而 pak 里这些
图层常常是 .jpg 或带下划线的变体（SelectorScreen_BG.jpg / SelectorScreen_BG_Center_.png）。
本工具按别名表取图、统一转成 PNG 并改成 R2Ga 期望的名字，避免转换器报 missing_parts。

用法：
  python tools/pak-parts-alias.py <main.pak> <out_dir> [--map Name=alias.png ...]
仅读取，不修改 pak；输出的是版权素材，不得入库/发布。
"""
import argparse
import importlib.util
import io
import os
import sys

from PIL import Image


def load_pak_class(path=r"tools\pak-list.py"):
    """按文件路径加载 pak-list.py（模块名带连字符，不能直接 import）。"""
    spec = importlib.util.spec_from_file_location("paklist", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.Pak


# 默认别名表：R2Ga 期望名 -> pak 里真实存在的候选名（按优先级）
DEFAULT_MAP = {
    "Selectorscreen_bg.png": ["reanim/SelectorScreen_BG.jpg", "reanim/SelectorScreen_BG_.png"],
    "Selectorscreen_bg_center.png": [
        "reanim/SelectorScreen_BG_Center.jpg",
        "reanim/SelectorScreen_BG_Center_.png",
    ],
    "Selectorscreen_bg_left.png": [
        "reanim/SelectorScreen_BG_Left.jpg",
        "reanim/SelectorScreen_BG_Left_.png",
    ],
    "Selectorscreen_bg_right.png": [
        "reanim/SelectorScreen_BG_Right.jpg",
        "reanim/SelectorScreen_BG_Right_.png",
    ],
}


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("pak")
    ap.add_argument("out_dir")
    ap.add_argument("--map", action="append", default=[], help="额外别名：期望名=候选名")
    args = ap.parse_args(argv)

    alias = dict(DEFAULT_MAP)
    for item in args.map:
        want, cand = item.split("=", 1)
        alias.setdefault(want, []).insert(0, cand)

    Pak = load_pak_class()
    pak = Pak(args.pak)
    # pak 记录名是反斜杠，统一成正斜杠后再建索引
    index = {name.replace("\\", "/").lower(): rec for rec, name in
             ((rec, rec[0]) for rec in pak.records)}
    os.makedirs(args.out_dir, exist_ok=True)

    ok = 0
    for want, candidates in alias.items():
        rec = None
        for cand in candidates:
            rec = index.get(cand.lower())
            if rec is not None:
                break
        if rec is None:
            print("MISS", want, "->", candidates)
            continue
        data = pak.read(rec)
        img = Image.open(io.BytesIO(data)).convert("RGBA")
        dst = os.path.join(args.out_dir, want)
        img.save(dst)
        print("OK  ", want, "<-", rec[0], img.size)
        ok += 1
    print(f"done: {ok}/{len(alias)}")
    return 0 if ok == len(alias) else 1


if __name__ == "__main__":
    sys.exit(main())
