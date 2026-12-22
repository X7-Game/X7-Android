# SPDX-License-Identifier: GPL-3.0-or-later
"""TI-99/4A Command Module, 10.4 x 2.2 x 6.8 cm, lying as it goes into the
computer: the label is on its front edge, facing +Z.

Measured on Commons "TI Command Module Gehäuse.jpg" (from above) and on
LaunchBox photos of Parsec and Return to Pirate's Isle. Signature features: a
low black block with a bevelled front, the narrower, lower back half that goes
into the slot, and the long label strip along the front.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front  # noqa: E402

BLACK = (57, 56, 57)
SEAM = (24, 24, 24)
HOLE = (14, 14, 16)
GOLD = (222, 178, 72)
PAPER = (206, 48, 90)         # plain label (picture fallback)

F, B, W, NW = 3.4, -3.4, 5.2, 4.85
FRONT = [(F, 0), (F, 1.6), (2.35, 2.2), (-0.1, 2.2), (-0.1, 0)]             # (z, y): the front half's profile
REAR = [(-0.1, 0), (-0.1, 1.65), (-3.0, 1.65), (B, 1.3), (B, 0)]

m = Model('ti994a', 'media', shell=[BLACK])
for prof, w in ((FRONT, W), (REAR, NW)):
    n = len(prof)
    for i in range(n - 1):
        (z0, y0), (z1, y1) = prof[i], prof[i + 1]
        if prof is REAR and i in (0, 3) or prof is FRONT and i == 0:
            continue
        nz, ny = (y1 - y0) * -1, (z1 - z0)
        nrm = (0, abs(ny), nz * (1 if ny < 0 else -1)) if y1 != y0 and z1 != z0 else ((0, 1, 0) if y1 == y0 else (0, 0, 1 if prof is FRONT and i == 0 else -1))
        if y1 != y0 and z1 != z0:
            nrm = (0, 1, 0.6 if prof is FRONT else -0.6)
        m.polygon([(-w, y0, z0), (w, y0, z0), (w, y1, z1), (-w, y1, z1)], BLACK, normal=nrm)
    for s in (-1, 1):
        m.polygon([(s * w, y, z) for z, y in prof], BLACK, normal=(s, 0, 0))
        m.polygon([(s * (w + 0.02), y, z) for z, y in ((prof[0][0], 0.42), (prof[0][0], 0.52), (prof[-1][0], 0.52), (prof[-1][0], 0.42))], SEAM, normal=(s, 0, 0))
f = front(m, F)
f.rect(-W, 0, W, 1.6, BLACK, 0)
f.rect(-4.7, 0.18, 4.7, 1.5, SEAM, 0.02)
m.image_xy(-4.6, 0.24, 4.6, 1.44, F + 0.04, fallback=PAPER)
b = back(m, B)                                            # the open end with the board's contacts
b.rect(-NW, 0, NW, 1.3, BLACK, 0)
b.rect(-2.6, 0.35, 2.6, 1.0, HOLE)
for i in range(7):
    b.rect(-2.2 + i * 0.64, 0.5, -1.76 + i * 0.64, 0.72, GOLD, 0.04)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
