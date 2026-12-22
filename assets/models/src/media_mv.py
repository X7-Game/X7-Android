# SPDX-License-Identifier: GPL-3.0-or-later
"""Milton Bradley Microvision cartridge (Block Buster, 1979), 9.0 x 19.7 x 1.4
cm, standing upright, front to +Z.

The cartridge is the handheld's whole front: label, screen mask and keys.
From Commons "Milton-Bradley-Microvision-BlockBuster-Front.jpg", "-BlockBuster-
Back.jpg" and "-Cartridge-Exposed.jpg"; the contacts of the last, 2.54 mm
apart, give the scale. Signature features: the tan shell with sloping sides,
the rounded label, the deep window with the printed mask, which is open so
that the handheld's own screen shows through it, the four blue keys, the
narrow tongue on top.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, loft  # noqa: E402

TAN = (222, 190, 156)
SHADE = (173, 142, 115)
LABEL = (0, 97, 181)          # plain label (picture fallback)
BLUE = (24, 113, 206)
PALE = (222, 231, 222)
YELLOW = (255, 219, 0)
ORANGE = (247, 125, 33)
RED = (222, 65, 41)
WHITE = (239, 239, 239)
GOLD = (222, 186, 82)

m = Model('mv', 'media', shell=[TAN, SHADE])
L, C = 18.0, 0.7                                         # length; z of the middle
W, WC, F = 4.48, 3.25, 1.4 - C                           # half width, the crease, the front
sec = [(-W, -C), (W, -C), (W, 0.62 - C), (4.08, 1.12 - C), (WC, F), (-WC, F), (-4.08, 1.12 - C), (-W, 0.62 - C)]
lo, hi = [(x, 0, z) for x, z in sec], [(x, L, z) for x, z in sec]
for i in (1, 2, 3, 5, 6, 7):
    j = (i + 1) % 8
    m.polygon([lo[i], lo[j], hi[j], hi[i]], TAN, normal=(sec[i][0] + sec[j][0], 0, max(0, sec[i][1] + sec[j][1] + 0.4)))
m.polygon(lo, TAN, normal=(0, -1, 0))
m.polygon(hi, TAN, normal=(0, 1, 0))

# ---------------------------------------------------------------- the front
f = front(m, F)
win = (-2.95, 7.98, 2.95, 13.68)
keys = [(-2.8, 4.1, -1.06, 5.1), (-0.87, 4.1, 0.87, 5.1), (1.06, 4.1, 2.8, 5.1), (-0.87, 1.62, 0.87, 2.6)]
f.sheet([(-WC, 0), (WC, 0), (WC, L), (-WC, L)], [win] + keys, TAN)
for k in keys:
    f.well(*k, 0.14, SHADE, BLUE)
for q in ((-3.0, 6.5, 3.0, 6.6), (-3.0, 1.36, 3.0, 1.46), (-3.0, 1.46, -2.92, 6.5), (2.92, 1.46, 3.0, 6.5)):
    f.rect(*q, SHADE)
D = 1.0                                                  # the window, down to the mask
a0, b0, a1, b1 = win
i0, j0, i1, j1 = -2.45, 8.13, 2.45, 12.9
for p, q, r, t, n in (((a0, b0), (a1, b0), (i1, j0), (i0, j0), (0, 1, 0)), ((a0, b1), (a1, b1), (i1, j1), (i0, j1), (0, -1, 0)), ((a0, b0), (a0, b1), (i0, j1), (i0, j0), (1, 0, 0)), ((a1, b0), (a1, b1), (i1, j1), (i1, j0), (-1, 0, 0))):
    m.polygon([f.at(*p), f.at(*q), f.at(*r, -D), f.at(*t, -D)], TAN, normal=n)
h0, k0, h1, k1 = -1.83, 8.6, 1.83, 12.1
f.sheet([(i0, j0), (i1, j0), (i1, j1), (i0, j1)], [(h0, k0, h1, k1)], BLUE, -D)
f.rect(i0, k1 + 0.18, i1, j1, PALE, -D + 0.02)           # the print round the screen
f.rect(h0 - 0.16, k1, h1 + 0.16, k1 + 0.18, YELLOW, -D + 0.02)
for s in (-1, 1):
    x0, x1 = sorted((s * h1, s * i1))
    f.rect(x0, 11.55, x1, k1 + 0.02, PALE, -D + 0.02)
    f.rect(x0, 11.25, x1, 11.55, YELLOW, -D + 0.02)
    f.rect(x0, 10.95, x1, 11.25, ORANGE, -D + 0.02)
    f.rect(x0, 10.65, x1, 10.95, RED, -D + 0.02)
box = 0.05 - C                                           # behind the mask the window goes right through
zm = F - D
for p, q, n in (((h0, k0), (h1, k0), (0, 1, 0)), ((h0, k1), (h1, k1), (0, -1, 0)), ((h0, k0), (h0, k1), (1, 0, 0)), ((h1, k0), (h1, k1), (-1, 0, 0))):
    m.polygon([(*p, zm), (*q, zm), (*q, box), (*p, box)], SHADE, normal=n)
x0, y0, x1, y1, r, z = -3.05, 14.45, 3.05, 17.83, 0.55, F + 0.02
m.image_polygon([(x0 + r, y0, z), (x1 - r, y0, z), (x1, y0 + r, z), (x1, y1 - r, z), (x1 - r, y1, z), (x0 + r, y1, z), (x0, y1 - r, z), (x0, y0 + r, z)],
                ((x0, y0, z), (x1, y0, z), (x0, y1, z)), LABEL)

# ---------------------------------------------------------------- the back
b = back(m, -C)
hollow = (-3.9, 0.35, 3.9, 13.5)
b.sheet([(-W, 0), (W, 0), (W, L), (-W, L)], [hollow], TAN)
b.well(*hollow, 0.42, SHADE, SHADE)
b.rect(-3.2, 0.95, 3.2, 7.0, WHITE, -0.4)                # the film behind the keys
o = [(-2.9, 7.75), (2.9, 7.75), (2.9, 13.49), (-2.9, 13.49)]
b.sheet(o, [(-h1, k0, -h0, k1)], TAN, -0.05)
b.walls(o, -0.42, -0.05, TAN)
b.rect(-1.2, 15.1, 1.2, 16.4, WHITE)
# ---------------------------------------------------------------- the tongue with the contacts, the clips
t0, t1 = 0.2 - C, 0.66 - C
T = [(-3.3, L), (3.3, L), (3.3, L + 1.62), (-3.3, L + 1.62)]
front(m, t1).poly(T, TAN)
tb = back(m, t0)
tb.poly(T, TAN)
tb.rect(-3.1, L + 0.9, 3.1, L + 1.5, GOLD)
front(m, 0).walls(T, t0, t1, TAN, skip=(0,))
for s in (-1, 1):
    x0, x1 = sorted((s * W, s * (W + 0.13)))
    m.box(x0, 1.4, 0.04 - C, x1, 2.6, 0.58 - C, SHADE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
