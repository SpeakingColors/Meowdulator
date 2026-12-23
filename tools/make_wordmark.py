#!/usr/bin/env python3
# Draws the Meowdulator wordmark from its own letter shapes and writes ui/Wordmark.h and docs/wordmark.svg. Needs shapely.
import math
from shapely.geometry import LineString, Polygon, box, Point
from shapely.ops import unary_union
from shapely import affinity
T = 15.; H = 100.; h = T / 2
def ln(p, w=T, cap=2, join=1): return LineString(p).buffer(w / 2, cap_style=cap, join_style=join, quad_segs=6)
def arc(cx, cy, rx, ry, a, b, n=22): return [(cx + rx * math.sin(math.radians(a + (b - a) * i / n)), cy - ry * math.cos(math.radians(a + (b - a) * i / n))) for i in range(n + 1)]
def rr(x0, y0, x1, y1, r): return box(x0 + r, y0 + r, x1 - r, y1 - r).buffer(r, quad_segs=10)
def slit(cx, cy, w, l): return Polygon([(cx + w * math.sin(math.pi * i / 14), cy - l + 2 * l * i / 14) for i in range(15)] + [(cx - w * math.sin(math.pi * i / 14), cy + l - 2 * l * i / 14) for i in range(1, 14)])
def ring(w, r): return rr(0, 0, w, H, r).difference(rr(T, T, w - T, H - T, max(2, r - T)))
def M():
    w = 66; return Polygon([(0, 100), (0, -7), (w / 2, 34), (w, -7), (w, 100), (w - T, 100), (w - T, 27), (w / 2, 54), (T, 27), (T, 100)]), w
def E(): return unary_union([rr(0, 0, 36, H, 12).intersection(box(0, 0, 24, H)), box(20, 0, 41, T), box(10, 50 - h, 37, 50 + h), box(20, H - T, 41, H)]).difference(box(T, T, 60, 50 - h)).difference(box(T, 50 + h, 60, H - T)), 41
def O(): return unary_union([ring(48, 21), slit(24, 50, 5.2, 27)]), 48
def W(): 
    w = 72; o = unary_union([rr(0, -40, 43.5, H, 20), rr(28.5, -40, w, H, 20)]); i = unary_union([rr(T, -60, 28.5, H - T, 6.7), rr(43.5, -60, w - T, H - T, 6.7)]); return o.difference(i).intersection(box(0, 0, w, H)).difference(box(28.5, 0, 43.5, 22)), w
def D(): return unary_union([rr(-30, 0, 46, H, 22).intersection(box(0, 0, 60, H))]).difference(rr(T, T, 46 - T, H - T, 8)), 46
def U(): return rr(0, -40, 46, H, 21).difference(rr(T, -60, 46 - T, H - T, 7)).intersection(box(0, 0, 46, H)), 46
def L(): return rr(0, -40, 80, H, 12).difference(box(T, -60, 90, H - T)).intersection(box(0, 0, 38, H)), 38
def A(): return unary_union([rr(0, 0, 47, 150, 21).difference(rr(T, T, 47 - T, 170, 7)).intersection(box(0, 0, 47, H)), box(6, 58, 41, 58 + T)]), 47
def Tt(): return unary_union([box(0, 0, 44, T), box(22 - h, 0, 22 + h, H)]), 44
def R(): return unary_union([box(0, 0, T, H), rr(-30, 0, 46, 62, 20).intersection(box(0, 0, 60, H)).difference(rr(T, T, 46 - T, 62 - T, 6)), Polygon([(18, 55), (34, 55), (48, 100), (31.5, 100)])]), 48
x = 0; parts = []; GAP = 7
for ch in (M, E, O, W, D, U, L, A, Tt, O, R):
    g, w = ch(); gap = GAP - (3 if ch in (Tt,) else 0); parts.append((affinity.translate(g, x, 0), x, w)); x += w + gap
WID = x - GAP
ph = lambda X: 2 * math.pi * (X / 110 + 3.2 * max(0., X / WID) ** 2.4)          # the wave speeds up from left to right: frequency modulation
wav = lambda X, o=0: 63 + o + 7.5 * math.sin(ph(X))
def band(o, w): return LineString([(X, wav(X, o)) for X in [-20 + i * 1.5 for i in range(int((WID + 40) / 1.5))]]).buffer(w / 2, cap_style=2, quad_segs=2)
def under(o): return Polygon([(X, wav(X, o)) for X in [-20 + i * 1.5 for i in range(int((WID + 40) / 1.5))]] + [(WID + 30, 200), (-20, 200)])
top, low = [], []
cut = unary_union([band(0, 4.5), band(14, 3.6), band(27, 3.6)])
def polys(g): return [p for p in (g.geoms if hasattr(g, 'geoms') else [g]) if p.geom_type == 'Polygon' and p.area > 3]
def key(p):   # one closed line per shape: a hole is joined to the outside by a seam without width
    ext = list(p.exterior.coords)[:-1]
    for hole in p.interiors:
        ho = list(hole.coords)[:-1]; a, b = min(((i, j) for i in range(len(ext)) for j in range(len(ho))), key=lambda q: (ext[q[0]][0] - ho[q[1]][0]) ** 2 + (ext[q[0]][1] - ho[q[1]][1]) ** 2); area = Polygon(ho).exterior.is_ccw == Polygon(ext).exterior.is_ccw
        if area: ho = ho[::-1]; b = len(ho) - 1 - b
        ext = ext[:a + 1] + ho[b:] + ho[:b + 1] + ext[a:]
    return ext
shapes = []
for k, (g, X, w) in enumerate(parts):
    for s, a in ((0, g.difference(under(0)).difference(cut)), (1, g.intersection(under(0)).difference(cut))):
        for p in polys(a): shapes.append((k, s, key(p.simplify(.12))))
with open('ui/Wordmark.h', 'w') as f:
    f.write('// Made by tools/make_wordmark.py. The Meowdulator wordmark as plain shapes: letter, part (0 top, 1 below the wave), points.\n#pragma once\n#include <vector>\nnamespace meowd\n{\nstruct WordShape { int letter, part; std::vector<float> xy; };\nconstexpr float WORD_W = %.1ff, WORD_H = 100;\ninline const std::vector<WordShape>& wordmark()\n{\n    static const std::vector<WordShape> S {\n' % WID)
    for k, s, p in shapes: f.write('        { %d, %d, { %s } },\n' % (k, s, ', '.join('%.1ff' % c for q in p for c in q)))
    f.write('    };\n    return S;\n}\n}\n')
COL = ['#02EBBA', '#02EBBA', '#6CC9F5', '#6CC9F5', '#774BF9', '#A43DFF', '#CD92FE', '#FF7BB1', '#FF1383', '#FF9000', '#FFD100']
def svg(bg=None):
    o = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="-14 -18 %.0f 132" role="img" aria-label="Meowdulator">' % (WID + 28)
    if bg: o += '<rect x="-14" y="-18" width="%.0f" height="132" rx="10" fill="%s"/>' % (WID + 28, bg)
    for k, s, p in shapes: o += '<path fill="%s" d="M%sZ"/>' % (COL[k] if s else '#f4f5f7', 'L'.join('%.1f %.1f' % q for q in p))
    return o + '</svg>'
open('docs/wordmark.svg', 'w').write(svg('#0b0b0d'))
print('width', round(WID, 1), 'shapes', len(shapes))
