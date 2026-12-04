#!/usr/bin/env python3
"""
reanim-bake.py —— 把 PvZ `.reanim` 动画"烘焙"成一张静态帧 PNG（自研，用于 R1/R2 美术接入）。

为什么需要：
  原版植物/僵尸不是单张图，而是"骨架 + 零件图"（reanim）。我们要先看静态帧的话，
  最省事的做法是按 reanim 里的 x/y/sx/sy/alpha 把零件图叠起来，导出成一张 PNG。
  不追求与原版逐像素一致，只求"一眼认得出是什么植物/僵尸"。

格式要点（实测 PeaShooter.reanim）：
  <fps>12</fps>
  <track><name>anim_xxx</name><t><f>0</f></t>...</track>   ← 动画轨道，烘焙时跳过
  <track><name>backleaf</name><t><f>-1</f></t><t></t>...
         <t><x>27.7</x><y>53</y><sx>0.555</sx><sy>0.555</sy><f>0</f><i>IMAGE_...</i></t>
  * 每一帧是"增量更新"：没写的字段沿用上一帧；
  * <i> 是图片 id（IMAGE_REANIM_<PART>），映射到 pak 里 `reanim\\<Part>.png`；
  * 绘制顺序 = 文件里的 track 顺序（先画的在后面）。

用法:
  python tools/reanim-bake.py --pak <main.pak> --list PeaShooter
  python tools/reanim-bake.py --pak <main.pak> --bake PeaShooter --frame 12 --out build/f7/peashooter.png
  python tools/reanim-bake.py --pak <main.pak> --batch tools/reanim-bake-list.json --outdir game2/assets/sprites

注意：输出的 PNG 仍属于官方美术，**只可本地使用，不得进仓库/发布包**（见 docs/06 §4）。
"""
import argparse
import importlib.util
import io
import json
import re
import sys
from pathlib import Path

from PIL import Image

# ---------------------------------------------------------------- pak 访问


