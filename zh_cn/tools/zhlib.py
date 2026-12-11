# -*- coding: utf-8 -*-
"""Shared helpers for the ESP32-DIV zh-CN localisation tool-chain."""
import re, os, glob

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SKETCH = os.path.join(ROOT, 'ESP32-DIV')
LANG_TSV = os.path.join(ROOT, 'zh_cn', 'lang', 'zh-CN.tsv')
# files that belong to the localisation layer or are pure data -> never scanned
SKIP_FILES = {'icon.h'}
SKIP_DIRS = {'src'}

_ESC = {'n': '\n', 'r': '\r', 't': '\t', '\\': '\\', '"': '"', "'": "'", '0': '\0'}

def c_unescape(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == '\\' and i + 1 < len(s):
            n = s[i + 1]
            if n in _ESC:
                out.append(_ESC[n]); i += 2; continue
            if n == 'x':
                m = re.match(r'[0-9a-fA-F]{1,2}', s[i + 2:])
                if m:
                    out.append(chr(int(m.group(0), 16))); i += 2 + len(m.group(0)); continue
        out.append(c); i += 1
    return ''.join(out)

def tsv_escape(s):
    return s.replace('\\', '\\\\').replace('\n', '\\n').replace('\r', '\\r').replace('\t', '\\t')

def tsv_unescape(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == '\\' and i + 1 < len(s):
            n = s[i + 1]
            m = {'n': '\n', 'r': '\r', 't': '\t', '\\': '\\'}.get(n)
            if m is not None:
                out.append(m); i += 2; continue
        out.append(c); i += 1
    return ''.join(out)

TOKEN = re.compile(r'''
    (?P<lc>//[^\n]*) | (?P<bc>/\*.*?\*/) |
    (?P<pp>^[ \t]*\#[^\n]*(?:\\\n[^\n]*)*) |
    (?P<chr>'(?:[^'\\\n]|\\.)+') |
    (?P<str>"(?:[^"\\\n]|\\.)*") | (?P<ws>\s+) | (?P<other>.)
''', re.X | re.S | re.M)

def scan_file(path):
    """Yield (merged_text, line, context_prev_token) for each C string literal group
    (adjacent literals are merged exactly as the compiler does)."""
    src = open(path, encoding='utf-8', errors='replace').read()
    line = 1
    cur, cur_line, prev = None, 0, ''
    pieces = []
    res = []
    for m in TOKEN.finditer(src):
        kind = m.lastgroup
        txt = m.group(0)
        if kind == 'str':
            body = c_unescape(txt[1:-1])
            if cur is None:
                cur, cur_line = body, line; pieces = [body]
            else:
                cur += body; pieces.append(body)
        elif kind in ('ws', 'lc', 'bc'):
            pass
        else:
            if cur is not None:
                res.append((cur, cur_line, prev, pieces))
                cur = None
            if kind == 'pp' and txt.lstrip().startswith('#include'):
                pass
            prev = txt.strip()[:1] if kind == 'other' else prev
        line += txt.count('\n')
    if cur is not None:
        res.append((cur, cur_line, prev, pieces))
    return res

def sketch_files():
    fs = []
    for p in sorted(glob.glob(os.path.join(SKETCH, '*'))):
        if os.path.isdir(p): continue
        b = os.path.basename(p)
        if b in SKIP_FILES or not b.endswith(('.cpp', '.ino', '.h')): continue
        fs.append(p)
    return fs

def load_tsv(path=LANG_TSV):
    d = {}
    if not os.path.exists(path): return d
    for ln in open(path, encoding='utf-8'):
        ln = ln.rstrip('\n')
        if not ln or ln.startswith('#'): continue
        parts = ln.split('\t')
        if len(parts) < 2: continue
        d[tsv_unescape(parts[0])] = tsv_unescape(parts[1])
    return d


def compose_merged(tr):
    """Adjacent C literals ("a" "b") reach the display as one string. Build the merged
    dictionary entry from the translations of the individual pieces."""
    out = {}
    for p in sketch_files():
        for s, _ln, _prev, pieces in scan_file(p):
            if len(pieces) < 2 or s in tr or s in out: continue
            zh = []
            for piece in pieces:
                if piece in tr: zh.append(tr[piece])
                elif not re.search(r'[A-Za-z]{2}', piece): zh.append(piece)
                else: zh = None; break
            if zh: out[s] = ''.join(zh)
    return out


def load_effective():
    tr = load_tsv()
    for k, v in compose_merged(tr).items(): tr.setdefault(k, v)
    return tr
