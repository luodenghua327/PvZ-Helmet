"""从 Pad HD 的 main.rsb 导出「战前选卡屏」用到的美术，统一成固定文件名。

用法::

    python tools/hd-chooser-assets.py
    python tools/hd-chooser-assets.py --hd <hd-ipa 解包目录> --out <输出目录>

产物（默认写到 game2/mods/assets/art/ui/chooser/，该目录被 .gitignore 忽略）::

    panel_top.png        1164x105  木质面板顶（含 "CHOOSE YOUR PLANTS" 烤字）
    panel_middle.png     1164x2    面板中段可平铺木纹
    panel_bottom.png     1164x40   面板底边
    lets_rock.png        222x234   "LET'S ROCK!" 木牌按钮
    lets_rock_glow.png   222x236   同上高亮
    summary.txt                   本次导出清单

素材是官方美术，不进仓库、不进发布包，玩家自备 pak。
"""

from __future__ import annotations

import argparse
import importlib.util
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

DEFAULT_HD = ROOT / "build" / "f6" / "hd-ipa" / "Payload" / "PvZHD.app"
DEFAULT_OUT = ROOT / "game2" / "mods" / "assets" / "ui" / "hd" / "chooser"

# 资源 id -> 固定文件名
MANIFEST = {
    "IMAGE_SEEDCHOOSER_BACKGROUND_TOP": "panel_top.png",
    "IMAGE_SEEDCHOOSER_BACKGROUND_MIDDLE": "panel_middle.png",
    "IMAGE_SEEDCHOOSER_BACKGROUND_BOTTOM": "panel_bottom.png",
    "IMAGE_SEEDCHOOSER_BUTTON": "lets_rock.png",
    "IMAGE_SEEDCHOOSER_BUTTON_GLOW": "lets_rock_glow.png",
}

GROUP = "_2048"


def load_rsb_module():
    path = ROOT / "tools" / "rsb-extract.py"
    spec = importlib.util.spec_from_file_location("rsb_extract", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="导出 HD 战前选卡屏美术")
    parser.add_argument("--hd", default=str(DEFAULT_HD), help="PvZHD.app 解包目录")
    parser.add_argument("--out", default=str(DEFAULT_OUT), help="输出目录")
    args = parser.parse_args(argv)

    hd = Path(args.hd)
    rsb = hd / "main.rsb"
    xml = hd / "properties" / "resources.xml"
    for path in (rsb, xml):
        if not path.exists():
            print(f"missing: {path}", file=sys.stderr)
            return 2

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    tmp = out / "_raw"
    tmp.mkdir(exist_ok=True)

    rx = load_rsb_module()
    archive = rx.Rsb(str(rsb))
    resources = rx.parse_resources_xml(str(xml))
    lines: list[str] = []
    failures = 0
    for image_id, final_name in MANIFEST.items():
        try:
            rx.cmd_sub(archive, resources, str(tmp), image_id, GROUP)
        except Exception as exc:  # noqa: BLE001 - 导出失败只记录，不中断
            print(f"[fail] {image_id}: {exc}")
            failures += 1
            continue
        produced = sorted(tmp.glob(f"{image_id}_*.png"))
        if not produced:
            print(f"[fail] {image_id}: 没有产出文件")
            failures += 1
            continue
        shutil.copyfile(produced[-1], out / final_name)
        from PIL import Image  # noqa: PLC0415 - 只有成功时才需要

        with Image.open(out / final_name) as img:
            lines.append(f"{final_name}\t{img.width}x{img.height}\t<- {image_id}")

    for leftover in tmp.glob("*.png"):
        leftover.unlink()
    tmp.rmdir()

    (out / "summary.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    print(f"images={len(lines)} failures={failures} -> {out}")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
