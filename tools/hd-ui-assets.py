#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""从 HD iPad 版 main.rsb 里取出主界面（R3）所需的界面素材，并合成 16:9 主菜单背景。

用法（在仓库根目录）：

    python tools/hd-ui-assets.py                 # 默认：取 2048 档美术 + 合成背景
    python tools/hd-ui-assets.py --list          # 只打印清单，不落盘
    python tools/hd-ui-assets.py --no-compose    # 只取单图，不合成背景

输出目录默认 `game2/mods/assets/art/ui/menu/`（官方美术，`game2/mods/assets/` 已被
`.gitignore` 忽略，**不入库、不随包分发**）。

设计说明（R3）：
* 素材来源只认 `officialArchive` 里的 HD ipa，玩家本地自备；仓库里只保存本脚本与
  尺寸/坐标清单（`game2/mods/assets/art/ui/menu/hd_ui.json` 同样属于本地生成物）。
* HD 版**没有**主菜单 reanim，菜单版式由代码绘制，所以这里只负责"取图 + 合成底图"，
  版式坐标放在 `game2/scripts/ui/hd_main_menu.gd` 里维护。
* 背景合成：`BG1_A`(2048x1024, 天空+树) + `BG1_B`(2048x512, 草地+剪影) 上下拼成
  2048x1536，再按 16:9 居中裁切到 2048x1152，最后缩到 1280x720。
