# SPDX-License-Identifier: GPL-3.0-or-later
"""Atari Jaguar game cartridge, low-poly: 10.8 x 8.84 x 1.8 cm, standing,
label to the front.

Measured on the Commons photo "Atari-Jaguar-CD-Memory-Track-Cart.jpg" (the
same shell) and scaled to the published size over all; 10.8 is the handle's
length, the slab under it is narrower:
  * the HANDLE: a round bar 1.8 cm thick, longer than the slab is wide, its
    ends a little thicker than its middle, on a narrower neck
  * the slab, 10.2 x 7.0 cm, with a raised frame round its sides and top
  * in the frame the label, 9.45 x 4.42 cm, its upper corners rounded, and
    under it a ribbed band that takes the lowest 2.1 cm
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, loft  # noqa: E402

SHELL = (66, 65, 66)
HANDLE = (74, 73, 74)
BAND = (49, 48, 49)           # between the ribs
SEAM = (24, 24, 24)
LABEL = (150, 40, 40)

W, H = 5.09, 6.98             # half the slab's width, its height
ZF, ZB = 0.8, -0.8
LW, L0, L1 = 4.72, 2.14, 6.56 # the label: half its width, bottom, top
R = 0.34                      # its rounded corners

m = Model('jaguar', 'media', shell=[SHELL, HANDLE])

# ---- the slab: sides, top, back
f = front(m, ZF)
corner = [(LW - R + R * math.cos(math.radians(a)), L1 - R + R * math.sin(math.radians(a))) for a in (0, 45, 90)]
inner = corner + [(-x, y) for x, y in corner[::-1]]                            # the label's upper edge, right to left
f.poly([(LW, 0), (W, 0), (W, H), (LW, L1 - R)], SHELL)                         # the frame
f.poly([(-LW, 0), (-LW, L1 - R), (-W, H), (-W, 0)], SHELL)
f.sheet([(LW, L1 - R), (W, H), (-W, H), (-LW, L1 - R)] + inner[1:-1][::-1], [], SHELL)
rim = [(LW, 0)] + inner + [(-LW, 0)]
loft(m, [(x, y, ZF) for x, y in rim], [(x, y, ZF - 0.1) for x, y in rim], BAND, closed=False, inward=True)
for s in (-1, 1):
    m.polygon([(s * W, 0, ZF), (s * W, 0, ZB), (s * W, H, ZB), (s * W, H, ZF)], SHELL, normal=(s, 0, 0))
    m.polygon([(s * (W + 0.02), 0, 0.05), (s * (W + 0.02), 0, -0.07), (s * (W + 0.02), H, -0.07), (s * (W + 0.02), H, 0.05)], SEAM, normal=(s, 0, 0))
m.polygon([(-W, H, ZF), (W, H, ZF), (W, H, ZB), (-W, H, ZB)], SHELL, normal=(0, 1, 0))
b = back(m, ZB)
b.poly([(-W, 0), (W, 0), (W, H), (-W, H)], SHELL)
b.rect(-4.4, 0.0, 4.4, 1.9, BAND)
for x in (-3.9, 3.9):
    b.disc(x, 5.9, 0.28, SEAM, seg=6)

# ---- the label and the ribbed band, in the frame
m.image_xy(-LW, L0, LW, L1, ZF - 0.1, fallback=LABEL, lift=0.0, outline=[(-LW, L0), (LW, L0)] + inner)
f = front(m, ZF - 0.1)
f.rect(-LW, 0, LW, L0, BAND, 0)
for k in range(7):
    y = 0.1 + 0.293 * k
    f.rect(-LW, y, LW, y + 0.16, SHELL)

# ---- the neck and the handle
for z, n in ((0.45, 1), (-0.45, -1)):
    m.polygon([(-4.8, H, z), (4.8, H, z), (4.8, H + 0.5, z), (-4.8, H + 0.5, z)], SHELL, normal=(0, 0, n))
N = 10
ring = lambda x, r: [(x, 7.94 + r * math.sin(2 * math.pi * (i + 0.5) / N), r * math.cos(2 * math.pi * (i + 0.5) / N)) for i in range(N)]   # noqa: E731
rings = [ring(-5.4, 0.74), ring(-5.24, 0.9), ring(0, 0.85), ring(5.24, 0.9), ring(5.4, 0.74)]
for p, q in zip(rings, rings[1:]):
    loft(m, p, q, HANDLE)
m.polygon(rings[0], HANDLE, normal=(-1, 0, 0))
m.polygon(rings[-1], HANDLE, normal=(1, 0, 0))
even(m, SHELL, HANDLE, BAND)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
