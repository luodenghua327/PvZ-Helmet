#!/usr/bin/env python3
"""pvz-assets-pipeline.py — 从玩家自备的 main.pak 重建 Godot 工程 assets 的一条命令管线。

流程：扫描工程引用 → 分类（overrides / pak 匹配 / 占位）→ 落盘 → 补缺 → 校验 → 报告。

用法：
    python tools/pvz-assets-pipeline.py --project game --pak <main.pak>            # 只分析出报告（不写文件）
    python tools/pvz-assets-pipeline.py --project game --pak <main.pak> --apply    # 真正落盘 + 补缺
    python tools/pvz-assets-pipeline.py --project game --pak <main.pak> --validate # 只校验当前 assets 是否齐

约定：
  * overrides 目录（默认 <project>/mods/assets）优先级最高：同相对路径的文件会覆盖 pak 结果。
    这是以后"TV 版素材 / HD 卡片逐张替换"的注入点。
  * pak 匹配梯度：精确内置路径 → 后缀路径 → 文件名 → 去扩展名 → 去尾部数字（shieldhit1→shieldhit）。
  * 缺失的 PNG 用 1x1 透明图占位；缺失的 BGM（.mp3 引用）生成 0.5s 静音 WAV 并改引用。
  * 本工具只读 pak，不修改 pak；生成物仅用于本地开发，不可随发布包分发。
"""
from __future__ import annotations

import argparse
import csv
import importlib.util
import json
import re
import struct
import sys
import zlib
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT_TEXT_EXTS = {".gd", ".tscn", ".tres", ".json", ".cfg", ".gdshader"}
SKIP_DIRS = {"assets", "addons", ".git", ".godot"}
REF_RE = re.compile(r"res://assets/([^\"'\],;]+)")
MP3_RE = re.compile(r"assets/audio/BGM/[A-Za-z0-9_]+\.mp3")

# 已知不可随包分发的字体（本地占位，发布前必须替换）
FONT_POLICY = {
    "方正少儿_gbk.ttf": ("商业字体（方正）", "不可分发；建议换 Noto Sans SC（OFL）"),
    "simsun.ttc": ("微软系统字体", "不可分发；建议换 Noto Sans SC（OFL）"),
    "bake_soda.otf": ("来源不明（当前用 Pico12 占位）", "不可分发；建议换项目自带 OFL 字体"),
}


def norm(s: str) -> str:
    return re.sub(r"[^a-z0-9]", "", s.lower())


def strip_digits(s: str) -> str:
    return re.sub(r"\d+$", "", s)


def load_pak_module():
    spec = importlib.util.spec_from_file_location("paklist", HERE / "pak-list.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def collect_refs(project: Path) -> dict[str, set[str]]:
    """扫描工程文本文件，返回 {assets 相对路径: 引用者集合}。"""
    refs: dict[str, set[str]] = {}
    for p in project.rglob("*"):
        if not p.is_file() or p.suffix not in PROJECT_TEXT_EXTS:
            continue
        rel = p.relative_to(project).as_posix()
        if any(rel.startswith(d + "/") for d in SKIP_DIRS):
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        for m in REF_RE.finditer(text):
            refs.setdefault(m.group(1).rstrip(".,;"), set()).add(rel)
    return refs


class PakIndex:
    """pak 记录的多级索引。"""

    def __init__(self, records):
        self.records = records
        self.by_path: dict[str, str] = {}
        self.by_base: dict[str, str] = {}
        self.by_norm: dict[str, str] = {}
        self.by_stem: dict[str, list[str]] = {}
        for name, off, size, _ in records:
            p = name.replace("\\", "/")
            self.by_path.setdefault(p.lower(), name)
            base = p.rsplit("/", 1)[-1]
            self.by_base.setdefault(base.lower(), name)
            stem = base.rsplit(".", 1)[0]
            self.by_norm.setdefault(norm(stem), name)
            self.by_stem.setdefault(strip_digits(norm(stem)), []).append(name)

    def match(self, rel: str) -> tuple[str, str]:
        """返回 (pak 记录名, 匹配方法)，失败返回 ('', '')。"""
        low = rel.lower()
        if low in self.by_path:
            return self.by_path[low], "path"
        base = low.rsplit("/", 1)[-1]
        if base in self.by_base:
            return self.by_base[base], "basename"
        n = norm(base.rsplit(".", 1)[0])
        if n in self.by_norm:
            return self.by_norm[n], "stem"
        sd = strip_digits(n)
        if sd in self.by_norm:
            return self.by_norm[sd], "strip-digits"
        hits = self.by_stem.get(sd, [])
        if len(hits) == 1:
            return hits[0], "stem-multi"
        return "", ""


def blank_png(path: Path) -> None:
    raw = b"\x00\x00\x00\x00\x00"
    def chunk(tag: bytes, data: bytes) -> bytes:
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))
    ihdr = struct.pack(">IIBBBBB", 1, 1, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
                     + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def silent_wav(path: Path, seconds: float = 0.5, rate: int = 8000) -> None:
    n = int(rate * seconds)
    data = b"\x00\x00" * n
    hdr = b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt "
    hdr += struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16)
    hdr += b"data" + struct.pack("<I", len(data))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(hdr + data)