"""

from __future__ import annotations

import argparse
import json
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

HD_APP = os.path.join(ROOT, "build", "f6", "hd-ipa", "Payload", "PvZHD.app")
DEFAULT_RSB = os.path.join(HD_APP, "main.rsb")
DEFAULT_XML = os.path.join(HD_APP, "properties", "resources.xml")
DEFAULT_OUT = os.path.join(ROOT, "game2", "mods", "assets", "ui", "hd")

# (资源 id, 输出名, 说明) —— 顺序即清单顺序，方便对照 docs 里的表
MANIFEST = [
    # 主菜单背景分层
    ("IMAGE_BG1_A", "bg1_a", "背景上层：天空 + 右侧大树"),
    ("IMAGE_BG1_B", "bg1_b", "背景下层：草地 + 远处房屋剪影"),
    ("IMAGE_BG1_HOUSES_OVERLAY", "bg1_houses_overlay", "房屋剪影叠加层"),
    ("IMAGE_BG1_TREEOVERLAY_A", "bg1_tree_a", "树冠叠加层 A"),
    ("IMAGE_BG1_TREEOVERLAY_B", "bg1_tree_b", "树干叠加层 B"),
    ("IMAGE_BG1_TREEOVERLAY_C", "bg1_tree_c", "树冠叠加层 C"),
    ("IMAGE_REANIM_SELECTORSCREEN_LEAVES", "sign_leaves", "树叶装饰（木牌用）"),
    # 四个模式墓碑按钮（普通 / 高亮）
    ("IMAGE_REANIM_BUTTON_ADVENTURE", "btn_adventure", "冒险模式墓碑"),
    ("IMAGE_REANIM_BUTTON_ADVENTURE_LIT", "btn_adventure_lit", "冒险模式墓碑（高亮）"),
    ("IMAGE_REANIM_BUTTON_MINIGAMES", "btn_minigames", "迷你游戏墓碑"),
    ("IMAGE_REANIM_BUTTON_MINIGAMES_LIT", "btn_minigames_lit", "迷你游戏墓碑（高亮）"),
    ("IMAGE_REANIM_BUTTON_PUZZLE", "btn_puzzle", "益智模式墓碑"),
    ("IMAGE_REANIM_BUTTON_PUZZLE_LIT", "btn_puzzle_lit", "益智模式墓碑（高亮）"),
    ("IMAGE_REANIM_BUTTON_SURVIVAL", "btn_survival", "生存模式墓碑"),
    ("IMAGE_REANIM_BUTTON_SURVIVAL_LIT", "btn_survival_lit", "生存模式墓碑（高亮）"),
    # 木牌与图标
    ("IMAGE_REANIM_WOODSIGN1", "sign_welcome", "「欢迎回来」木牌"),
    ("IMAGE_REANIM_WOODSIGN1_HIGHLIGHT", "sign_welcome_hl", "「欢迎回来」木牌（高亮）"),
    ("IMAGE_REANIM_WOODSIGN2", "plank", "木板条纹理（拼字用）"),
    ("IMAGE_SELECTORSCREEN_ALMANAC", "icon_almanac", "图鉴（书）"),
    ("IMAGE_SELECTORSCREEN_ALMANACHIGHLIGHT", "icon_almanac_hl", "图鉴（高亮）"),
    ("IMAGE_SELECTORSCREEN_STORE", "icon_store", "商店（小车）"),
    ("IMAGE_SELECTORSCREEN_STOREHIGHLIGHT", "icon_store_hl", "商店（高亮）"),
    ("IMAGE_SELECTORSCREEN_OPTIONS1", "icon_options", "选项（齿轮 1）"),
    ("IMAGE_SELECTORSCREEN_OPTIONS2", "icon_options_alt", "选项（齿轮 2）"),
    ("IMAGE_REANIM_BUTTON_ACHIEVEMENTS", "icon_achievements", "成就（奖杯牌）"),
    ("IMAGE_REANIM_BUTTON_ACHIEVEMENTS_LIT", "icon_achievements_lit", "成就（高亮）"),
    # 装饰
    ("IMAGE_PVZ_LOGO", "pvz_logo", "PvZ 标志"),
    ("IMAGE_TOMBSTONES", "tombstones", "墓碑贴图集（5x4）"),
    ("IMAGE_REANIM_FOREGROUND_TOMBSTONES", "fg_tombstones", "前景大墓碑"),
]

GROUP_FILTER_2048 = "_2048"


def load_rsb_module():
    """把 tools/rsb-extract.py 当模块加载（复用它的解码与裁切实现）。"""
    import importlib.util

    path = os.path.join(ROOT, "tools", "rsb-extract.py")
    spec = importlib.util.spec_from_file_location("rsb_extract", path)
    mod = importlib.util.module_from_spec(spec)
    sys.modules["rsb_extract"] = mod
    spec.loader.exec_module(mod)
    return mod


def write_png(path: str, width: int, height: int, rows) -> None:
    """stdlib PNG 写入（与 rsb-extract.py 同一实现，避免依赖 Pillow）。"""

    def chunk(tag: bytes, payload: bytes) -> bytes:
        return (struct.pack(">I", len(payload)) + tag + payload
                + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    with open(path, "wb") as fh:
        fh.write(b"\x89PNG\r\n\x1a\n")
        fh.write(chunk(b"IHDR", ihdr))
        fh.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        fh.write(chunk(b"IEND", b""))


def compose_background(out_dir: str, sizes: dict) -> dict | None:
    """BG1_A + BG1_B 拼成 2048x1536，再 16:9 裁切缩放到 1280x720。"""
    a_path = os.path.join(out_dir, "bg1_a.png")
    b_path = os.path.join(out_dir, "bg1_b.png")
    if not (os.path.exists(a_path) and os.path.exists(b_path)):
        return None
    try:
        from PIL import Image
    except ImportError:
        print("skip compose: Pillow 不可用（只取单图）", file=sys.stderr)
        return None

    a = Image.open(a_path).convert("RGBA")
    b = Image.open(b_path).convert("RGBA")
    width = max(a.width, b.width)
    full = Image.new("RGBA", (width, a.height + b.height), (0, 0, 0, 0))
    full.alpha_composite(a, ((width - a.width) // 2, 0))
    full.alpha_composite(b, ((width - b.width) // 2, a.height))

    # 16:9 居中裁切（保留底部草地：顶部天空多裁一些）
    target_h = int(round(full.width * 720 / 1280))
    if target_h <= full.height:
        top = min(full.height - target_h, max(0, int((full.height - target_h) * 0.62)))
    else:
        top = 0
        target_h = full.height
    crop = full.crop((0, top, full.width, top + target_h))
    out = crop.resize((1280, 720), Image.LANCZOS)
    out_path = os.path.join(out_dir, "menu_bg.png")
    out.save(out_path)
    print("compose %s  %dx%d -> 1280x720  (crop top=%d, sheet=%dx%d)"
          % (os.path.relpath(out_path, ROOT), full.width, full.height, top,
             full.width, full.height))
    return {"file": "menu_bg.png", "width": 1280, "height": 720,
            "source": "BG1_A+BG1_B", "crop_top": top,
            "sheet_width": full.width, "sheet_height": full.height}


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="HD 主界面素材抽取 + 背景合成（R3）")
    ap.add_argument("--rsb", default=DEFAULT_RSB)
    ap.add_argument("--xml", default=DEFAULT_XML)
    ap.add_argument("--out", default=DEFAULT_OUT)
    ap.add_argument("--list", action="store_true", help="只打印清单")
    ap.add_argument("--no-compose", action="store_true", help="不合成背景")
    ap.add_argument("--only", default=None, help="只处理 id 里含该子串的条目")
    args = ap.parse_args(argv)

    if args.list:
        for rid, name, desc in MANIFEST:
            print("%-44s -> %-24s %s" % (rid, name + ".png", desc))
        return 0

    for path, label in ((args.rsb, "main.rsb"), (args.xml, "resources.xml")):
        if not os.path.exists(path):
            print("缺少 %s：%s" % (label, path), file=sys.stderr)
            print("请先把 HD ipa 解包到 build/f6/hd-ipa（见 docs/07-hd-rsb-spike.md）",
                  file=sys.stderr)
            return 2

    rx = load_rsb_module()
    rsb = rx.Rsb(args.rsb)
    xml = rx.parse_resources_xml(args.xml)
    os.makedirs(args.out, exist_ok=True)

    entries = {}
    failures = []
    for rid, name, desc in MANIFEST:
        if args.only and args.only.lower() not in (rid + name).lower():
            continue
        # 用临时目录接 cmd_sub 的 `<ID>_<W>x<H>.png` 命名，再改名成固定名
        try:
            files_before = set(os.listdir(args.out))
            rx.cmd_sub(rsb, xml, args.out, rid, GROUP_FILTER_2048)
            new = [f for f in os.listdir(args.out) if f not in files_before]
            if not new:
                failures.append((rid, "no output"))
                continue
            src = os.path.join(args.out, new[0])
            dst = os.path.join(args.out, name + ".png")
            if os.path.exists(dst):
                os.remove(dst)
            os.rename(src, dst)
            width, height = new[0].rsplit("_", 1)[1][:-4].split("x")
            entries[name] = {"id": rid, "file": name + ".png",
                             "width": int(width), "height": int(height),
                             "desc": desc}
        except SystemExit as exc:  # cmd_sub 用 SystemExit 报错
            failures.append((rid, str(exc)))
        except Exception as exc:  # noqa: BLE001 - 单个资源失败不影响整体
            failures.append((rid, repr(exc)))

    bg = None
    if not args.no_compose:
        bg = compose_background(args.out, entries)

    manifest = {
        "tier": 2048,
        "source": "HD iPad main.rsb (本地解包，不随包分发)",
        "background": bg,
        "images": entries,
        "failures": [{"id": rid, "error": err} for rid, err in failures],
    }
    man_path = os.path.join(args.out, "hd_ui.json")
    with open(man_path, "w", encoding="utf-8") as fh:
        json.dump(manifest, fh, ensure_ascii=False, indent=2)
    print("manifest %s  images=%d failures=%d"
          % (os.path.relpath(man_path, ROOT), len(entries), len(failures)))
    for rid, err in failures:
        print("  FAIL %s: %s" % (rid, err), file=sys.stderr)
    return 0 if not failures else 1


if __name__ == "__main__":
    raise SystemExit(main())
