#!/usr/bin/env python3
"""
pak-list.py —— PvZ main.pak 记录列表工具（自研，用于素材盘点/合规检查）。

格式依据（已在 PvZ-Portable 源码核实）：
  * 整文件按字节 XOR 0xF7
  * magic   : 0xBAC04AC0 (小端字节序 c0 4a c0 ba)
  * version : uint32 == 0
  * 记录    : flags(uint8) | nameWidth(uint8) | name(nameWidth) | size(int32) | fileTime(int64)
              flags & 0x80 表示记录表结束
  * 数据区  : 所有记录之后顺序存放，按记录顺序累加偏移

用法:
  python tools/pak-list.py <main.pak>                 # 统计 + 顶层目录
  python tools/pak-list.py <main.pak> --list          # 列出全部记录
  python tools/pak-list.py <main.pak> --grep menu     # 只列名字含 menu 的
  python tools/pak-list.py <main.pak> --extract images/menu.png --out out.png

注意：本工具只读取，不修改；不要用它分发版权资源。
"""
import argparse
import struct
import sys
from collections import Counter

XOR = 0xF7
MAGIC = 0xBAC04AC0


class Pak:
    def __init__(self, path: str):
        self.path = path
        self.records = []  # (name, offset, size, filetime)
        self._parse()

    def _read(self, f, n):
        data = f.read(n)
        if len(data) != n:
            raise ValueError("unexpected EOF")
        return bytes(b ^ XOR for b in data)

    def _parse(self):
        with open(self.path, "rb") as f:
            magic = struct.unpack("<I", self._read(f, 4))[0]
            if magic != MAGIC:
                raise ValueError(f"bad magic 0x{magic:08X}, expected 0x{MAGIC:08X}")
            version = struct.unpack("<I", self._read(f, 4))[0]
            if version != 0:
                raise ValueError(f"unsupported version {version}")

            data_offset = 0
            while True:
                flags = self._read(f, 1)[0]
                if flags & 0x80:
                    break
                name_width = self._read(f, 1)[0]
                name = self._read(f, name_width).decode("utf-8", "replace")
                size = struct.unpack("<i", self._read(f, 4))[0]
                filetime = struct.unpack("<q", self._read(f, 8))[0]
                self.records.append((name, data_offset, size, filetime))
                data_offset += size
            self.data_start = f.tell()

    def read(self, rec):
        name, offset, size, _ = rec
        with open(self.path, "rb") as f:
            f.seek(self.data_start + offset)
            return self._read(f, size)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("pak")
    ap.add_argument("--list", action="store_true", help="列出全部记录")
    ap.add_argument("--grep", help="只列名字包含该子串（不区分大小写）的记录")
    ap.add_argument("--extract", help="按名字提取单个文件（精确匹配，先试原样再试小写）")
    ap.add_argument("--out", help="--extract 的输出路径")
    args = ap.parse_args()

    pak = Pak(args.pak)
    total = sum(r[2] for r in pak.records)
    print(f"pak      : {args.pak}")
    print(f"records  : {len(pak.records)}")
    print(f"payload  : {total/1024/1024:.1f} MB")
    print(f"data at  : {pak.data_start}")

    tops = Counter(r[0].replace("\\", "/").split("/")[0] for r in pak.records)
    print("\ntop-level dirs:")
    for k, v in tops.most_common():
        print(f"  {k:<32} {v}")

    if args.grep:
        pat = args.grep.lower()
        hits = [r for r in pak.records if pat in r[0].lower()]
        print(f"\nmatches ({len(hits)}):")
        for name, off, size, _ in hits[:200]:
            print(f"  {size:>10}  {name}")
        if len(hits) > 200:
            print(f"  ... and {len(hits)-200} more")
    elif args.list:
        for name, off, size, _ in pak.records:
            print(f"  {size:>10}  {name}")

    if args.extract:
        want = args.extract.replace("\\", "/").lower()
        match = next((r for r in pak.records if r[0].replace("\\", "/").lower() == want), None)
        if not match:
            print(f"\nnot found: {args.extract}", file=sys.stderr)
            return 1
        data = pak.read(match)
        out = args.out or match[0].replace("\\", "/").split("/")[-1]
        with open(out, "wb") as f:
            f.write(data)
        print(f"\nextracted {len(data)} bytes -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
