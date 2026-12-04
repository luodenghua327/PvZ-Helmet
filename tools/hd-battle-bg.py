# -*- coding: utf-8 -*-
"""导出 Pad HD 的战斗背景（`IMAGE_BACKGROUND1` 2048 档，2800×1536）并量出草坪矩形。

草坪矩形用于把背景与 `BoardGrid` 对齐：背景按 `scale` 缩放后，草坪左上角要落在
`BoardGrid.ORIGIN` 上，这样种植格、僵尸行、割草机都与背景草地严格重合。

用法：python tools/hd-battle-bg.py [--hd build/f6/hd-ipa/Payload/PvZHD.app] [--out game2/mods/assets/art/backgrounds]
"""
from __future__ import annotations

import argparse
import importlib.util
import json
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

# BoardGrid 的目标几何（逻辑 1280×720 画布）：9 列 × 5 行。
BOARD_ORIGIN = (200.0, 178.0)
BOARD_CELL = (91.0, 101.0)


def load_rsb_module():
    spec = importlib.util.spec_from_file_location("rsb_extract", ROOT / "tools" / "rsb-extract.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def measure_lawn(img: Image.Image) -> tuple[int, int, int, int]:
    """按"亮绿草地"像素量出草坪外接矩形。"""
    rgb = img.convert("RGB")
    w, h = rgb.size
    px = rgb.load()
    threshold = w // 8

    def is_lawn(c: tuple[int, int, int]) -> bool:
        r, g, b = c
        return g > 110 and g - r > 55 and g - b > 55

    top = bottom = None
    for y in range(h):
        count = 0
        for x in range(0, w, 4):
            if is_lawn(px[x, y]):
                count += 1
        if count > threshold:
            if top is None:
                top = y
            bottom = y
    if top is None or bottom is None:
        raise SystemExit("没量到草坪区域")

    mid = (top + bottom) // 2
    xs = [x for x in range(w) if is_lawn(px[x, mid])]
    left, right = min(xs), max(xs)
    return left, top, right - left + 1, bottom - top + 1


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--hd", default=str(ROOT / "build" / "f6" / "hd-ipa" / "Payload" / "PvZHD.app"))
    ap.add_argument("--out", default=str(ROOT / "game2" / "mods" / "assets" / "ui" / "hd" / "battle"))
    args = ap.parse_args()

    hd = Path(args.hd)
    rsb_path, xml_path = hd / "main.rsb", hd / "properties" / "resources.xml"
    if not rsb_path.exists() or not xml_path.exists():
        print(f"缺少 HD 资源：{rsb_path}")
        return 2
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    tmp = out / "_tmp"
    tmp.mkdir(parents=True, exist_ok=True)

    rx = load_rsb_module()
    archive = rx.Rsb(str(rsb_path))
    resources = rx.parse_resources_xml(str(xml_path))
    rx.cmd_sub(archive, resources, str(tmp), "IMAGE_BACKGROUND1", "_2048")
    produced = sorted(tmp.glob("IMAGE_BACKGROUND1_*.png"))
    if not produced:
        print("[fail] IMAGE_BACKGROUND1 未产出")
        return 1
    dst = out / "bg_day.png"
    if dst.exists():
        dst.unlink()
    produced[0].replace(dst)
    for leftover in tmp.glob("*"):
        leftover.unlink()
    tmp.rmdir()

    img = Image.open(dst)
    left, top, width, height = measure_lawn(img)
    scale = BOARD_CELL[0] / (width / 9.0)
    scale_y = BOARD_CELL[1] / (height / 5.0)
    scale = round((scale + scale_y) * 0.5, 4)
    data = {
        "source": "IMAGE_BACKGROUND1_2048",
        "image": "res://mods/assets/art/backgrounds/bg_day.png",
        "image_size": [img.size[0], img.size[1]],
        "lawn": {"x": left, "y": top, "w": width, "h": height},
        "board": {
            "origin": list(BOARD_ORIGIN),
            "cell": list(BOARD_CELL),
            "cols": 9,
            "rows": 5,
        },
        "scale": scale,
        "offset": [
            round(BOARD_ORIGIN[0] - left * scale, 3),
            round(BOARD_ORIGIN[1] - top * scale, 3),
        ],
    }
    (out / "battle_bg.json").write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    print(
        f"bg={img.size[0]}x{img.size[1]} lawn=({left},{top},{width},{height}) "
        f"scale={scale} offset={data['offset']} -> {dst}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
