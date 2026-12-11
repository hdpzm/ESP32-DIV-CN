# -*- coding: utf-8 -*-
"""Minimal BDF reader -> dict codepoint -> 1bpp cell rows (list of ints, MSB first, width bits)."""
ADV = {}

def load_bdf(path, cell):
    glyphs = {}
    ADV.clear()
    asc = fbx = fby = None
    cur = None
    bitmap = False
    rows = []
    with open(path, encoding='latin-1') as f:
        for ln in f:
            ln = ln.strip()
            if ln.startswith('FONTBOUNDINGBOX'):
                _, w, h, x, y = ln.split(); fbx, fby = int(x), int(y); fh = int(h)
            elif ln.startswith('FONT_ASCENT'):
                asc = int(ln.split()[1])
            elif ln.startswith('STARTCHAR'):
                cur = {'enc': -1}; rows = []; bitmap = False
            elif ln.startswith('ENCODING') and cur is not None:
                cur['enc'] = int(ln.split()[1])
            elif ln.startswith('BBX') and cur is not None:
                _, w, h, x, y = ln.split(); cur['bbx'] = (int(w), int(h), int(x), int(y))
            elif ln.startswith('DWIDTH') and cur is not None:
                cur['dw'] = int(ln.split()[1])
            elif ln.startswith('BITMAP'):
                bitmap = True
            elif ln.startswith('ENDCHAR'):
                if cur and cur['enc'] >= 0 and 'bbx' in cur:
                    w, h, x, y = cur['bbx']
                    top = asc - (y + h)        # row of glyph top inside the cell
                    cell_rows = [0] * cell
                    for r, hexs in enumerate(rows):
                        yy = top + r
                        if not (0 <= yy < cell): continue
                        nbytes = len(hexs) // 2
                        v = int(hexs, 16)
                        total = nbytes * 8
                        for c in range(w):
                            if (v >> (total - 1 - c)) & 1:
                                xx = x - fbx + c
                                if 0 <= xx < cell:
                                    cell_rows[yy] |= 1 << (cell - 1 - xx)
                    glyphs[cur['enc']] = cell_rows
                    ADV[cur['enc']] = cur.get('dw', cell)
                cur = None; bitmap = False
            elif bitmap and cur is not None:
                rows.append(ln)
    return glyphs

def show(rows, cell):
    return '\n'.join(''.join('#' if (r >> (cell - 1 - c)) & 1 else '.' for c in range(cell)) for r in rows)

if __name__ == '__main__':
    import sys
    g = load_bdf(sys.argv[1], int(sys.argv[2]))
    print(len(g))
    for ch in sys.argv[3]:
        print(ch); print(show(g[ord(ch)], int(sys.argv[2])))
