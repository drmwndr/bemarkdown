#!/usr/bin/env python3
"""
BeMarkDown toolbar icon generator (pixel art, BeOS R5 style).

The toolbar icons are 16 x 16 pixel bitmaps drawn point by point, like the
mini icons of BeOS R5: a small palette of flat colors, a one pixel black
outline and a hard drop shadow to the bottom right. The app enlarges them
without smoothing when the system font is big, so they stay crisp.

Each icon is drawn below as a grid of characters, one character per pixel
(see PALETTE). Pieces that repeat, like letters and digits, are drawn once
and placed with compose(), which also adds the outline and the shadow.

Running the script, from the repository root:

    python3 artwork/make_toolbar_icons.py

writes artwork/toolbar/<name>.png and artwork/toolbar/preview.html, and
rewrites the toolbar icon resources in BeMarkDown.rdef (between the
"Toolbar icons" markers). It only needs Python 3, nothing else.
"""
import os, re, struct, zlib

SIZE = 16

# One character per pixel. '.' is transparent.
PALETTE = {
    'K': (0, 0, 0),          # outline
    'W': (255, 255, 255),
    'L': (216, 216, 216),    # light gray, the BeOS panel color
    'G': (152, 152, 152),
    'D': (96, 96, 96),
    'Y': (255, 203, 0),      # BeOS yellow
    'y': (255, 241, 156),
    'O': (203, 152, 0),
    'R': (232, 0, 0),
    'r': (152, 0, 0),
    'B': (40, 88, 232),
    'b': (0, 40, 152),
    'c': (152, 184, 255),
    'N': (0, 176, 0),
    'n': (0, 100, 0),
    'T': (0, 160, 160),
    'P': (152, 0, 200),
    's': None,               # shadow: black, partly transparent
}
SHADOW_ALPHA = 96

# ================================================================ pieces
def grid(text):
    rows = [r for r in text.strip('\n').split('\n')]
    w = max(len(r) for r in rows)
    return [r.ljust(w, '.') for r in rows]

H = grid("""
RR..RR
RR..RR
RR..RR
RRRRRR
RRRRRR
RR..RR
RR..RR
RR..RR
RR..RR
""")
DIGIT = {
    1: grid("""
.B.
BB.
.B.
.B.
.B.
BBB
"""),
    2: grid("""
BBB.
...B
..B.
.B..
B...
BBBB
"""),
    3: grid("""
BBB.
...B
.BB.
...B
...B
BBB.
"""),
}
def ball(color, dark):
    return grid("""
.cc.
cWcc
cccd
.dd.
""".replace('c', color).replace('d', dark))

STAR = grid("""
...K...
..KyK..
.KKYKK.
KyYWYyK
.KKYKK.
..KyK..
...K...
""")

# ================================================================ drawing
def blank(w=SIZE, h=SIZE):
    return [['.'] * w for _ in range(h)]

def place(canvas, piece, x, y):
    for j, row in enumerate(piece):
        for i, ch in enumerate(row):
            if ch != '.' and 0 <= y + j < len(canvas) and 0 <= x + i < len(canvas[0]):
                canvas[y + j][x + i] = ch

def outside(canvas):
    """The transparent pixels that can be reached from the edges."""
    h, w = len(canvas), len(canvas[0])
    seen = set()
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + \
           [(x, y) for y in range(h) for x in (0, w - 1)]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h) or canvas[y][x] != '.':
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen

def outline(canvas):
    """Black border around everything drawn, touching on all 8 sides."""
    h, w = len(canvas), len(canvas[0])
    out = [row[:] for row in canvas]
    for y in range(h):
        for x in range(w):
            if canvas[y][x] != '.':
                continue
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < h and 0 <= xx < w and canvas[yy][xx] not in '.K':
                        out[y][x] = 'K'
    return out

def shadow(canvas):
    """Hard drop shadow, one pixel to the bottom right, outside the icon."""
    h, w = len(canvas), len(canvas[0])
    free = outside(canvas)
    out = [row[:] for row in canvas]
    for y in range(h - 1):
        for x in range(w - 1):
            if canvas[y][x] not in '.s' and (x + 1, y + 1) in free:
                out[y + 1][x + 1] = 's'
    return out

def compose(*pieces, outlined=True):
    """Place pieces (grid, x, y) on a canvas, add the outline and shadow."""
    canvas = blank()
    for piece, x, y in pieces:
        place(canvas, piece, x, y)
    if outlined:
        canvas = outline(canvas)
    return canvas

def ring_pixels(color, light, a, b, r):
    """A chain link: pixels at distance r from the segment a-b."""
    canvas = blank()
    for y in range(SIZE):
        for x in range(SIZE):
            px, py = x + 0.5, y + 0.5
            dx, dy = b[0] - a[0], b[1] - a[1]
            t = max(0, min(1, ((px - a[0]) * dx + (py - a[1]) * dy) / (dx * dx + dy * dy)))
            d = ((px - a[0] - t * dx) ** 2 + (py - a[1] - t * dy) ** 2) ** 0.5
            if abs(d - r) <= 0.55:
                canvas[y][x] = light if (px - a[0]) + (py - b[1]) < 0 else color
    return canvas

