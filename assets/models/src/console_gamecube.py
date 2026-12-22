# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo GameCube (DOL-001, 2001), indigo, low-poly, 15.0 x 11.0 x 15.0 cm
and the handle behind it.

Measured on Commons "Nintendo GameCube 20201004.jpg" (front) and "Nintendo
GameCube right view 20210103.jpg", after straightening, to Nintendo's width;
the look on "Nintendo-GameCube-Console-FL.jpg", "...-FL-Open.jpg" and
"...-BR.jpg". What makes it a GameCube:
  * the cube, its base set off by a seam all round
  * the pale grey front, bowed forward, with four round sockets in a row
    over the two memory card flaps
  * the lid with its wide black disc badge, cut round the three buttons at
    its corners; OPEN is the grey one
  * the square grille in each side with the curved ledge under it
  * the black carrying handle, one broad band sweeping round behind the
    back

The lid swings up at its back edge, the little disc goes in, label up, and
the lid closes.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, left, level, ngon, rect, right, save_system, shrink  # noqa: E402

INDIGO = (99, 85, 173)
LITE = (123, 109, 198)        # bevels, buttons
SEAM = (57, 44, 115)
GREY = (189, 190, 186)        # the front
GREY2 = (148, 150, 146)       # its lines, sockets' rims
BLACK = (41, 40, 47)          # badge, handle
DARK = (24, 24, 28)           # sockets, vents, the well
PALE = (214, 215, 211)        # the OPEN button
METAL = (132, 134, 145)

m = Model('gamecube', 'console')
X, ZF, ZB, H, YS = 7.5, 7.5, -7.5, 11.0, 2.4
o = Model.rounded_rect(-X, -ZF, X, -ZB, 0.5, segments=1)         # (a, b = -z)
g = level(m, 0.0)
sides = [i for i in range(len(o)) if abs(o[i][0] - o[(i + 1) % len(o)][0]) < 0.01 or abs(o[i][1] - o[(i + 1) % len(o)][1]) < 0.01]
corners = [i for i in range(len(o)) if i not in sides]
g.walls(o, 0.0, H - 0.3, INDIGO, skip=corners)
g.walls(o, 0.0, H - 0.3, LITE, skip=sides)            # the edges catch the light
in_ = [(a - math.copysign(0.3, a), b - math.copysign(0.3, b)) for a, b in o]
for i in range(len(o)):                                  # the bevel round the top
    j = (i + 1) % len(o)
    m.polygon([g.at(*o[i], H - 0.3), g.at(*o[j], H - 0.3), g.at(*in_[j], H), g.at(*in_[i], H)], INDIGO,
              normal=(o[j][1] - o[i][1], abs(o[j][1] - o[i][1]) + abs(o[j][0] - o[i][0]), o[j][0] - o[i][0]))
# the lid's outline: a square cut round the buttons at three corners
LX, LF, LB = 5.85, 5.4, -6.0                             # half width, front z, back z
lid = [(-LX + 1.95, -LF), (LX - 1.95, -LF), (LX - 0.8, -LF + 1.05), (LX, -LF + 2.1), (LX, -LB), (-LX + 1.0, -LB),
       (-LX + 1.0, 4.3 - 0.8), (-LX, 4.3 - 1.35), (-LX, -LF + 2.1), (-LX + 0.8, -LF + 1.05)]
t = level(m, H)
t.sheet(in_, [lid], INDIGO)
t.walls(lid, -1.0, 0, SEAM, inward=True)
# the well
CX, CZ, R = 0.0, 0.0, 4.35
d = level(m, H - 1.0)
well = ngon(CX, -CZ, R, 14)
d.sheet(lid, [well], SEAM)
d.walls(well, -1.1, 0, BLACK, inward=True)
d.poly(well, BLACK, -1.1)
d.disc(CX, -CZ, 1.6, DARK, -1.08, seg=8)
d.stud(CX, -CZ, 0.68, 0.5, METAL, seg=6, base=-1.06, inset=0.08)
with m.part('lid'):
    L = shrink(lid, 0.09)
    t.poly(L, INDIGO)
    t.walls(L, -0.75, 0, SEAM)
    Plane(m, (0, H - 0.75, 0), (1, 0, 0), (0, 0, 1)).poly([(a, -b) for a, b in L][::-1], LITE)
    t.disc(0.0, 0.25, 3.9, BLACK, 0.02, seg=20)
    t.rect(-1.5, -0.1, 1.5, 0.25, METAL, 0.05)
    t.rect(-1.0, 0.45, 1.0, 0.62, METAL, 0.05)
# the three buttons
for x, z, col, h in ((-5.75, 5.35, LITE, 0.04), (5.75, 5.35, LITE, 0.04), (-6.0, -4.3, PALE, 0.22)):
    t.disc(x, -z, 0.92, SEAM, 0.015, seg=10)
    t.stud(x, -z, 0.78, h, col, seg=10, base=0.02, inset=0.06)

# ---------------------------------------------------------------- the front
f = front(m, ZF)
f.rect(-X + 0.5, YS - 0.06, X - 0.5, YS + 0.06, SEAM)
back(m, ZB).rect(-X + 0.5, YS - 0.06, X - 0.5, YS + 0.06, SEAM)
PX, P0, P1 = 5.85, 2.45, 8.5
bow = [(P0, 0.1), (P0 + 0.5, 0.42), (5.0, 0.6), (7.0, 0.6), (P1 - 0.45, 0.42), (P1, 0.1)]     # (y, how far it stands out)
for (ya, za), (yb, zb) in zip(bow, bow[1:]):
    m.polygon([(-PX, ya, ZF + za), (PX, ya, ZF + za), (PX, yb, ZF + zb), (-PX, yb, ZF + zb)], GREY, normal=(0, za - zb, yb - ya))
