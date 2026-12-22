# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 3DS game card, 3.3 x 3.5 x 0.38 cm (3.5 cm wide with its tab),
standing on its contact end with the label to +Z.

Measured on the straight photo Commons "Nintendo-3ds-cartridge.jpg" (back).
Signature features: a DS card's shape in pale grey, but with the tab at the
top of one side that keeps it out of a DS; the notch lower down the same
side; at the back the contacts in a comb of ribs.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, rect  # noqa: E402

GREY = (222, 222, 222)        # the shell
RIM = (198, 198, 198)         # its sides
DEEP = (140, 142, 140)        # the recess, the ribs
GOLD = (206, 142, 41)         # the contacts
BOARD = (90, 146, 82)
WHITE = (247, 247, 247)       # plain label (picture fallback)

W, H, T = 1.65, 3.5, 0.19
m = Model('3ds', 'media', shell=[GREY, RIM])
o = [(-W + 0.3, 0.0), (W - 0.1, 0.0), (W, 0.1), (W, H - 0.62), (W + 0.2, H - 0.54), (W + 0.2, H - 0.1), (W + 0.1, H), (-W + 0.1, H), (-W, H - 0.1),
     (-W, 1.78), (-W + 0.16, 1.7), (-W + 0.16, 1.4), (-W, 1.32), (-W, 0.72), (-W + 0.16, 0.6), (-W + 0.16, 0.4), (-W, 0.3)]
f, b = front(m, T), back(m, -T)
hole = (-1.42, 0.3, 1.5, H - 0.1)
f.sheet(o, [hole], GREY)
f.walls(rect(*hole), -0.05, 0, DEEP, inward=True)
f.rect(*hole, RIM, -0.05)
b.sheet([(-x, y) for x, y in o], [], GREY)
for i in range(len(o)):
    (x0, y0), (x1, y1) = o[i], o[(i + 1) % len(o)]
    m.polygon([(x0, y0, -T), (x1, y1, -T), (x1, y1, T), (x0, y0, T)], RIM, normal=(y1 - y0, x0 - x1, 0))
lab = [(-1.16, 0.36), (1.34, 0.36), (1.44, 0.46), (1.44, 3.24), (1.34, 3.34), (-1.26, 3.34), (-1.36, 3.24), (-1.36, 0.56)]
m.image_polygon([(x, y, T - 0.02) for x, y in lab], ((-1.36, 0.36, T - 0.02), (1.44, 0.36, T - 0.02), (-1.36, 3.34, T - 0.02)), WHITE, normal=(0, 0, 1))
f.poly([(0.0, 0.06), (0.14, 0.2), (-0.14, 0.2)], DEEP, 0.01)
# the back: the contacts between their ribs
b.rect(-1.38, 0.0, 1.38, 1.02, DEEP, 0.01)
b.rect(-1.3, 0.8, 1.3, 0.97, BOARD, 0.02)
for i in range(17):
    x = -1.28 + i * 0.153
    b.rect(x, 0.12, x + 0.1, 0.8, GOLD, 0.02)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