def finish(canvas):
    return [''.join(row) for row in shadow(canvas)]

# ================================================================ icons
def icon_new():
    doc = grid("""
KKKKKKKK....
KWWWWWWKK...
KWWWWWWKLK..
KWccccWKLLK.
KWWWWWWKKKKK
KWccccccccLK
KWWWWWWWWWLK
KWccccccccLK
KWWWWWWWWWLK
KWccccccccLK
KWWWWWWWWWLK
KWccccccWWLK
KWWWWWWWWWLK
KLLLLLLLLLLK
KKKKKKKKKKKK
""")
    c = compose((doc, 1, 0), outlined=False)
    place(c, STAR, 9, 9)
    return finish(c)

def icon_open():
    return finish(compose((grid("""
................
.KKKK...........
KyYYYK..........
KYOOOOKKKKKKK...
KYOWWWWWWWWOOK..
KYOWccccccWOOK..
KYOWWWWWWWWOOK..
KYOKKKKKKKKKKKKK
KYKyyyyyyyyyyyK.
KYKYYYYYYYYYYYK.
KKYYYYYYYYYYYK..
KKYYYYYYYYYYYK..
KYYYYYYYYYYYK...
KOOOOOOOOOOOK...
KKKKKKKKKKKKK...
"""), 0, 0), outlined=False))

def icon_save():
    return finish(compose((grid("""
KKKKKKKKKKKK..
KcBKLLLLDLKBK.
KcBKWLLLDLKBBK
KcBKLLLLDLKBBK
KcBKKKKKKKKBBK
KcBBBBBBBBBBBK
KcKKKKKKKKKKbK
KcKWWWWWWWWKbK
KcKWRRRRRRWKbK
KcKWWWWWWWWKbK
KcKWRRRRRRWKbK
KcKWWWWWWWWKbK
KBKWWWWWWWWKbK
KKKKKKKKKKKKKK
"""), 1, 1), outlined=False))

def icon_heading(level):
    return finish(compose((H, 1, 2), (DIGIT[level], 10, 7)))

def icon_bold():
    return finish(compose((grid("""
cBBBBB.
BBB.BBB
BBB.BBB
BBB.BBB
BBBBBB.
BBB.BBB
BBB.BBB
BBB.BBB
BBB.BBB
BBBBBB.
"""), 4, 2)))

def icon_italic():
    return finish(compose((grid("""
...NNNNN
.....NN.
.....NN.
....NN..
....NN..
...NN...
...NN...
..NN....
..NN....
NNNNN...
"""), 3, 2)))

def icon_strike():
    c = compose((grid("""
.PPPPP.
PP...PP
PP.....
PP.....
.PPPPP.
.....PP
.....PP
PP...PP
PP...PP
.PPPPP.
"""), 4, 2))
    bar = compose((grid("RRRRRRRRRRRR"), 2, 7))
    for y in range(SIZE):
        for x in range(SIZE):
            if bar[y][x] != '.':
                c[y][x] = bar[y][x]
    return finish(c)

def icon_code():
    less = grid("""
...TT
..TT.
.TT..
TT...
.TT..
..TT.
...TT
""")
    slash = grid("""
..TT
..TT
.TT.
.TT.
.TT.
TT..
TT..
""")
    more = [row[::-1] for row in less]
    return finish(compose((less, 0, 4), (slash, 6, 4), (more, 11, 4)))

def list_icon(markers):
    pieces = list(markers)
    for y in (3, 8, 13):
        pieces.append((grid('GGGGGGGG'), 7, y))
    return finish(compose(*pieces))

def icon_bullets():
    return list_icon([(ball('R', 'r'), 1, 1), (ball('N', 'n'), 1, 6),
                      (ball('B', 'b'), 1, 11)])

def icon_numbers():
    return finish(compose((DIGIT[1], 2, 1), (DIGIT[2], 1, 9),
                          (grid('GGGGGGG'), 8, 3), (grid('GGGGGGG'), 8, 11)))

def icon_quote():
    mark = grid("""
..YY
.YY.
YYYY
YYYY
.YY.
""")
    return finish(compose((mark, 2, 5), (mark, 8, 5)))

def icon_link():
    a = ring_pixels('G', 'L', (4.5, 11.5), (6.5, 9.5), 2.4)
    b = ring_pixels('G', 'L', (9.5, 6.5), (11.5, 4.5), 2.4)
    c = blank()
    place(c, [''.join(r) for r in a], 0, 0)
    place(c, [''.join(r) for r in b], 0, 0)
    return finish(outline(c))

def icon_rule():
    c = compose((grid('RRRRRRRRRRRRRR\nRRRRRRRRRRRRRR\nrrrrrrrrrrrrrr'), 1, 7))
    for y in (3, 12):
        for x in range(2, 14):
            c[y][x] = 'G'
    return finish(c)

