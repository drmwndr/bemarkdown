#!/usr/bin/env python3
"""
BeMarkDown toolbar icon generator.

Draws the toolbar icons in the style of classic BeOS icons: solid objects
with a little depth, flat strong colors, square corners, dark outlines,
and a hard shadow at the bottom right. Every icon is drawn once here and
written in two formats, so they never drift apart:

  artwork/toolbar/<name>.svg  - to view them or open them in other editors
  artwork/toolbar/<name>.hvif - Haiku Vector Icon Format, loaded by the app

It also rewrites the toolbar icon resources in BeMarkDown.rdef (between the
"Toolbar icons" markers) and writes artwork/toolbar/preview.html, a page that
shows all the icons at toolbar size and enlarged.

Run it from the repository root:  python3 artwork/make_toolbar_icons.py

Icons are drawn on a 64 x 64 grid, (0, 0) is the top left corner.
"""
import math, os, re, struct

# ================================================================ colors
def hexc(s, a=255):
    s = s.lstrip('#')
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16), a)

def lin(p1, p2, *stops):
    """Linear gradient from point p1 to point p2."""
    return ('lin', p1, p2, stops)

def rad(center, radius, *stops):
    """Circular gradient around center."""
    return ('rad', center, radius, stops)

OUTLINE = hexc('#101010')
SHADOW = (0, 0, 0, 70)
DEPTH = (3, -3)          # how far the objects stand out (towards top right)
OUT_W = 3                # outline width; HVIF only stores whole numbers

# ================================================================ shapes
class Icon:
    def __init__(self):
        self.shapes = []

    def fill(self, contours, style):
        """Fill one or more closed contours (holes run the other way)."""
        if contours and isinstance(contours[0][0], (int, float)):
            contours = [contours]
        self.shapes.append(dict(paths=[(rnd(c), True) for c in contours],
                                style=style, stroke=None))

    def stroke(self, lines, style, width, closed=False, round_ends=True):
        """Draw lines with a pen of the given width."""
        if lines and isinstance(lines[0][0], (int, float)):
            lines = [lines]
        self.shapes.append(dict(paths=[(rnd(l), closed) for l in lines],
                                style=style, stroke=(width, round_ends)))

def rnd(pts):
    return [(round(x, 2), round(y, 2)) for x, y in pts]

def move(pts, dx, dy):
    return [(x + dx, y + dy) for x, y in pts]

def arc(cx, cy, r, a0, a1, steps=None, ry=None):
    """Points on a circle; angles in degrees, 0 = right, 90 = down."""
    ry = r if ry is None else ry
    steps = steps or max(3, int(abs(a1 - a0) / 15))
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / steps)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / steps)))
            for i in range(steps + 1)]

def circle(cx, cy, r, steps=24):
    return arc(cx, cy, r, 0, 360, steps)[:-1]

# ================================================================ SVG
def svg_color(c):
    return 'rgb(%d,%d,%d)' % c[:3], c[3] / 255

def to_svg(icon, size=64, prefix='g'):
    defs, body = [], []
    for i, s in enumerate(icon.shapes):
        d = ''
        for pts, closed in s['paths']:
            d += 'M' + ' L'.join('%g,%g' % p for p in pts) + (' Z ' if closed else ' ')
        st = s['style']
        if st[0] in ('lin', 'rad'):
            gid = '%s%d' % (prefix, i)
            stops = ''.join('<stop offset="%g" stop-color="%s" stop-opacity="%g"/>'
                            % (o, *svg_color(c)) for o, c in st[3])
            if st[0] == 'lin':
                defs.append('<linearGradient id="%s" gradientUnits="userSpaceOnUse" '
                            'x1="%g" y1="%g" x2="%g" y2="%g">%s</linearGradient>'
                            % (gid, *st[1], *st[2], stops))
            else:
                defs.append('<radialGradient id="%s" gradientUnits="userSpaceOnUse" '
                            'cx="%g" cy="%g" r="%g">%s</radialGradient>'
                            % (gid, *st[1], st[2], stops))
            paint, opacity = 'url(#%s)' % gid, 1
        else:
            paint, opacity = svg_color(st)
        if s['stroke']:
            w, round_ends = s['stroke']
            join = 'round' if round_ends is True else 'miter'
            cap = {True: 'round', False: 'butt', 'square': 'square'}[round_ends]
            attrs = (' fill="none" stroke="%s" stroke-opacity="%g" stroke-width="%g" '
                     'stroke-linejoin="%s" stroke-linecap="%s"'
                     % (paint, opacity, w, join, cap))
        else:
            attrs = ' fill="%s" fill-opacity="%g"' % (paint, opacity)
        body.append('<path d="%s"%s/>' % (d.strip(), attrs))
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" '
            'viewBox="0 0 64 64"><defs>%s</defs>%s</svg>'
            % (size, size, ''.join(defs), ''.join(body)))

