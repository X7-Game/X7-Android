# SPDX-License-Identifier: GPL-3.0-or-later
"""The plug of a USB cable (type B), 1.7 x 6.2 x 1.5 cm, standing on its
metal end with the label to +Z.

A P/ECE has no cartridge: its games were sent to it from a computer through
its USB socket, so the cable's plug is the medium here, and the game's
picture is on a label on the plug's grip. Signature features: the square
metal end with two slanted corners, the black moulded grip, the ribbed
sleeve where the cable leaves it, and a short piece of cable.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import level, loft, ngon  # noqa: E402

GRIP = (57, 56, 61)
CABLE = (41, 40, 41)
METAL = (181, 186, 189)
WHITE = (231, 231, 231)
LABEL = (222, 219, 206)

m = Model('piece', 'media', shell=[GRIP])
SH = [(-0.6, -0.54), (0.6, -0.54), (0.6, 0.3), (0.38, 0.54), (-0.38, 0.54), (-0.6, 0.3)]     # the metal end, from below: x, z
t = level(m, 0)
pts = [(x, -z) for x, z in SH]
t.walls(pts, 0, 1.2, METAL)
level(m, 0.02).poly(pts[::-1], WHITE, 0)                   # the block inside the open end
m.box(-0.85, 1.2, -0.75, 0.85, 3.5, 0.75, GRIP)
m.image_xy(-0.7, 1.4, 0.7, 3.3, 0.75, fallback=LABEL, lift=0.01)
a = [(x, 3.5, z) for x, z in ngon(0, 0, 0.62, 6)]
b = [(x, 4.4, z) for x, z in ngon(0, 0, 0.34, 6)]
c = [(x, 6.2, z) for x, z in ngon(0, 0, 0.26, 6)]
loft(m, a, b, GRIP)
loft(m, [(x, 4.4, z) for x, z in ngon(0, 0, 0.26, 6)], c, CABLE)
m.polygon(c, CABLE, normal=(0, 1, 0))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
