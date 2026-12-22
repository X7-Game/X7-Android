# SPDX-License-Identifier: GPL-3.0-or-later
"""Entex Adventure Vision (1982), low-poly, front to +Z.

22.9 x 25.4 x 33.7 cm (9 x 10 x 13.25 inches). Measured on Commons "Entex-
AdventureVision det.jpg" with those sizes held (1.8 pixels off in 983).
Signature features:
  * the shape: a small arcade cabinet, a long low control deck in front of the
    upright screen, with a marquee that stands out over it
  * the two white cheeks, as one curve from the deck up to the marquee
  * the red and orange marquee with white lettering
  * the deep black hood with the dark red screen and its line of LEDs
  * the silver stick on its black square, four white buttons in a diamond on
    either side, the cartridge standing in the deck, the black hump behind
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, even, front, left, level, loft, right, save_system, shrink  # noqa: E402

WHITE = (239, 239, 231)       # the cheeks, buttons, lettering
LINE = (189, 190, 181)
BLACK = (49, 48, 49)
DARK = (24, 24, 24)
GLASS = (41, 12, 24)
MAROON = (82, 24, 41)
LED = (255, 48, 49)
RED = (222, 40, 33)
ORANGE = (247, 113, 49)
SILVER = (173, 174, 173)
PLATE = (140, 134, 123)       # the control panel's print

m = Model('advision', 'console')
W, WI = 11.43, 10.45
YD = 3.75                                                # the deck
prof = [(0.4, 16.85), (3.1, 16.85), (YD, 16.2), (YD, 1.6), (4.2, 0.45), (5.4, -0.2), (21.6, -2.4), (22.5, -1.4), (25.0, -1.4), (25.4, -1.8), (25.1, -13.5), (24.7, -13.9), (1.0, -13.9), (0, -12.9), (0, 16.4)]
for s, side in ((1, right(m, W)), (-1, left(m, -W))):     # the cheeks
    pts = [(-z * s, y) for y, z in prof]
    if s < 0:
        pts = pts[::-1]
    inn = shrink(pts, 0.35)
    side.poly(inn, WHITE)
    A = [side.at(a, b, 0) for a, b in inn]
    B = [side.at(a, b, -0.35) for a, b in pts]
    C = [side.at(a, b, -(W - WI)) for a, b in pts]
    for i in range(len(pts)):                            # its rounded edge, then its thickness
        j = (i + 1) % len(pts)
        dz, dy = B[j][2] - B[i][2], B[j][1] - B[i][1]
        k = -1 if s > 0 else 1                           # which way round the outline runs
        n = (0, k * dz, -k * dy)
        m.polygon([B[i], B[j], A[j], A[i]], WHITE, normal=(s * math.hypot(dz, dy), n[1], n[2]))
        m.polygon([C[i], C[j], B[j], B[i]], WHITE, normal=n)
    a0, a1 = sorted((-8.2 * s, -1.6 * s))                  # the panel in the cheek
    for q in ((a0, 1.0, a1, 1.12), (a0, 2.75, a1, 2.87), (a0, 1.0, a0 + 0.13, 2.87), (a1 - 0.13, 1.0, a1, 2.87)):
        side.rect(*q, LINE, 0.015)

# ---------------------------------------------------------------- the deck
f = front(m, 16.6)
f.rect(-WI, 0, WI, 3.05, BLACK, 0)
m.polygon([(-WI, 3.05, 16.6), (WI, 3.05, 16.6), (WI, YD - 0.05, 15.8), (-WI, YD - 0.05, 15.8)], BLACK, normal=(0, 1, 1))
d = level(m, YD - 0.05)
SX, S0, S1 = 3.17, 3.48, 6.1                              # the slot: half width, back, front
d.sheet([(-WI, -15.8), (WI, -15.8), (WI, -0.6), (-WI, -0.6)], [(-SX, -S1, SX, -S0)], BLACK)
d.well(-SX, -S1, SX, -S0, 3.55, DARK)
d.rect(-WI, -15.5, WI, -9.6, PLATE)
d.poly([(-WI, -13.6), (-6.2, -10.0), (-3.4, -10.0), (-7.4, -14.4), (-WI, -14.4)], SILVER, 0.03)
d.poly([(WI, -13.6), (6.2, -10.0), (3.4, -10.0), (7.4, -14.4), (WI, -14.4)][::-1], SILVER, 0.03)
d.rect(-WI, -9.6, WI, -7.05, DARK, 0.02)
for z in (9.6, 7.2):
    d.rect(-WI, -z, WI, -z + 0.2, RED, 0.035)
d.block(7.0, -9.0, 7.75, -8.3, 0.7, LED)                  # the power switch
d.disc(-8.6, -8.3, 0.4, RED, 0.035, seg=6)
d.rect(-7.9, -8.45, -5.9, -8.15, SILVER, 0.035)
# the stick on its stepped square
d.raise_([(-3.0, -14.3), (3.0, -14.3), (3.0, -9.75), (-3.0, -9.75)], 0.3, DARK, inset=0.25)
g = level(m, YD + 0.25)
g.raise_([(-1.7, -13.4), (1.7, -13.4), (1.7, -10.7), (-1.7, -10.7)], 0.35, BLACK, inset=0.7)
ring = lambda r, y: [(r * math.cos(t), y, 12.05 - r * math.sin(t)) for t in (math.tau * i / 6 for i in range(6))]     # noqa: E731
loft(m, ring(0.42, YD + 0.4), ring(0.42, YD + 3.5), SILVER)
m.polygon(ring(0.42, YD + 3.5), WHITE, normal=(0, 1, 0))
# four buttons in a diamond on either side
for cx in (-7.75, 7.75):
    for dx, dz in ((0, 1.1), (0, -1.1), (1.1, 0), (-1.1, 0)):
        x, z, r = cx + dx, 11.95 + dz, 0.98
        top = [(x, z + r - 0.12), (x + r - 0.12, z), (x, z - r + 0.12), (x - r + 0.12, z)]
        bot = [(x, z + r), (x + r, z), (x, z - r), (x - r, z)]
        loft(m, [(a, YD, b) for a, b in bot], [(a, YD + 0.5, b) for a, b in top], LINE)
        m.polygon([(a, YD + 0.5, b) for a, b in top], WHITE, normal=(0, 1, 0))

# ---------------------------------------------------------------- the hood and the screen
y0, z0, y1, z1 = YD - 0.05, 0.6, 5.3, -0.75
m.polygon([(-WI, y0, z0), (WI, y0, z0), (WI, y1, z1), (-WI, y1, z1)], BLACK, normal=(0, 1, 1))
Y2, Z2 = 22.4, -2.95
P = Plane(m, (0, y1, z1), (1, 0, 0), (0, Y2 - y1, Z2 - z1))
L = math.hypot(Y2 - y1, Z2 - z1)
rim = [(-9.0, 1.6), (9.0, 1.6), (9.7, 2.4), (9.35, 15.9), (8.7, 16.6), (-8.7, 16.6), (-9.35, 15.9), (-9.7, 2.4)]
box = (-9.0, 1.95, 9.0, 16.3)
P.sheet([(-WI, 0), (WI, 0), (WI, L), (-WI, L)], [box], BLACK)
a0, b0, a1, b1 = box
deep = 3.0
i0, j0, i1, j1 = a0 + 0.75, b0 + 0.7, a1 - 0.75, b1 - 0.5
for p, q, r, t_, n in (((a0, b0), (a1, b0), (i1, j0), (i0, j0), (0, 1, 0)), ((a0, b1), (a1, b1), (i1, j1), (i0, j1), (0, -1, 0)), ((a0, b0), (a0, b1), (i0, j1), (i0, j0), (1, 0, 0)), ((a1, b0), (a1, b1), (i1, j1), (i1, j0), (-1, 0, 0))):
    m.polygon([P.at(*p, 0), P.at(*q, 0), P.at(*r, -deep), P.at(*t_, -deep)], DARK, normal=n)
P.rect(i0, j0, i1, j1, GLASS, -deep)
P.poly([(i0 + 0.3, j0 + 0.3), (-4.6, j0 + 0.3), (-3.4, j1 - 0.3), (i0 + 0.3, j1 - 0.3)], MAROON, -deep + 0.02)
P.poly([(3.6, j0 + 0.3), (i1 - 0.3, j0 + 0.3), (i1 - 0.3, j1 - 0.3), (4.8, j1 - 0.3)], MAROON, -deep + 0.02)
for a, b, c_, e in ((i0, j0, i1, j0 + 0.16), (i0, j1 - 0.16, i1, j1), (i0, j0, i0 + 0.16, j1), (i1 - 0.16, j0, i1, j1)):
    P.rect(a, b, c_, e, PLATE, -deep + 0.03)
for i, b in enumerate((3.2, 4.5, 5.4, 7.4, 8.7, 9.6, 11.6, 12.9)):    # the LED column
    P.rect(1.5 + b * 0.05, b, 1.75 + b * 0.05, b + (0.9 if i % 3 else 0.5), LED, -deep + 0.05)

# ---------------------------------------------------------------- the marquee, the top, the hump
q = front(m, -1.55)
m.polygon([(-WI, Y2, Z2), (WI, Y2, Z2), (WI, 22.6, -1.55), (-WI, 22.6, -1.55)], BLACK, normal=(0, -1, 0.5))
q.rect(-WI, 22.6, WI, 25.1, SILVER, 0)
q.rect(-WI, 22.75, WI, 24.95, RED)
q.rect(-WI, 23.05, WI, 23.45, ORANGE, 0.03)
q.rect(-WI, 24.25, WI, 24.65, ORANGE, 0.03)
x = -7.5                                                 # ADVENTURE VISION
for w in (0.72, 0.72, 0.72, 0.62, 0.72, 0.62, 0.72, 0.62, 0.62, None, 0.72, 0.24, 0.62, 0.24, 0.72, 0.72):
    if w is None:
        x += 0.6
        continue
    q.poly([(x, 23.15), (x + 0.24, 23.15), (x + 0.3, 24.55), (x + 0.06, 24.55)], WHITE, 0.045)
    if w > 0.3:
        q.poly([(x + w - 0.24, 23.15), (x + w, 23.15), (x + w + 0.06 - 0.12, 24.55), (x + w - 0.3, 24.55)], WHITE, 0.045)
        q.rect(x + 0.2, 23.7, x + w - 0.2, 23.95, WHITE, 0.045)
    x += w + 0.24
t = level(m, 25.15)
t.rect(-WI, 1.55, WI, 13.6, BLACK, 0)
for i in range(4):                                       # the openings in the top
    a = -8.6 + i * 4.5
    t.poly([(a, 4.0), (a + 3.6, 4.0), (a + 3.6, 7.6), (a, 7.6)], DARK)
hump = [(24.9, -13.85), (18.2, -13.85), (14.4, -16.8), (1.0, -16.8), (0, -15.8)]
xs = [WI, W - 0.15, W - 0.4, W - 0.4, W - 0.4]
for (y0, z0), (y1, z1), xa, xb in zip(hump, hump[1:], xs, xs[1:]):
    m.polygon([(-xa, y0, z0), (xa, y0, z0), (xb, y1, z1), (-xb, y1, z1)], BLACK, normal=(0, 0.2, -1))
for s in (-1, 1):
    m.polygon([(s * x, y, z) for (y, z), x in zip(hump[1:], xs[1:])] + [(s * (W - 0.4), 0, -13.8)], BLACK, normal=(s, 0, -0.1))
even(m, BLACK, SILVER, DARK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y, z = YD + 1.75 - 2.6, (S0 + S1) / 2 + 1.18
    print(save_system('advision', [34, 24], [((0, 16.5, z + 7), (-62, 0, 0)), ((0, 7.4, z), (-90, 0, 0)), ((0, y, z), (-90, 0, 0))],
                      steps=[{'time': 0.55, 'media': [0, 1]}, {'time': 0.45, 'media': [1, 2]}]))
