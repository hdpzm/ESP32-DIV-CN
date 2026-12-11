#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Merge zh_cn/lang/parts/*.txt  ("English => 中文" per line, '#' comments)  into zh_cn/lang/zh-CN.tsv.
Identity pairs (English == Chinese) are dropped."""
import sys, os, glob
sys.path.insert(0, os.path.dirname(__file__))
from zhlib import *
parts = os.path.join(ROOT, 'zh_cn', 'lang', 'parts')
out, bad = {}, 0
for p in sorted(glob.glob(os.path.join(parts, '*.txt'))):
    for n, ln in enumerate(open(p, encoding='utf-8'), 1):
        ln = ln.rstrip('\n')
        if not ln or ln.startswith('#'): continue
        if ' => ' not in ln:
            print(f'BAD {os.path.basename(p)}:{n}: {ln}'); bad += 1; continue
        k, v = ln.split(' => ', 1)
        k = k.replace('\\n', '\n'); v = v.replace('\\n', '\n')
        if k != v: out[k] = v
with open(LANG_TSV, 'w', encoding='utf-8') as f:
    f.write('# ESP32-DIV zh-CN dictionary: English<TAB>Chinese (\\n \\t \\\\ escaped). GENERATED from parts/*.txt by tools/build_tsv.py\n')
    for k, v in out.items(): f.write(tsv_escape(k) + '\t' + tsv_escape(v) + '\n')
print(f'{len(out)} entries, {bad} malformed lines -> {LANG_TSV}')
sys.exit(1 if bad else 0)
