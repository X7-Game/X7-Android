# SPDX-License-Identifier: GPL-3.0-or-later
"""TRS-80 Color Computer Program Pak, 10.4 x 7.35 x 1.9 cm, standing with the
label to +Z.

Measured on LaunchBox's straight photos of Football's front and back; the
width from the slot it fits. Signature features: a flat black box whose label
runs off its lower edge, with rounded corners at the top; the arrow above the
label that points into the computer; a notch in either side. The contacts are
at the TOP, behind a cover in the back: it goes in top first and the label
stays outside. The thickness is an estimate.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, loft  # noqa: E402

BLACK = (57, 56, 57)
EDGE = (82, 81, 82)
DEEP = (24, 24, 24)
PAPER = (239, 206, 57)

W, H, T, C = 5.2, 7.35, 0.95, 0.14
N0, N1, ND = 0.85, 2.1, 0.32              # the notches in the sides

m = Model('trs80coco', 'media', shell=[BLACK, EDGE, DEEP])


def ring(d):
    w, h = W - d, H - d
    return [(-w, d), (w, d), (w, N0), (w - ND, N0), (w - ND, N1), (w, N1), (w, h - 0.12), (w - 0.12, h), (-w + 0.12, h), (-w, h - 0.12), (-w, N1), (-w + ND, N1), (-w + ND, N0), (-w, N0)]


def at(d, z):
    return [(x, y, z) for x, y in ring(d)]


front(m, T).sheet(ring(C), [], BLACK)
back(m, -T).sheet([(-x, y) for x, y in reversed(ring(C))], [], BLACK)
out, inn = ring(0), ring(C)
for z, s in ((T, 1), (-T, -1)):
    for i in range(14):
        j = (i + 1) % 14
        dx, dy = out[j][0] - out[i][0], out[j][1] - out[i][1]
        m.polygon([(*inn[i], z), (*inn[j], z), (*out[j], z - s * C), (*out[i], z - s * C)], EDGE, normal=(dy, -dx, s * (abs(dx) + abs(dy))))
for i in range(14):
    j = (i + 1) % 14
    dx, dy = out[j][0] - out[i][0], out[j][1] - out[i][1]
    m.polygon([(*out[i], T - C), (*out[j], T - C), (*out[j], C - T), (*out[i], C - T)], BLACK, normal=(dy, -dx, 0))
# the label, cut at its two upper corners, on a dark edge
f = front(m, T)
LX, LY0, LY1, LC = 4.48, 0.16, 4.9, 0.36
f.poly([(-LX - 0.08, LY0), (LX + 0.08, LY0), (LX + 0.08, LY1 - LC), (LX - LC, LY1 + 0.08), (-LX + LC, LY1 + 0.08), (-LX - 0.08, LY1 - LC)], DEEP, 0.02)
m.image_polygon([(-LX, LY0, T + 0.04), (LX, LY0, T + 0.04), (LX, LY1 - LC, T + 0.04), (LX - LC, LY1, T + 0.04), (-LX + LC, LY1, T + 0.04), (-LX, LY1 - LC, T + 0.04)],
                ((-LX, LY0, T), (LX, LY0, T), (-LX, LY1, T)), PAPER, normal=(0, 0, 1))
f.poly([(-1.2, 5.45), (1.2, 5.45), (0, 6.65)], EDGE, 0.02)           # the arrow, a raised triangle
f.poly([(-1.02, 5.52), (1.02, 5.52), (0, 6.54)], BLACK, 0.04)
# the back: the cover over the contacts with its screw, the step below it
b = back(m, -T)
b.rect(-4.25, 3.55, 4.25, 3.75, DEEP)
b.rect(-4.0, 5.02, 4.0, 5.14, DEEP)
for x in (-4.06, 3.94):
    b.rect(x, 5.02, x + 0.12, H - C, DEEP)
b.disc(0, 5.8, 0.26, DEEP, seg=6)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
