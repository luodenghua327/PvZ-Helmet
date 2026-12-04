#!/usr/bin/env python3
"""扫描 Godot 工程里所有 res://assets 引用，找出缺失文件并给 pak 候选。

用途：G0/G1 素材补齐。只读工程与 pak 记录清单，输出 CSV 报告，不改文件。
匹配梯度：exact → suffix → basename → 去掉尾部数字 → 去掉 _mask/数字后缀 → 前缀。
"""
from __future__ import annotations

import argparse
import csv
import re
from pathlib import Path

REF_RE = re.compile(r'res://assets/[^"\'\s\)\]]+')
DROP_EXT = {".import"}


def norm(name: str) -> str:
    """归一化：小写、只留字母数字。"""
    return re.sub(r"[^a-z0-9]", "", name.lower())


def strip_digits(name: str) -> str:
    """去掉尾部数字（可多次），用于 shieldhit1 -> shieldhit。"""
    return re.sub(r"\d+$", "", name)


def collect_refs(project: Path) -> dict[str, set[str]]:
    """返回 {相对路径: 引用它的文件集合}。"""
    refs: dict[str, set[str]] = {}
    for p in project.rglob("*"):
        if not p.is_file() or p.suffix in DROP_EXT:
            continue
        rel = p.relative_to(project).as_posix()
        if rel.startswith(("assets/", "addons/", ".git/", ".godot/")):
            continue
        try:
            text = p.read_text(encoding="utf-8", errors="ignore")
        except OSError:
            continue
        for m in REF_RE.finditer(text):
            ref = m.group(0).rstrip(".,;:")
            refs.setdefault(ref, set()).add(rel)
    return refs


def load_pak_records(path: Path) -> list[str]:
    """从 pak-list 输出读记录（每行 '  idx  name'）。"""
    out = []
    for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = line.strip()
        if not line:
            continue
        parts = line.split(None, 1)
        name = parts[1] if len(parts) == 2 and parts[0].isdigit() else line
        out.append(name.strip())
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", default="game")
    ap.add_argument("--pak-records", default="build/f0/pak-records.txt")
    ap.add_argument("--csv", default="build/f2/godot-missing-report.csv")
    args = ap.parse_args()

    project = Path(args.project)
    refs = collect_refs(project)
    missing = {r for r in refs if not (project / r[len("res://"):]).exists()}

    records = load_pak_records(Path(args.pak_records))
    by_norm: dict[str, str] = {}
    by_stem: dict[str, list[str]] = {}
    for rec in records:
        base = rec.replace("\\", "/").rsplit("/", 1)[-1]
        n = norm(base.rsplit(".", 1)[0])
        by_norm.setdefault(n, rec)
        by_stem.setdefault(strip_digits(n), []).append(rec)

    rows = []
    methods = {}
    for ref in sorted(missing):
        rel = ref[len("res://"):]
        base = rel.rsplit("/", 1)[-1]
        stem = base.rsplit(".", 1)[0]
        n = norm(stem)
        cand, method = "", ""
        if n in by_norm:
            cand, method = by_norm[n], "norm"
        else:
            for key in (strip_digits(n), n.rstrip("0123456789")):
                if key in by_norm:
                    cand, method = by_norm[key], "strip-digits"
                    break
        if not cand:
            hits = by_stem.get(strip_digits(n), [])
            if len(hits) == 1:
                cand, method = hits[0], "stem"
            elif hits:
                # 多个候选时取名字最短的
                cand, method = min(hits, key=len), "stem-multi"
        rows.append({"ref": rel, "used_by": ";".join(sorted(refs[ref])[:3]),
                     "candidate": cand, "method": method})
        methods[method or "unmatched"] = methods.get(method or "unmatched", 0) + 1

    out = Path(args.csv)
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["ref", "used_by", "candidate", "method"])
        w.writeheader()
        w.writerows(rows)

    print(f"refs={len(refs)} missing={len(missing)} report={out}")
    for k, v in sorted(methods.items(), key=lambda kv: -kv[1]):
        print(f"  {k:12s} {v}")
    print("\nunmatched:")
    for r in rows:
        if not r["method"]:
            print(f"  {r['ref']}   <- {r['used_by']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
