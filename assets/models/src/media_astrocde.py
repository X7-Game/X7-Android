# SPDX-License-Identifier: GPL-3.0-or-later
"""Bally Videocade, the Astrocade's cassette (1978), 10.0 x 6.3 x 1.3 cm,
standing with the label upright; its contact end is the top, as it goes in.

Measured on Bally Alley's 300 dpi scans (ballyalley.com, cartridge pictures);
the thickness, that of an audio cassette in its size, is an estimate.
Signature features: the black grained shell of a tape cassette, the wide
label with round corners in its recess, nearer to the lower edge.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, level, loft, rect  # noqa: E402

SHELL = (57, 56, 57)
FACE = (66, 65, 66)
RECESS = (24, 24, 24)
LABEL = (239, 239, 231)       # plain label (picture fallback)
GOLD = (222, 186, 82)
SCREW = (132, 130, 132)

W, H, T = 5.0, 6.3, 0.65
m = Model('astrocde', 'media', shell=[SHELL, FACE])
c = 0.28
out = [(W - c, 0), (W, c), (W, H - c), (W - c, H), (-W + c, H), (-W, H - c), (-W, c), (-W + c, 0)]
inn = [(x * 0.982, (y - H / 2) * 0.972 + H / 2) for x, y in out]
loft(m, [(x, y, -T + 0.08) for x, y in out], [(x, y, T - 0.08) for x, y in out], SHELL)
loft(m, [(x, y, T - 0.08) for x, y in out], [(x, y, T) for x, y in inn], SHELL)
loft(m, [(x, y, -T) for x, y in inn], [(x, y, -T + 0.08) for x, y in out], SHELL)
f, b = front(m, T), back(m, -T)
LX, L0, L1 = 4.45, 0.6, 4.72                             # the label's recess
f.sheet(inn, [(-LX, L0, LX, L1)], FACE)
f.well(-LX, L0, LX, L1, 0.06, RECESS, RECESS)
b.poly([(-x, y) for x, y in inn][::-1], FACE)
for x, y in ((-4.4, 0.6), (4.4, 0.6), (0, 3.1), (-4.4, 5.7), (4.4, 5.7)):
    b.disc(x, y, 0.2, SCREW, seg=6)
# the label
lx, y0, y1, r, z = 4.33, 0.7, 4.62, 0.2, T - 0.04
pts = [(-lx + r, y0), (lx - r, y0), (lx, y0 + r), (lx, y1 - r), (lx - r, y1), (-lx + r, y1), (-lx, y1 - r), (-lx, y0 + r)]
m.image_polygon([(x, y, z) for x, y in pts], ((-lx, y0, z), (lx, y0, z), (-lx, y1, z)), LABEL)
# the contact end
t = level(m, H)
t.rect(-3.6, -0.42, 3.6, 0.3, RECESS, 0.02)
t.rect(-3.2, -0.1, 3.2, 0.02, GOLD, 0.03)
even(m, SHELL, FACE, RECESS, SCREW)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