# ================================================================ HVIF
def coord(v):
    if v == int(v) and -32 <= v <= 95:
        return bytes([int(v) + 32])
    n = int(round((v + 128.0) * 102.0))
    assert 0 <= n < 0x8000, v
    return bytes([0x80 | (n >> 8), n & 0xff])

def float24(v):
    if abs(v) < 1e-6:
        return b'\0\0\0'
    bits = struct.unpack('>I', struct.pack('>f', v))[0]
    sign = bits >> 31
    exp = ((bits >> 23) & 0xff) - 127
    mant = bits & 0x7fffff
    assert -32 <= exp < 32, v
    val = (sign << 23) | ((exp + 32) << 17) | (mant >> 6)
    return bytes([(val >> 16) & 0xff, (val >> 8) & 0xff, val & 0xff])

def linear_matrix(p1, p2):
    # HVIF gradients run from x=-64 to x=64; map that onto p1->p2.
    dx, dy = p2[0] - p1[0], p2[1] - p1[1]
    s = math.hypot(dx, dy) / 128.0
    a = math.atan2(dy, dx)
    c, sn = math.cos(a) * s, math.sin(a) * s
    return (c, sn, -sn, c, (p1[0] + p2[0]) / 2, (p1[1] + p2[1]) / 2)

def radial_matrix(center, radius):
    s = radius / 64.0
    return (s, 0, 0, s, center[0], center[1])

def to_hvif(icon):
    styles, style_idx = [], {}
    paths, path_idx = [], {}
    shapes = []

    def style(st):
        key = repr(st)
        if key in style_idx:
            return style_idx[key]
        if st[0] in ('lin', 'rad'):
            kind = 0 if st[0] == 'lin' else 1
            matrix = (linear_matrix(st[1], st[2]) if kind == 0
                      else radial_matrix(st[1], st[2]))
            b = bytes([2, kind, 0x02, len(st[3])])
            for v in matrix:
                b += float24(v)
            for o, c in st[3]:
                b += bytes([int(round(o * 255))]) + bytes(c)
        elif st[3] == 255:
            b = bytes([3]) + bytes(st[:3])
        else:
            b = bytes([1]) + bytes(st)
        style_idx[key] = len(styles)
        styles.append(b)
        return style_idx[key]

    def path(pts, closed):
        key = (tuple(pts), closed)
        if key not in path_idx:
            path_idx[key] = len(paths)
            flags = 0x08 | (0x02 if closed else 0)     # lines only
            b = bytes([flags, len(pts)])
            for x, y in pts:
                b += coord(x) + coord(y)
            paths.append(b)
        return path_idx[key]

    for s in icon.shapes:
        si = style(s['style'])
        ps = [path(p, c) for p, c in s['paths']]
        b = bytes([10, si, len(ps)]) + bytes(ps)
        if s['stroke']:
            w, round_ends = s['stroke']
            assert w == int(w), 'HVIF stroke widths must be whole numbers'
            # agg line join: 0 miter, 2 round; line cap: 0 butt, 2 round
            options = {True: 0x22, False: 0x00, 'square': 0x10}[round_ends]
            b += bytes([0x10, 1, 23, int(w) + 128, options, 4])
        else:
            b += bytes([0])
        shapes.append(b)

    assert len(styles) < 256 and len(paths) < 256 and len(shapes) < 256
    out = b'ncif'
    out += bytes([len(styles)]) + b''.join(styles)
    out += bytes([len(paths)]) + b''.join(paths)
    out += bytes([len(shapes)]) + b''.join(shapes)
    return out

# ================================================================ helpers
def shade(c, f):
    """Lighter (f > 1) or darker (f < 1) version of a color."""
    if f >= 1:
        return tuple(int(v + (255 - v) * (f - 1)) for v in c[:3]) + (c[3],)
    return tuple(int(v * f) for v in c[:3]) + (c[3],)

