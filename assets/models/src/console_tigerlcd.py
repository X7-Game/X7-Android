# SPDX-License-Identifier: GPL-3.0-or-later
"""Tiger Electronics LCD handheld, the white case of 1988-1992 (Gauntlet,
Batman, Castlevania II, Sonic 2), low-poly, standing upright, front to +Z.

14 x 12.2 x 2.5 cm. The layout is measured on the Handheld Museum's scans of
Castlevania II and Batman, which are straight on; the 14 cm and the depth are
estimates (it takes two AA cells). Signature features:
  * the outline: a wide top half, two round lobes that stand out below for the
    hands, a third, smaller one for the speaker in the middle
  * the printed plate round the screen, cut in at an angle below
  * the two round control fields: a cross on the left, two pills on the right
  * the raised speaker oval with five long slots
The plate shown here is a plain one, set back a little; a game's own plate
goes over it (see media_tigerlcd.py).
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from x7model import Model  # noqa: E402
from x7shapes import back, front, loft, ngon, save_system  # noqa: E402
from media_tigerlcd import FRAME, KEY, NAME, PLATE, PRINT, marks  # noqa: E402

WHITE = (239, 239, 231)
SEAM = (165, 166, 156)
RED = (206, 24, 49)
WINE = (156, 24, 82)
FIELD = (74, 53, 156)
YELLOW = (255, 211, 24)
DOT = (255, 235, 115)
LCD = (148, 166, 165)
SLOT = (41, 40, 41)

m = Model('tigerlcd', 'console')
half = [(2.35, 0), (2.8, 0.42), (5.4, 0.42), (6.4, 1.15), (6.97, 2.5), (6.97, 6.1), (6.55, 6.45), (6.72, 11.15), (6.45, 11.85), (5.75, 12.16)]
F, B = 1.25, -1.25
Y = 3.18                                                 # the plate's lower edge


def ring(d, z):
    """the outline, moved in by d, at depth z"""
    out = []
    for x, y in half:
        out.append((x - d if x > 3 else x - d * 0.45, y + d if y < 2 else y - d if y > 11 else y - (d * 0.5 if y == 6.1 else 0)))
    return [(x, y, z) for x, y in out] + [(-x, y, z) for x, y in out[::-1]]


r0, r1, r2, r3 = ring(0.34, F), ring(0, F - 0.42), ring(0, B + 0.4), ring(0.34, B)
for p, q, nz in ((r1, r0, 1.0), (r2, r1, 0), (r3, r2, -1.0)):
    for i in range(len(p)):
        j = (i + 1) % len(p)
        m.polygon([p[i], p[j], q[j], q[i]], WHITE, normal=(p[j][1] - p[i][1], p[i][0] - p[j][0], nz * math.hypot(p[j][1] - p[i][1], p[i][0] - p[j][0])))
f, b = front(m, F), back(m, B)
b.poly([(-x, y) for x, y, z in r3][::-1], WHITE)
hole = [(x, y + Y) for x, y in PLATE]
f.sheet([(x, y) for x, y, z in r0], [hole], WHITE)
D = 0.42                                                 # the recess the plate sits in
f.walls(hole, -D, 0, WHITE, inward=True)
g = front(m, F - D)
bands = ((0, 1.95, PRINT), (1.95, 3.9, WINE), (3.9, 8.15, RED))
for y0, y1, col in bands:                                # the plain print, darker towards the bottom
    pts = []
    for (xa, ya), (xb, yb) in zip(PLATE, PLATE[1:] + PLATE[:1]):
        if y0 <= ya <= y1:
            pts.append((xa, ya))
        for c in (y0, y1):
            if (ya - c) * (yb - c) < 0:
                pts.append((xa + (xb - xa) * (c - ya) / (yb - ya), c))
    cy = (y0 + y1) / 2
    pts.sort(key=lambda p: math.atan2(p[1] - cy, p[0]))
    g.poly([(x, y + Y) for x, y in pts], col)
marks(g, Y, 0.02, LCD)
g.poly([(-3.6, Y + 6.75), (-3.0, Y + 6.45), (3.0, Y + 6.45), (3.6, Y + 6.75), (3.0, Y + 7.6), (-3.0, Y + 7.6)], NAME, 0.02)       # a title
g.poly([(-3.2, Y + 6.8), (-2.85, Y + 6.62), (2.85, Y + 6.62), (3.2, Y + 6.8), (2.85, Y + 7.43), (-2.85, Y + 7.43)], PRINT, 0.035)

# ---------------------------------------------------------------- the control fields
for s in (-1, 1):
    f.poly(ngon(s * 4.8, 2.84, 1.56, 12), FIELD, 0.02)
cx, cy, a, w = -4.8, 2.84, 1.23, 0.36
cross = [(-w, -a), (w, -a), (w, -w), (a, -w), (a, w), (w, w), (w, a), (-w, a), (-w, w), (-a, w), (-a, -w), (-w, -w)]
f.raise_([(cx + x, cy + y) for x, y in cross], 0.3, YELLOW)
for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)):
    f.disc(cx + dx * 0.87, cy + dy * 0.87, 0.27, DOT, 0.32, seg=6)
for y in (3.36, 2.24):
    pill = [(4.8 + x, y + v) for x, v in ((-0.8, -0.33), (0.8, -0.33), (0.98, 0), (0.8, 0.33), (-0.8, 0.33), (-0.98, 0))]
    f.raise_(pill, 0.3, YELLOW, inset=0.06)
# ---------------------------------------------------------------- the speaker
o = [(-2.1, 0.78), (2.1, 0.78), (2.62, 1.1), (2.8, 1.8), (2.62, 2.5), (2.1, 2.84), (-2.1, 2.84), (-2.62, 2.5), (-2.8, 1.8), (-2.62, 1.1)]
i_ = [(x * 0.87, 1.81 + (y - 1.81) * 0.8) for x, y in o]
loft(m, [f.at(*p, 0) for p in o], [f.at(*p, 0.28) for p in i_], WHITE)
f.poly(i_, WHITE, 0.28)
for k in range(5):
    y = 1.1 + k * 0.355
    f.rect(-1.83, y - 0.065, 1.83, y + 0.065, SLOT, 0.3)

# ---------------------------------------------------------------- the back: the battery door and the screws
b.rect(-3.1, 2.2, 3.1, 5.6, SEAM)
b.rect(-3.0, 2.3, 3.0, 5.5, WHITE, 0.035)
b.rect(-0.5, 5.0, 0.5, 5.2, SEAM, 0.05)
b.rect(-3.2, 7.6, 3.2, 9.6, KEY)
for x, y in ((5.6, 11.0), (5.9, 2.2)):
    for s in (-1, 1):
        b.disc(s * x, y, 0.24, FRAME, seg=6)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    z = F - D + 0.03 + 0.15
    print(save_system('tigerlcd', [24, 16], [((0, Y + 5.5, 15), (-22, 0, 0)), ((0, Y, z + 1.6), (0, 0, 0)), ((0, Y, z), (0, 0, 0))],
                      steps=[{'time': 0.7, 'media': [0, 1]}, {'time': 0.35, 'media': [1, 2]}]))
