# SPDX-License-Identifier: GPL-3.0-or-later
"""Amiga CD32 (Commodore, 1993), low-poly, front to +Z.

30.8 x 7.7 x 20.6 cm. Measured on the photos Commons "Amiga-CD32-HFL.jpg" and
"-HFR.jpg", fitted together (2.3 pixels off in 1231). Signature features, in
this order:
  * the shape: a flat charcoal slab that slopes a little to the front, split
    lengthwise: the left half is one big lid, bent down at the front
  * the round cap on the lid, level, so that it stands out at the front, with
    the lens-shaped window; the white "32bit"
  * the right half: the grille of ridges, the AMIGA CD32 label in red and
    white, the hollow along the front with the oval button, two lights, the
    volume slider and the headphone socket
  * the smaller plinth under it all

The lid opens at the back; the disc goes on the hub, label up.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, left, level, loft, right, save_system  # noqa: E402

BODY = (99, 97, 99)           # charcoal
DARK = (24, 24, 24)           # the window, slots, seams
INNER = (66, 65, 66)          # under the lid, the plinth
RIDGE = (49, 48, 49)
CAP = (107, 105, 107)
WHITE = (239, 239, 239)
RED = (222, 40, 49)
SHINE = (107, 121, 132)       # the reflection in the window
SILVER = (181, 182, 181)
YELLOW = (231, 211, 41)

m = Model('amigacd32', 'console')
W, XS = 15.4, 0.93                                       # half the width, where it is split
ZB, YK = -10.82, 7.66                                    # the back
ZC, YC = 6.28, 6.26                                      # where the lid bends
ZF, YF, YL = 9.74, 4.74, 4.11                            # its front edge, top and bottom
YB = 1.76                                                # the body's lower edge
TH = YF - YL                                             # the lid's thickness
top = lambda z: YK + (YC - YK) * (z - ZB) / (ZC - ZB) if z <= ZC else YC + (YF - YC) * (z - ZC) / (ZF - ZC)      # noqa: E731
valley = [(ZB, YK), (6.4, top(6.4) + 0.03), (7.55, 5.12), (8.2, 5.0), (ZF, 4.8)]    # the right half's outline


def tilt(y0, z0, y1, z1):
    """a plane from its front edge (y0, z0) up to its back edge: a = x, b = the distance back"""
    return Plane(m, (0, y0, z0), (1, 0, 0), (0, y1 - y0, z1 - z0)), math.hypot(y1 - y0, z1 - z0)


# ---------------------------------------------------------------- the lower body
f = front(m, ZF)
f.rect(-W, YB, XS, YL, BODY, 0)
f.rect(XS, YB, W, 4.8, BODY, 0)
f.poly([(-12.4, 4.05), (-11.7, 3.1), (-2.9, 3.1), (-2.2, 4.05)], INNER, 0.02)      # the hollow for the fingers
f.rect(-11.6, 3.1, -3.0, 3.18, CAP, 0.03)
right(m, W).sheet([(-ZF, YB), (-ZB, YB)] + [(-z, y) for z, y in valley], [], BODY)
left(m, -W).sheet([(ZB, YB), (ZF, YB), (ZF, YL), (ZC, YC - TH), (ZB, YK - TH)], [], BODY)
b_ = back(m, ZB)
b_.rect(-W, YB, -XS, YK, BODY, 0)
b_.rect(-XS, YB, W, YK - TH, BODY, 0)
for pl, a0, a1 in ((front(m, 8.5), -14.3, 14.3), (back(m, -9.6), -14.3, 14.3), (right(m, 14.3), -8.5, 9.6), (left(m, -14.3), -9.6, 8.5)):
    pl.rect(a0, 0, a1, YB + 0.02, INNER, 0)              # the plinth

# ---------------------------------------------------------------- the right half
for (z1, y1), (z0, y0) in zip(valley, valley[1:]):
    m.polygon([(XS, y0, z0), (W, y0, z0), (W, y1, z1), (XS, y1, z1)], BODY, normal=(0, abs(z0 - z1), y1 - y0))
g, L = tilt(YC, ZC, YK, ZB)                              # its flat part: b = back from the bend
gb = lambda z: (ZC - z) * L / (ZC - ZB)                  # noqa: E731
for i in range(9):                                       # the ridges
    b = gb(1.9 - i * 0.76)
    g.rect(1.15, b - 0.17, W - 0.06, b + 0.17, RIDGE, 0.02)
g.rect(2.95, gb(4.85), 13.75, gb(2.1), INNER, 0.015)     # the label, a fine frame round it
g.rect(3.05, gb(4.75), 13.65, gb(2.2), BODY, 0.03)
for i, (a, w) in enumerate(((3.4, 1.05), (4.6, 1.25), (6.0, 0.4), (6.55, 1.05), (7.75, 1.05))):
    g.poly([(a, gb(4.05)), (a + w, gb(4.05)), (a + w + 0.2, gb(2.75)), (a + 0.2, gb(2.75))], RED, 0.045)
for a in (9.35, 10.6):
    g.rect(a, gb(4.05), a + 1.05, gb(2.75), WHITE, 0.045)
for a in (11.85, 12.65):
    g.rect(a, gb(3.4), a + 0.65, gb(2.75), RED, 0.045)
for i in range(9):                                       # the maker's name
    g.rect(6.6 + i * 0.75, gb(-8.3), 7.17 + i * 0.75, gb(-8.85 if i in (0, 6) else -8.75), WHITE, 0.03)
v, LV = tilt(5.12, 7.55, top(6.4) + 0.03, 6.4)           # the hollow's back slope
o = level(m, 5.62)                                       # the oval button bridges the hollow
bt = [(2.85 + 1.5 * math.cos(math.radians(t)), -7.0 + 1.15 * math.sin(math.radians(t))) for t in range(0, 360, 36)]
loft(m, [(x, 4.95, -y) for x, y in bt], [(2.85 + (x - 2.85) * 0.92, 5.62, 7.0 + (-y - 7.0) * 0.92) for x, y in bt], RIDGE)
o.poly([(2.85 + (x - 2.85) * 0.92, -7.0 + (y + 7.0) * 0.92) for x, y in bt], CAP)
for b in (0.35, 0.95):                                   # the lights
    v.rect(6.7, b, 8.2, b + 0.22, SILVER, 0.03)
v.rect(9.0, 0.25, 11.3, 0.95, DARK, 0.03)                # the volume slider
v.block(9.95, 0.0, 10.35, 1.45, 0.35, RIDGE)
v.disc(13.3, 0.62, 0.42, DARK, 0.03, seg=8)              # the headphone socket
v.disc(13.3, 0.62, 0.2, SILVER, 0.045, seg=6)
lp, LP = tilt(4.8, ZF, 5.0, 8.2)
for a, w in ((2.2, 1.3), (6.9, 0.5), (9.2, 1.9), (13.0, 0.6)):
    lp.rect(a, 0.75, a + w, 0.95, RIDGE, 0.02)

# ---------------------------------------------------------------- under the lid: the deck, the disc's well, the hub
DX, DZ, RW, YW = -7.2, -1.9, 6.45, 5.4                   # the well: middle, radius, floor
deck, LD = tilt(YC - TH, ZC, YK - TH, ZB)
db = lambda z: (ZC - z) * LD / (ZC - ZB)                 # noqa: E731
N = 18
circ = [(DX + RW * math.cos(2 * math.pi * i / N), DZ + RW * math.sin(2 * math.pi * i / N)) for i in range(N)]
deck.sheet([(-W, 0), (XS, 0), (XS, LD), (-W, LD)], [[(x, db(z)) for x, z in circ]], INNER)
m.polygon([(-W, YL, ZF), (XS, YL, ZF), (XS, YC - TH, ZC), (-W, YC - TH, ZC)], INNER, normal=(0, 1, 0.4))
loft(m, [(x, YW, z) for x, z in circ], [(x, top(z) - TH, z) for x, z in circ], RIDGE, inward=True)
lv = level(m, YW)
lv.poly([(x, -z) for x, z in circ][::-1], RIDGE)
lv.disc(DX, -DZ, 2.3, INNER, 0.01, seg=10)
lv.rect(DX - 0.9, -DZ - 5.0, DX + 0.9, -DZ - 1.2, DARK, 0.02)
lv.rect(DX - 0.35, -DZ - 3.4, DX + 0.35, -DZ - 2.6, SHINE, 0.03)
lv.stud(DX, -DZ, 0.66, 0.42, CAP, seg=8)
left(m, XS).sheet([(ZB, YK - TH), (ZC, YC - TH), (ZF, YL)] + [(z, y) for z, y in valley[::-1]], [], INNER)

# ---------------------------------------------------------------- the lid
with m.part('lid'):
    x1 = XS - 0.07
    m.polygon([(-W, YC, ZC), (x1, YC, ZC), (x1, YK, ZB), (-W, YK, ZB)], BODY, normal=(0, 1, 0))
    m.polygon([(-W, YF, ZF), (x1, YF, ZF), (x1, YC, ZC), (-W, YC, ZC)], BODY, normal=(0, 1, 0.4))
    m.polygon([(-W, YL + 0.05, ZF), (x1, YL + 0.05, ZF), (x1, YF, ZF), (-W, YF, ZF)], CAP, normal=(0, 0, 1))
    side = [(ZB, YK - TH + 0.05), (ZC, YC - TH + 0.05), (ZF, YL + 0.05), (ZF, YF), (ZC, YC), (ZB, YK)]
    left(m, -W).sheet(side, [], BODY)
    right(m, x1).sheet([(-z, y) for z, y in side][::-1], [], INNER)
    m.polygon([(-W, YK - TH + 0.05, ZB), (x1, YK - TH + 0.05, ZB), (x1, YK, ZB), (-W, YK, ZB)], BODY, normal=(0, 0, -1))
    m.polygon([(-W, YC - TH + 0.05, ZC), (x1, YC - TH + 0.05, ZC), (x1, YK - TH + 0.05, ZB), (-W, YK - TH + 0.05, ZB)], INNER, normal=(0, -1, 0))
    m.polygon([(-W, YL + 0.05, ZF), (x1, YL + 0.05, ZF), (x1, YC - TH + 0.05, ZC), (-W, YC - TH + 0.05, ZC)], INNER, normal=(0, -1, -0.4))
    un = lambda z, d: top(z) - TH + 0.05 - d             # noqa: E731  the lid's inside: the ring, the clamp
    for r, d, c, n in ((6.4, 0.01, RIDGE, 14), (1.7, 0.03, SILVER, 10), (1.2, 0.05, DARK, 8)):
        m.polygon([(DX + r * math.cos(2 * math.pi * i / n), un(DZ + r * math.sin(2 * math.pi * i / n), d), DZ + r * math.sin(2 * math.pi * i / n)) for i in range(n)], c, normal=(0, -1, 0))
    # the cap, level where the lid slopes
    PX, PZ, R0, R1 = -7.15, -1.8, 7.05, 6.65
    cy = lambda z: 7.42 - 0.035 * (z - PZ + R1)          # noqa: E731
    M = 20
    a = [(PX + R0 * math.cos(2 * math.pi * i / M), PZ + R0 * math.sin(2 * math.pi * i / M)) for i in range(M)]
    b = [(PX + R1 * math.cos(2 * math.pi * i / M), PZ + R1 * math.sin(2 * math.pi * i / M)) for i in range(M)]
    loft(m, [(x, top(z), z) for x, z in a], [(x, max(cy(z), top(z) + 0.03), z) for x, z in b], BODY)
    c = Plane(m, (PX, cy(PZ), PZ), (1, 0, 0), (0, 0.035, -1))
    c.poly([(x - PX, PZ - z) for x, z in b][::-1], CAP, 0.0)
    win = [(-6.3, -3.3), (-5.2, -4.8), (-3.0, -6.0), (0, -6.4), (3.0, -6.0), (5.2, -4.8), (6.3, -3.3), (3.3, -2.25), (0, -1.9), (-3.3, -2.25)]
    c.sheet(win, [], DARK, 0.02)
    c.poly([(0.2, -5.3), (1.2, -5.5), (3.4, -3.9), (1.6, -3.3)], SHINE, 0.03)
    c.poly([(-5.4, -3.4), (-3.9, -4.2), (-3.0, -3.7), (-4.6, -3.0)], RIDGE, 0.03)
    for x, w, h in ((-3.0, 1.1, 1.35), (-1.7, 1.1, 1.35), (-0.4, 1.1, 1.35), (0.9, 0.4, 1.35), (1.5, 1.0, 1.35)):       # "32bit"
        c.poly([(x, 0.0), (x + w, 0.0), (x + w + 0.12, h), (x + 0.12, h)], WHITE, 0.02)
    arc = [(-6.35, 1.75), (-3.3, 2.6), (0, 2.9), (3.3, 2.6), (6.35, 1.75)]
    for (x0, y0), (x1_, y1) in zip(arc, arc[1:]):
        c.poly([(x0, y0), (x1_, y1), (x1_, y1 + 0.09), (x0, y0 + 0.09)], RIDGE, 0.02)

# ---------------------------------------------------------------- the sockets: joysticks at the left, picture and sound at the back
l_ = left(m, -W)
for z in (-8.9, -5.4):
    l_.poly([(z, 2.3), (z + 2.0, 2.3), (z + 2.2, 3.4), (z - 0.2, 3.4)], SILVER, 0.02)
    l_.poly([(z + 0.15, 2.45), (z + 1.85, 2.45), (z + 2.0, 3.25), (z, 3.25)], DARK, 0.03)
    l_.rect(z + 0.3, 2.8, z + 1.7, 2.9, YELLOW, 0.04)
l_.disc(-1.4, 2.9, 0.55, DARK, 0.02, seg=8)
for a, c in ((14.4, WHITE), (13.2, RED), (12.0, YELLOW)):
    b_.disc(a, 3.2, 0.45, c, 0.02, seg=8)
b_.disc(10.6, 3.2, 0.5, DARK, 0.02, seg=8)
b_.disc(9.0, 3.2, 0.5, SILVER, 0.02, seg=8)
b_.rect(-8.5, 2.6, -6.6, 3.9, DARK)
even(m, BODY, INNER, RIDGE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = YW + 0.12
    print(save_system('amigacd32', [30, 32], [((DX, 19.0, 20.0), (-75, 0, 0)), ((DX, y + 8.0, DZ + 6.0), (-90, 0, 0)), ((DX, y, DZ + 6.0), (-90, 0, 0))],
                      parts={'lid': {'hinge': {'pivot': [DX, YK - TH + 0.05, ZB - 0.02], 'axis': [1, 0, 0], 'angle': -76}}},
                      steps=[{'time': 0.45, 'open': ['lid']}, {'time': 0.9, 'media': [0, 2]}, {'time': 0.45, 'close': ['lid']}]))
