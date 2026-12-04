#!/usr/bin/env python3
"""给工程里缺失的 BGM（.mp3 引用）生成静音 .wav 占位，并把 .mp3 引用改指 .wav。

背景：Godot 工程引用 `assets/audio/BGM/*.mp3`，但官方 main.pak 只有 .mo3/.ogg，
仓库也未随包音乐。G0/G1 阶段先用 0.5s 静音 WAV 让场景能 preload，后续再换真实音乐。
只改 .gd/.tscn/.tres 文本；已存在的 .wav 不覆盖（--force 可覆盖）。
"""
from __future__ import annotations

import argparse
import re
import struct
from pathlib import Path

BGM_RE = re.compile(r"assets/audio/BGM/[A-Za-z0-9_]+\.mp3")
TEXT_EXT = {".gd", ".tscn", ".tres"}


def silent_wav(path: Path, seconds: float = 0.5, rate: int = 8000) -> None:
    """写一个单声道 16bit 静音 WAV。"""
    n = int(rate * seconds)
    data = b"\x00\x00" * n
    hdr = b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt "
    hdr += struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16)
    hdr += b"data" + struct.pack("<I", len(data))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(hdr + data)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", default="game")
    ap.add_argument("--force", action="store_true")
    args = ap.parse_args()
    project = Path(args.project)

    changed_files = 0
    made = 0
    for p in project.rglob("*"):
        if not p.is_file() or p.suffix not in TEXT_EXT:
            continue
        rel = p.relative_to(project).as_posix()
        if rel.startswith(("assets/", ".godot/", ".git/")):
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        refs = sorted(set(BGM_RE.findall(text)))
        if not refs:
            continue
        new = text
        for ref in refs:
            wav_rel = ref[:-4] + ".wav"
            wav_path = project / wav_rel
            if not wav_path.exists() or args.force:
                silent_wav(wav_path)
                made += 1
            new = new.replace(ref, wav_rel)
        if new != text:
            p.write_text(new, encoding="utf-8")
            changed_files += 1
            print(f"patched {rel} ({len(refs)} refs)")

    print(f"wav_made={made} files_patched={changed_files}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
