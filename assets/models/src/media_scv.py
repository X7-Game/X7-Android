# SPDX-License-Identifier: GPL-3.0-or-later
"""Epoch Super Cassette Vision cartridge (1984), 7.4 x 7.0 x 1.6 cm, standing
on its contact end with the label to +Z.

From Commons "Yeno Cassette Vision (26554938151).jpg", where one stands in the
console, and LaunchBox's photos of Boulder Dash, Astro Wars and Kung-Fu Road;
the scale is that of the slot. Signature features: the coloured shell, the finger
ridges down both slanted sides, the black label that folds over the top edge
with a yellow corner.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, level  # noqa: E402

SHELL = (165, 138, 198)       # they came in many colours; this is Kung-Fu Road's
SIDE = (148, 121, 181)
RIDGE = (99, 77, 132)
BLACK = (24, 24, 24)
LABEL = (49, 48, 49)          # plain label (picture fallback)
YELLOW = (239, 211, 74)
RED = (222, 40, 57)
GOLD = (222, 186, 82)

W, H, T, IN, TS = 3.7, 7.0, 0.8, 3.2, 0.5
m = Model('scv', 'media', shell=[SHELL, SIDE])
sec = [(-W, TS), (-IN, T), (IN, T), (W, TS), (W, -TS), (IN, -T), (-IN, -T), (-W, -TS)]
for i, ((x0, z0), (x1, z1)) in enumerate(zip(sec, sec[1:] + sec[:1])):
    h0, h1 = ((H if abs(x) == IN else H - 0.18) for x in (x0, x1))
    n = ((z1 - z0) * -1, 0, (x1 - x0))
    m.polygon([(x0, 0, z0), (x1, 0, z1), (x1, h1, z1), (x0, h0, z0)], SHELL if i in (0, 1, 2) else SIDE, normal=n)
t = level(m, H)
t.rect(-IN, -T, IN, T, SHELL, 0)
for s in (-1, 1):                                        # the lower shoulders
    m.polygon([(s * IN, H, T), (s * W, H - 0.18, TS), (s * W, H - 0.18, -TS), (s * IN, H, -T)], SHELL, normal=(0.3 * s, 1, 0))
    for i in range(6):                                   # the ridges, on the slant and the side
        y = 4.3 + i * 0.37
        e = 0.02
        m.polygon([(s * IN + s * 0.06 + e * s, y, T - 0.02 + e), (s * W + e * s, y, TS + e), (s * W + e * s, y + 0.17, TS + e), (s * IN + s * 0.06 + e * s, y + 0.17, T - 0.02 + e)], RIDGE, normal=(s * 0.6, 0, 1))
        m.polygon([(s * (W + e), y, TS), (s * (W + e), y, -TS), (s * (W + e), y + 0.17, -TS), (s * (W + e), y + 0.17, TS)], RIDGE, normal=(s, 0, 0))
f, b = front(m, T), back(m, -T)
# the label, down the front and over the top
r = 0.3
f.poly([(-3.15 + r, 3.4), (3.15 - r, 3.4), (3.15, 3.4 + r), (3.15, H), (-3.15, H), (-3.15, 3.4 + r)], BLACK, 0.02)
t.rect(-3.12, -T, 3.12, 0.45, BLACK, 0.02)
t.poly([(-3.12, -T), (-0.9, 0.45), (-3.12, 0.45)], YELLOW, 0.03)
t.poly([(-0.3, -0.35), (1.9, -0.35), (2.1, -0.05), (-0.1, -0.05)], RED, 0.03)
t.poly([(0.3, 0.1), (1.7, 0.1), (1.85, 0.3), (0.45, 0.3)], RED, 0.03)
x0, y0, y1, z = 3.0, 3.55, 6.88, T + 0.035
m.image_polygon([(-x0, y0, z), (x0, y0, z), (x0, y1, z), (-x0, y1, z)], ((-x0, y0, z), (x0, y0, z), (-x0, y1, z)), LABEL)
b.rect(-1.65, 0, 1.65, 3.4, SIDE)                        # the hollow in the back
for q_ in ((-1.75, 0, -1.65, 3.5), (1.65, 0, 1.75, 3.5), (-1.65, 3.4, 1.65, 3.5)):
    b.rect(*q_, RIDGE)
for i in range(4):
    b.rect(-3.1, 5.3 + i * 0.36, 3.1, 5.46 + i * 0.36, RIDGE)
q = Plane(m, (0, 0.02, 0), (1, 0, 0), (0, 0, 1))         # the contact end
q.poly([(x, z_) for x, z_ in sec][::-1], SIDE, 0)
q.rect(-3.0, -0.45, 3.0, 0.45, BLACK, 0.01)
q.rect(-2.7, -0.08, 2.7, 0.08, GOLD, 0.02)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
