"""Decode a PopCap "compiled definition" file (TV / Xbox-360 era reanim) to JSON.

Container: [u32 0xDEADFED4][u32 uncompressed_size][zlib stream]

Payload layout (reverse-engineered against the TV APK main menu, 8 MB payload,
consumed exactly to the last byte):

    u32   schema-hash placeholder (0 in the TV assets)
    raw ReanimatorDefinition (32-bit build): tracks.ptr, tracks.count, fps, atlas.ptr
    i32   track-struct size (20)
    ...   tracks.count * 20 bytes of raw track structs
    per track:
        string  name                       (i32 length + bytes)
        i32     transform-struct size (48)
        ...     count * 48 bytes raw transforms (8 floats: x,y,kx,ky,sx,sy,frame,alpha)
        per transform: 6 * string          (image id / image path / font / text / +2 spare)

Unset numeric fields are DEFAULT_FIELD_PLACEHOLDER (-10000.0): keep the previous
value while replaying frames.

Usage:
  python tools/tv-reanim-decode.py \
      --compiled build/f0/tv-apk/assets/files/compiled/reanim/mainmenu3/mainmenu.reanim.compiled \
      --out build/f16/tv-mainmenu-tracks.json
"""

import argparse
import json
import struct
import zlib
from pathlib import Path

COOKIE = 0xDEADFED4
TRACK_STRUCT_SIZE = 20
TRACK_COUNT_OFFSET = 12
N_TRANSFORM_FIXUPS = 6


def decode(compiled_path: Path):
    raw = compiled_path.read_bytes()
    cookie, usize = struct.unpack_from("<II", raw, 0)
    if cookie != COOKIE:
        raise SystemExit(f"bad cookie {cookie:#x} in {compiled_path}")
    payload = zlib.decompress(raw[8:])
    if len(payload) != usize:
        raise SystemExit(f"size mismatch: header {usize}, inflate {len(payload)}")

    off = 0

    def i32():
        nonlocal off
        v = struct.unpack_from("<i", payload, off)[0]
        off += 4
        return v

    def u32():
        nonlocal off
        v = struct.unpack_from("<I", payload, off)[0]
        off += 4
        return v

    def f32():
        nonlocal off
        v = struct.unpack_from("<f", payload, off)[0]
        off += 4
        return v

    def string():
        nonlocal off
        n = i32()
        if n <= 0:
            return ""
        s = payload[off : off + n].decode("utf-8", "replace")
        off += n
        return s

    schema_hash = u32()
    u32()  # tracks pointer placeholder
    track_count = u32()
    fps = f32()
    u32()  # atlas pointer placeholder
    track_struct_size = i32()
    if track_struct_size != TRACK_STRUCT_SIZE:
        raise SystemExit(f"unexpected track struct size {track_struct_size}")

    base = off
    counts = [struct.unpack_from("<I", payload, base + i * TRACK_STRUCT_SIZE + TRACK_COUNT_OFFSET)[0] for i in range(track_count)]
    off = base + track_count * TRACK_STRUCT_SIZE

    tracks = []
    for i in range(track_count):
        name = string()
        transform_size = i32()
        count = counts[i]
        bulk = off
        frames = []
        for k in range(count):
            vals = struct.unpack_from("<8f", payload, bulk + k * transform_size)
            frames.append({"t": [round(v, 3) for v in vals], "fix": [""] * N_TRANSFORM_FIXUPS})
        off = bulk + count * transform_size
        for k in range(count):
            for f in range(N_TRANSFORM_FIXUPS):
                frames[k]["fix"][f] = string()
        tracks.append({"name": name, "count": count, "transform_size": transform_size, "frames": frames})

    if off != len(payload):
        raise SystemExit(f"payload not fully consumed: {off} / {len(payload)}")
    return {"schema_hash": schema_hash, "fps": fps, "track_count": track_count, "tracks": tracks}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--compiled", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    data = decode(Path(args.compiled))
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(data), encoding="utf-8")
    print(f"tracks={data['track_count']} fps={data['fps']} -> {out} ({out.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
