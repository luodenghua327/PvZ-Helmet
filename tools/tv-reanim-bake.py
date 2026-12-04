"""tv-reanim-bake.py —— 把 TV / Xbox 360 版 `*.reanim.compiled` 烘成静态帧 PNG。

覆盖场景：成就徽章（`compiled/reanim/achmnt_*.reanim.compiled`）等"只有 compiled、
没有 XML reanim"的美术。解码逻辑复用 `tools/tv-reanim-decode.py`，贴图取 TV APK
`assets/files/reanim/` 下的分层 PNG。

用法：
  # 单张
  python tools/tv-reanim-bake.py \
      --compiled build/f0/tv-apk/assets/files/compiled/reanim/achmnt_explodonator.reanim.compiled \
      --frame 2 --out build/f24/ach.png

  # 批量：把目录下所有 achmnt_*.reanim.compiled 烘到输出目录
  python tools/tv-reanim-bake.py \
      --glob "build/f0/tv-apk/assets/files/compiled/reanim/achmnt_*.reanim.compiled" \
      --frame 2 --outdir game2/mods/assets/art/ui/screens/ach --prefix ""
"""

import argparse
import glob as globmod
import importlib.util
import sys
from pathlib import Path

from PIL import Image

PH = -10000.0
TOOLS = Path(__file__).resolve().parent
DEFAULT_TV = Path("build/f0/tv-apk/assets/files")
DEFAULT_ART = DEFAULT_TV / "reanim"


def load_decode_module():
    spec = importlib.util.spec_from_file_location("tv_decode", TOOLS / "tv-reanim-decode.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


DEC = load_decode_module()


def replay(track, frame):
    st = {"x": 0.0, "y": 0.0, "kx": 0.0, "ky": 0.0, "sx": 1.0, "sy": 1.0, "alpha": 1.0, "image": ""}
    frames = track["frames"]
    for fr in frames[: frame + 1]:
        for k, v in zip(("x", "y", "kx", "ky", "sx", "sy"), fr["t"]):
            if v != PH:
                st[k] = v
        a = fr["t"][7]
        if a != PH:
            st["alpha"] = a
        img = fr["fix"][0] or fr["fix"][1]
        if img:
            st["image"] = img
    return st


_ART_INDEX = None


def _index(art_dir: Path):
    global _ART_INDEX
    if _ART_INDEX is None:
        _ART_INDEX = {}
        for f in art_dir.rglob("*.png"):
            _ART_INDEX.setdefault(f.stem.lower(), f)
    return _ART_INDEX


def image_path(name: str, art_dir: Path):
    if not name:
        return None
    base = name.replace("\\", "/")
    for pfx in ("IMAGE_REANIM_LAYER_", "IMAGE_REANIM_", "IMAGE_"):
        if base.upper().startswith(pfx):
            base = base[len(pfx):]
            break
    if base.upper().startswith("LAYER_"):
        base = base[len("LAYER_"):]
    base = base.split("/")[-1]
    if base.lower().endswith(".png"):
        base = base[:-4]
    idx = _index(art_dir)
    hit = idx.get(base.lower())
    if hit is not None:
        return hit
    compact = base.replace(" ", "").replace("-", "").lower()
    for key, path in idx.items():
        if key.replace(" ", "").replace("-", "") == compact:
            return path
    return None


def bake(decoded: dict, frame: int, art_dir: Path, scale: float = 1.0, pad: int = 8,
         only=None, exclude=None):
    items = []
    missing = []
    for track in decoded["tracks"]:
        name = track["name"]
        if name == "camera" or name.startswith("anim_"):
            continue
        if only and not only.lower() in name.lower():
            continue
        if exclude and exclude.lower() in name.lower():
            continue
        st = replay(track, frame)
        if not st["image"] or st["alpha"] <= 0.004:
            continue
        path = image_path(st["image"], art_dir)
        if path is None:
            missing.append((name, st["image"]))
            continue
        img = Image.open(path).convert("RGBA")
        sw = max(1, int(round(img.width * abs(st["sx"]) * scale)))
        sh = max(1, int(round(img.height * abs(st["sy"]) * scale)))
        if (sw, sh) != img.size:
            img = img.resize((sw, sh), Image.BICUBIC)
        if st["alpha"] < 0.999:
            img = img.copy()
            img.putalpha(img.getchannel("A").point(lambda v: int(v * st["alpha"])))
        x = int(round(st["x"] * scale))
        y = int(round(st["y"] * scale))
        items.append((img, x, y))

    if not items:
        raise SystemExit(f"nothing to bake (missing={missing[:5]})")

    left = min(x for _, x, _ in items)
    top = min(y for _, _, y in items)
    right = max(x + img.width for img, x, _ in items)
    bottom = max(y + img.height for img, _, y in items)
    canvas = Image.new("RGBA", (right - left + pad * 2, bottom - top + pad * 2), (0, 0, 0, 0))
    for img, x, y in items:
        canvas.alpha_composite(img, (x - left + pad, y - top + pad))
    for m in missing:
        print("  missing art:", m)
    return canvas, {"pad": pad, "w": canvas.width, "h": canvas.height}


def bake_one(compiled: Path, frame: int, out: Path, art_dir: Path, scale: float = 1.0,
             only=None, exclude=None):
    decoded = DEC.decode(compiled)
    img, info = bake(decoded, frame, art_dir, scale=scale, only=only, exclude=exclude)
    out.parent.mkdir(parents=True, exist_ok=True)
    img.save(out)
    print(f"{compiled.name} -> {out} {img.width}x{img.height} tracks={decoded['track_count']} fps={decoded['fps']}")
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--compiled", help="单个 .reanim.compiled")
    ap.add_argument("--glob", help="批量：glob 表达式")
    ap.add_argument("--frame", type=int, default=0)
    ap.add_argument("--out", help="单张输出路径")
    ap.add_argument("--outdir", help="批量输出目录")
    ap.add_argument("--prefix", default="", help="批量输出文件名前缀")
    ap.add_argument("--art", default=str(DEFAULT_ART), help="TV 分层 PNG 目录")
    ap.add_argument("--scale", type=float, default=1.0)
    ap.add_argument("--only", default=None, help="轨道名子串过滤")
    ap.add_argument("--exclude", default=None, help="轨道名子串排除")
    args = ap.parse_args()

    art_dir = Path(args.art)
    if args.compiled:
        out = Path(args.out or "build/f24/bake.png")
        bake_one(Path(args.compiled), args.frame, out, art_dir, args.scale, args.only, args.exclude)
        return
    if args.glob:
        outdir = Path(args.outdir or "build/f24/bake")
        files = sorted(globmod.glob(args.glob))
        if not files:
            raise SystemExit(f"no file matched {args.glob}")
        for f in files:
            p = Path(f)
            name = p.name.split(".")[0]
            bake_one(p, args.frame, outdir / (args.prefix + name + ".png"), art_dir,
                     args.scale, args.only, args.exclude)
        print(f"baked {len(files)} files -> {outdir}")
        return
    ap.error("需要 --compiled 或 --glob")


if __name__ == "__main__":
    sys.exit(main())
