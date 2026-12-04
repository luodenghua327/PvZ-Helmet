#!/usr/bin/env python3
"""生成 1x1 透明 PNG 占位（无第三方依赖），用于本地跑通阶段。"""
from __future__ import annotations

import struct
import sys
import zlib
from pathlib import Path


def blank_png(path: Path, size: int = 1) -> None:
    raw = b"".join(b"\x00" + b"\x00\x00\x00\x00" * size for _ in range(size))

    def chunk(tag: bytes, data: bytes) -> bytes:
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
           + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: make-blank-png.py <out.png> [more.png ...]")
        return 2
    for arg in sys.argv[1:]:
        blank_png(Path(arg))
        print(f"wrote {arg}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
