# SPDX-License-Identifier: GPL-3.0-or-later
"""Amstrad GX4000 / CPC Plus cartridge (1990), 6.8 x 6.6 x 1.24 cm, standing
on its contact end with the label to +Z.

The width from Commons "Amstrad GX4000 (1990) 1.jpg", where one stands in the
console; the rest from LaunchBox's photos of Barbarian II. Signature
features: the plain pale grey shell, nearly square, the label with its red
band, which folds over the top, the two arrows that point into the slot.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, level, loft  # noqa: E402

SHELL = (214, 215, 214)
SIDE = (189, 190, 189)
SEAM = (132, 130, 132)
RED = (239, 69, 33)
WARM = (247, 130, 74)
LABEL = (239, 239, 239)       # plain label (picture fallback)
HOLE = (41, 40, 41)
GOLD = (222, 186, 82)

W, H, T = 3.4, 6.6, 0.62
m = Model('gx4000', 'media', shell=[SHELL, SIDE])
half = [(W, 0), (W, H - 0.55), (W - 0.18, H - 0.18), (W - 0.55, H)]
out = half + [(-x, y) for x, y in half[::-1]]
fr = [(x * 0.965, y if y == 0 else y - 0.12) for x, y in out]
for zf, zr, c in ((T, 0.42, SHELL), (0.42, -0.42, SIDE), (-0.42, -T, SIDE)):
    a, b = (fr if zf == T else out), (fr if zr == -T else out)
    loft(m, [(x, y, zr) for x, y in b], [(x, y, zf) for x, y in a], c, skip=(7,))
f, b = front(m, T), back(m, -T)
f.poly(fr, SHELL)
b.poly([(-x, y) for x, y in fr][::-1], SIDE)
# the contact end
q = Plane(m, (0, 0.02, 0), (1, 0, 0), (0, 0, 1))
q.rect(-W, -0.42, W, 0.42, SIDE, 0)
q.rect(-2.9, -0.32, 2.9, 0.32, HOLE, 0.01)
q.rect(-2.6, -0.06, 2.6, 0.06, GOLD, 0.02)
# the label: a red band over the top and down the front, the picture under it
LW, y0, y1, y2 = 2.42, 2.83, 5.73, H - 0.14
z = T + 0.02
f.rect(-LW, y1, LW, y2, RED, 0.02)
f.rect(LW - 1.3, y1, LW, y2, WARM, 0.03)
t = level(m, H)
t.rect(-LW, -0.44, LW, 0.44, RED, 0.02)
t.rect(LW - 1.3, -0.44, LW, 0.44, WARM, 0.03)
m.polygon([(-LW, y2, T + 0.02), (LW, y2, T + 0.02), (LW, H + 0.02, 0.44), (-LW, H + 0.02, 0.44)], RED, normal=(0, 1, 1))
m.image_polygon([(-LW, y0, z), (LW, y0, z), (LW, y1, z), (-LW, y1, z)], ((-LW, y0, z), (LW, y0, z), (-LW, y1, z)), LABEL)
for s in (-1, 1):
    f.poly([(s * 1.78, 0.5), (s * 1.78 + 0.6, 0.95), (s * 1.78 - 0.6, 0.95)], SEAM, 0.02)
b.rect(-2.42, 2.83, 2.42, 5.9, SHELL)
b.rect(-0.2, 1.4, 0.2, 1.8, SEAM)
even(m, SEAM, HOLE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
