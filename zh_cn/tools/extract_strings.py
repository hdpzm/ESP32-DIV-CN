#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Scan the (upstream) sketch for user-visible English strings.

  python3 zh_cn/tools/extract_strings.py            -> writes zh_cn/lang/_candidates.tsv
  python3 zh_cn/tools/extract_strings.py --missing  -> list candidates with no zh-CN translation yet

Adjacent literals are merged like the compiler does, so keys equal the strings that
really reach tft.print()/drawString() at run time.
"""
import re, sys, os, collections
sys.path.insert(0, os.path.dirname(__file__))
from zhlib import *

NONUI_EXT = re.compile(r'\.(txt|json|csv|pcap|bin|sub|ir|log|html|js|css|tmp)$', re.I)

def is_ui(s, srcline):
    if not re.search(r'[A-Za-z]{2}', s): return False
    if re.search(r'Serial\.|#include|ESP_LOG|log_[ewid]\(|\.printf\(\s*"%s"', srcline): return False
    if s.startswith('/') or s.startswith('<') or '</' in s or 'http' in s: return False
    if NONUI_EXT.search(s) or s.startswith(('Content-', 'HTTP', '{', '.', '#', 'POST ', 'GET ')): return False
    if re.fullmatch(r'[A-Za-z0-9_\-\.\*\+]+', s) and (('_' in s) or s.islower()): return False   # identifiers / json keys
    if '{' in s and '}' in s and ':' in s: return False                    # css
    return True

def collect():
    found = collections.OrderedDict()
    for p in sketch_files():
        lines = open(p, encoding='utf-8', errors='replace').read().split('\n')
        for s, ln, _, _p in scan_file(p):
            src = lines[ln - 1] if 0 < ln <= len(lines) else ''
            if is_ui(s, src):
                found.setdefault(s, []).append((os.path.basename(p), ln))
    return found

if __name__ == '__main__':
    found = collect()
    tr = load_effective()
    if '--missing' in sys.argv:
        n = 0
        for s, locs in found.items():
            if s not in tr:
                print(f"{locs[0][0]}:{locs[0][1]}\t{tsv_escape(s)}"); n += 1
        print(f"# {n} untranslated / {len(found)} candidates", file=sys.stderr)
    else:
        out = os.path.join(ROOT, 'zh_cn', 'lang', '_candidates.tsv')
        with open(out, 'w', encoding='utf-8') as f:
            for s, locs in found.items():
                f.write(f"{tsv_escape(s)}\t{locs[0][0]}:{locs[0][1]}\t{len(locs)}\n")
        print(f"{len(found)} candidates -> {out}")