def icon_table():
    return finish(compose((grid("""
KKKKKKKKKKKKK
KcccKcccKcccK
KBBBKBBBKBBBK
KBBBKBBBKBBBK
KKKKKKKKKKKKK
KWWWKWWWKWWWK
KWWWKWWWKWWWK
KKKKKKKKKKKKK
KWWWKWWWKWWWK
KWWWKWWWKWWWK
KKKKKKKKKKKKK
KWWWKWWWKWWWK
KWWWKWWWKWWWK
KKKKKKKKKKKKK
"""), 1, 1), outlined=False))

ICONS = [
    ('new', icon_new), ('open', icon_open), ('save', icon_save),
    ('heading1', lambda: icon_heading(1)), ('heading2', lambda: icon_heading(2)),
    ('heading3', lambda: icon_heading(3)),
    ('bold', icon_bold), ('italic', icon_italic), ('strikethrough', icon_strike),
    ('code', icon_code),
    ('bullets', icon_bullets), ('numbers', icon_numbers), ('quote', icon_quote),
    ('link', icon_link), ('rule', icon_rule), ('table', icon_table),
]
FIRST_ID = 1001     # resource ids; the app loads the icons by name

# ================================================================ output
def rgba(rows):
    """The icon as rows of (r, g, b, a)."""
    out = []
    for row in rows:
        line = []
        for ch in row:
            if ch == '.':
                line.append((0, 0, 0, 0))
            elif ch == 's':
                line.append((0, 0, 0, SHADOW_ALPHA))
            else:
                line.append(PALETTE[ch] + (255,))
        out.append(line)
    return out

def png(pixels, scale=1):
    h, w = len(pixels) * scale, len(pixels[0]) * scale
    raw = b''
    for row in pixels:
        line = b'\0' + b''.join(bytes(p) * scale for p in row)
        raw += line * scale
    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))

def bgra(pixels):
    """Raw bytes in the order of Haiku's B_RGBA32 color space."""
    return b''.join(bytes((b, g, r, a)) for row in pixels for r, g, b, a in row)

def preview(names):
    import base64
    def img(name, scale):
        return '<img src="%s.png" width="%d" height="%d">' % (name, 16 * scale, 16 * scale)
    bar = ''.join('<span class="b">%s</span>' % img(n, 1) for n in names)
    bar2 = ''.join('<span class="b">%s</span>' % img(n, 2) for n in names)
    cells = ''.join('<div class="c">%s<p>%s</p></div>' % (img(n, 4), n) for n in names)
    return ('<!DOCTYPE html><html><head><meta charset="utf-8"><style>'
            'body{background:#d8d8d8;font:12px sans-serif;margin:16px}'
            'img{image-rendering:pixelated}'
            '.bar{background:#d8d8d8;border:1px solid #888;border-color:#fff #888 #888 #fff;'
            'padding:2px;display:inline-flex;gap:1px;margin-bottom:8px}'
            '.b{padding:3px;line-height:0}'
            '.g{display:flex;flex-wrap:wrap;gap:10px;margin-top:8px}'
            '.c{background:#e0e0e0;border:1px solid #aaa;padding:8px;width:76px;text-align:center}'
            'p{margin:4px 0 0}</style></head><body>'
            '<div class="bar">%s</div><br><div class="bar">%s</div><div class="g">%s</div>'
            '</body></html>' % (bar, bar2, cells))

def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    outdir = os.path.join(root, 'artwork', 'toolbar')
    os.makedirs(outdir, exist_ok=True)
    blocks = []
    for i, (name, draw) in enumerate(ICONS):
        rows = draw()
        assert len(rows) == SIZE and all(len(r) == SIZE for r in rows), name
        pixels = rgba(rows)
        with open(os.path.join(outdir, name + '.png'), 'wb') as f:
            f.write(png(pixels))
        data = bgra(pixels).hex().upper()
        lines = ['\t$"%s"' % data[j:j + 64] for j in range(0, len(data), 64)]
        blocks.append('resource(%d, "toolbar:%s") #\'RAWT\' array {\n%s\n};'
                      % (FIRST_ID + i, name, '\n'.join(lines)))
    with open(os.path.join(outdir, 'preview.html'), 'w') as f:
        f.write(preview([n for n, _ in ICONS]))

    begin = '// Toolbar icons, generated by artwork/make_toolbar_icons.py'
    end = '// End of toolbar icons'
    section = (begin + '\n// 16 x 16 pixels, B_RGBA32 (blue, green, red, alpha)\n\n'
               + '\n\n'.join(blocks) + '\n\n' + end)
    rdef = os.path.join(root, 'BeMarkDown.rdef')
    text = open(rdef).read()
    text = re.sub(r'// Toolbar icons, generated by .*?' + re.escape(end), lambda _: section,
                  text, flags=re.S)
    if begin not in text:
        text = text.rstrip('\n') + '\n\n' + section + '\n'
    open(rdef, 'w').write(text)
    print('%d icons written' % len(ICONS))

if __name__ == '__main__':
    main()