for s in (-1, 1):
    m.polygon([(s * PX, P0, ZF)] + [(s * PX, y, ZF + z) for y, z in bow] + [(s * PX, P1, ZF)], GREY2, normal=(s, 0, 0))
m.polygon([(-PX, P1, ZF), (PX, P1, ZF), (PX, P1, ZF + 0.1), (-PX, P1, ZF + 0.1)], GREY, normal=(0, 1, 0))
q = front(m, ZF + 0.6)
for x in (-4.35, -1.45, 1.45, 4.35):
    q.disc(x, 6.0, 1.0, GREY2, 0.015, seg=10)
    q.disc(x, 6.0, 0.8, DARK, 0.03, seg=10)
w = Plane(m, (0, P0 + 0.5, ZF + 0.42), (1, 0, 0), (0, 5.0 - P0 - 0.5, 0.18))
for x0, x1 in ((-4.7, -1.0), (1.0, 4.7)):
    w.rect(x0, 0.1, x1, 0.95, GREY2)
    w.rect(x0 + 0.09, 0.2, x1 - 0.09, 0.95, GREY, 0.03)
    w.rect(x0 + 0.09, 0.95, x1 - 0.09, 1.03, DARK, 0.03)

# ---------------------------------------------------------------- the sides
for s, side in ((1, right), (-1, left)):
    p = side(m, s * X)
    a0, a1 = sorted((s * -2.5, s * 2.75))
    p.rect(a0, 3.4, a1, 8.7, DARK)
    n = 6
    for i in range(1, n):                                # the grille's bars
        a = a0 + (a1 - a0) * i / n
        p.rect(a - 0.12, 3.4, a + 0.12, 8.7, INDIGO, 0.03)
        y = 3.4 + 5.3 * i / n
        p.rect(a0, y - 0.12, a1, y + 0.12, INDIGO, 0.035)
    p.rect(-ZF + 0.5, YS - 0.06, -ZB - 0.5, YS + 0.06, SEAM)                 # the base's seam
    p.poly([(a0 - 0.4, 3.15), (a0 + 0.6, 2.75), (a1 - 0.6, 2.75), (a1 + 0.4, 3.15)], LITE, 0.02)
    for z0, z1 in ((2.6, 5.0), (-2.0, -0.4)):            # the covers in the base
        b0, b1 = sorted((-s * z0, -s * z1))
        p.rect(b0, 0.5, b1, 2.1, SEAM, 0.015)
        p.rect(b0 + 0.08, 0.58, b1 - 0.08, 2.02, INDIGO, 0.03)

# ---------------------------------------------------------------- the back and the handle
bk = back(m, ZB)
bk.rect(-5.6, 2.8, 5.6, 5.6, SEAM)
bk.rect(-4.6, 3.2, -1.8, 4.6, DARK, 0.03)
bk.rect(-1.0, 3.2, 1.6, 4.6, DARK, 0.03)
for i in range(5):
    bk.rect(2.6 + i * 0.55, 3.2, 2.85 + i * 0.55, 5.2, DARK, 0.03)
HY0, HY1, HX, OUT, TH = 6.3, 8.7, 6.7, 2.9, 0.62         # the band: heights, half width, how far out, thickness
N = 8
arc = lambda hx, out: [(hx * math.cos(math.pi * i / N), ZB - out * math.sin(math.pi * i / N) ** 0.75) for i in range(N + 1)]          # noqa: E731
A_, B_ = arc(HX, OUT), arc(HX - TH, OUT - TH)
for i in range(N):
    (x0, z0), (x1, z1), (u0, v0), (u1, v1) = A_[i], A_[i + 1], B_[i], B_[i + 1]
    nx, nz = -(z1 - z0), (x1 - x0)
    k = 1 if nx * (x0 + x1) + nz * (z0 + z1 - 2 * ZB) > 0 else -1
    m.polygon([(x0, HY0, z0), (x1, HY0, z1), (x1, HY1 - 0.25, z1), (x0, HY1 - 0.25, z0)], BLACK, normal=(k * nx, 0, k * nz))
    m.polygon([(u0, HY0, v0), (u1, HY0, v1), (u1, HY1, v1), (u0, HY1, v0)], BLACK, normal=(-k * nx, 0, -k * nz))
    m.polygon([(x0, HY1 - 0.25, z0), (x1, HY1 - 0.25, z1), (u1, HY1, v1), (u0, HY1, v0)], BLACK, normal=(k * nx, 1.5, k * nz))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = H - 1.0 - 0.98 + 0.3
    print(save_system('gamecube', [28, 34], [((CX, H + 12.0, CZ + 4.0), (-90, 0, 0)), ((CX, y, CZ + 4.0), (-90, 0, 0))],
                      parts={'lid': {'hinge': {'pivot': [0, H, LB + 0.05], 'axis': [1, 0, 0], 'angle': -84}}},
                      steps=[{'time': 0.35, 'open': ['lid']}, {'time': 0.75, 'media': [0, 1]}, {'time': 0.35, 'close': ['lid']}]))
