# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 3DS (CTR-001, 2011) in Aqua Blue, open, low-poly, front to +Z.

13.4 x 7.4 x 2.1 cm closed. Measured on the photos Commons
"Nintendo-3DS-AquaOpen.jpg", "Nintendo3DSAqua.png", "Nintendo 3DS - back
ports.jpg" and "Nintendo 3DS - L button.jpg". Signature features, in this
order:
  * three layers, a different blue each: the bright turquoise bottom, the
    dark aqua middle, the lid, glossy black inside
  * the thick hinge bar right across, in the body's colour
  * the wide upper screen in the black lid, a round camera over it, six
    little holes for each speaker, the silver 3D slider on the right edge
  * the lower screen in its sunken frame, the pale Circle Pad in its ring
    over the small cross, four aqua buttons, the square power button
  * at the back the dark metallic strip with the card slot left of the middle
    (seen from the front), L and R in turquoise at its ends

The game card goes in label down.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, level, save_system  # noqa: E402

AQUA = (0, 125, 148)          # the middle layer, the hinge, the buttons
PALE = (49, 206, 206)         # the bottom layer, L and R
SHADE = (0, 77, 99)           # the sunken frame, seams, the pad's ring
BLACK = (24, 24, 28)          # the lid's inside, screen surrounds, slots
METAL = (107, 85, 82)         # the strip at the back
WHITE = (247, 247, 247)       # the lit screens
GREY = (189, 194, 202)        # the Circle Pad, the slider, what is on the screens
BLUE = (74, 158, 222)
ORANGE = (247, 158, 41)
GREEN = (115, 198, 82)
RED = (222, 65, 57)

m = Model('3ds', 'console')
X, ZF, ZB = 6.7, 3.7, -3.7
YB, YT = 0.55, 1.28                                      # the bottom layer's top, the face


def slab(r0, r1, x, z0, z1):
    """a plan outline (a, b = -z): corners r0 at the back, r1 at the front"""
    return [(-x + r1, -z1), (x - r1, -z1), (x - 0.3 * r1, -z1 + 0.3 * r1), (x, -z1 + r1), (x, -z0 - r0), (x - r0, -z0),
            (-x + r0, -z0), (-x, -z0 - r0), (-x, -z1 + r1), (-x + 0.3 * r1, -z1 + 0.3 * r1)]


# ---------------------------------------------------------------- the bottom half
o = slab(0.4, 0.8, X, ZB, ZF)
g = level(m, 0.0)
g.raise_(o, YB, PALE, top=False, skip=(5,))
i_ = slab(0.4, 0.75, X - 0.08, ZB, ZF - 0.08)
g.raise_(i_, YT - YB - 0.15, AQUA, base=YB, top=False, skip=(5,))
g.raise_(i_, 0.15, AQUA, base=YT - 0.15, inset=0.15)
SX, S0, S1, SC = 1.86, 0.34, 0.8, -2.55                  # the card slot: half width, bottom, top, middle
w = back(m, ZB)
w.sheet([(-X + 0.4, 0), (X - 0.4, 0), (X - 0.4, YT - 0.15), (-X + 0.4, YT - 0.15)], [(-SC - SX, S0, -SC + SX, S1)], METAL)
w.well(-SC - SX, S0, -SC + SX, S1, 3.5, BLACK)
w.rect(-1.15, 0.36, -0.2, 0.76, BLACK)                   # the power socket, the infrared window
w.rect(4.75, 0.4, 5.1, 0.74, BLACK)
for s in (-1, 1):                                        # L and R round the back corners
    x0, x1 = sorted((s * 4.9 if s > 0 else s * 5.25, s * (X + 0.05)))
    m.box(x0, 0.3, ZB - 0.05, x1, YT - 0.1, ZB + 0.6, PALE, faces={'bottom': None, 'front': None})