def front_grad(top, bottom, y0=8, y1=56):
    """Light at the top left, darker at the bottom right."""
    return lin((20, y0), (44, y1), (0, top), (1, bottom))

def solid(ic, poly, front, side, depth=DEPTH, shadow=True, out_w=OUT_W,
          outline=OUTLINE):
    """A flat convex object (sheet, disk, panel) with some thickness."""
    dx, dy = depth
    if shadow:
        ic.fill(move(poly, 3, 3), SHADOW)
    # sides that face up or right are visible
    n = len(poly)
    area = sum(poly[i][0] * poly[(i + 1) % n][1] - poly[(i + 1) % n][0] * poly[i][1]
               for i in range(n))
    for i in range(n):
        p, q = poly[i], poly[(i + 1) % n]
        ex, ey = q[0] - p[0], q[1] - p[1]
        nx, ny = (ey, -ex) if area > 0 else (-ey, ex)
        if nx * dx + ny * dy <= 0:
            continue
        L = math.hypot(nx, ny) or 1
        col = shade(side, 1.25) if -ny / L > nx / L else side
        quad = [p, q, (q[0] + dx, q[1] + dy), (p[0] + dx, p[1] + dy)]
        ic.fill(quad, col)
        ic.stroke(quad, outline, 2, closed=True)
    ic.fill(poly, front)
    ic.stroke(poly, outline, out_w, closed=True)

def raised(ic, lines, width, front, side, depth=DEPTH, steps=4, shadow=True,
           ends='square'):
    """Thick pen lines (letters, bars, rings) standing out of the page."""
    dx, dy = depth
    if shadow:
        ic.stroke([move(l, 3, 3) for l in lines], SHADOW, width + 2, round_ends=ends)
    # dark silhouette of the whole body, then its colored side, then the face
    for k in range(steps, -1, -1):
        ic.stroke([move(l, dx * k / steps, dy * k / steps) for l in lines],
                  OUTLINE, width + 2 * OUT_W - 2, round_ends=ends)
    for k in range(steps, 0, -1):
        ic.stroke([move(l, dx * k / steps, dy * k / steps) for l in lines],
                  side, width, round_ends=ends)
    ic.stroke(lines, OUTLINE, width + 2, round_ends=ends)
    ic.stroke(lines, front, width, round_ends=ends)

def ball(ic, cx, cy, r, color):
    """A shiny ball, lit from the top left."""
    ic.fill(circle(cx + 2.5, cy + 2.5, r), SHADOW)
    ic.fill(circle(cx, cy, r), rad((cx - r * 0.35, cy - r * 0.4), r * 1.6,
                                   (0, shade(color, 1.5)), (0.3, color),
                                   (1, shade(color, 0.6))))
    ic.stroke(circle(cx, cy, r), OUTLINE, 2, closed=True)

def star(ic, cx, cy, r):
    """A yellow sparkle, the BeOS sign for something new."""
    pts = []
    for i in range(8):
        a = math.radians(i * 45 - 90)
        rr = r if i % 2 == 0 else r * 0.38
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    ic.fill(pts, rad((cx - 2, cy - 2), r, (0, hexc('#ffffd0')), (0.5, hexc('#ffe030')),
                     (1, hexc('#ff9a00'))))
    ic.stroke(pts, hexc('#9a5a00'), 2, closed=True)

# ================================================================ palette
RED = (hexc('#ff8a6a'), hexc('#e82010'), hexc('#8a1206'))
BLUE = (hexc('#8ab4ff'), hexc('#3060e8'), hexc('#102a80'))
GREEN = (hexc('#9af07a'), hexc('#20b030'), hexc('#0e5a14'))
TEAL = (hexc('#80f0e0'), hexc('#0e8a90'), hexc('#06505a'))
PURPLE = (hexc('#d8a0ff'), hexc('#7a28c8'), hexc('#481478'))
ORANGE = (hexc('#ffe080'), hexc('#ffcb00'), hexc('#b07800'))
STEEL = (hexc('#f0f4ff'), hexc('#a8b4c8'), hexc('#4a5670'))
GRAY = (hexc('#e8e8e8'), hexc('#b0b0b0'), hexc('#606060'))