def load_pak_module():
    """按文件路径加载 tools/pak-list.py 里的 Pak 类（避免复制一份解析逻辑）。"""
    here = Path(__file__).resolve().parent
    spec = importlib.util.spec_from_file_location("pak_list", here / "pak-list.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.Pak


class PakReader:
    """pak 内容读取 + 名字索引（大小写不敏感，统一用 / 分隔）。"""

    def __init__(self, pak_path: str):
        Pak = load_pak_module()
        self.pak = Pak(pak_path)
        self.by_name = {}
        for rec in self.pak.records:
            self.by_name[rec[0].replace("\\", "/").lower()] = rec

    def read(self, name: str):
        key = name.replace("\\", "/").lower()
        rec = self.by_name.get(key)
        if rec is None:
            return None
        return self.pak.read(rec)

    def has(self, name: str) -> bool:
        return name.replace("\\", "/").lower() in self.by_name

    def image(self, name: str):
        data = self.read(name)
        if data is None:
            return None
        try:
            return Image.open(io.BytesIO(data)).convert("RGBA")
        except Exception:
            return None


# ---------------------------------------------------------------- reanim 解析

TAG_RE = re.compile(r"<t>(.*?)</t>", re.S)
FIELD_RE = re.compile(r"<(\w+)>([^<]*)</\1>")


class Track:
    """一条轨道：名字 + 每一帧的增量更新。"""

    def __init__(self, name: str):
        self.name = name
        self.frames = []  # list[dict]

    def add_frame(self, updates: dict):
        self.frames.append(updates)

    def state_at(self, frame: int) -> dict:
        """把 0..frame 的增量累加成完整状态。"""
        state = {"x": 0.0, "y": 0.0, "sx": 1.0, "sy": 1.0, "a": 1.0, "i": None, "f": 0, "kx": 0.0, "ky": 0.0}
        for idx in range(min(frame + 1, len(self.frames))):
            for key, raw in self.frames[idx].items():
                if key == "i":
                    state["i"] = raw
                elif key == "f":
                    state["f"] = int(float(raw))
                elif key in ("x", "y", "sx", "sy", "a", "kx", "ky"):
                    state[key] = float(raw)
        return state


class Reanim:
    """解析后的 reanim：fps + 轨道列表。"""

    def __init__(self, xml_text: str):
        self.fps = 12
        m = re.search(r"<fps>(\d+)</fps>", xml_text)
        if m:
            self.fps = int(m.group(1))
        self.tracks = []
        for track_body in re.findall(r"<track>(.*?)</track>", xml_text, re.S):
            name_m = re.search(r"<name>([^<]*)</name>", track_body)
            if not name_m:
                continue
            track = Track(name_m.group(1).strip())
            body_after_name = track_body[name_m.end():]
            for frame_body in TAG_RE.findall(body_after_name):
                updates = {}
                for key, value in FIELD_RE.findall(frame_body):
                    updates[key] = value
                track.add_frame(updates)
            self.tracks.append(track)

    def part_tracks(self):
        """零件轨道 = 帧里出现过图片 id 的轨道（其余是动画定义轨道，烘焙时跳过）。

        注意：不能只按名字判断——像 nim_face（头）、nim_stem（茎）虽然是 anim_ 前缀，
        但它们是真正的零件轨道，必须绘制。
        """
        result = []
        for track in self.tracks:
            for frame in track.frames:
                if frame.get("i"):
                    result.append(track)
                    break
        return result

    def frame_count(self) -> int:
        return max((len(t.frames) for t in self.part_tracks()), default=1)

    def segment(self, track_name: str):
        """取某条动画轨道的可见区间 (start, end)；找不到返回 None。"""
        for track in self.tracks:
            if track.name != track_name:
                continue
            start = None
            for idx, updates in enumerate(track.frames):
                raw = updates.get("f")
                if raw is None:
                    continue
                if int(float(raw)) >= 0 and start is None:
                    start = idx
                elif int(float(raw)) < 0 and start is not None:
                    return (start, idx - 1)
            if start is not None:
                return (start, len(track.frames) - 1)
        return None

    def _visible_count(self, frame: int) -> int:
        count = 0
        for track in self.part_tracks():
            state = track.state_at(frame)
            if state["i"] and state["f"] >= 0:
                count += 1
        return count

    def auto_frame(self, offset: int = 0) -> int:
        """挑一个"整株/整只都露出来"的帧。

        reanim 文件把多段动画拼成一条长帧序列（PeaShooter 实测：帧 1-3 眨眼、
        4-28 身体 idle、29-53 头部 idle、79+ full_idle 全身可见；Zombie 实测：
        帧 44-137 走路、138-177 啃食、178-216 死亡、454+ 跳舞/全身）。
        策略：先按优先级在这些"已知全身段"里挑可见零件最多的帧，
        都找不到再全局搜索。
        """
        total = self.frame_count()
        for name in ("anim_full_idle", "anim_walk", "anim_idle"):
            seg = self.segment(name)
            if seg is None:
                continue
            best_frame, best_count = seg[0], -1
            for frame in range(seg[0], seg[1] + 1):
                count = self._visible_count(frame)
                if count > best_count:
                    best_frame, best_count = frame, count
            return max(0, min(best_frame + offset, total - 1))
        best_frame, best_count = 0, -1
        for frame in range(total):
            count = self._visible_count(frame)
            if count > best_count:
                best_frame, best_count = frame, count
        return max(0, min(best_frame + offset, total - 1))


# ---------------------------------------------------------------- 图片 id → pak 文件

ID_RE = re.compile(r"^IMAGE_REANIM_(.+)$")


def id_to_candidates(image_id: str, reanim_name: str):
    """把 IMAGE_REANIM_PEASHOOTER_BACKLEAF 转成候选 pak 路径列表。"""
    m = ID_RE.match(image_id.strip())
    if not m:
        return []
    suffix = m.group(1).lower()
    cands = [f"reanim/{image_id.strip()}.png"]
    # 逐段尝试：把 PARTS 用 reanim 名字前缀 + 其余部分拼成文件名
    parts = suffix.split("_")
    joined = "_".join(parts)
    cands.append(f"reanim/{reanim_name}_{joined}.png")
    return cands


def _build_reanim_index(pak: PakReader) -> dict:
    """把 reanim/ 下的图按“去下划线小写”索引：base -> {ext: name}。

    GOTY 中文 pak 会把带透明通道的大图层拆成两个文件：
    `X.jpg`（颜色，无 alpha）+ `X_.png`（灰度 alpha 遮罩，白=不透明、黑=透明）。
    只取其中一个都会出错（前者变黑块、后者变白影），必须配对合成。
    """
    index = {}
    for name in pak.by_name:
        if not name.startswith("reanim/"):
            continue
        low = name.lower()
        ext = None
        for cand_ext in (".png", ".jpg", ".jpeg"):
            if low.endswith(cand_ext):
                ext = cand_ext
                break
        if ext is None:
            continue
        stem = name[len("reanim/"):-len(ext)]
        base = stem.lower().replace("_", "")
        slot = index.setdefault(base, {})
        slot[ext] = name
        if ext == ".png" and stem.endswith("_"):
            slot["mask"] = name
        elif ext == ".png":
            slot["plain_png"] = name
    return index


_REANIM_INDEX_CACHE = {}


def _reanim_index(pak: PakReader) -> dict:
    key = id(pak)
    if key not in _REANIM_INDEX_CACHE:
        _REANIM_INDEX_CACHE[key] = _build_reanim_index(pak)
    return _REANIM_INDEX_CACHE[key]


def _load_part(pak: PakReader, slot: dict):
    """按索引槽取图：优先 颜色 jpg + 遮罩 png 合成；否则普通 png；最后裸 jpg。"""
    mask_name = slot.get("mask")
    color_name = slot.get(".jpg") or slot.get(".jpeg")
    if color_name is not None and mask_name is not None:
        color = pak.image(color_name)
        mask = pak.image(mask_name)
        if color is not None and mask is not None and mask.size == color.size:
            rgba = color.convert("RGBA")
            alpha = mask.convert("L")
            rgba.putalpha(alpha)
            return rgba
    plain = slot.get("plain_png")
    if plain is not None:
        img = pak.image(plain)
        if img is not None:
            return img
    for ext in (".png", ".jpg", ".jpeg"):
        name = slot.get(ext)
        if name is not None:
            img = pak.image(name)
            if img is not None:
                return img
    return None


def resolve_part_image(pak: PakReader, image_id: str, reanim_name: str):
    """按 id 找零件图：优先用 pak 索引里的模糊匹配（去下划线、小写比较）。"""
    m = ID_RE.match(image_id.strip())
    if not m:
        return None
    want = m.group(1).lower().replace("_", "")
    # 1) 精确规则（命名约定完全对得上时直接取；但要避免取到纯遮罩）
    for cand in id_to_candidates(image_id, reanim_name):
        img = pak.image(cand)
        if img is not None and not str(cand).lower().endswith("_.png"):
            return img
    # 2) 模糊索引：颜色 jpg + 遮罩 png 配对合成，其次普通 png，最后裸 jpg
    slot = _reanim_index(pak).get(want)
    if slot:
        return _load_part(pak, slot)
    return None


# ---------------------------------------------------------------- 烘焙


def bake(pak: PakReader, reanim_name: str, frame: int, scale: float = 1.0, pad: int = 2,
         exclude: str = None, only_tracks: str = None, exclude_tracks: str = None,
         bbox_out: dict = None):
    """把一个 reanim 的指定帧合成成一张 RGBA 图（自动裁掉透明边）。

    only_tracks / exclude_tracks 是按“轨道名”过滤的正则（用来单独抠某个按钮）；
    bbox_out 非空时会被填入该图在原 reanim 坐标（已乘 scale）里的位置与尺寸，
    便于把抠出来的按钮摆回整张背景上。
    """
    xml_bytes = pak.read(f"reanim/{reanim_name}.reanim")
    if xml_bytes is None:
        raise SystemExit(f"pak 里没有 reanim/{reanim_name}.reanim")
    reanim = Reanim(xml_bytes.decode("utf-8", "replace"))

    # 1) 先算所有零件摆放后的包围盒（以 0,0 为 reanim 原点，y 轴向下）。
    exclude_re = re.compile(exclude, re.I) if exclude else None
    only_track_re = re.compile(only_tracks, re.I) if only_tracks else None
    skip_track_re = re.compile(exclude_tracks, re.I) if exclude_tracks else None
    layers = []
    for track in reanim.part_tracks():
        if only_track_re is not None and not only_track_re.search(track.name):
            continue
        if skip_track_re is not None and skip_track_re.search(track.name):
            continue
        state = track.state_at(frame)
        if not state["i"]:
            continue
        if exclude_re is not None and exclude_re.search(str(state["i"])):
            continue
        img = resolve_part_image(pak, str(state["i"]), reanim_name)
        if img is None:
            continue
        w = img.width * state["sx"]
        h = img.height * state["sy"]
        if abs(w) < 0.5 or abs(h) < 0.5:
            continue
        # 锚点：reanim 的 x/y 是零件图片的左上角（与 Godot 转换工程里 centered=false 一致），
        # 不是中心点；按中心点摆放会让各零件错位。
        left = state["x"]
        top = state["y"]
        layers.append((left, top, w, h, img, state))
    if not layers:
        raise SystemExit(f"{reanim_name} 第 {frame} 帧没有可绘制的零件")

    min_x = min(l[0] for l in layers) - pad
    min_y = min(l[1] for l in layers) - pad
    max_x = max(l[0] + l[2] for l in layers) + pad
    max_y = max(l[1] + l[3] for l in layers) + pad
    width = int(round(max_x - min_x))
    height = int(round(max_y - min_y))
    canvas = Image.new("RGBA", (max(width, 1), max(height, 1)), (0, 0, 0, 0))

    # 2) 按 track 顺序叠图（先出现的画在下面）。
    for left, top, w, h, img, state in layers:
        piece = img.resize((max(int(round(w)), 1), max(int(round(h)), 1)), Image.LANCZOS)
        alpha = state["a"]
        if alpha < 0.999:
            a = piece.split()[3].point(lambda v: int(v * alpha))
            piece.putalpha(a)
        canvas.alpha_composite(piece, (int(round(left - min_x)), int(round(top - min_y))))

    if scale != 1.0:
        canvas = canvas.resize(
            (max(int(canvas.width * scale), 1), max(int(canvas.height * scale), 1)), Image.LANCZOS
        )
    if bbox_out is not None:
        # 包围盒是"这张图在 reanim 坐标（已乘 scale）里的落地位置"，
        # 用于把抠出来的按钮摆回整张背景的同一位置。
        bbox_out.update({
            "x": round(min_x * scale, 2),
            "y": round(min_y * scale, 2),
            "w": round(max(width, 1) * scale, 2),
            "h": round(max(height, 1) * scale, 2),
            "frame": frame,
        })
    return canvas


def resolve_frame(pak: PakReader, reanim_name: str, frame_spec) -> int:
    """把 --frame 的取值（auto / -1 / 整数）解析成具体帧号。"""
    if str(frame_spec).lower() in ("auto", "-1"):
        xml = pak.read(f"reanim/{reanim_name}.reanim")
        if xml is None:
            raise SystemExit(f"pak 里没有 reanim/{reanim_name}.reanim")
        return Reanim(xml.decode("utf-8", "replace")).auto_frame()
    return int(frame_spec)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pak", required=True, help="main.pak 路径")
    ap.add_argument("--list", help="列出该 reanim 的轨道与零件图片解析情况")
    ap.add_argument("--bake", help="要烘焙的 reanim 名字（不含扩展名），如 PeaShooter")
    ap.add_argument("--frame", default="auto", help="烘焙第几帧；auto=自动挑全身可见帧，-1 等同 auto")
    ap.add_argument("--out", help="输出 PNG 路径")
    ap.add_argument("--batch", help="批量烘焙清单 JSON：{名字: 帧} 或 [{name, frame, out}]")
    ap.add_argument("--outdir", help="批量输出目录")
    ap.add_argument("--scale", type=float, default=1.0, help="输出缩放")
    ap.add_argument("--exclude", default=None, help="按图片 id 正则排除零件（例如僵尸的 CONE|SCREENDOOR 等配件）")
    ap.add_argument("--only-tracks", default=None, help="按轨道名正则只烘焙匹配的零件（用来单独抠按钮）")
    ap.add_argument("--exclude-tracks", default=None, help="按轨道名正则排除零件（例如 --exclude-tracks 'button|shadow' 只要背景）")
    ap.add_argument("--bbox-json", default=None, help="把烘焙结果的包围盒（已乘 --scale）写成 JSON，便于摆回原位")
    args = ap.parse_args()

    pak = PakReader(args.pak)

    if args.list:
        xml = pak.read(f"reanim/{args.list}.reanim")
        if xml is None:
            print(f"pak 里没有 reanim/{args.list}.reanim", file=sys.stderr)
            return 1
        reanim = Reanim(xml.decode("utf-8", "replace"))
        print(f"reanim {args.list}: fps={reanim.fps} tracks={len(reanim.tracks)} parts={len(reanim.part_tracks())} frames={reanim.frame_count()}")
        for track in reanim.tracks:
            state = track.state_at(0)
            kind = "anim" if track.name.startswith("anim_") else "part"
            img = ""
            if kind == "part" and state["i"]:
                found = resolve_part_image(pak, str(state["i"]), args.list)
                img = f"  -> {'OK' if found is not None else 'MISSING'} {state['i']}"
            print(f"  [{kind}] {track.name:<28} frames={len(track.frames):<4}{img}")
        return 0

    if args.bake:
        frame = resolve_frame(pak, args.bake, args.frame)
        bbox = {}
        img = bake(pak, args.bake, frame, args.scale, exclude=args.exclude,
                   only_tracks=args.only_tracks, exclude_tracks=args.exclude_tracks,
                   bbox_out=bbox)
        out = Path(args.out or f"{args.bake}.png")
        out.parent.mkdir(parents=True, exist_ok=True)
        img.save(out)
        if args.bbox_json:
            bbox_path = Path(args.bbox_json)
            bbox_path.parent.mkdir(parents=True, exist_ok=True)
            bbox_path.write_text(json.dumps(bbox, ensure_ascii=False, indent=2), encoding="utf-8")
        print(f"baked {args.bake} frame={frame} size={img.width}x{img.height} bbox={bbox} -> {out}")
        return 0

    if args.batch:
        outdir = Path(args.outdir or "build/f7/sprites")
        outdir.mkdir(parents=True, exist_ok=True)
        raw = json.loads(Path(args.batch).read_text(encoding="utf-8"))
        items = raw.items() if isinstance(raw, dict) else [(i["name"], i) for i in raw]
        ok = 0
        fail = []
        for name, spec in items:
            frame_spec = spec if isinstance(spec, int) else spec.get("frame", "auto")
            frame = resolve_frame(pak, name, frame_spec)
            out_name = (spec.get("out") if isinstance(spec, dict) else None) or f"{name}.png"
            try:
                img = bake(pak, name, frame, args.scale, exclude=args.exclude)
            except SystemExit as exc:
                fail.append((name, str(exc)))
                continue
            img.save(outdir / out_name)
            ok += 1
            print(f"  ok {name} frame={frame} {img.width}x{img.height} -> {out_name}")
        print(f"batch done: ok={ok} fail={len(fail)} -> {outdir}")
        for name, why in fail:
            print(f"  fail {name}: {why}", file=sys.stderr)
        return 0 if not fail else 1

    ap.print_help()
    return 0


if __name__ == "__main__":
    sys.exit(main())
