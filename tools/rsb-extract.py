#!/usr/bin/env python3
"""rsb-extract.py -- extract textures from a PopCap "1bsr" RSB v3 archive.

Reverse-engineered against the iPad "Plants vs. Zombies HD" build
(main.rsb, 118,607,872 bytes, u32 version = 3) and cross-checked against the
PvZ2 reader in https://github.com/nineteendo/pyvz2 (OBBEdit/unpack.py).

Everything here was verified byte-level against this archive on 2026-11-19;
comments marked [verified] were confirmed by decoding an image and looking at
it, so please do not "clean up" the channel orders to match the names that
properties/resources.xml uses -- those names are misleading (see FORMATS).

Header (little endian, offsets in bytes from file start):

  0x00  char[4]  "1bsr"
  0x04  u32      version (=3)
  0x08  u32      unused
  0x0c  u32      HEADER_SIZE          end of the index area == first data byte
  0x10  u32      FILE_LIST_SIZE
  0x14  u32      FILE_LIST_OFFSET    (v3 stores paths as u32-per-char cells)
  0x18  u32[2]   unused
  0x20  u32      SUBGROUP_LIST_SIZE
  0x24  u32      SUBGROUP_LIST_OFFSET
  0x28  u32      SUBGROUP_INFO_ENTRIES
  0x2c  u32      SUBGROUP_INFO_OFFSET
  0x30  u32      SUBGROUP_INFO_ENTRY_SIZE (=204)
  0x34  u32      GROUP_INFO_ENTRIES
  0x38  u32      GROUP_INFO_OFFSET
  0x3c  u32      GROUP_INFO_ENTRY_SIZE
  0x40  u32      GROUP_LIST_SIZE
  0x44  u32      GROUP_LIST_OFFSET
  0x48  u32      AUTOPOOL_INFO_ENTRIES
  0x4c  u32      AUTOPOOL_INFO_OFFSET
  0x50  u32      AUTOPOOL_INFO_ENTRY_SIZE (=152)
  0x54  u32      PTX_INFO_ENTRIES     number of textures in the archive
  0x58  u32      PTX_INFO_OFFSET
  0x5c  u32      PTX_INFO_ENTRY_SIZE  (=16)
  0x60  u32      DIR7_OFFSET
  0x64  u32      DIR8_OFFSET
  0x68  u32      DIR9_OFFSET

SUBGROUP_INFO entry (204 bytes).  Each entry is one "resource group"
(roughly: one <Resources> block of properties/resources.xml) and points at a
"pgsr" record inside the data area:

  +0    char[128] name                     NUL padded ASCII
  +128  u32   record_offset                absolute offset of the "pgsr" block
  +132  u32   record_size
  +136  u32   subgroup_id
  +140  u32   compression_flags            bit0 = image blob is zlib compressed
  +144  u32   record_header_length         (4096 in practice)
  +148  u32   data_offset                  relative to record_offset
  +152  u32   compressed_data_size
  +156  u32   decompressed_data_size
  +160  u32   unused
  +164  u32   image_data_offset            relative to record_offset
  +168  u32   compressed_image_size
  +172  u32   decompressed_image_size
  +176  u8[20] unused
  +196  u32   image_entries                number of textures in this group
  +200  u32   image_id                     first index into the PTX_INFO table

PTX_INFO entry (16 bytes):

  +0  u32 width
  +4  u32 height
  +8  u32 row_bytes   (always width * bytes_per_pixel here)
  +12 u32 format_id

The decompressed image blob holds each texture of the group back to back in
PTX_INFO order (no padding), so a texture's pixel offset is the running sum of
row_bytes * height of the preceding textures of the same group.  A handful of
"noatlas" groups carry a few bytes of trailing padding after the last texture;
those are reported as trailing_bytes and ignored.

Texture formats
---------------

format_id -> storage.  "block" means the image is stored as a row-major grid of
32x32 tiles, each tile itself linear (the classic PopCap/iOS upload layout);
"linear" is a plain scanline image.  Channel order inside a 16 bpp word is
LOW-to-HIGH significance as written; resources.xml calls 21 "a4r4g4b4" but the
actual packing puts ALPHA in the low nibble [verified against the seed-packet
and dialog art]:

  0   rgba8888  linear   4 bpp, bytes R,G,B,A            [verified]
  1   rgba4444  linear   2 bpp, R,G,B,A high->low nibble
  2   rgb565    linear   2 bpp, R(5) G(6) B(5)
  3   rgba5551  linear   2 bpp, R(5) G(5) B(5) A(1)      [verified: backgrounds]
  21  rgba4444  block    32x32 tiles, same pixel order   [verified: atlas pages]
  22  rgb565    block    32x32 tiles                     [verified: almanac page]
  23  rgba5551  block    32x32 tiles

Usage:
  python tools/rsb-extract.py --rsb <main.rsb> [--xml properties/resources.xml] --list
  python tools/rsb-extract.py --rsb <main.rsb> [--xml ...] --list --csv build/f6/rsb-list.csv
  python tools/rsb-extract.py --rsb <main.rsb> [--xml ...] --extract <outdir> [--filter REGEX]
                             [--res 1024] [--cut] [--limit N]
  python tools/rsb-extract.py --rsb <main.rsb> [--xml ...] --sub IMAGE_SEEDS --outdir <dir>

--list/--extract only touch the archive; no game code is needed.  Nothing is
downloaded.  These are copyrighted textures: keep the output out of the repo.
"""