def colored(pal):
    """Flat face color and a darker side, like the old BeOS icons."""
    light, mid, dark = pal
    return mid, dark

# ================================================================ icons
# New, Open and Save are outlined in a dark shade of their own color, not
# black, and thinner: a black outline around a big light object stands out
# more than the object itself.
PAPER_LINE = hexc('#5a6478')
FOLDER_LINE = hexc('#7a5200')
DISK_LINE = hexc('#22306a')

def icon_new():
    ic = Icon()
    page = [(12, 8), (38, 8), (50, 20), (50, 58), (12, 58)]
    solid(ic, page, front_grad(hexc('#ffffff'), hexc('#c8d4e8')), hexc('#a8b2c8'),
          depth=(2, -2), out_w=2, outline=PAPER_LINE)
    ear = [(38, 8), (38, 20), (50, 20)]
    ic.fill(ear, lin((38, 20), (44, 14), (0, hexc('#b4c0d8')), (1, hexc('#eef2fa'))))
    ic.stroke(ear, PAPER_LINE, 2, closed=True)
    for y in (28, 35, 42):
        ic.stroke([(18, y), (42, y)], hexc('#9ab4e8'), 2, round_ends='square')
    star(ic, 46, 48, 14)
    return ic

def icon_open():
    ic = Icon()
    back = [(6, 14), (22, 14), (26, 20), (54, 20), (54, 56), (6, 56)]
    ic.fill(move(back, 3, 3), SHADOW)
    ic.fill(back, front_grad(hexc('#f0c050'), hexc('#c08418')))
    ic.stroke(back, FOLDER_LINE, 2, closed=True)
    sheet = [(14, 6), (40, 6), (48, 14), (48, 40), (14, 40)]
    ic.fill(sheet, front_grad(hexc('#ffffff'), hexc('#d8e0ee')))
    ic.stroke(sheet, PAPER_LINE, 2, closed=True)
    for y in (16, 23):
        ic.stroke([(20, y), (40, y)], hexc('#9ab4e8'), 2, round_ends='square')
    flap = [(12, 30), (62, 30), (54, 56), (6, 56)]
    ic.fill(flap, lin((20, 30), (40, 58), (0, hexc('#fff4b0')), (1, hexc('#f4c040'))))
    ic.stroke(flap, FOLDER_LINE, 2, closed=True)
    ic.stroke([(15, 33), (57, 33)], hexc('#fffbe8'), 2)
    return ic

def icon_save():
    ic = Icon()
    body = [(10, 10), (48, 10), (54, 16), (54, 56), (10, 56)]
    solid(ic, body, front_grad(hexc('#6a8cf0'), hexc('#1a2e90')), hexc('#101c60'),
          depth=(1, -1), shadow=False, out_w=2, outline=DISK_LINE)
    shutter = [(19, 10), (43, 10), (43, 26), (19, 26)]
    ic.fill(shutter, lin((19, 10), (43, 26), (0, hexc('#ffffff')), (0.5, hexc('#d8dce6')),
                         (1, hexc('#a0a8bc'))))
    ic.stroke(shutter, hexc('#5a6480'), 2, closed=True)
    slot = [(35, 13), (40, 13), (40, 23), (35, 23)]
    ic.fill(slot, hexc('#5a6480'))
    label = [(16, 34), (48, 34), (48, 56), (16, 56)]
    ic.fill(label, front_grad(hexc('#ffffff'), hexc('#e4e4e4'), 34, 56))
    ic.stroke(label, hexc('#5a6480'), 2, closed=True)
    for y in (42, 49):
        ic.stroke([(22, y), (42, y)], hexc('#e86040'), 2, round_ends='square')
    return ic

H_GLYPH = [[(10, 12), (10, 50)], [(30, 12), (30, 50)], [(10, 31), (30, 31)]]
DIGITS = {
    1: [[(42, 30), (48, 25), (48, 52)]],
    2: [arc(48, 32, 6.5, 195, 375) + [(41, 52), (56, 52)]],
    3: [arc(48, 32, 6, 200, 450) + arc(48, 44.5, 7, 270, 520)],
}

def icon_heading(level):
    ic = Icon()
    f, s = colored(RED)
    raised(ic, H_GLYPH, 8, f, s)
    f, s = colored(BLUE)
    raised(ic, DIGITS[level], 5, f, s)
    return ic

