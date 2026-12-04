"""Prepare front-end assets for the adventure level-select screen.

Source: the already-extracted Android TV (Xbox 360 port) asset tree
`build/f0/tv-apk/assets/files/images/`.

Outputs (official art -> git-ignored `game2/mods/assets/art/ui/levels/`):
  challenge_bg.jpg    挑战/选关背景（1280x720）
  lock.png / lock_open.png
  thumb_<key>.jpg     6 张区域缩略图（白天/黑夜/泳池/浓雾/屋顶/屋顶 Boss）

Usage:
  python tools/adventure-select-assets.py
"""

import shutil
from pathlib import Path

from PIL import Image, ImageFilter

ROOT = Path(r"D:\PvZModified")
SRC = ROOT / "build/f0/tv-apk/assets/files/images"
OUT = ROOT / "game2/mods/assets/art/ui/levels"

THUMB_KEYS = {
    "day": "background1.jpg",
    "night": "background2.jpg",
    "pool": "background3.jpg",
    "fog": "background4.jpg",
    "roof": "background5.jpg",
    "roof_boss": "background6boss.jpg",
}

THUMB_SIZE = (400, 225)
COPY = ["Challenge_Background.jpg", "lock.png", "lock_open.png"]


def make_thumb(src: Path, dst: Path) -> None:
    img = Image.open(src).convert("RGB")
    w, h = img.size
    # 原图 1880x720：居中裁成 16:9 再缩放，避免缩略图被拉扁
    target_ratio = THUMB_SIZE[0] / THUMB_SIZE[1]
    if w / h > target_ratio:
        new_w = int(round(h * target_ratio))
        x0 = (w - new_w) // 2
        img = img.crop((x0, 0, x0 + new_w, h))
    else:
        new_h = int(round(w / target_ratio))
        y0 = (h - new_h) // 2
        img = img.crop((0, y0, w, y0 + new_h))
    img = img.resize(THUMB_SIZE, Image.LANCZOS)
    img.save(dst, quality=88)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    # 背景：把挑战界面底图压暗 + 轻模糊，避免原图中间的木质横幅抢戏，也让亮色缩略图更突出。
    bg = Image.open(SRC / "Challenge_Background.jpg").convert("RGB")
    bg = bg.filter(ImageFilter.GaussianBlur(16.0))
    bg = Image.eval(bg, lambda v: int(v * 0.42))
    bg.save(OUT / "select_bg.jpg", quality=90)
    print("bg    -> select_bg.jpg")
    for name in ("lock.png", "lock_open.png"):
        shutil.copyfile(SRC / name, OUT / name)
        print(f"icon  -> {name}")
    for key, name in THUMB_KEYS.items():
        dst = OUT / f"thumb_{key}.jpg"
        make_thumb(SRC / name, dst)
        print(f"thumb -> {dst.name} ({dst.stat().st_size} B)")


if __name__ == "__main__":
    main()
