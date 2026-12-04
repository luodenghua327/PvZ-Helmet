"""从 HD (iPad) main.rsb 导出「战斗背景 + 旗标进度条」素材。

用法（在仓库根目录）：
    py -X utf8 tools/hd-level-assets.py [--rsb ...] [--xml ...] [--out ...]

输出（默认 `game2/mods/assets/art/ui/menu/`，被 .gitignore 忽略，官方美术不入库）：
    battle/bg_day.png      IMAGE_BACKGROUND1（2048 档，2800×1536）
    battle/bg_night.png    IMAGE_BACKGROUND2（黑夜）
    battle/bg_pool.png     IMAGE_BACKGROUND3（泳池）
    battle/bg_fog.png      IMAGE_BACKGROUND4（浓雾）
    battle/bg_roof.png     IMAGE_BACKGROUND5（屋顶）
    hud/flagmeter.png      IMAGE_FLAGMETER（进度条底）
    hud/flagmeter_fill.png IMAGE_FLAGMETER_FILL（进度填充）
    hud/flagmeter_flag.png IMAGE_FLAGMETER_FLAG（旗子）
    hud/flagmeter_pole.png IMAGE_FLAGMETER_FLAG_POLE（旗杆）
    hud/flagmeter_head.png IMAGE_FLAGMETER_HEAD（僵尸头标记）

依赖 `tools/rsb-extract.py`（同目录，用 importlib 载入）。
"""

from __future__ import annotations

import argparse
import importlib.util
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

DEFAULT_RSB = ROOT / "build/f6/hd-ipa/Payload/PvZHD.app/main.rsb"
DEFAULT_XML = ROOT / "build/f6/hd-ipa/Payload/PvZHD.app/properties/resources.xml"
DEFAULT_OUT = ROOT / "game2/mods/assets/art/ui/menu"

#: (资源 id, 相对输出路径)
MANIFEST: list[tuple[str, str]] = [
    ("IMAGE_BACKGROUND1", "battle/bg_day.png"),
    ("IMAGE_BACKGROUND2", "battle/bg_night.png"),
    ("IMAGE_BACKGROUND3", "battle/bg_pool.png"),
    ("IMAGE_BACKGROUND4", "battle/bg_fog.png"),
    ("IMAGE_BACKGROUND5", "battle/bg_roof.png"),
    ("IMAGE_FLAGMETER", "hud/flagmeter.png"),
    ("IMAGE_FLAGMETER_FILL", "hud/flagmeter_fill.png"),
    ("IMAGE_FLAGMETER_FLAG", "hud/flagmeter_flag.png"),
    ("IMAGE_FLAGMETER_FLAG_POLE", "hud/flagmeter_pole.png"),
    ("IMAGE_FLAGMETER_HEAD", "hud/flagmeter_head.png"),
]

#: 背景与旗标进度条都只要 2048 档。
GROUP = "_2048"


def load_rsb_module():
    path = ROOT / "tools/rsb-extract.py"
    spec = importlib.util.spec_from_file_location("rsb_extract", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)  # type: ignore[union-attr]
    return module


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="导出 HD 战斗背景与旗标进度条素材")
    parser.add_argument("--rsb", default=str(DEFAULT_RSB))
    parser.add_argument("--xml", default=str(DEFAULT_XML))
    parser.add_argument("--out", default=str(DEFAULT_OUT))
    parser.add_argument("--only", default="", help="只导这些资源 id（逗号分隔）")
    args = parser.parse_args(argv)

    rsb_path = Path(args.rsb)
    xml_path = Path(args.xml)
    out_root = Path(args.out)
    if not rsb_path.is_file():
        print(f"[fail] rsb 不存在：{rsb_path}")
        return 2
    if not xml_path.is_file():
        print(f"[fail] resources.xml 不存在：{xml_path}")
        return 2

    only = {item.strip() for item in args.only.split(",") if item.strip()}
    entries = [(rid, rel) for rid, rel in MANIFEST if not only or rid in only]

    rx = load_rsb_module()
    archive = rx.Rsb(str(rsb_path))
    resources = rx.parse_resources_xml(str(xml_path))

    ok = 0
    failed: list[str] = []
    with tempfile.TemporaryDirectory(prefix="hdlevel_") as tmp:
        tmp_dir = Path(tmp)
        for rid, rel in entries:
            target = out_root / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            try:
                rx.cmd_sub(archive, resources, tmp_dir, rid, GROUP)
            except Exception as exc:  # noqa: BLE001
                failed.append(f"{rid}: {exc}")
                print(f"[fail] {rid}: {exc}")
                continue
            produced = _pick_newest(tmp_dir, rid)
            if produced is None:
                failed.append(f"{rid}: 没有产出文件")
                print(f"[fail] {rid}: 没有产出文件")
                continue
            shutil.move(str(produced), str(target))
            # 清掉临时目录里本轮产出，避免下一轮误取
            for leftover in tmp_dir.glob("*"):
                leftover.unlink()
            ok += 1
            print(f"[ok] {rid} -> {rel} ({target.stat().st_size:,}B)")

    # 顺手写一份尺寸清单，方便版式换算
    summary = out_root / "hd_level_assets.txt"
    lines = [f"rsb={rsb_path.name}", f"xml={xml_path.name}", f"group={GROUP}", ""]
    from PIL import Image  # noqa: PLC0415  (只在末尾用一次)

    for _rid, rel in entries:
        path = out_root / rel
        if not path.is_file():
            continue
        with Image.open(path) as im:
            lines.append(f"{rel}\t{im.width}x{im.height}\t{path.stat().st_size}B")
    summary.write_text("\n".join(lines) + "\n", encoding="utf-8")

    print(f"\nimages={ok} failures={len(failed)} out={out_root}")
    print(f"清单：{summary}")
    return 0 if not failed else 1


def _pick_newest(folder: Path, rid: str) -> Path | None:
    candidates = [p for p in folder.iterdir() if p.is_file() and p.suffix.lower() == ".png"]
    if not candidates:
        return None
    return max(candidates, key=lambda p: p.stat().st_mtime)


if __name__ == "__main__":
    sys.exit(main())