front(m, ZF - 0.08).rect(-0.2, 0.7, 0.2, 1.0, BLACK)     # the headphone socket
t = level(m, YT)
t.rect(-3.62, -2.98, 3.62, 2.85, SHADE)                  # the frame: a dark line round a panel in the body's colour
t.rect(-3.5, -2.86, 3.5, 2.85, AQUA, 0.03)
t.rect(-3.2, -2.06, 3.2, 2.72, BLACK, 0.04)
t.rect(-3.07, -1.93, 3.07, 2.6, WHITE, 0.05)             # the touch screen, lit: the HOME menu
for i, c in enumerate((BLUE, ORANGE, GREEN, RED, GREY, BLUE)):
    a, b = -2.55 + (i % 3) * 1.85, 0.75 - (i // 3) * 1.6
    t.rect(a, b, a + 1.35, b + 1.3, c, 0.06)
t.rect(-3.07, -1.93, 3.07, -1.45, GREY, 0.06)
for x in (-2.1, 0.0, 2.1):                               # SELECT, HOME, START
    t.rect(x - 0.4, -2.62, x + 0.4, -2.4, SHADE, 0.04)
t.disc(-5.07, 1.45, 1.12, SHADE, seg=10)                 # the Circle Pad in its ring
t.stud(-5.07, 1.45, 0.8, 0.14, GREY, base=0.02, inset=0.06)
cx, cb, a, l = -5.15, -1.35, 0.31, 0.95                  # the cross
t.raise_([(cx - a, cb - l), (cx + a, cb - l), (cx + a, cb - a), (cx + l, cb - a), (cx + l, cb + a), (cx + a, cb + a), (cx + a, cb + l),
          (cx - a, cb + l), (cx - a, cb + a), (cx - l, cb + a), (cx - l, cb - a), (cx - a, cb - a)], 0.16, SHADE, skip=(6,), top=AQUA)
for dx, db in ((0, 0.8), (0.86, 0), (0, -0.8), (-0.86, 0)):
    t.disc(5.02 + dx, 1.55 + db, 0.46, SHADE, seg=6)
    t.stud(5.02 + dx, 1.55 + db, 0.38, 0.14, AQUA, seg=6, inset=0.05, skip=(1, 2), base=0.02)
t.rect(3.95, -2.55, 4.55, -1.95, SHADE)                  # power
t.rect(4.03, -2.47, 4.47, -2.03, PALE, 0.03)

# ---------------------------------------------------------------- the hinge bar
HY, HZ, HR = YT + 0.12, ZB + 0.42, 0.46
pts = [(HY + HR * math.sin(math.radians(q)), HZ + HR * math.cos(math.radians(q))) for q in (-20, 30, 80, 130, 180, 230)]
for x0, x1, c in ((-X + 0.12, -X + 0.75, AQUA), (-X + 0.8, X - 0.8, AQUA), (X - 0.75, X - 0.12, AQUA)):
    for (y0, z0), (y1, z1) in zip(pts, pts[1:]):
        m.polygon([(x0, y0, z0), (x1, y0, z0), (x1, y1, z1), (x0, y1, z1)], c, normal=(0, (y0 + y1) / 2 - HY, (z0 + z1) / 2 - HZ))
for s in (-1, 1):
    m.polygon([(s * (X - 0.12), y, z) for y, z in pts], AQUA, normal=(s, 0, 0))

# ---------------------------------------------------------------- the lid
A = math.radians(58)                                     # how far it leans, from flat
F = Plane(m, (0, HY + 0.32, HZ - 0.1), (1, 0, 0), (0, math.sin(A), -math.cos(A)))
B0, B1, TH = -0.1, 7.0, 0.75
q = [(-X, B0), (X, B0), (X, B1 - 0.75), (X - 0.22, B1 - 0.22), (X - 0.75, B1), (-X + 0.75, B1), (-X + 0.22, B1 - 0.22), (-X, B1 - 0.75)]
F.raise_(q, 0.14, AQUA, base=-0.14, inset=0.14, top=BLACK)                      # the rim round the black inside
F.raise_(q, TH - 0.34, AQUA, base=-TH + 0.2, top=False)
R = Plane(m, F.at(0, 0, -TH + 0.2), (-1, 0, 0), F.v)     # the glossy back
R.raise_([(-x, b) for x, b in q], 0.2, SHADE, inset=0.35)
for x in (-0.9, 0.9):
    R.disc(x, 6.0, 0.3, BLACK, 0.22, seg=8)
F.rect(-3.84, 1.0, 3.84, 5.61, WHITE, 0.02)              # the upper screen, lit
F.rect(-3.84, 1.0, 3.84, 2.1, GREY, 0.03)
F.rect(-1.05, 2.4, 1.05, 4.5, BLUE, 0.03)
F.rect(-0.6, 2.85, 0.6, 4.05, WHITE, 0.04)
F.disc(0, 6.2, 0.24, GREY, 0.02, seg=8)                  # the camera
for s in (-1, 1):                                        # the speaker holes
    for x, y in ((0, 0.42), (0, -0.42), (0.4, 0.21), (0.4, -0.21), (-0.4, 0.21), (-0.4, -0.21)):
        F.rect(s * 5.35 + x - 0.09, 3.7 + y - 0.09, s * 5.35 + x + 0.09, 3.7 + y + 0.09, METAL)
F.rect(6.22, 1.7, 6.46, 3.2, METAL)                      # the 3D slider
F.rect(6.2, 2.5, 6.5, 2.95, GREY, 0.04)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = (S0 + S1) / 2
    path = [((SC, y + 3.4, ZB - 6.0), (0, 180, 0)), ((SC, y + 1.0, ZB - 5.2), (45, 180, 0)), ((SC, y, ZB - 3.9), (90, 180, 0)),
            ((SC, y, ZB + 3.2), (90, 180, 0))]
    print(save_system('3ds', [152, 22], path, steps=[{'time': 0.7, 'media': [0, 2]}, {'time': 0.6, 'media': [2, 3]}]))