from __future__ import annotations

import argparse
import csv
import os
import re
import struct
import sys
import zlib

try:  # numpy is optional: it is only used to speed the pixel conversion up
    import numpy as _np
except Exception:  # pragma: no cover - fallback path is still correct
    _np = None

MAGIC = b"1bsr"
PGSR_MAGIC = b"pgsr"
TILE = 32

# format_id -> storage parameters (see module docstring)
FORMATS = {
    0:  dict(name="rgba8888", bpp=4, block=False, kind="rgba8888"),
    1:  dict(name="rgba4444", bpp=2, block=False, kind="rgba4444"),
    2:  dict(name="rgb565",   bpp=2, block=False, kind="rgb565"),
    3:  dict(name="rgba5551", bpp=2, block=False, kind="rgba5551"),
    21: dict(name="rgba4444", bpp=2, block=True,  kind="rgba4444"),
    22: dict(name="rgb565",   bpp=2, block=True,  kind="rgb565"),
    23: dict(name="rgba5551", bpp=2, block=True,  kind="rgba5551"),
}

XML_ATTR_RE = re.compile(r'([A-Za-z_][\w.]*)="([^"]*)"')
XML_BARE_RE = re.compile(
    r'\b(rsbformat|rsbfilter|nobits|nopal|atlas|runtime|'
    r'a8r8g8b8|a4r4g4b4|r5g6b5|r5g5b5a1|rgba4444|rgba5551)=([^"\s>]+)')


def describe_format(fmt_id: int) -> str:
    f = FORMATS.get(fmt_id)
    if f is None:
        return "fmt%d" % fmt_id
    return "%s%s" % (f["name"], "/block" if f["block"] else "")


