# SPDX-License-Identifier: GPL-3.0-or-later
"""Dragon 32 cartridge, 10.4 x 7 x 1.9 cm, standing on its contact end with
the label to +Z.

Measured on LaunchBox's straight photo of Starship Chameleon and on Commons
"Meteoroids cartridge.jpg"; the width from the slot, which is as wide as the
Color Computer's. Signature features: a plain black box with a groove down
either side, the long recess at the top to pull it out by, a narrow white
label across the middle, and the open lower end between two short legs.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, loft, rect  # noqa: E402

BLACK = (57, 56, 57)
EDGE = (82, 81, 82)
DEEP = (24, 24, 24)
BOARD = (40, 92, 60)
GOLD = (222, 178, 72)
PAPER = (239, 235, 231)

W, H, T, C = 5.2, 7.0, 0.95, 0.14
LG, LH = 3.9, 0.75                                        # the open end between the legs
R0, R1, RX = 5.35, 6.65, 2.85                             # the recess
LX, LY0, LY1 = 3.9, 2.62, 4.45                            # the label

m = Model('dragon', 'media', shell=[BLACK, EDGE, DEEP])


def ring(d, z):
    w, h = W - d, H - d
    return [(-w, d if z else 0, z), (w, d if z else 0, z), (w, h - 0.12, z), (w - 0.12, h, z), (-w + 0.12, h, z), (-w, h - 0.12, z)]


f = front(m, T)
f.sheet([(x, y) for x, y, _ in ring(C, T)], [(-RX, R0, RX, R1)], BLACK)
f.walls(rect(-RX, R0, RX, R1), -0.4, 0, DEEP, inward=True)
f.rect(-RX, R0, RX, R1, DEEP, -0.4)
b = back(m, -T)
b.sheet([(-W + C, C), (-LG, C), (-LG, LH), (LG, LH), (LG, C), (W - C, C), (W - C, H - C), (-W + C, H - C)], [], BLACK)
b.walls([(-LG, 0), (LG, 0), (LG, LH), (-LG, LH)], -1.5, 0, DEEP, inward=True, skip=(0,))
for z, s in ((T, 1), (-T, -1)):
    loft(m, ring(C, z), ring(0, z - s * C), EDGE)
loft(m, ring(0, T - C), ring(0, C - T), BLACK)
f0 = front(m, -T + 0.42)                                  # the board's contacts, seen through the open end
back(m, -T + 0.42).rect(-3.2, 0.05, 3.2, LH + 0.4, BOARD, 0)
g = back(m, -T + 0.4)
for i in range(9):
    g.rect(-2.75 + i * 0.63, 0.1, -2.35 + i * 0.63, 0.6, GOLD, 0)
# the grooves, the label with its dark edge, the two screws
for x in (-4.47, 4.33):
    f.rect(x, C, x + 0.14, H - C, DEEP)
f.rect(-LX - 0.1, LY0 - 0.1, LX + 0.1, LY1 + 0.1, DEEP)
m.image_xy(-LX, LY0, LX, LY1, T + 0.04, fallback=PAPER)
for x in (-3.35, 3.35):
    f.disc(x, 0.65, 0.2, DEEP, seg=5)
b.rect(-4.2, 2.0, 4.2, 6.4, DEEP)
b.rect(-4.1, 2.1, 4.1, 6.3, BLACK, 0.03)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
