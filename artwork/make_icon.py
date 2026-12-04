#!/usr/bin/env python3
"""
BeMarkDown icon generator.

Draws the application icon (a yellow note pad with a red "#" standing on it,
in the isometric, black-outlined style of BeOS icons) and writes it in two
formats from the same drawing, so they never drift apart:

  artwork/BeMarkDown.svg   - to view it or open it in other editors
  artwork/BeMarkDown.hvif  - Haiku Vector Icon Format, used by Tracker/Deskbar

It also rewrites the vector_icon resource at the end of BeMarkDown.rdef.
Run it from the repository root:  python3 artwork/make_icon.py
"""
import math, struct

def hexc(s, a=255):
    s = s.lstrip('#')
    return (int(s[0:2],16), int(s[2:4],16), int(s[4:6],16), a)

class Icon:
    def __init__(self):
        self.shapes = []
    def add(self, pts, fill=None, stroke=None, width=1):
        self.shapes.append(dict(pts=[(round(x,2),round(y,2)) for x,y in pts],
                                fill=fill, stroke=stroke, width=width))

def lin(p1, p2, *stops):
    return ('lin', p1, p2, stops)

# ---------------------------------------------------------------- SVG
def svg_color(c):
    return 'rgb(%d,%d,%d)' % c[:3], c[3]/255

def to_svg(icon, size=64):
    defs, body = [], []
    for i, s in enumerate(icon.shapes):
        d = 'M' + ' L'.join('%g,%g' % p for p in s['pts']) + ' Z'
        attrs = ''
        f = s['fill']
        if f is None:
            attrs += ' fill="none"'
        elif f[0] == 'lin':
            gid = 'g%d' % i
            stops = ''.join('<stop offset="%g" stop-color="%s" stop-opacity="%g"/>' %
                            (o, *svg_color(c)) for o, c in f[3])
            defs.append('<linearGradient id="%s" gradientUnits="userSpaceOnUse" '
                        'x1="%g" y1="%g" x2="%g" y2="%g">%s</linearGradient>' %
                        (gid, *f[1], *f[2], stops))
            attrs += ' fill="url(#%s)"' % gid
        else:
            col, op = svg_color(f)
            attrs += ' fill="%s" fill-opacity="%g"' % (col, op)
        if s['stroke']:
            col, op = svg_color(s['stroke'])
            attrs += (' stroke="%s" stroke-opacity="%g" stroke-width="%g" '
                      'stroke-linejoin="round"' % (col, op, s['width']))
        body.append('<path d="%s"%s/>' % (d, attrs))
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" '
            'viewBox="0 0 64 64"><defs>%s</defs>%s</svg>' %
            (size, size, ''.join(defs), ''.join(body)))

# ---------------------------------------------------------------- HVIF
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

def gradient_matrix(p1, p2):
    # HVIF linear gradients run from x=-64 to x=64; map that onto p1->p2.
    dx, dy = p2[0]-p1[0], p2[1]-p1[1]
    length = math.hypot(dx, dy)
    a = math.atan2(dy, dx)
    s = length / 128.0
    c, sn = math.cos(a)*s, math.sin(a)*s
    mx, my = (p1[0]+p2[0])/2, (p1[1]+p2[1])/2
    return (c, sn, -sn, c, mx, my)