def icon_bold():
    ic = Icon()
    b = ([(18, 54), (18, 10), (32, 10)] + arc(32, 20.5, 10.5, 270, 450)[1:]
         + [(18, 31), (34, 31)] + arc(34, 42.5, 11.5, 270, 450)[1:] + [(18, 54)])
    f, s = colored(BLUE)
    raised(ic, [b], 9, f, s)
    return ic

def icon_italic():
    ic = Icon()
    f, s = colored(GREEN)
    raised(ic, [[(38, 10), (27, 54)], [(28, 10), (48, 10)], [(17, 54), (37, 54)]], 7, f, s)
    return ic

def icon_strike():
    ic = Icon()
    s_glyph = arc(32, 21, 11, 335, 90, 14) + arc(32, 43, 11, 270, 515, 14)
    f, s = colored(PURPLE)
    raised(ic, [s_glyph], 7, f, s)
    f, s = colored(RED)
    raised(ic, [[(8, 32), (56, 32)]], 5, f, s, shadow=False)
    return ic

def icon_code():
    ic = Icon()
    f, s = colored(TEAL)
    raised(ic, [[(22, 18), (8, 33), (22, 48)], [(42, 18), (56, 33), (42, 48)],
                [(36, 12), (28, 54)]], 6, f, s)
    return ic

def list_lines(ic, rows):
    f, s = colored(GRAY)
    raised(ic, [[(30, y), (56, y)] for y in rows], 5, f, s, steps=2)

def icon_bullets():
    ic = Icon()
    rows = (14, 32, 50)
    list_lines(ic, rows)
    for y, pal in zip(rows, (RED, GREEN, BLUE)):
        ball(ic, 13, y, 7, pal[1])
    return ic

def icon_numbers():
    ic = Icon()
    rows = (20, 46)
    list_lines(ic, rows)
    f, s = colored(BLUE)
    raised(ic, [move(l, -36, -18) for l in DIGITS[1]], 5, f, s)
    raised(ic, [move(l, -35, 8) for l in DIGITS[2]], 5, f, s)
    return ic

def indent_icon(right):
    ic = Icon()
    f, s = colored(GRAY)
    raised(ic, [[(8, 10), (56, 10)], [(30, 24), (56, 24)], [(30, 38), (56, 38)],
                [(8, 52), (56, 52)]], 5, f, s, steps=2)
    arrow = [(4, 26), (12, 26), (12, 19), (24, 31), (12, 43), (12, 36), (4, 36)]
    if not right:
        arrow = [(28 - x, y) for x, y in arrow][::-1]
    solid(ic, arrow, hexc('#20b030'), hexc('#0e5a14'))
    return ic

def icon_indent():
    return indent_icon(True)

def icon_outdent():
    return indent_icon(False)

def icon_quote():
    ic = Icon()
    f, s = colored(ORANGE)
    marks = []
    for x in (18, 42):
        marks.append([(x, 38), (x, 38)])
        marks.append([(x - 2, 36), (x - 1, 26), (x + 6, 16)])
    # the tail first, then the round part (a very short, very thick line)
    raised(ic, [m for m in marks if m[0] != m[1]], 7, f, s)
    raised(ic, [m for m in marks if m[0] == m[1]], 16, f, s, shadow=False, ends=True)
    return ic

def ring(cx, cy, angle):
    """A chain link: a long rounded ring, turned by angle degrees."""
    pts = arc(10, 0, 9, -90, 90, 8, ry=7) + arc(-10, 0, 9, 90, 270, 8, ry=7)
    a = math.radians(angle)
    pts = [(cx + x * math.cos(a) - y * math.sin(a), cy + x * math.sin(a) + y * math.cos(a))
           for x, y in pts]
    return pts + [pts[0]]

def icon_link():
    ic = Icon()
    f, s = colored(STEEL)
    raised(ic, [ring(21, 42, -45)], 6, f, s, ends=True)
    raised(ic, [ring(42, 21, -45)], 6, f, s, ends=True)
    return ic

def icon_rule():
    ic = Icon()
    for y in (12, 20, 46, 54):
        ic.stroke([(10, y), (54, y)], hexc('#8a8a8a'), 3)
    f, s = colored(RED)
    raised(ic, [[(8, 33), (56, 33)]], 8, f, s)
    return ic

