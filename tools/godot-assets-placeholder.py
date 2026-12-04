#!/usr/bin/env python3
"""godot-assets-placeholder.py —— 为工程里"作者自制、官方 pak 无来源"的缺资产补占位图。

用途：本地跑通验证，不代表最终素材方案。
  * 缺失的 .png 引用 → 写 1x1 全透明 PNG（Godot 会正常导入为 Texture2D）。
  * 缺失的无扩展名引用（reanim/Tanglekelp_arm 等）→ 暂不处理，仅报告。
  * 缺失音频（mp3）→ 不处理（脚本 preload 失败，非致命）。

用法: python tools/godot-assets-placeholder.py [--project third_party/PVZ-Godot-Dream]
"""

import argparse
import os
import struct
import zlib

# 1x1 透明 PNG（手工拼装，无第三方依赖）
def png_1x1_transparent():
    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))
    ihdr = struct.pack(">IIBBBBB", 1, 1, 8, 6, 0, 0, 0)  # 1x1, 8bit, RGBA
    raw = b"\x00\x00\x00\x00\x00"  # filter=0 + RGBA(0,0,0,0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", default=os.path.join("third_party", "PVZ-Godot-Dream"))
    ap.add_argument("--log", default=os.path.join("build", "logs", "godot-run3.txt"))
    args = ap.parse_args()

    raw = open(args.log, "rb").read()
    text = raw.decode("utf-16", errors="replace") if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else raw.decode("utf-8", errors="replace")
    missing = sorted({m.split(" (")[0] for m in (line.split("Resource file not found: ", 1)[1].strip()
                                                 for line in text.splitlines() if "Resource file not found: " in line)})
    png = png_1x1_transparent()
    written, skipped = [], []
    for rel in missing:
        if not rel.startswith("res://assets/"):
            continue
        target = os.path.join(args.project, rel[len("res://"):].replace("/", os.sep))
        if not rel.lower().endswith(".png"):
            skipped.append(rel)
            continue
        if os.path.exists(target):
            skipped.append(rel + "  (已存在)")
            continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, "wb") as f:
            f.write(png)
        written.append(rel)
    print("占位写入 : %d" % len(written))
    for w in written:
        print("  + " + w)
    print("跳过     : %d" % len(skipped))
    for s in skipped:
        print("  - " + s)


if __name__ == "__main__":
    main()
