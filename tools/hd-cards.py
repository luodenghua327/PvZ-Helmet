"""hd-cards.py —— 从 Pad HD 版的 `IMAGE_SEEDPACKETS` 图集（7×8 = 56 张种子卡片）
切出单张卡图，供 game2 战斗种子栏 / 选卡屏使用。

来源：build/f6/hd-ipa/Payload/PvZHD.app/{main.rsb,properties/resources.xml}
图集：`SeedPackets_SeedAtlas_2048` 页内的 `IMAGE_SEEDPACKETS`（cols=7 rows=8，
2048 档导出为 910×1440，单张 130×180）。

用法：
  python tools/hd-cards.py
  python tools/hd-cards.py --out game2/mods/assets/art/ui/cards --sheet build/f24/hd_cards

产物：`<out>/<plant_id>.png`（已知植物）+ `<out>/cell_<row>_<col>.png`（其余）+ `<out>/cards_index.json`
（不写进仓库；`game2/mods/assets/` 已被 .gitignore 忽略）
"""

import argparse
import importlib.util
import json
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_RSB = ROOT / "build/f6/hd-ipa/Payload/PvZHD.app/main.rsb"
DEFAULT_XML = ROOT / "build/f6/hd-ipa/Payload/PvZHD.app/properties/resources.xml"
DEFAULT_OUT = ROOT / "game2/mods/assets/art/ui/cards"

# 图集里的卡片顺序（7 列 × 8 行，行优先）。只标出已经确认的，其余留空。
NAMES = [
    "PeaShooter", "SunFlower", "CherryBomb", "Wallnut", "PotatoMine", "SnowPea", "Chomper",
    "Repeater", "PuffShroom", "SunShroom", "FumeShroom", "Gravebuster", "HypnoShroom", "ScaredyShroom",
    "IceShroom", "DoomShroom", "LilyPad", "Squash", "ThreePeater", "Tanglekelp", "Jalapeno",
    "Spikeweed", "Torchwood", "Tallnut", "SeaShroom", "Plantern", "Cactus", "Blover",
    "SplitPea", "Starfruit", "Pumpkin", "Magnetshroom", "Cabbagepult", "FlowerPot", "Kernelpult",
    "Coffeebean", "Garlic", "Umbrellaleaf", "Marigold", "Melonpult", "GatlingPea", "TwinSunflower",
    "GloomShroom", "Cattail", "WinterMelon", "GoldMagnet", "Spikerock", "CobCannon", "Imitater",
    "", "", "",
]
COLS, ROWS = 7, 8


def load_rsb_module():
    spec = importlib.util.spec_from_file_location("rsb", ROOT / "tools/rsb-extract.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def extract_sheet(rsb_path: Path, xml_path: Path, sheet_dir: Path) -> Path:
    sheet_dir.mkdir(parents=True, exist_ok=True)
    existing = sorted(sheet_dir.glob("IMAGE_SEEDPACKETS_*.png"))
    if existing:
        return existing[0]
    rx = load_rsb_module()
    rsb = rx.Rsb(rsb_path)
    xml = rx.load_xml(xml_path)
    rx.cmd_sub(rsb, xml, sheet_dir, "IMAGE_SEEDPACKETS", "_2048")
    found = sorted(sheet_dir.glob("IMAGE_SEEDPACKETS_*.png"))
    if not found:
        raise SystemExit("导出失败：没找到 IMAGE_SEEDPACKETS 的 PNG")
    return found[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rsb", default=str(DEFAULT_RSB))
    ap.add_argument("--xml", default=str(DEFAULT_XML))
    ap.add_argument("--out", default=str(DEFAULT_OUT))
    ap.add_argument("--sheet", default=str(ROOT / "build/f24/hd_cards"))
    args = ap.parse_args()

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    sheet_path = extract_sheet(Path(args.rsb), Path(args.xml), Path(args.sheet))
    sheet = Image.open(sheet_path).convert("RGBA")
    cw = sheet.width // COLS
    ch = sheet.height // ROWS
    index = {"sheet": sheet_path.name, "cell": [cw, ch], "cards": {}}
    for row in range(ROWS):
        for col in range(COLS):
            cell = sheet.crop((col * cw, row * ch, (col + 1) * cw, (row + 1) * ch))
            idx = row * COLS + col
            name = NAMES[idx] if idx < len(NAMES) else ""
            filename = f"{name}.png" if name else f"cell_{row}_{col}.png"
            cell.save(out / filename)
            if name:
                index["cards"][name] = filename
    (out / "cards_index.json").write_text(json.dumps(index, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"sheet={sheet_path.name} {sheet.width}x{sheet.height} cell={cw}x{ch} -> {out} ({len(index['cards'])} named cards)")


if __name__ == "__main__":
    main()
