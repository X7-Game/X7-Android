# SPDX-License-Identifier: GPL-3.0-or-later
"""Entex Adventure Vision cartridge (1982), 6.1 x 2.4 x 5.2 cm, lying on its
back, so that its label, which is on its end, faces +Z.

From Commons "Entex-AdventureVision.jpg", where one stands in the console: the
end that shows, its label and how far it stands out are measured there; the
part inside the slot is an estimate. Signature features: a plain black box,
the only label the one on the end you push.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, level, loft  # noqa: E402

SHELL = (57, 56, 57)
EDGE = (82, 81, 82)
LABEL = (165, 32, 24)         # plain label (picture fallback)
HOLE = (24, 24, 24)
GOLD = (222, 186, 82)

W, H, Z = 3.05, 2.36, 2.6
m = Model('advision', 'media', shell=[SHELL, EDGE])
c = 0.22
out = [(W - c, 0), (W, c), (W, H - c), (W - c, H), (-W + c, H), (-W, H - c), (-W, c), (-W + c, 0)]
inn = [(x * 0.95, (y - H / 2) * 0.88 + H / 2) for x, y in out]
loft(m, [(x, y, -Z) for x, y in out], [(x, y, Z - 0.16) for x, y in out], SHELL)
loft(m, [(x, y, Z - 0.16) for x, y in out], [(x, y, Z) for x, y in inn], EDGE)
f, b = front(m, Z), back(m, -Z)
f.poly(inn, SHELL)
b.poly([(-x, y) for x, y in out][::-1], SHELL)
b.rect(-2.5, 0.75, 2.5, 1.6, HOLE)
b.rect(-2.2, 1.1, 2.2, 1.24, GOLD, 0.03)
for z in (-1.7, -1.2, -0.7):                             # grip lines, front and back
    level(m, H).rect(-2.3, -z - 0.12, 2.3, -z + 0.12, HOLE)
x0, y0, y1, z = 2.72, 0.3, H - 0.3, Z + 0.02
m.image_polygon([(-x0, y0, z), (x0, y0, z), (x0, y1, z), (-x0, y1, z)], ((-x0, y0, z), (x0, y0, z), (-x0, y1, z)), LABEL)
even(m, SHELL, EDGE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
