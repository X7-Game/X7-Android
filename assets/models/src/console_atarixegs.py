# SPDX-License-Identifier: GPL-3.0-or-later
"""Atari XE Game System (1987), low-poly, front to +Z.

34 x 20.6 x 6 cm. Measured on the photos Commons "Atari XEGS.jpg" and "Atari
XEGS-7941.jpg", fitted together (1.3 pixels off in 1231); its scale is the
slot's, which takes a 6.9 cm cartridge. Signature features, in this order:
  * the shape: a flat pale grey slab with a lower ledge along the front,
    overhanging a smaller base
  * the diagonal: the ribbed triangle over the whole left back corner, cut at
    exactly 45 degrees
  * the slot along that diagonal, in a wedge-shaped hollow: the cartridge
    stands at 45 degrees and its label stays in view
  * the pastel round buttons: four in the ledge (green, yellow, orange,
    lilac) and the light green power button in its own triangle
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, left, level, loft, right, save_system  # noqa: E402

BODY = (206, 207, 198)
EDGE = (189, 190, 181)
BASE = (173, 174, 165)
RIB = (140, 142, 132)         # the grooves between the ribs, embossed lettering
DARK = (24, 24, 24)
SEAM = (82, 81, 82)
MINT, LEMON, PEACH, LILAC, LIME = (165, 214, 198), (247, 231, 140), (247, 186, 156), (206, 182, 222), (198, 239, 173)
METAL = (198, 198, 198)
RED = (198, 57, 49)

m = Model('atarixegs', 'console')
W, ZB, ZF = 17.0, -11.0, 9.75
YD, YR, YP, YL = 5.5, 6.0, 5.15, 3.5                     # deck, ribs, power triangle, the lip's lower edge
ZS, D = 4.6, -10.9                                       # the step to the ledge; the diagonal is x + z = D
R = math.sqrt(0.5)
E, N = (R, 0, -R), (R, 0, R)                             # along the diagonal, and across it to the front
CX, CZ, SL = -3.5, D + 3.5, 3.62                         # the slot: its middle on the diagonal, half its length
at = lambda s, t: (CX + (s + t) * R, CZ + (t - s) * R)   # noqa: E731  (x, z) of a place along and across
TF, TS, YW = 6.7, 2.36, 3.0                              # the hollow: its far edge, the slot's width, its floor

# ---------------------------------------------------------------- the deck, the ledge, the rim
d = level(m, YD)
hollow = [at(-SL, 0), at(-SL, TF), at(SL, TF), at(SL, 0)]
deck = [(-10.7, D + 10.7)] + hollow + [(D - ZB - 0.4, ZB + 0.4), (W - 0.4, ZB + 0.4), (W - 0.4, ZS), (-5.75, ZS)]
d.sheet([(x, -z) for x, z in deck], [], BODY)
d.rect(-W + 0.4, -ZS, -15.6, -ZB - 0.4, BODY, 0)


def strip(a, b, x0, x1, color, h=0.0):
    """between two (z, y) points, from x0 to x1"""
    (z0, y0), (z1, y1) = a, b
    Plane(m, (0, y0, z0), (1, 0, 0), (0, y1 - y0, z1 - z0)).rect(x0, 0, x1, math.hypot(y1 - y0, z1 - z0), color, h)


strip((4.95, 4.86), (ZS, YD), -5.75, W - 0.4, EDGE)      # the step
strip((4.95, 4.86), (ZS, YP), -15.6, -5.75, EDGE)
strip((4.95, 4.86), (ZS, YD), -W + 0.4, -15.6, EDGE)
strip((ZF - 0.3, 4.65), (4.95, 4.86), -W + 0.25, W - 0.25, BODY)     # the ledge
strip((ZF, 4.25), (ZF - 0.3, 4.65), -W, W, BODY)
front(m, ZF).rect(-W, YL, W, 4.25, EDGE, 0)
back(m, ZB).rect(-W, YL, W, 5.05, EDGE, 0)
m.polygon([(-W, 5.05, ZB), (W, 5.05, ZB), (W - 0.4, YD, ZB + 0.4), (-W + 0.4, YD, ZB + 0.4)], EDGE, normal=(0, 1, -1))
for s in (-1, 1):
    pl = right(m, W) if s > 0 else left(m, -W)
    side = [(-ZF, YL), (-ZB, YL), (-ZB, 5.05), (-4.95, 5.05), (-4.95, 4.76), (-ZF + 0.3, 4.55), (-ZF, 4.25)]
    pl.sheet(side if s > 0 else [(-a, b) for a, b in side][::-1], [], EDGE)
    m.polygon([(s * W, 5.05, 4.95), (s * W, 5.05, ZB), (s * (W - 0.4), YD, ZB + 0.4), (s * (W - 0.4), YD, ZS)], BODY, normal=(s, 1, 0))
    m.polygon([(s * W, 4.76, 4.95), (s * W, 5.05, 4.95), (s * (W - 0.4), YD, ZS), (s * (W - 0.4), 4.86, 4.95)], EDGE, normal=(0, 0, 1))
    m.polygon([(s * W, 4.55, ZF - 0.3), (s * W, 4.76, 4.95), (s * (W - 0.25), 4.86, 4.95), (s * (W - 0.25), 4.65, ZF - 0.3)], BODY, normal=(s, 1, 0))
    m.polygon([(s * W, 4.25, ZF), (s * W, 4.55, ZF - 0.3), (s * (W - 0.25), 4.65, ZF - 0.3)], BODY, normal=(s, 1, 1))
    pl.rect(-ZF if s > 0 else ZB, 4.13, -ZB if s > 0 else ZF, 4.2, SEAM)
front(m, ZF).rect(-W, 4.13, W, 4.2, SEAM)
back(m, ZB).rect(-W, 4.13, W, 4.2, SEAM)

# ---------------------------------------------------------------- the ribbed triangle
XL, ZR = -15.6, ZB + 0.4
r = level(m, YR)
c = D - 0.7                                              # its upper edge is x + z = c
r.poly([(XL, -(c - XL)), (c - ZR, -ZR), (XL, -ZR)], BODY)
m.polygon([(XL, YD, D - XL), (D - ZR, YD, ZR), (c - ZR, YR, ZR), (XL, YR, c - XL)], BODY, normal=(1, 1, 1))
left(m, XL).poly([(ZR, YD), (D - XL, YD), (c - XL, YR), (ZR, YR)], EDGE)
back(m, ZR).poly([(-(D - ZR), YD), (-XL, YD), (-XL, YR), (-(c - ZR), YR)], EDGE)
for i in range(10):
    k = c - 0.6 - i * 1.42
    r.poly([(XL, -(k - XL)), (k - ZR, -ZR), (k - 0.62 - ZR, -ZR), (XL, -(k - 0.62 - XL))], RIB, 0.02)

# ---------------------------------------------------------------- the slot in its hollow
wall = Plane(m, (CX, 0, CZ), E, (0, 1, 0))
wall.rect(-SL, YW, SL, YD, BASE, 0)
for s, v in ((-1, (-R, 0, -R)), (1, (R, 0, R))):         # the two sides
    x, z = at(s * SL, 0)
    pts = [(0, YW), (TS, YW), (TF, YD), (0, YD)]
    Plane(m, (x, 0, z), v, (0, 1, 0)).poly([(-a, b) for a, b in pts][::-1] if s < 0 else pts, EDGE)
(x0, z0), (x1, z1), (x2, z2), (x3, z3) = at(-SL, TS), at(SL, TS), at(SL, TF), at(-SL, TF)
m.polygon([(x0, YW, z0), (x1, YW, z1), (x2, YD, z2), (x3, YD, z3)], BODY, normal=(0, 1, 0))
k = Plane(m, (CX, YW, CZ), E, (-R, 0, -R))
k.well(-SL, -TS, SL, 0, YW - 0.9, DARK)

# ---------------------------------------------------------------- the power button in its triangle
p = level(m, YP)
p.poly([(-15.6, -ZS), (-5.75, -ZS), (-10.7, -(D + 10.7)), (-15.6, -(D + 15.6))], BODY)
for (xa, za), (xb, zb) in (((-15.6, D + 15.6), (-10.7, D + 10.7)), ((-10.7, D + 10.7), (-5.75, ZS))):
    m.polygon([(xa, YP, za), (xb, YP, zb), (xb, YD, zb), (xa, YD, za)], BASE, normal=(za - zb, 0, xb - xa))
for pl, x, z, col in ((p, -10.7, 2.45, LIME),) + tuple((level(m, 4.75), x, 7.05, col) for x, col in ((2.5, MINT), (6.17, LEMON), (9.84, PEACH), (13.5, LILAC))):
    pl.disc(x, -z, 1.52, RIB, 0.025, seg=12)
    y = pl.at(0, 0, 0)[1]
    ring = lambda r, h: [(x + r * math.sin(math.radians(t)), y + h, z + r * math.cos(math.radians(t))) for t in range(0, 360, 30)]     # noqa: E731
    loft(m, ring(1.42, 0.03), ring(0.95, 0.27), col)
    m.polygon(ring(0.95, 0.27), col, normal=(0, 1, 0))
p.disc(-10.15, -2.75, 0.17, DARK, 0.3, seg=6)

# ---------------------------------------------------------------- the maker's name in relief
g = Plane(m, (0, 4.65, ZF - 0.3), (1, 0, 0), (0, 0.21, -4.5))
for pts in ([(-15.0, 0.95), (-14.75, 0.95), (-14.75, 3.4), (-15.0, 3.4)], [(-16.2, 0.95), (-15.75, 1.05), (-15.2, 2.2), (-15.2, 3.4), (-15.4, 3.4), (-15.4, 2.3)],
            [(-13.55, 0.95), (-14.55, 2.3), (-14.55, 3.4), (-14.35, 3.4), (-14.35, 2.2), (-13.95, 1.05)][::1]):
    g.poly(pts if pts[0][0] < -14 else pts[::-1], RIB, 0.02)
for x, w, y in ((-12.9, 0.3, 0), (-11.7, 0.3, 0), (-10.5, 0.3, 0), (-9.4, 0.3, 0), (-8.2, 0.3, 0), (-7.0, 0.3, 0)):
    g.poly([(x, 0.95), (x + w, 0.95), (x + w + 0.5, 3.4), (x + 0.5, 3.4)], RIB, 0.02)
for x, y in ((-12.5, 1.6), (-10.9, 3.15), (-9.0, 1.6), (-7.8, 3.15)):
    g.rect(x, y, x + 0.95, y + 0.25, RIB, 0.02)
d.poly([(13.6, 8.2), (15.9, 10.2), (15.75, 10.4), (13.45, 8.4)], RIB, 0.02)

# ---------------------------------------------------------------- the base and its sockets
BX, BZ0, BZ1 = 15.04, -10.4, 8.63
for pl, a0, a1 in ((front(m, BZ1), -BX, BX), (back(m, BZ0), -BX, BX), (right(m, BX), -BZ1, -BZ0), (left(m, -BX), BZ0, BZ1)):
    pl.rect(a0, 0, a1, YL + 0.02, BASE, 0)
q = right(m, BX)
for z in (2.6, -3.6):                                    # two joystick ports
    q.poly([(-z - 1.0, 1.1), (-z + 1.0, 1.1), (-z + 1.2, 2.4), (-z - 1.2, 2.4)], DARK, 0.02)
    for a in (-0.6, 0.0, 0.6):
        q.rect(-z + a - 0.12, 1.65, -z + a + 0.12, 1.85, METAL, 0.03)
b = back(m, BZ0)
for a, col in ((-13.4, DARK), (-10.9, DARK), (-6.9, RED)):
    b.disc(a, 1.9, 0.6, DARK, 0.02, seg=8)
    b.disc(a, 1.9, 0.3, METAL if col is DARK else RED, 0.03, seg=6)
b.poly([(7.1, 1.4), (10.7, 1.4), (10.4, 2.8), (7.4, 2.8)], DARK, 0.02)
b.rect(7.8, 2.0, 10.0, 2.2, METAL, 0.03)
b.disc(13.0, 1.95, 0.85, DARK, 0.02, seg=8)
even(m, SEAM)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    x, z = at(0, 0.12 + 1.05)
    print(save_system('atarixegs', [28, 34], [((x + 1.5, 15.0, z + 3.0), (-14, 45, 0)), ((x, 9.6, z), (0, 45, 0)), ((x, 1.0, z), (0, 45, 0))],
                      steps=[{'time': 0.45, 'media': [0, 1]}, {'time': 0.6, 'media': [1, 2]}]))
