# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo Switch game card, 2.1 x 3.1 x 0.33 cm, standing on its contact
end with the label to +Z.

Measured on the straight photo Commons "Nintendo-Switch-Cartridge.jpg"
(front and back). Signature features: the tiny black card, the big label in
its recess, the arrow under it, the notch in the right side low down; at the
back five windows with the gold contacts and the green board.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, rect  # noqa: E402

SHELL = (58, 57, 58)          # the black card, lifted so that it shades
RIM = (82, 81, 82)            # its rim, the sides
DEEP = (24, 24, 24)           # the recess, the windows
GOLD = (198, 142, 57)
BOARD = (99, 170, 99)
WHITE = (231, 231, 231)       # plain label (picture fallback)

W, H, T = 1.05, 3.1, 0.165
m = Model('switch', 'media', shell=[SHELL, RIM])
o = [(-W + 0.14, 0.0), (W - 0.22, 0.0), (W - 0.09, 0.13), (W - 0.09, 0.62), (W - 0.16, 0.68), (W - 0.16, 0.92), (W, 1.0), (W, H - 0.16),
     (W - 0.05, H - 0.05), (W - 0.16, H), (-W + 0.16, H), (-W + 0.05, H - 0.05), (-W, H - 0.16), (-W, 0.14)]
f, b = front(m, T), back(m, -T)
hole = (-0.84, 0.44, 0.84, H - 0.1)
f.sheet(o, [hole], SHELL)
f.walls(rect(*hole), -0.05, 0, DEEP, inward=True)
f.rect(*hole, DEEP, -0.05)
b.poly([(-x, y) for x, y in o][::-1], SHELL)
for i in range(len(o)):
    (x0, y0), (x1, y1) = o[i], o[(i + 1) % len(o)]
    m.polygon([(x0, y0, -T), (x1, y1, -T), (x1, y1, T), (x0, y0, T)], RIM, normal=(y1 - y0, x0 - x1, 0))
lab = Model.rounded_rect(-0.8, 0.48, 0.8, H - 0.14, 0.1, 1)
m.image_polygon([(x, y, T - 0.02) for x, y in lab], ((-0.8, 0.48, T - 0.02), (0.8, 0.48, T - 0.02), (-0.8, H - 0.14, T - 0.02)), WHITE, normal=(0, 0, 1))
f.poly([(0.0, 0.12), (0.17, 0.3), (-0.17, 0.3)], DEEP, 0.01)
for i in range(5):                                       # the five windows, their contacts
    x = -0.86 + i * 0.35
    b.rect(x, 0.05, x + 0.28, 1.6, DEEP, 0.01)
    b.rect(x + 0.03, 0.1, x + 0.25, 1.15, GOLD, 0.02)
    b.rect(x + 0.03, 1.2, x + 0.25, 1.5, BOARD, 0.02)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
