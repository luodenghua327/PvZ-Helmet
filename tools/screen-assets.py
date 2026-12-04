# -*- coding: utf-8 -*-
"""把 TV(X360) APK 里"图鉴 / 商店 / 选项 / 成就"这几屏要用的 UI 图拷进 game2。

来源：build/f0/tv-apk/assets/files/images（渡维移植的 Xbox 360 版美术）
目标：game2/mods/assets/art/ui/screens/（官方美术，被 .gitignore 忽略，不入库）

用法：
    python tools/screen-assets.py            # 拷贝 + 打印尺寸
    python tools/screen-assets.py --list     # 只列出候选
"""
from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "build" / "f0" / "tv-apk" / "assets" / "files" / "images"
DST = ROOT / "game2" / "mods" / "assets" / "ui" / "screens"

# 每屏需要的图（按用途分组，缺文件只警告不中断）。
GROUPS: dict[str, list[str]] = {
    "almanac": [
        "Almanac.png",
        "Almanac_IndexBack.jpg",
        "Almanac_PlantBack.jpg",
        "Almanac_ZombieBack.jpg",
        "Almanac_GroundDay.jpg",
        "Almanac_GroundNight.jpg",
        "Almanac_GroundPool.jpg",
        "Almanac_GroundIce.jpg",
        "Almanac_GroundNightPool.jpg",
        "Almanac_GroundRoof.jpg",
        "Almanac_PlantCard.png",
        "Almanac_ZombieCard.png",
        "Almanac_PlantBlank.png",
        "Almanac_ZombieBlank.png",
        "Almanac_ZombieWindow.png",
        "Almanac_ZombieWindow2.png",
        "Almanac_Imitater.png",
    ],
    "store": [
        "Store_Background.jpg",
        "Store_BackgroundNight.jpg",
        "Store_Sign.png",
        "Store_PriceTag.png",
        "Store_PrevButton.png",
        "Store_PrevButtonHighlight.png",
        "Store_PrevButtonDisabled.png",
        "Store_NextButton.png",
        "Store_NextButtonHighlight.png",
        "Store_NextButtonDisabled.png",
        "Store_MainMenuButton.png",
        "Store_MainMenuButtonHighlight.png",
        "Store_MainMenuButtonDown.png",
        "Store_SoldOutLabel.png",
        "Store_ComingSoonLabel.png",
        "Store_SpeechBubble.png",
        "Store_SpeechBubble2.png",
        "Store_SpeechBubble3.png",
        "Store_ZenGardenIcon.png",
        "Store_AquariumGardenIcon.png",
        "Store_FirstAidWallnutIcon.png",
        "Store_MushroomGardenIcon.png",
        "Store_TreeOfWisdomIcon.png",
        "Store_PvZIcon.png",
        "Store_Car.png",
        "Store_CarClosed.png",
        "Store_PacketUpgrade.png",
        "storeSeedPack_catTail.png",
        "storeSeedPack_cobCannon.png",
        "storeSeedPack_doubleSunflower.png",
        "storeSeedPack_frozenWatermelon.png",
        "storeSeedPack_gloomShroom.png",
        "storeSeedPack_goldMagnet.png",
        "storeSeedPack_imitater.png",
        "storeSeedPack_repeater.png",
        "storeSeedPack_spikeRock.png",
    ],
    "options": [
        "options_background.png",
        "options_menuback.png",
        "options_checkbox0.png",
        "options_checkbox1.png",
        "options_sliderknob2.png",
        "options_sliderslot.png",
        "button_left.png",
        "button_middle.png",
        "button_right.png",
    ],
    "achievements": [
        "help_menu_image_achmt.png",
        "help_menu_image_shadow.png",
        "help_menu_paper01.png",
        "help_menu_paper02.png",
    ],
    "shared": [
        "dialog_header.png",
        "dialog_topleft.png",
        "dialog_topmiddle.png",
        "dialog_topright.png",
        "dialog_centerleft.png",
        "dialog_centermiddle.png",
        "dialog_centerright.png",
        "dialog_bottomleft.png",
        "dialog_bottommiddle.png",
        "dialog_bottomright.png",
        "dialog_bigbottomleft.png",
        "dialog_bigbottommiddle.png",
        "dialog_bigbottomright.png",
        "lock.png",
        "lock_open.png",
        "SeedPacket_Larger.png",
        "SeedPacket_Shadow.png",
        "Coin_gold.png",
        "Coin_silver.png",
    ],
}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--list", action="store_true", help="只打印来源目录里匹配的文件")
    args = ap.parse_args()

    if not SRC.exists():
        raise SystemExit(f"来源目录不存在：{SRC}")
    DST.mkdir(parents=True, exist_ok=True)

    missing: list[str] = []
    copied = 0
    rows: list[str] = []
    for group, names in GROUPS.items():
        for name in names:
            src = SRC / name
            if not src.exists():
                # images 里也允许同名 .png/.jpg 互换
                alt = src.with_suffix(".png" if src.suffix.lower() == ".jpg" else ".jpg")
                if alt.exists():
                    src = alt
                else:
                    missing.append(f"{group}/{name}")
                    continue
            if args.list:
                rows.append(f"{group}\t{src.name}\t{src.stat().st_size}")
                continue
            dst = DST / src.name
            shutil.copyfile(src, dst)
            copied += 1
            try:
                with Image.open(dst) as im:
                    rows.append(f"{group}\t{src.name}\t{im.width}x{im.height}\t{src.stat().st_size}")
            except Exception as exc:  # noqa: BLE001
                rows.append(f"{group}\t{src.name}\t?\t{src.stat().st_size}\t{exc}")

    if args.list:
        print("\n".join(rows))
        return 0

    print(f"copied={copied} missing={len(missing)} -> {DST}")
    print("group\tfile\tdims\tbytes")
    print("\n".join(rows))
    if missing:
        print("missing:", ", ".join(missing))
    return 0


if __name__ == "__main__":
    sys.exit(main())
