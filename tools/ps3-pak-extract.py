#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""解包 PS3 版《植物大战僵尸》的 main.pak（PSN 版 NPUA30059）。

和 PC 版 pak 的差别（本次实测）：
  * 文件头同样是 magic 0xBAC04AC0 + u32 version，但**没有 PC 版那层 XOR 0xF7 加密**；
  * 记录布局： [flags u8][nameWidth u8][name][storedSize u32][rawSize u32][fileTime u64]，
    flags & 0x80 表示记录表结束；
  * 数据区按记录顺序紧凑存放，但**每条记录内容前有 3~13 字节不等的填充/前缀**；
  * 带 rawSize 的记录（ps3 的 `.ptx`）内容是 **zlib 流**，解压后长度 == rawSize；
  * 解压后的 `.ptx` 其实是标准 **DDS / DXT5** 贴图（magic "DDS "，fourCC "DXT5"）。

用法：
  python tools/ps3-pak-extract.py --pak <main.pak> --out <dir> [--grep REGEX]
                                  [--png] [--flat] [--list]

  --png   把 .ptx 解成 PNG（Pillow 读 DDS→RGBA），文件名后缀改 .png
  --flat  扁平输出（只保留文件名），适合给 reanim 零件目录喂图
"""
from __future__ import annotations

import argparse
import io
import re
import struct
import sys
import zlib
from pathlib import Path

MAGIC = 0xBAC04AC0
ZLIB_HEADS = (b"\x78\x9c", b"\x78\xda", b"\x78\x01")
TEXT_HEADS = (b"<", b"GIF8", b"\x89PNG", b"\xff\xd8", b"\xef\xbb\xbf")


def parse_pak(raw: bytes):
    magic, version = struct.unpack("<II", raw[:8])
    if magic != MAGIC:
        raise SystemExit(f"bad magic 0x{magic:08X}, expected 0x{MAGIC:08X}")
    off = 8
    recs = []
    while True:
        flags = raw[off]
        off += 1
        if flags & 0x80:
            break
        name_width = raw[off]
        off += 1
        name = raw[off:off + name_width].decode("latin-1")
        off += name_width
        stored, raw_size = struct.unpack("<II", raw[off:off + 8])
        off += 8
        file_time = struct.unpack("<Q", raw[off:off + 8])[0]
        off += 8
        recs.append({"name": name, "stored": stored, "raw": raw_size, "time": file_time})
    return version, recs, off


def find_payload(raw: bytes, pos: int, size: int) -> tuple[bytes, int] | None:
    """未压缩记录：在 pos..pos+32 内找内容起点（XML 文本 / GIF / PNG / JPEG / BOM）。

    返回 (内容, 内容结束偏移)。
    """
    for k in range(0, 33):
        head = raw[pos + k:pos + k + 8]
        if head.startswith(TEXT_HEADS):
            start = pos + k
            return raw[start:start + size], start + size
    return None


def inflate_at(raw: bytes, pos: int, size: int, want: int) -> tuple[bytes, int] | None:
    """在 pos..pos+32 内找 zlib 流并解压，要求输出长度 == want。"""
    for k in range(0, 33):
        s = pos + k
        if raw[s:s + 2] not in ZLIB_HEADS:
            continue
        try:
            d = zlib.decompressobj(15)
            data = d.decompress(raw[s:s + size]) + d.flush()
        except zlib.error:
            continue
        if len(data) == want:
            return data, s + size
    return None


def dds_to_png(data: bytes) -> bytes | None:
    try:
        from PIL import Image
    except ImportError:
        return None
    if not data.startswith(b"DDS "):
        return None
    try:
        with Image.open(io.BytesIO(data)) as im:
            im = im.convert("RGBA")
            buf = io.BytesIO()
            im.save(buf, format="PNG")
            return buf.getvalue()
    except Exception:
        return None


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pak", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--grep")
    ap.add_argument("--png", action="store_true", help="ptx(DDS) 转 PNG")
    ap.add_argument("--flat", action="store_true", help="扁平输出")
    ap.add_argument("--list", action="store_true", help="只列记录")
    args = ap.parse_args(argv)

    raw = Path(args.pak).read_bytes()
    version, recs, data_start = parse_pak(raw)
    print(f"pak={args.pak} version={version} records={len(recs)} data_start={data_start} size={len(raw)}")

    if args.list:
        for r in recs:
            print(f"{r['stored']:9d} {r['raw']:9d}  {r['name']}")
        return 0

    outdir = Path(args.out)
    outdir.mkdir(parents=True, exist_ok=True)
    pattern = re.compile(args.grep, re.IGNORECASE) if args.grep else None

    pos = data_start
    written = 0
    png_ok = 0
    png_fail = 0
    total_bytes = 0
    for r in recs:
        name = r["name"]
        size = r["stored"]
        payload = None
        if r["raw"]:
            got = inflate_at(raw, pos, size, r["raw"])
            if got is not None:
                payload, pos = got
        if payload is None:
            got = find_payload(raw, pos, size)
            if got is not None:
                payload, pos = got
        if payload is None:
            # 无法定位：保守按记录长度前进
            payload = raw[pos:pos + size]
            pos += size

        if pattern is None or pattern.search(name):
            rel = name.replace("\\", "/")
            if args.flat:
                rel = Path(rel).name
            dst = outdir / rel
            dst.parent.mkdir(parents=True, exist_ok=True)
            data = payload
            if args.png and rel.lower().endswith(".ptx"):
                converted = dds_to_png(data)
                if converted is None:
                    png_fail += 1
                else:
                    data = converted
                    dst = dst.with_suffix(".png")
                    png_ok += 1
            dst.write_bytes(data)
            written += 1
            total_bytes += len(data)

    print(f"written={written} bytes={total_bytes} png_ok={png_ok} png_fail={png_fail} end_offset={pos} file={len(raw)}")
    if pos != len(raw):
        print(f"WARNING: 数据区没有对齐到文件末尾，差 {len(raw) - pos} 字节", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