# --------------------------------------------------------------------------
# PNG writer (stdlib only; no Pillow in this environment)
# --------------------------------------------------------------------------
def write_png(path: str, width: int, height: int, rgba_rows: list[bytes]) -> None:
    def chunk(tag: bytes, payload: bytes) -> bytes:
        return (struct.pack(">I", len(payload)) + tag + payload
                + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    raw = b"".join(b"\x00" + bytes(row) for row in rgba_rows)
    idat = zlib.compress(raw, 9)
    with open(path, "wb") as fh:
        fh.write(b"\x89PNG\r\n\x1a\n")
        fh.write(chunk(b"IHDR", ihdr))
        fh.write(chunk(b"IDAT", idat))
        fh.write(chunk(b"IEND", b""))


# --------------------------------------------------------------------------
# pixel decoders
# --------------------------------------------------------------------------
def _decode_np(data: bytes, width: int, height: int, fmt: dict) -> "list[bytes]":
    kind, bpp = fmt["kind"], fmt["bpp"]
    if bpp == 2:
        arr = _np.frombuffer(data, dtype="<u2").reshape(height, width)
        if fmt["block"]:
            arr = _unblock_np(arr, height, width)
        a16 = arr.astype(_np.uint32)
        if kind == "rgba4444":
            r = ((a16 >> 12) & 0xF) * 17
            g = ((a16 >> 8) & 0xF) * 17
            b = ((a16 >> 4) & 0xF) * 17
            a = (a16 & 0xF) * 17
        elif kind == "rgb565":
            r = (((a16 >> 11) & 0x1F) * 255 + 15) // 31
            g = (((a16 >> 5) & 0x3F) * 255 + 31) // 63
            b = ((a16 & 0x1F) * 255 + 15) // 31
            a = _np.full_like(r, 255)
        else:  # rgba5551
            r = (((a16 >> 11) & 0x1F) * 255 + 15) // 31
            g = (((a16 >> 6) & 0x1F) * 255 + 15) // 31
            b = (((a16 >> 1) & 0x1F) * 255 + 15) // 31
            a = (a16 & 1) * 255
    else:
        arr = _np.frombuffer(data, dtype=_np.uint8).reshape(height, width, 4)
        if fmt["block"]:
            arr = arr.reshape(height // TILE, width // TILE, TILE, TILE, 4)
            arr = arr.transpose(0, 2, 1, 3, 4).reshape(height, width, 4)
        r, g, b, a = arr[..., 0], arr[..., 1], arr[..., 2], arr[..., 3]
    rgba = _np.dstack([r, g, b, a]).astype(_np.uint8)
    return [bytearray(row.tobytes()) for row in rgba]


def _unblock_np(arr, height: int, width: int):
    """Undo the 32x32 tile-major storage: tiles are stored row-major as
    separate w/32 x h/32 blocks, each block linear 32x32."""
    return (arr.reshape(height // TILE, width // TILE, TILE, TILE)
               .transpose(0, 2, 1, 3).reshape(height, width))


_LUT_CACHE: dict[str, list[bytes]] = {}


def _lut16(kind: str) -> list[bytes]:
    """65536-entry LUT: 16 bpp word -> 4 RGBA bytes (pure-python fallback)."""
    lut = [b""] * 65536
    for v in range(65536):
        if kind == "rgba4444":
            r, g, b, a = (v >> 12) & 0xF, (v >> 8) & 0xF, (v >> 4) & 0xF, v & 0xF
            lut[v] = bytes((r * 17, g * 17, b * 17, a * 17))
        elif kind == "rgb565":
            r, g, b = (v >> 11) & 0x1F, (v >> 5) & 0x3F, v & 0x1F
            lut[v] = bytes(((r * 255 + 15) // 31, (g * 255 + 31) // 63,
                            (b * 255 + 15) // 31, 255))
        elif kind == "rgba5551":
            r, g, b = (v >> 11) & 0x1F, (v >> 6) & 0x1F, (v >> 1) & 0x1F
            lut[v] = bytes(((r * 255 + 15) // 31, (g * 255 + 15) // 31,
                            (b * 255 + 15) // 31, 255 if v & 1 else 0))
        else:  # pragma: no cover
            raise ValueError(kind)
    return lut


def _decode_py(data: bytes, width: int, height: int, fmt: dict) -> "list[bytearray]":
    """Pure-python decoder, byte-for-byte equivalent to _decode_np."""
    kind, bpp, block = fmt["kind"], fmt["bpp"], fmt["block"]
    stride = width * bpp
    if not block:
        if bpp == 4:
            return [bytearray(data[y * stride:(y + 1) * stride]) for y in range(height)]
        lut = _LUT_CACHE.setdefault(kind, _lut16(kind))
        return [bytearray(b"".join(
                    lut[v] for v in struct.unpack("<%dH" % width, data[y * stride:(y + 1) * stride])))
                for y in range(height)]
    rows = [bytearray(width * 4) for _ in range(height)]
    tiles_x = width // TILE
    lut = _LUT_CACHE.setdefault(kind, _lut16(kind)) if bpp == 2 else None
    for ty in range(height // TILE):
        for tx in range(tiles_x):
            base = (ty * tiles_x + tx) * TILE * TILE
            col = tx * TILE * 4
            for py in range(TILE):
                dst = rows[ty * TILE + py]
                start = base + py * TILE
                if bpp == 2:
                    words = struct.unpack_from("<%dH" % TILE, data, start * 2)
                    dst[col:col + TILE * 4] = b"".join(lut[v] for v in words)
                else:
                    dst[col:col + TILE * 4] = data[start * 4:start * 4 + TILE * 4]
    return rows


def decode_page(page: dict) -> "list[bytes]":
    """Decode one PTX texture into RGBA rows."""
    fmt = FORMATS.get(page["format_id"])
    if fmt is None:
        raise SystemExit("unsupported format_id %d for %dx%d texture"
                         % (page["format_id"], page["width"], page["height"]))
    if page["row_bytes"] != page["width"] * fmt["bpp"]:
        raise SystemExit("row_bytes mismatch: %dx%d fmt=%s expected %d got %d"
                         % (page["width"], page["height"], fmt["name"],
                            page["width"] * fmt["bpp"], page["row_bytes"]))
    if fmt["block"] and (page["width"] % TILE or page["height"] % TILE):
        raise SystemExit("block format but %dx%d is not a multiple of %d"
                         % (page["width"], page["height"], TILE))
    if len(page["data"]) != page["row_bytes"] * page["height"]:
        raise SystemExit("texture %dx%d has %d bytes, expected %d"
                         % (page["width"], page["height"], len(page["data"]),
                            page["row_bytes"] * page["height"]))
    if _np is not None:
        return _decode_np(page["data"], page["width"], page["height"], fmt)
    return _decode_py(page["data"], page["width"], page["height"], fmt)


def crop_rows(rows: list[bytearray], x: int, y: int, w: int, h: int) -> list[bytearray]:
    return [bytearray(rows[yy][4 * x:4 * (x + w)]) for yy in range(y, y + h)]


# --------------------------------------------------------------------------
# resources.xml
# --------------------------------------------------------------------------
def parse_resources_xml(path: str) -> dict[str, list[dict[str, str]]]:
    """Parse properties/resources.xml into {<Resources id>: [<Image attrs>, ...]}.

    The file is *not* valid XML: rsbformat/rsbfilter/nobits/nopal are emitted
    without quotes (e.g. ``rsbformat=a4r4g4b4 rsbfilter=none``), so
    ElementTree refuses it.  Parse it line by line instead.
    """
    groups: dict[str, list[dict[str, str]]] = {}
    current = None
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            start = re.search(r'<Resources\s+([^>]*)>', line)
            if start:
                attrs = dict(XML_ATTR_RE.findall(start.group(1)))
                current = attrs.get("id", "")
                groups.setdefault(current, [])
                continue
            if "</Resources>" in line:
                current = None
                continue
            if current is None:
                continue
            m = re.search(r'<Image\s+([^>]*)>', line)
            if not m:
                continue
            raw = m.group(1)
            attrs = dict(XML_ATTR_RE.findall(raw))
            for key, value in XML_BARE_RE.findall(raw):
                attrs.setdefault(key, value)
            groups[current].append(attrs)
    return groups


# --------------------------------------------------------------------------
# RSB reader
# --------------------------------------------------------------------------
class Rsb:
    def __init__(self, path: str):
        with open(path, "rb") as fh:
            self.data = fh.read()
        if self.data[:4] != MAGIC:
            raise SystemExit("not a 1bsr archive: %s" % path)
        # magic at 0x00 is the ascii "1bsr"; the scalar header starts at 0x04
        u = struct.unpack_from("<26I", self.data, 4)
        (self.version, _, self.header_size, self.file_list_size,
         self.file_list_offset, _, _, self.subgroup_list_size,
         self.subgroup_list_offset, self.subgroup_entries,
         self.subgroup_offset, self.subgroup_entry_size, self.group_entries,
         self.group_info_offset, self.group_info_entry_size,
         self.group_list_size, self.group_list_offset, self.autopool_entries,
         self.autopool_offset, self.autopool_entry_size, self.ptx_entries,
         self.ptx_offset, self.ptx_entry_size, *_rest) = u
        if self.version != 3:
            print("warning: unexpected rsb version %d" % self.version, file=sys.stderr)
        self.groups = [self._subgroup(i) for i in range(self.subgroup_entries)]
        self.ptx = [self._ptx(i) for i in range(self.ptx_entries)]
        self.groups = [g for g in self.groups if g["name"]]

    # -- tables ------------------------------------------------------------
    def _u32(self, off: int) -> int:
        return struct.unpack_from("<I", self.data, off)[0]

    def _subgroup(self, i: int) -> dict:
        base = self.subgroup_offset + i * self.subgroup_entry_size
        raw = self.data[base:base + 128]
        name = raw.split(b"\x00", 1)[0].decode("ascii", "replace").strip()
        (record_offset, record_size, subgroup_id, flags, header_length,
         data_offset, cdata, ddata, unused, image_data_offset,
         cimage, dimage) = struct.unpack_from("<12I", self.data, base + 128)
        image_entries = self._u32(base + 196)
        image_id = self._u32(base + 200)
        return dict(index=i, name=name, record_offset=record_offset,
                    record_size=record_size, subgroup_id=subgroup_id,
                    flags=flags, header_length=header_length,
                    data_offset=data_offset, compressed_data_size=cdata,
                    decompressed_data_size=ddata, image_data_offset=image_data_offset,
                    compressed_image_size=cimage, decompressed_image_size=dimage,
                    image_entries=image_entries, image_id=image_id)

    def _ptx(self, i: int) -> tuple[int, int, int, int]:
        return struct.unpack_from("<4I", self.data, self.ptx_offset + i * self.ptx_entry_size)

    # -- pgsr record -------------------------------------------------------
    def record(self, group: dict) -> bytes:
        off = group["record_offset"]
        return self.data[off:off + group["record_size"]]

    def image_blob(self, group: dict) -> bytes:
        if not group["compressed_image_size"]:
            return b""
        start = group["record_offset"] + group["image_data_offset"]
        raw = self.data[start:start + group["compressed_image_size"]]
        if group["flags"] & 1:
            try:
                out = zlib.decompress(raw)
            except zlib.error as exc:
                raise SystemExit("zlib failed for %s: %s" % (group["name"], exc))
        else:
            out = raw
        want = group["decompressed_image_size"]
        if want and len(out) != want:
            raise SystemExit("size mismatch for %s: got %d want %d"
                             % (group["name"], len(out), want))
        return out

    def group_pages(self, group: dict) -> list[dict]:
        """Split the group image blob into its textures (PTX_INFO order)."""
        blob = self.image_blob(group)
        pages = []
        off = 0
        for k in range(group["image_entries"]):
            w, h, row_bytes, fmt_id = self.ptx[group["image_id"] + k]
            size = row_bytes * h
            pages.append(dict(index=k, width=w, height=h, row_bytes=row_bytes,
                              format_id=fmt_id, offset=off, size=size,
                              data=blob[off:off + size]))
            off += size
        trailing = len(blob) - off
        if trailing < 0:
            raise SystemExit("blob too short for %s: need %d have %d"
                             % (group["name"], off, len(blob)))
        if trailing:
            group["trailing_bytes"] = trailing
        return pages


# --------------------------------------------------------------------------
# commands
# --------------------------------------------------------------------------
def cmd_list(rsb: Rsb, xml: dict | None, csv_path: str | None) -> None:
    rows = []
    for g in rsb.groups:
        pages = rsb.group_pages(g)
        res = (xml or {}).get(g["name"], [])
        atlases = [i for i in res if i.get("atlas") == "true"]
        dims = []
        for p in pages:
            dims.append("%dx%d:%s" % (p["width"], p["height"],
                                      describe_format(p["format_id"])))
        rows.append(dict(name=g["name"], pages=len(pages), image_id=g["image_id"],
                         dims=",".join(dims),
                         decompressed=g["decompressed_image_size"],
                         compressed=g["compressed_image_size"],
                         trailing=g.get("trailing_bytes", 0),
                         subimages=sum(1 for i in res if i.get("parent")),
                         path=(atlases[0].get("path") if atlases
                               else (res[0].get("path") if res else ""))))
    rows.sort(key=lambda r: r["name"].lower())
    if csv_path:
        os.makedirs(os.path.dirname(os.path.abspath(csv_path)), exist_ok=True)
        with open(csv_path, "w", newline="", encoding="utf-8") as fh:
            w = csv.DictWriter(fh, fieldnames=list(rows[0].keys()))
            w.writeheader()
            w.writerows(rows)
        print("wrote %s (%d rows)" % (csv_path, len(rows)))
    for r in rows:
        print("%-52s pages=%-2d sub=%-4d %-6s %s"
              % (r["name"], r["pages"], r["subimages"], r["image_id"], r["dims"]))


def cmd_extract(rsb: Rsb, xml: dict | None, outdir: str, pattern: str | None,
                res_filter: str | None, cut: bool, limit: int | None) -> None:
    regex = re.compile(pattern, re.I) if pattern else None
    os.makedirs(outdir, exist_ok=True)
    done = 0
    for g in rsb.groups:
        name = g["name"]
        if regex and not regex.search(name):
            continue
        if res_filter and not re.search(r"_%s$" % re.escape(res_filter), name):
            continue
        if limit is not None and done >= limit:
            break
        pages = rsb.group_pages(g)
        res = (xml or {}).get(name, [])
        atlases = [i for i in res if i.get("atlas") == "true"]
        decoded: list[list[bytearray]] = []
        for k, p in enumerate(pages):
            rows = decode_page(p)
            decoded.append(rows)
            fname = "%s__p%d_%dx%d_%s.png" % (safe(name), k, p["width"],
                                              p["height"],
                                              describe_format(p["format_id"]).replace("/", "-"))
            write_png(os.path.join(outdir, fname), p["width"], p["height"], rows)
            print("page  %-52s %4dx%-4d %-16s -> %s"
                  % (name, p["width"], p["height"],
                     describe_format(p["format_id"]), fname))
        if cut and res:
            cdir = os.path.join(outdir, "cut", safe(name))
            os.makedirs(cdir, exist_ok=True)
            index_of_atlas = {i.get("id"): atlases.index(i) for i in atlases}
            for img in res:
                parent = img.get("parent")
                if not parent or parent not in index_of_atlas:
                    continue
                k = index_of_atlas[parent]
                if k >= len(decoded):
                    continue
                try:
                    ax, ay = int(img.get("ax", 0)), int(img.get("ay", 0))
                    aw, ah = int(img.get("aw", 0)), int(img.get("ah", 0))
                except (TypeError, ValueError):
                    continue
                if aw <= 0 or ah <= 0:
                    continue
                p = pages[k]
                if ax + aw > p["width"] or ay + ah > p["height"]:
                    print("WARN  %s: rect out of page %dx%d"
                          % (img.get("id"), p["width"], p["height"]))
                    continue
                write_png(os.path.join(cdir, "%s_%dx%d.png"
                                       % (safe(img.get("id", "img")), aw, ah)),
                          aw, ah, crop_rows(decoded[k], ax, ay, aw, ah))
            print("cut   %s (%d sub-images)" % (name, len(os.listdir(cdir))))
        done += 1


def cmd_sub(rsb: Rsb, xml: dict | None, outdir: str, image_id: str,
            group_filter: str | None = None) -> None:
    """Export one logical image by its <Image id=...> (crops its atlas rect).

    The same id often exists twice (a 1024 and a 2048 copy) and, for text
    images, once per language (``LoadingImages_Translation_*_DEDE`` and
    friends).  Pass --group to pick one; otherwise the 1024 tier and the
    English (ENUS) localization win.
    """
    xml = xml or {}
    cands = [(g, i) for g, imgs in xml.items() for i in imgs if i.get("id") == image_id]
    if group_filter:
        rx = re.compile(group_filter, re.I)
        cands = [c for c in cands if rx.search(c[0])]
    if not cands:
        raise SystemExit("image id not found in resources.xml: %s" % image_id)
    if len(cands) > 1:
        print("note: %d candidates for %s (%s), picking %s"
              % (len(cands), image_id, ", ".join(c[0] for c in cands), cands[0][0]),
              file=sys.stderr)
    chosen = None
    for want in ("_1024_ENUS", "_1024", "_ENUS"):
        chosen = next((c for c in cands if want in c[0]), None)
        if chosen:
            break
    gname, img = chosen or cands[0]
    group = next((g for g in rsb.groups if g["name"] == gname), None)
    if group is None:
        raise SystemExit("no rsb group for %s" % gname)
    pages = rsb.group_pages(group)
    atlases = [i for i in xml.get(gname, []) if i.get("atlas") == "true"]
    parent = img.get("parent")
    if parent is None:
        k = 0  # standalone noatlas image: the page is the image itself
    else:
        ids = [i.get("id") for i in atlases]
        if parent not in ids:
            raise SystemExit("%s: parent %s not found in %s" % (image_id, parent, gname))
        k = ids.index(parent)
    page = pages[k]
    rows = decode_page(page)
    ax, ay = int(img.get("ax") or 0), int(img.get("ay") or 0)
    aw = int(img.get("aw") or page["width"])
    ah = int(img.get("ah") or page["height"])
    os.makedirs(outdir, exist_ok=True)
    outp = os.path.join(outdir, "%s_%dx%d.png" % (safe(image_id), aw, ah))
    write_png(outp, aw, ah, crop_rows(rows, ax, ay, aw, ah))
    print("%s <- %s page %d (%dx%d %s) rect %d,%d %dx%d"
          % (outp, gname, k, page["width"], page["height"],
             describe_format(page["format_id"]), ax, ay, aw, ah))


def safe(s: str) -> str:
    return re.sub(r"[^A-Za-z0-9._-]+", "_", s)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Extract textures from a 1bsr/RSB v3 archive")
    ap.add_argument("--rsb", required=True, help="path to main.rsb")
    ap.add_argument("--xml", help="path to properties/resources.xml (paths/crops)")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--list", action="store_true", help="list groups and their textures")
    mode.add_argument("--extract", metavar="OUTDIR", help="export atlas pages as PNG")
    mode.add_argument("--sub", metavar="IMAGE_ID", help="export one logical image id")
    ap.add_argument("--outdir", default="build/f6/out", help="output dir for --sub")
    ap.add_argument("--csv", help="with --list: write a CSV summary here")
    ap.add_argument("--filter", help="with --extract: regex on group name")
    ap.add_argument("--res", choices=["1024", "2048"], help="with --extract: one resolution only")
    ap.add_argument("--cut", action="store_true", help="with --extract: also cut sub-images")
    ap.add_argument("--group", help="with --sub: regex on the rsb group name")
    ap.add_argument("--limit", type=int, help="with --extract: at most N groups")
    args = ap.parse_args(argv)

    rsb = Rsb(args.rsb)
    xml = parse_resources_xml(args.xml) if args.xml else None
    print("rsb: version=%d header_size=%d groups=%d textures=%d"
          % (rsb.version, rsb.header_size, rsb.subgroup_entries, rsb.ptx_entries),
          file=sys.stderr)
    if args.list:
        cmd_list(rsb, xml, args.csv)
    elif args.extract:
        cmd_extract(rsb, xml, args.extract, args.filter, args.res, args.cut, args.limit)
    elif args.sub:
        cmd_sub(rsb, xml, args.outdir, args.sub, args.group)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