def to_hvif(icon):
    styles, style_idx = [], {}
    paths, path_idx = [], {}
    shapes = []

    def style(key, data):
        if key not in style_idx:
            style_idx[key] = len(styles)
            styles.append(data)
        return style_idx[key]

    def path(pts):
        key = tuple(pts)
        if key not in path_idx:
            path_idx[key] = len(paths)
            b = bytes([0x02 | 0x08, len(pts)])  # closed, lines only
            for x, y in pts:
                b += coord(x) + coord(y)
            paths.append(b)
        return path_idx[key]

    def solid(c):
        if c[3] == 255:
            return style(('s', c), bytes([3]) + bytes(c[:3]))
        return style(('s', c), bytes([1]) + bytes(c))

    for s in icon.shapes:
        p = path(s['pts'])
        f = s['fill']
        if f is not None:
            if f[0] == 'lin':
                stops = f[3]
                b = bytes([2, 0, 0x02, len(stops)])
                for v in gradient_matrix(f[1], f[2]):
                    b += float24(v)
                for o, c in stops:
                    b += bytes([int(round(o*255))]) + bytes(c)
                si = style(('g', f[1], f[2], tuple(stops)), b)
            else:
                si = solid(f)
            shapes.append(bytes([10, si, 1, p, 0]))
        if s['stroke']:
            si = solid(s['stroke'])
            w = int(round(s['width'] + 128))
            # stroke transformer: width, round join (1) | round cap (1<<4), miter 4
            shapes.append(bytes([10, si, 1, p, 0x10, 1, 23, w, 0x11, 4]))

    out = b'ncif'
    assert len(styles) < 256 and len(paths) < 256 and len(shapes) < 256
    out += bytes([len(styles)]) + b''.join(styles)
    out += bytes([len(paths)]) + b''.join(paths)
    out += bytes([len(shapes)]) + b''.join(shapes)
    return out

OUT = hexc('#141414')          # outline color
SHADOW = (0, 0, 0, 80)         # drop shadow

# ---------------------------------------------------------------- drawing
def make_proj(o, k=0.86, zk=1.0):
    def P(x, y, z=0):
        return (o[0] + k*x + k*y, o[1] - 0.5*k*x + 0.5*k*y - zk*z)
    return P

def area(poly):
    return sum(poly[i][0]*poly[(i+1) % len(poly)][1] - poly[(i+1) % len(poly)][0]*poly[i][1]
               for i in range(len(poly))) / 2

def extrude(ic, P, poly, z0, h, top_fill, left_col, front_col, width=1, out=OUT):
    """Draw a prism standing on the plane z=z0, seen BeOS-style from front-left."""
    ccw = area(poly) > 0      # in plane coords (y down) positive = clockwise on screen
    sides = []
    n = len(poly)
    for i in range(n):
        p, q = poly[i], poly[(i+1) % n]
        ex, ey = q[0]-p[0], q[1]-p[1]
        # outward normal
        nx, ny = (ey, -ex) if ccw else (-ey, ex)
        L = math.hypot(nx, ny) or 1
        nx, ny = nx/L, ny/L
        vis = ny - nx
        if vis <= 0.05:
            continue
        depth = ((p[1]+q[1]) - (p[0]+q[0])) / 2
        shade = front_col if ny > -nx else left_col
        sides.append((depth, [P(*p, z0), P(*q, z0), P(*q, z0+h), P(*p, z0+h)], shade))
    for _, quad, col in sorted(sides, key=lambda s: s[0]):
        ic.add(quad, fill=col, stroke=out, width=width)
    ic.add([P(x, y, z0+h) for x, y in poly], fill=top_fill, stroke=out, width=width)

M_GLYPH = [(0,18),(0,0),(5,0),(9,6.5),(13,0),(18,0),(18,18),(13,18),
           (13,8.5),(9,14),(5,8.5),(5,18)]
ARROW = [(3.5,0),(7.5,0),(7.5,9),(11,9),(5.5,18),(0,9),(3.5,9)]

def slab(ic, P, W, H, T, ear, top_fill, left_col, front_col, ear_fill, lines=()):
    foot = [(0,0),(W-ear,0),(W,ear),(W,H),(0,H)]
    ic.add([(x+2.5, y+3) for x, y in [P(*p, 0) for p in foot]], fill=SHADOW)
    extrude(ic, P, foot, 0, T, top_fill, left_col, front_col)
    for (x0, x1, y, col) in lines:
        ic.add([P(x0,y,T), P(x1,y,T), P(x1,y+1.6,T), P(x0,y+1.6,T)], fill=col)
    ic.add([P(W-ear,0,T), P(W-ear,ear,T), P(W,ear,T)], fill=ear_fill, stroke=OUT, width=1)