def icon_table():
    ic = Icon()
    grid = [(8, 10), (54, 10), (54, 56), (8, 56)]
    solid(ic, grid, front_grad(hexc('#ffffff'), hexc('#d4dce8')), hexc('#7a8aa8'))
    header = [(8, 10), (54, 10), (54, 23), (8, 23)]
    ic.fill(header, front_grad(hexc('#8ab4ff'), hexc('#1f48c8'), 10, 23))
    for y in (23, 34, 45):
        ic.stroke([(8, y), (54, y)], OUTLINE, 2)
    for x in (23.5, 38.5):
        ic.stroke([(x, 10), (x, 56)], OUTLINE, 2)
    ic.stroke(grid, OUTLINE, OUT_W, closed=True)
    return ic

# name used in the resources -> drawing
ICONS = [
    ('new', icon_new), ('open', icon_open), ('save', icon_save),
    ('heading1', lambda: icon_heading(1)), ('heading2', lambda: icon_heading(2)),
    ('heading3', lambda: icon_heading(3)),
    ('bold', icon_bold), ('italic', icon_italic), ('strikethrough', icon_strike),
    ('code', icon_code),
    ('bullets', icon_bullets), ('numbers', icon_numbers), ('quote', icon_quote),
    ('indent', icon_indent), ('outdent', icon_outdent),
    ('link', icon_link), ('rule', icon_rule), ('table', icon_table),
]
FIRST_ID = 1001     # resource ids; the app loads the icons by name

# ================================================================ main
def preview(svgs):
    cells = ''.join(
        '<div class="c"><div>%s</div><div class="big">%s</div><p>%s</p></div>'
        % (s.replace('width="64" height="64"', 'width="24" height="24"'),
           s.replace('width="64" height="64"', 'width="64" height="64"'), n)
        for n, s in svgs)
    bar = ''.join('<span class="b">%s</span>'
                  % s.replace('width="64" height="64"', 'width="24" height="24"')
                  for n, s in svgs)
    return ('<!DOCTYPE html><html><head><meta charset="utf-8"><style>'
            'body{background:#d8d8d8;font:12px sans-serif;margin:16px}'
            '.bar{background:#e0e0e0;border:1px solid #999;padding:3px;display:inline-flex;gap:2px}'
            '.b{padding:3px;display:inline-block;line-height:0}'
            '.g{display:flex;flex-wrap:wrap;gap:12px;margin-top:16px}'
            '.c{background:#e8e8e8;border:1px solid #aaa;padding:8px;width:84px;text-align:center}'
            '.big{margin-top:6px}p{margin:4px 0 0}</style></head><body>'
            '<div class="bar">%s</div><div class="g">%s</div></body></html>' % (bar, cells))

def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    outdir = os.path.join(root, 'artwork', 'toolbar')
    os.makedirs(outdir, exist_ok=True)
    blocks, svgs = [], []
    for i, (name, draw) in enumerate(ICONS):
        ic = draw()
        svg = to_svg(ic, prefix=name + '-')
        svgs.append((name, svg))
        with open(os.path.join(outdir, name + '.svg'), 'w') as f:
            f.write(svg + '\n')
        data = to_hvif(ic)
        with open(os.path.join(outdir, name + '.hvif'), 'wb') as f:
            f.write(data)
        hexdata = data.hex().upper()
        lines = ['\t$"%s"' % hexdata[j:j + 64] for j in range(0, len(hexdata), 64)]
        blocks.append('resource(%d, "toolbar:%s") #\'VICN\' array {\n%s\n};'
                      % (FIRST_ID + i, name, '\n'.join(lines)))
        print('%-14s %5d bytes of HVIF' % (name, len(data)))
    with open(os.path.join(outdir, 'preview.html'), 'w') as f:
        f.write(preview(svgs))

    begin = '// Toolbar icons, generated by artwork/make_toolbar_icons.py'
    end = '// End of toolbar icons'
    section = begin + '\n\n' + '\n\n'.join(blocks) + '\n\n' + end
    rdef = os.path.join(root, 'BeMarkDown.rdef')
    text = open(rdef).read()
    if begin in text:
        text = re.sub(re.escape(begin) + '.*?' + re.escape(end), lambda _: section,
                      text, flags=re.S)
    else:
        text = text.rstrip('\n') + '\n\n' + section + '\n'
    open(rdef, 'w').write(text)

if __name__ == '__main__':
    main()