# Pillow 只用于把 pak 里扩展名与内容不一致的 JPEG 转成真 PNG；
# 装不上 Pillow 时退回透明占位，避免 Godot 导入失败。
try:
    from PIL import Image as _PILImage
    _HAVE_PIL = True
except Exception:  # noqa: BLE001 - 可选依赖
    _PILImage = None
    _HAVE_PIL = False

PNG_MAGIC = b"\x89PNG\r\n\x1a\n"


def png_payload(data: bytes) -> tuple[bytes, str]:
    """返回可直接写入 .png 的字节；把伪装成 png 的 jpeg 转码，非法内容换成透明占位。"""
    if data.startswith(PNG_MAGIC):
        return data, ""
    if data[:2] == b"\xff\xd8" and _HAVE_PIL:
        try:
            import io
            with _PILImage.open(io.BytesIO(data)) as im:
                buf = io.BytesIO()
                im.convert("RGBA").save(buf, format="PNG")
                return buf.getvalue(), "jpeg->png"
        except Exception:  # noqa: BLE001 - 坏图一律占位
            pass
    # 走到这里说明内容既不是 PNG 也转不成，用 1x1 透明图兜底。
    return blank_png_bytes(), "invalid->blank"


def blank_png_bytes() -> bytes:
    raw = b"\x00\x00\x00\x00\x00"
    def chunk(tag: bytes, data: bytes) -> bytes:
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))
    ihdr = struct.pack(">IIBBBBB", 1, 1, 8, 6, 0, 0, 0)
    return (PNG_MAGIC + chunk(b"IHDR", ihdr)
            + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def repair_png_payloads(project: Path) -> Counter:
    """扫描已落盘的 assets/*.png，修复内容与扩展名不一致的文件。"""
    fixed = Counter()
    root = project / "assets"
    if not root.exists():
        return fixed
    for p in root.rglob("*.png"):
        try:
            head = p.read_bytes()[:8]
        except OSError:
            continue
        if head.startswith(PNG_MAGIC):
            continue
        data, note = png_payload(p.read_bytes())
        p.write_bytes(data)
        fixed[note or "repaired"] += 1
    return fixed


def classify(project: Path, refs, pak: PakIndex, overrides: Path | None):
    rows = []
    for rel, users in sorted(refs.items()):
        target = project / "assets" / rel
        row = {"ref": rel, "used_by": ";".join(sorted(users)[:3]),
               "exists": target.exists(), "source": "", "pak": "", "method": "",
               "placeholder": ""}
        if target.exists():
            row["source"] = "present"
        elif overrides and (overrides / rel).exists():
            row["source"] = "override"
        else:
            rec, how = pak.match(rel)
            if rec:
                row["source"], row["pak"], row["method"] = "pak", rec, how
        rows.append(row)
    return rows


def apply_rows(project: Path, rows, pak, overrides: Path | None) -> Counter:
    """把分类结果落盘，返回来源统计。"""
    stats = Counter()
    for row in rows:
        if row["exists"]:
            stats["present"] += 1
            continue
        target = project / "assets" / row["ref"]
        if row["source"] == "override":
            data = (overrides / row["ref"]).read_bytes()
            row["placeholder"] = ""
        elif row["source"] == "pak":
            rec = next(r for r in pak.records if r[0] == row["pak"])
            data = pak.read(rec)
        else:
            continue
        if target.suffix.lower() == ".png":
            data, note = png_payload(data)
            if note:
                row["placeholder"] = note
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        row["exists"] = True
        stats[row["source"]] += 1
    return stats


def fill_gaps(project: Path, rows, pak) -> tuple[Counter, list[str]]:
    """补占位：缺 PNG→透明图；缺 BGM mp3→静音 WAV 并改引用；仍缺的 ogg 用最小 pak 音效兜底。"""
    stats = Counter()
    patched: list[str] = []
    # 1) 缺 png / mp3 → 本地占位
    for row in rows:
        if row["exists"]:
            continue
        rel = row["ref"]
        target = project / "assets" / rel
        if rel.lower().endswith(".png"):
            blank_png(target)
            row["placeholder"] = "blank-png"
            stats["fill-png"] += 1
        elif rel.lower().endswith(".mp3"):
            silent_wav(project / "assets" / (rel[:-4] + ".wav"))
            row["placeholder"] = "silent-wav"
            stats["fill-bgm"] += 1
        elif rel.lower().endswith(".wav") and "bgm" in rel.lower():
            silent_wav(target)
            row["placeholder"] = "silent-wav"
            stats["fill-bgm"] += 1
    # 2) BGM 引用改 .wav（只改仍然指向 .mp3 的文本）
    for p in project.rglob("*"):
        if not p.is_file() or p.suffix not in PROJECT_TEXT_EXTS:
            continue
        relp = p.relative_to(project).as_posix()
        if any(relp.startswith(d + "/") for d in SKIP_DIRS):
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        refs = sorted(set(MP3_RE.findall(text)))
        if not refs:
            continue
        new = text
        for ref in refs:
            if (project / "assets" / (ref[:-4] + ".wav")).exists():
                new = new.replace(ref, ref[:-4] + ".wav")
        if new != text:
            p.write_text(new, encoding="utf-8")
            patched.append(relp)
    # 3) 仍缺的 ogg：用 pak 里最小的 ogg 兜底（本地开发用）
    smallest = None
    for name, off, size, _ in pak.records:
        if name.lower().endswith(".ogg") and "sound" in name.lower():
            if smallest is None or size < smallest[2]:
                smallest = (name, off, size)
    if smallest:
        rec = next(r for r in pak.records if r[0] == smallest[0])
        data = pak.read(rec)
        for row in rows:
            if row["exists"]:
                continue
            if row["ref"].lower().endswith(".ogg"):
                target = project / "assets" / row["ref"]
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(data)
                row["placeholder"] = f"fallback:{smallest[0]}"
                row["exists"] = True
                stats["fill-ogg"] += 1
    return stats, patched


def font_report(project: Path, refs) -> list[dict]:
    rows = []
    for rel in sorted(refs):
        if not rel.startswith("fonts/"):
            continue
        target = project / "assets" / rel
        base = rel.rsplit("/", 1)[-1].lower()
        lic, advice = FONT_POLICY.get(base, ("未知", "发布前确认授权"))
        rows.append({"ref": rel, "exists": target.exists(),
                     "bytes": target.stat().st_size if target.exists() else 0,
                     "license": lic, "advice": advice})
    return rows


# 本地字体来源（仅供本地跑通；商业/系统字体一律不可随包分发）
FONT_SOURCES = {
    "fonts/方正少儿_GBK.ttf": ("archive", "方正少儿GBK简体.ttf"),
    "fonts/Bake_Soda.otf": ("archive", "Pico12.ttf"),
    "fonts/SIMSUN.TTC": ("system", "simsun.ttc"),
}


def install_fonts(project: Path, refs, fonts_dir: Path | None) -> list[str]:
    """把缺的字体从本地字体包/系统复制到 assets/fonts（占位用途）。"""
    done = []
    for rel, (kind, fname) in FONT_SOURCES.items():
        target = project / "assets" / rel
        if target.exists() or rel not in refs:
            continue
        src = None
        if kind == "archive" and fonts_dir:
            hits = list(fonts_dir.rglob(fname))
            src = hits[0] if hits else None
        elif kind == "system":
            p = Path("C:/Windows/Fonts") / fname
            src = p if p.exists() else None
        if src and src.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(src.read_bytes())
            done.append(f"{rel} <- {src.name}（不可分发，仅本地）")
    return done


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", default="game")
    ap.add_argument("--pak", default="officialArchive/中文年度加强版完整版/main.pak")
    ap.add_argument("--overrides", default=None, help="覆盖目录（默认 <project>/mods/assets）")
    ap.add_argument("--report-dir", default="build/f3")
    ap.add_argument("--apply", action="store_true", help="真正写文件（含占位/改引用）")
    ap.add_argument("--validate", action="store_true", help="只校验当前 assets，不写文件")
    ap.add_argument("--strict", action="store_true", help="validate 有缺失时返回码 1")
    ap.add_argument("--fonts-dir", default="officialArchive/PvZ相关字体整理(30件)",
                    help="本地字体包目录（只用于本地占位，不可分发）")
    args = ap.parse_args()

    project = Path(args.project)
    overrides = Path(args.overrides) if args.overrides else project / "mods" / "assets"
    if not overrides.exists():
        overrides = None

    refs = collect_refs(project)
    pakmod = load_pak_module()
    pakpath = Path(args.pak)
    pak = None
    if not args.validate:
        if not pakpath.exists():
            print(f"缺 pak: {pakpath}（请放好你自己合法拥有的 main.pak）", file=sys.stderr)
            return 2
        pak = pakmod.Pak(str(pakpath))
        print(f"pak records: {len(pak.records)}")
    idx = PakIndex(pak.records) if pak else None

    rows = classify(project, refs, idx, overrides) if idx else [
        {"ref": rel, "used_by": ";".join(sorted(users)[:3]),
         "exists": (project / "assets" / rel).exists(), "source": "present" if (project / "assets" / rel).exists() else "",
         "pak": "", "method": "", "placeholder": ""}
        for rel, users in sorted(refs.items())]

    stats = Counter()
    patched: list[str] = []
    fonts_installed: list[str] = []
    if args.apply and pak:
        stats.update(apply_rows(project, rows, pak, overrides))
        stats.update(repair_png_payloads(project))
        fill_stats, patched = fill_gaps(project, rows, pak)
        stats.update(fill_stats)
        fonts_dir = Path(args.fonts_dir) if args.fonts_dir and Path(args.fonts_dir).exists() else None
        fonts_installed = install_fonts(project, refs, fonts_dir)
        for item in fonts_installed:
            print(f"font: {item}")
        for rel in [r["ref"] for r in rows if r["ref"].startswith("fonts/")]:
            if (project / "assets" / rel).exists():
                for r in rows:
                    if r["ref"] == rel:
                        r["exists"] = True

    # 统计
    total = len(rows)
    missing = [r for r in rows if not r["exists"] and not r["placeholder"]]
    by_source = Counter(r["source"] or "unmatched" for r in rows)
    missing += []  # keep list for report

    report_dir = Path(args.report_dir)
    report_dir.mkdir(parents=True, exist_ok=True)
    with (report_dir / "asset-report.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["ref", "used_by", "source", "pak", "method", "exists", "placeholder"])
        w.writeheader()
        for r in rows:
            w.writerow({k: r[k] for k in w.fieldnames})
    fonts = font_report(project, refs)
    payload = {
        "project": str(project), "pak": str(pakpath), "total_refs": total,
        "by_source": dict(by_source), "applied": dict(stats),
        "patched_files": patched, "missing": [r["ref"] for r in missing],
        "fonts_installed": fonts_installed,
        "fonts": fonts,
    }
    (report_dir / "asset-report.json").write_text(
        json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")

    print(f"refs={total}")
    for k, v in sorted(by_source.items(), key=lambda kv: -kv[1]):
        print(f"  {k:10s} {v}")
    if stats:
        print("applied:", dict(stats))
    if patched:
        print(f"patched {len(patched)} files: {', '.join(patched[:5])}")
    print(f"missing={len(missing)}")
    for r in missing[:15]:
        print(f"  - {r['ref']}")
    if fonts:
        print("fonts:")
        for f in fonts:
            print(f"  {f['ref']}  [{f['license']}]")
    print(f"report: {report_dir / 'asset-report.json'}")
    if args.validate and args.strict and missing:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