def upright(ic, P, glyph, x0, yp, zb, s, depth, front, top_col, left_col, gh=18, out=OUT):
    pts = [(x0 + gx*s, zb + (gh - gy)*s) for gx, gy in glyph]   # (X, Z)
    a = area(pts)
    sides = []
    n = len(pts)
    for i in range(n):
        p, q = pts[i], pts[(i+1) % n]
        ex, ez = q[0]-p[0], q[1]-p[1]
        nx, nz = (ez, -ex) if a > 0 else (-ez, ex)
        L = math.hypot(nx, nz) or 1
        nx, nz = nx/L, nz/L
        if nz - nx <= 0.05:
            continue
        col = top_col if nz > abs(nx) else left_col
        key = (p[1]+q[1]) - (p[0]+q[0])
        sides.append((key, [P(p[0], yp, p[1]), P(q[0], yp, q[1]),
                            P(q[0], yp+depth, q[1]), P(p[0], yp+depth, p[1])], col))
    for _, quad, col in sorted(sides, key=lambda t: t[0]):
        ic.add(quad, fill=col, stroke=out, width=1)
    ic.add([P(X, yp+depth, Z) for X, Z in pts], fill=front, stroke=out, width=1)

def variant_h():
    """Yellow note pad with a red '#' standing on it."""
    ic = Icon(); P = make_proj((3, 44))
    T = 4
    yel = lin(P(0,0,T), P(36,36,T), (0, hexc('#fff6a8')), (1, hexc('#ffd21a')))
    slab(ic, P, 36, 36, T, 8, yel, hexc('#ffe066'), hexc('#c99400'),
         lin(P(28,8,T), P(32,4,T), (0, hexc('#d9a800')), (1, hexc('#fff3a0'))),
         lines=[(3, 33, y, hexc('#6a8fd8')) for y in (25, 28.5, 32)])
    front = lin(P(8,20,T+22), P(28,20,T), (0, hexc('#ff8a6a')), (1, hexc('#d8260f')))
    HASH = [(5,0),(8,0),(7.2,5),(11.2,5),(12,0),(15,0),(14.2,5),(18,5),(18,8),(13.7,8),
            (13.1,12),(17,12),(17,15),(12.6,15),(11.8,20),(8.8,20),(9.6,15),(5.6,15),
            (4.8,20),(1.8,20),(2.6,15),(-1,15),(-1,12),(3.1,12),(3.7,8),(0,8),(0,5),(4.2,5)]
    # the hole in the middle of the '#' is painted on its front face
    upright(ic, P, HASH, 9, 14, T, 1.1, 5, front, hexc('#ffb09a'), hexc('#a8180a'), gh=20)
    hole = [(6.7,8),(10.7,8),(10.1,12),(6.1,12)]
    ic.add([P(9 + gx*1.1, 19, T + (20-gy)*1.1) for gx, gy in hole], fill=hexc('#7a1205'))
    return ic

def draw_icon():
    return variant_h()

# ---------------------------------------------------------------- main
import os, re

def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ic = draw_icon()
    with open(os.path.join(root, 'artwork', 'BeMarkDown.svg'), 'w') as f:
        f.write(to_svg(ic) + '\n')
    data = to_hvif(ic)
    with open(os.path.join(root, 'artwork', 'BeMarkDown.hvif'), 'wb') as f:
        f.write(data)

    hexdata = data.hex().upper()
    lines = ['\t$"%s"' % hexdata[i:i+64] for i in range(0, len(hexdata), 64)]
    block = 'resource vector_icon {\n' + '\n'.join(lines) + '\n};'
    rdef = os.path.join(root, 'BeMarkDown.rdef')
    text = open(rdef).read()
    if 'resource vector_icon {' in text:
        text = re.sub(r'resource vector_icon \{.*?\n\};', lambda _: block, text,
                      flags=re.S)
    else:
        text = (text.rstrip('\n') + '\n\n// Application icon, generated by '
                'artwork/make_icon.py\n' + block + '\n')
    open(rdef, 'w').write(text)
    print('icon: %d bytes of HVIF' % len(data))

if __name__ == '__main__':
    main()
