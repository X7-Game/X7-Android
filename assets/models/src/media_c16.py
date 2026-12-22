# SPDX-License-Identifier: GPL-3.0-or-later
"""Commodore 16 and Plus/4 cartridge, 7.1 x 11.8 x 1.9 cm, standing on its
contact end with the label to +Z.

Measured on a photo of the two open halves of one (Commons "Steckmodulhälften
für Commodore Plus 4.png"), scaled by the chip's pins (2.54 mm apart): a long
black shell whose lower 3.6 cm are narrower and thinner, so that it stops at
the computer's back. The label's size and the thickness are estimates.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, loft, rect  # noqa: E402

BLACK = (49, 48, 53)
EDGE = (66, 65, 70)
DEEP = (24, 24, 28)
BOARD = (40, 92, 60)
GOLD = (222, 178, 72)
PAPER = (222, 214, 206)

W, Y0, H, T = 3.55, 3.6, 11.8, 0.95      # the wide part: half width, bottom, top, half thickness
NW, NT = 3.32, 0.75                      # the neck that goes in
C = 0.18
LX, LY0, LY1 = 2.95, 5.6, 10.9           # the label

m = Model('c16', 'media', shell=[BLACK, EDGE, DEEP])


def ring(x, y0, y1, z):
    return [(-x, y0, z), (x, y0, z), (x, y1, z), (-x, y1, z)]


front(m, T).sheet(rect(-W + C, Y0 + C, W - C, H - C), [(-LX - 0.12, LY0 - 0.12, LX + 0.12, LY1 + 0.12)], BLACK)
back(m, -T).rect(-W + C, Y0 + C, W - C, H - C, BLACK, 0)
for z, s in ((T, 1), (-T, -1)):
    loft(m, ring(W - C, Y0 + C, H - C, z), ring(W, Y0, H, z - s * C), EDGE)
loft(m, ring(W, Y0, H, T - C), ring(W, Y0, H, C - T), BLACK)
f = front(m, T)
f.walls(rect(-LX - 0.12, LY0 - 0.12, LX + 0.12, LY1 + 0.12), -0.08, 0, DEEP, inward=True)
f.rect(-LX - 0.12, LY0 - 0.12, LX + 0.12, LY1 + 0.12, DEEP, -0.08)
m.image_xy(-LX, LY0, LX, LY1, T - 0.08, fallback=PAPER)
# the neck, open at its end, with the board in it
front(m, NT).rect(-NW, 0, NW, Y0, BLACK, 0)
back(m, -NT).rect(-NW, 0, NW, Y0, BLACK, 0)
for s in (-1, 1):
    m.polygon([(s * NW, 0, NT), (s * NW, 0, -NT), (s * NW, Y0, -NT), (s * NW, Y0, NT)], BLACK, normal=(s, 0, 0))
u = Plane(m, (0, 0, 0), (1, 0, 0), (0, 0, 1))
u.sheet(rect(-NW, -NT, NW, NT), [(-NW + 0.3, -NT + 0.25, NW - 0.3, NT - 0.25)], BLACK)
u.well(-NW + 0.3, -NT + 0.25, NW - 0.3, NT - 0.25, 1.2, DEEP)
m.box(-2.75, 0.12, -0.08, 2.75, 1.2, 0.08, BOARD, faces={'top': None})
f0 = front(m, 0.08)
for i in range(10):
    f0.rect(-2.6 + i * 0.53, 0.14, -2.27 + i * 0.53, 0.9, GOLD)
# the back: the screw and a moulded panel line
b = back(m, -T)
b.rect(-2.8, 6.0, 2.8, 10.6, DEEP)
b.rect(-2.7, 6.1, 2.7, 10.5, BLACK, 0.03)
b.disc(0, 4.8, 0.3, DEEP, seg=6)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
