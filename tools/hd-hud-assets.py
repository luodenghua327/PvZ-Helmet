# -*- coding: utf-8 -*-
"""导出 Pad HD 的战斗 HUD 贴图（阳光银行 / 铲子槽 / 种子包底图 / 高亮光）。

用法：python tools/hd-hud-assets.py [--hd build/f6/hd-ipa/Payload/PvZHD.app] [--out game2/mods/assets/art/ui/hud]
"""
from __future__ import annotations

import argparse
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# id -> 输出文件名（2048 档，本工程按 1024 逻辑屏的 1.25 倍缩放使用）
MANIFEST = {
    "IMAGE_SUNBANK": "sunbank.png",
    "IMAGE_SHOVELBANK": "shovelbank.png",
    "IMAGE_SEEDPACKET_BLANK": "packet_blank.png",
    "IMAGE_SEEDPACKETGLOW": "packet_glow.png",
}


def load_rsb_module():
    spec = importlib.util.spec_from_file_location("rsb_extract", ROOT / "tools" / "rsb-extract.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--hd", default=str(ROOT / "build" / "f6" / "hd-ipa" / "Payload" / "PvZHD.app"))
    ap.add_argument("--out", default=str(ROOT / "game2" / "mods" / "assets" / "ui" / "hd" / "hud"))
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
    failures = 0
    for image_id, name in MANIFEST.items():
        try:
            rx.cmd_sub(archive, resources, str(tmp), image_id, "_2048")
        except Exception as exc:  # noqa: BLE001 - 缺图不影响其它 HUD 素材
            print(f"[fail] {image_id}: {exc}")
            failures += 1
            continue
        produced = sorted(tmp.glob(f"{image_id}_*.png"))
        if not produced:
            print(f"[fail] {image_id}: 未产出 png")
            failures += 1
            continue
        src = produced[-1]
        dst = out / name
        if dst.exists():
            dst.unlink()
        src.replace(dst)
        print(f"[ok] {image_id} -> {name} ({dst.stat().st_size} B)")
    for leftover in tmp.glob("*"):
        leftover.unlink()
    tmp.rmdir()
    print(f"images={len(MANIFEST) - failures} failures={failures} -> {out}")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
