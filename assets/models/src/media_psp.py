# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PSP UMD (Universal Media Disc), standing upright, label to +Z.

Real size 6.4 x 6.3 x 0.42 cm: a flat, almost square case of smoke-grey
plastic round a 6 cm optical disc, with one chamfered top corner and rounded
others, and a stepped notch low on one edge (the part the PSP's drive grips).
The label is the picture area, on the upper part of the front face; below it
the round disc window shows the silver disc. The back has its own, larger
round window.

Insertion: into the bay in the back of the PSP behind the door, label facing
out (toward the back of the console), so the model is turned 180 degrees
about Y.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

CASE = (92, 94, 106)         # smoke-grey plastic
CASE_L = (130, 132, 146)     # frame round the label, rims
CASE_D = (46, 48, 58)        # window rim, back panel, notch
DISC = (190, 194, 206)       # the disc seen through the windows
HUB = (70, 72, 84)           # the hub of the disc
LABEL = (226, 222, 206)      # plain label paper (picture fallback)

W2, H, T2 = 3.2, 6.3, 0.21   # half width, height, half thickness

m = Model('psp', 'media', shell=[CASE, CASE_L, CASE_D])


def circle(cx, cy, r, n=12):
    return [(cx + r * math.cos(2 * math.pi * i / n), cy + r * math.sin(2 * math.pi * i / n)) for i in range(n)]


# ---- the case: chamfered top left, rounded top right and bottom corners, a notch in the right edge
outline = [(-W2 + 0.25, 0), (W2 - 0.25, 0), (W2, 0.25), (W2, 1.5), (W2 - 0.3, 1.5), (W2 - 0.3, 2.3), (W2, 2.3),
           (W2, H - 0.5), (W2 - 0.15, H - 0.15), (W2 - 0.5, H), (-W2 + 1.0, H), (-W2, H - 1.0), (-W2, 0.25)]
m.extrude_xy(outline, -T2, T2, CASE, back=CASE_D, side=CASE_D)

# ---- the front: a frame, the label (picture area), the disc window
m.decal_xy(Model.rounded_rect(-2.95, 2.05, 2.95, 6.0, 0.3, 1), T2, CASE_L, lift=0.015)
m.image_xy(-2.8, 2.2, 2.8, 5.85, T2, fallback=LABEL, lift=0.03,
           outline=Model.rounded_rect(-2.8, 2.2, 2.8, 5.85, 0.2, 1))
m.decal_xy(circle(0, 1.12, 0.88), T2, CASE_D, lift=0.015)
m.decal_xy(circle(0, 1.12, 0.72), T2, DISC, lift=0.03)
m.decal_xy(circle(0, 1.12, 0.22, 8), T2, HUB, lift=0.045)

# ---- the back: the round window onto the disc
m.polygon([(x, y, -T2 - 0.015) for x, y in circle(0, 3.15, 2.0, 16)], CASE_D, normal=(0, 0, -1))
m.polygon([(x, y, -T2 - 0.03) for x, y in circle(0, 3.15, 1.7, 16)], DISC, normal=(0, 0, -1))
m.polygon([(x, y, -T2 - 0.045) for x, y in circle(0, 3.15, 0.3, 8)], HUB, normal=(0, 0, -1))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
