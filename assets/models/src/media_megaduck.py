# SPDX-License-Identifier: GPL-3.0-or-later
"""Mega Duck cartridge (1993), 5.2 x 6.1 x 0.8 cm, standing on its contacts,
front to +Z.

From LaunchBox's front and back photos of 2nd Space; its 18 contacts, 2.54 mm
apart, give the scale. Signature features: the bare circuit board edge with
the gold contacts, the two bars across the top, the black label with the
square picture and the MegaDuck lettering below it, the two long grooves and
the gold oval on the back.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, loft  # noqa: E402

SHELL = (66, 77, 82)
EDGE = (90, 101, 107)
GROOVE = (41, 48, 49)
BLACK = (16, 16, 16)
ART = (41, 101, 148)          # plain label (picture fallback)
PRINT = (239, 239, 239)
BOARD = (123, 130, 90)
GOLD = (189, 154, 82)

m = Model('megaduck', 'media', shell=[SHELL, EDGE])
W, Y0, H, T = 2.6, 0.78, 6.04, 0.41
c, d = 0.1, 0.08
out = [(-W, Y0 + c), (-W + c, Y0), (W - c, Y0), (W, Y0 + c), (W, H - c), (W - c, H), (0, H + 0.08), (-W + c, H), (-W, H - c)]
inn = [(x * (1 - d / W), Y0 + d + (y - Y0) * (1 - 2 * d / (H - Y0))) for x, y in out]
P = [[(x, y, z) for x, y in o] for o, z in ((inn, -T), (out, d - T), (out, T - d), (inn, T))]
loft(m, P[1], P[2], SHELL)
loft(m, P[2], P[3], EDGE)
loft(m, P[0], P[1], SHELL)
f, b = front(m, T), back(m, -T)
f.poly(inn, SHELL)
b.poly([(-x, y) for x, y in inn][::-1], SHELL)
for y in (Y0 + 4.56, Y0 + 4.86):                         # the two bars
    f.poly([(-2.1, y), (2.1, y), (2.1, y + 0.16), (-2.1, y + 0.16)], EDGE, 0.02)
    f.rect(-2.1, y - 0.05, 2.1, y, GROOVE, 0.02)
r = 0.12
f.poly([(-2.12 + r, Y0 + 0.28), (2.12 - r, Y0 + 0.28), (2.12, Y0 + 0.28 + r), (2.12, Y0 + 4.4 - r), (2.12 - r, Y0 + 4.4), (-2.12 + r, Y0 + 4.4), (-2.12, Y0 + 4.4 - r), (-2.12, Y0 + 0.28 + r)], BLACK, 0.015)
x0, y0, s, z = -1.4, Y0 + 0.87, 3.5, T + 0.03
m.image_polygon([(x0, y0, z), (x0 + s, y0, z), (x0 + s, y0 + s - r, z), (x0 + s - r, y0 + s, z), (x0, y0 + s, z)], ((x0, y0, z), (x0 + s, y0, z), (x0, y0 + s, z)), ART)
for y, h in ((0.95, 0.24), (1.27, 0.18), (1.53, 0.18), (1.79, 0.18), (2.05, 0.18), (2.31, 0.18), (2.57, 0.18), (2.83, 0.12), (3.5, 0.2), (3.76, 0.16), (3.98, 0.16)):
    f.rect(-1.86 if y < 3 else -1.72, Y0 + y, -1.56, Y0 + y + h, PRINT, 0.03)      # the maker's name, up the side
for x, w in ((-0.65, 0.3), (-0.28, 0.17), (-0.04, 0.17), (0.2, 0.17), (0.5, 0.27), (0.84, 0.17), (1.08, 0.15), (1.3, 0.19)):
    f.rect(x, Y0 + 0.42, x + w, Y0 + (0.74 if w > 0.25 else 0.64), PRINT, 0.03)
for sx in (-1, 1):
    f.rect(sx * 2.38 - 0.08, Y0 + 2.91, sx * 2.38 + 0.08, Y0 + 3.07, GROOVE)
# ---------------------------------------------------------------- the back
for x in (-1.17, 1.17):
    b.rect(x - 0.18, Y0 + d, x, Y0 + 4.72, GROOVE)
    b.rect(x, Y0 + d, x + 0.18, Y0 + 4.72, EDGE)
b.rect(-2.52, Y0 + 4.5, -2.1, Y0 + 4.92, GROOVE)
b.disc(0, Y0 + 3.94, 0.67, GOLD, seg=8, ry=0.4)
# ---------------------------------------------------------------- the board with its contacts
for pl in (front(m, 0.08), back(m, -0.08)):
    pl.rect(-2.37, 0, 2.37, Y0, BOARD, 0)
    for i in range(18):
        x = (i - 8.5) * 0.254
        pl.rect(x - 0.08, 0.08, x + 0.08, Y0, GOLD)
for x, n in ((-2.37, -1), (2.37, 1)):
    m.polygon([(x, 0, -0.08), (x, 0, 0.08), (x, Y0, 0.08), (x, Y0, -0.08)], BOARD, normal=(n, 0, 0))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
