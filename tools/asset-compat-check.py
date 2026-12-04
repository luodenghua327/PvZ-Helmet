#!/usr/bin/env python3
"""
asset-compat-check.py —— 比较"引擎需要的资源 id"与"素材清单里定义的 id"。

用途：
  * 判断某套素材（GOTY / TV 版 / 其他改版）能否被 PvZ-Portable 直接加载；
  * 列出缺失的 IMAGE_/SOUND_/FONT_ id，供制作 override 清单或补图；
  * 盘点素材侧多出来的 id（改版新增内容）。

用法：
  python tools/asset-compat-check.py --manifest build/f0/tv-runtime/properties/resources.xml \
      --srcdir third_party/PvZ-Portable/src [--json out.json]
"""
import argparse
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

# 引擎里"按 id 取资源"的调用：GetImageThrow / LoadImage / GetSoundThrow / GetFontThrow ...
CALL_RE = re.compile(r'(Get|Load)(?:Image|Sound|Font)(?:Throw)?\s*\(\s*"((?:IMAGE|SOUND|FONT)_[A-Z0-9_]+)"')
# 引擎里直接引用全局变量：IMAGE_XXX、SOUND_XXX、FONT_XXX（Resources.h extern 声明 + 使用）
VAR_RE = re.compile(r'\b((?:IMAGE|SOUND|FONT)_[A-Z0-9_]{2,})\b')


def _normalize_bare_flags(text: str) -> str:
    """PvZ 的资源清单允许裸属性（如 <Sound ... 3d />、<Image ... nobits>），
    这不是合法 XML；ElementTree 会拒绝。这里把裸属性补成 name="1"。"""
    import re as _re
    pattern = _re.compile(r'(?<![<\w/"=])([A-Za-z0-9_]+)(?=\s*/?>)')

    def _fix(m):
        name = m.group(1)
        # XML 属性名不能以数字开头（如 3d），补前缀
        if name[0].isdigit():
            name = 'flag_' + name
        return name + '="1"'

    prev = None
    while prev != text:
        prev = text
        text = pattern.sub(_fix, text)
    return text


def parse_manifest(path: Path):
    """返回 (ids, entries)。处理 SetDefaults 的 path/idprefix 继承。"""
    raw = path.read_text(encoding='utf-8', errors='ignore')
    tree = ET.fromstring(_normalize_bare_flags(raw))
    root = tree
    ids = {}
    for resources in root.findall('Resources'):
        group = resources.get('id', '')
        path_prefix = ''
        id_prefix = ''
        for node in resources:
            tag = node.tag
            if tag == 'SetDefaults':
                if 'path' in node.attrib:
                    path_prefix = node.attrib['path']
                if 'idprefix' in node.attrib:
                    id_prefix = node.attrib['idprefix']
                continue
            if tag not in ('Image', 'Sound', 'Font'):
                continue
            rid = node.get('id', '')
            rpath = node.get('path', '')
            full_id = rid if rid.startswith(('IMAGE_', 'SOUND_', 'FONT_')) else id_prefix + rid
            ids[full_id] = {
                'group': group,
                'tag': tag,
                'path': str(Path(path_prefix) / rpath) if rpath else rpath,
                'rows': node.get('rows'),
                'cols': node.get('cols'),
            }
    return ids


def engine_ids(srcdir: Path):
    """只统计"实际按 id 取资源"的调用（GetImageThrow/LoadImage 等传入的字符串）。
    源码里的 IMAGE_* 常量/枚举（含 *_ID）不代表资源 id，不能计入，否则误报。"""
    needed = set()
    files = [p for p in srcdir.rglob('*') if p.suffix in ('.cpp', '.h', '.c')]
    for p in files:
        try:
            text = p.read_text(encoding='utf-8', errors='ignore')
        except OSError:
            continue
        needed.update(m.group(2) for m in CALL_RE.finditer(text))
    return needed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--manifest', required=True)
    ap.add_argument('--srcdir', default='third_party/PvZ-Portable/src')
    ap.add_argument('--json')
    args = ap.parse_args()

    manifest = parse_manifest(Path(args.manifest))
    needed = engine_ids(Path(args.srcdir))
    missing = sorted(x for x in needed if x not in manifest)
    extra = sorted(x for x in manifest if x not in needed)

    print(f"manifest : {args.manifest}")
    print(f"defined  : {len(manifest)} ids")
    print(f"engine   : {len(needed)} ids referenced by source")
    print(f"missing  : {len(missing)}   (引擎要、素材清单没有 → 会 FATAL)")
    for m in missing:
        print(f"  - {m}")
    print(f"extra    : {len(extra)}   (素材有、源码没直接引用 → 可能是改版新增/延迟加载)")
    if args.json:
        Path(args.json).write_text(json.dumps({
            'manifest': args.manifest,
            'defined': manifest,
            'missing': missing,
            'extra': extra,
        }, ensure_ascii=False, indent=1), encoding='utf-8')
        print(f"json     : {args.json}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
