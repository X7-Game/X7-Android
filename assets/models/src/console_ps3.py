# SPDX-License-Identifier: GPL-3.0-or-later
"""PlayStation 3 (CECHA01, 2006, the first 60 GB one), piano black, low-poly,
lying flat, front to +Z.

32.5 x 9.8 x 27.4 cm. The case's curve was read off both ends of the photos
Commons "Sony-PlayStation-3-CECHA01-Console-FR.jpg" and "-FL.jpg" with their
cameras fitted (1.4 pixels off in 960). Signature features, in this order:
  * the shape: the top one long curve from the back down to the front lip,
    and at the right end the underside curving the other way, so that the
    end is a lens that hangs free beside the foot
  * the chrome strip right across, and under it on the right the chrome face
    with the disc slot, set back over a black shelf; on the left the card
    reader's door carries the curve on to the lip
  * the foot, narrower on the right, with its grille of small square holes
  * the right end full of small holes, a seam along the middle
  * the silver lettering's place down the middle, the coloured mark

The disc goes into the slot, label up; a blue light comes on by the eject
button.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import Plane, back, even, front, left, level, rect, right, save_system  # noqa: E402

GLOSS = (49, 48, 49)          # the piano black top
SHEEN = (82, 81, 82)          # ... where it mirrors the light
SIDE = (66, 65, 66)           # the matt ends, the foot, the back
LINE = (16, 16, 16)           # slots, holes, seams
SILVER = (222, 222, 222)
MARK = (140, 142, 140)        # the lettering's place, small marks
RED, YELLOW, BLUE = (222, 48, 41), (239, 190, 41), (49, 121, 206)

m = Model('ps3', 'console')
X, XB = 16.25, 12.15                                     # the ends; the foot's right end
dome = [(-13.7, 7.1), (-12.6, 7.75), (-10.5, 8.45), (-8.0, 9.0), (-5.5, 9.4), (-3.0, 9.6), (-0.5, 9.62), (2.0, 9.37), (4.5, 8.95), (7.0, 8.45),
        (9.26, 7.93)]                                    # (z, y)
hull = [(13.7, 3.66), (10.2, 2.45), (7.0, 1.65), (1.0, 1.07), (-5.0, 1.39), (-11.2, 3.26), (-13.8, 4.62)]
ZC, YC = 9.74, 7.68                                      # the chrome strip's lower edge
ZS, YS = 10.5, 5.36                                      # the chrome face's
ZL, YL, YU = 13.7, 5.05, 3.66                            # the lip: front, top, bottom
ZD, YD = 13.8, 6.1                                       # the door's front edge


def strip(a, b, color, x0=-X, x1=X):
    """a band across the console between two (z, y) points, facing up and out"""
    (z0, y0), (z1, y1) = a, b
    m.polygon([(x0, y0, z0), (x1, y0, z0), (x1, y1, z1), (x0, y1, z1)], color, normal=(0, abs(z1 - z0) + 1e-6, (y0 - y1) * (1 if z1 >= z0 else -1)))


for i in range(len(dome) - 1):
    strip(dome[i], dome[i + 1], SHEEN if i in (1, 2, 3) else GLOSS)
strip(dome[-1], (ZC, YC), SILVER)
# ---------------------------------------------------------------- the left front: the card reader's door
strip((ZC, YC), (ZD, YD), GLOSS, -X, 0.0)
front(m, ZD).rect(-X, YL, 0.0, YD, GLOSS, 0)
right(m, 0.0).sheet([(-ZC, YC), (-ZS, YS), (-ZL, YL), (-ZD, YL), (-ZD, YD)], [], SIDE)
# ---------------------------------------------------------------- the right front: the chrome face with the slot, the shelf
C = Plane(m, (0, YS, ZS), (1, 0, 0), (0, YC - YS, ZC - ZS))
LC = math.hypot(YC - YS, ZC - ZS)
bf = lambda y: (y - YS) * LC / (YC - YS)                 # noqa: E731
zf = lambda y: ZS + (y - YS) * (ZC - ZS) / (YC - YS)     # noqa: E731
SX0, SX1, SY0, SY1 = 1.75, 14.1, 6.8, 7.37
C.sheet(rect(0, 0, X, LC), [(SX0, bf(SY0), SX1, bf(SY1))], SILVER)
C.rect(0.66, bf(SY0), SX0, bf(SY1), GLOSS)
C.rect(SX1, bf(SY0), 15.27, bf(SY1), GLOSS)
ZT = -3.2                                                # the drive's end
for y, n in ((SY0, 1), (SY1, -1)):
    m.polygon([(SX0, y, zf(y)), (SX1, y, zf(y)), (SX1, y, ZT), (SX0, y, ZT)], LINE, normal=(0, n, 0))
for x, n in ((SX0, 1), (SX1, -1)):
    m.polygon([(x, SY0, zf(SY0)), (x, SY1, zf(SY1)), (x, SY1, ZT), (x, SY0, ZT)], LINE, normal=(n, 0, 0))
m.polygon([(SX0, SY0, ZT), (SX1, SY0, ZT), (SX1, SY1, ZT), (SX0, SY1, ZT)], LINE, normal=(0, 0, 1))
a = bf(6.02)                                             # the coloured mark
C.poly([(7.6, a - 0.16), (8.3, a - 0.16), (8.5, a + 0.02), (7.4, a + 0.02)], BLUE, 0.02)
C.poly([(7.5, a - 0.02), (8.4, a - 0.02), (8.2, a + 0.1), (7.7, a + 0.1)], YELLOW, 0.03)
C.rect(7.82, a - 0.1, 8.12, a + 0.42, RED, 0.04)
strip((ZS, YS), (ZL, YL), GLOSS, 0.0, X)
s = Plane(m, (0, YL, ZL), (1, 0, 0), (0, YS - YL, ZS - ZL))
s.rect(0.0, 1.5, 15.2, 2.75, SHEEN, 0.015)               # the chrome mirrored in the shelf
s.rect(13.4, 1.0, 14.0, 1.22, MARK)                      # power, eject
s.rect(7.15, 1.0, 7.65, 1.22, MARK)
s.rect(0.0, 0.0, X, 0.1, SHEEN)
with m.part('light'):
    s.rect(7.9, 1.0, 8.6, 1.22, glow((90, 170, 255)), -0.05)
f = front(m, ZL)                                         # the lip
f.rect(-X, YU, X, YL, SIDE, 0)
f.rect(-X, YL - 0.62, X, YL - 0.54, LINE)
f.rect(14.0, YL - 0.95, 14.1, YL - 0.7, MARK)
f.rect(14.35, YL - 0.95, 14.45, YL - 0.7, MARK)
# ---------------------------------------------------------------- the ends
l_ = [(z, y) for z, y in dome] + [(ZC, YC), (ZD, YD), (ZD, YL), (ZL, YL), (ZL, YU), (10.9, 3.3), (10.1, 0.0), (-13.1, 0.0), (-13.1, 5.35), (-14.0, 5.35)]
left(m, -X).sheet(l_, [], SIDE)
le = left(m, -X)
le.poly([(-13.6, 6.0), (13.7, 4.4), (13.7, 4.48), (-13.6, 6.1)], LINE, 0.02)
le.poly([(-12.9, 1.35), (4.0, 1.35), (13.6, 3.8), (13.6, 3.88), (4.0, 1.45), (-12.9, 1.45)], LINE, 0.02)
for i in range(6):
    le.rect(-9.5 + i * 2.4, 0.3, -8.0 + i * 2.4, 0.55, LINE)
r_ = [(z, y) for z, y in dome] + [(ZC, YC), (ZS, YS), (ZL, YL)] + hull
re = right(m, X)
re.sheet([(-z, y) for z, y in r_], [], SIDE)
re.poly([(-13.6, 4.3), (13.7, 5.75), (13.7, 5.85), (-13.6, 4.4)], LINE, 0.02)


def inside(z, y, d):
    """d cm or more inside the lens at the right end"""
    def at(q, z):
        for (z0, y0), (z1, y1) in zip(q, q[1:]):
            if min(z0, z1) <= z <= max(z0, z1):
                return y0 + (y1 - y0) * (z - z0) / (z1 - z0)
    top, low = at(dome + [(ZC, YC), (ZS, YS), (ZL, YL)], z), at(hull, z)
    mid = 4.3 + (13.6 - z) * 1.45 / 27.3
    return low + d < y < top - d and abs(y - mid) > 0.55


for i in range(17):                                      # its small holes
    for j in range(8):
        z, y = 11.2 - i * 1.4, 2.0 + j * 0.95 + 0.047 * i
        if inside(z, y, 0.45):
            re.rect(-z - 0.17, y - 0.17, -z + 0.17, y + 0.17, LINE)
for (z0, y0), (z1, y1) in zip(hull, hull[1:]):           # the curved underside beside the foot
    m.polygon([(XB, y0, z0), (X, y0, z0), (X, y1, z1), (XB, y1, z1)], SIDE, normal=(0, -abs(z1 - z0), (y0 - y1) * (1 if z1 >= z0 else -1)))
# ---------------------------------------------------------------- the foot and its grille
m.polygon([(-X, 0, 10.1), (XB, 0, 10.1), (XB, 3.3, 10.9), (-X, 3.3, 10.9)], SIDE, normal=(0, -0.2, 1))
g = Plane(m, (0, 0, 10.1), (1, 0, 0), (0, 3.3, 0.8))
g.rect(-X, 0.0, XB, 0.14, SILVER)
for i in range(19):
    for y in (0.42, 1.12):
        g.rect(-15.6 + i * 1.44, y, -14.65 + i * 1.44, y + 0.5, LINE)
right(m, XB).rect(-10.1, 0, 13.1, 3.4, SIDE, 0)
# ---------------------------------------------------------------- the back
b = back(m, -13.1)
b.rect(-XB, 0, X, 5.35, SIDE, 0)
m.polygon([(-X, 7.1, -13.7), (X, 7.1, -13.7), (X, 5.35, -14.0), (-X, 5.35, -14.0)], SIDE, normal=(0, 0, -1))
for a0, a1, b0, b1 in ((-9.5, -3.8, 1.0, 3.3), (-2.8, 3.8, 1.0, 3.3), (-2.4, -1.0, 3.9, 4.6), (-0.4, 0.9, 3.8, 4.7), (1.5, 2.3, 3.9, 4.6),
                       (3.0, 4.8, 3.9, 4.6), (7.2, 9.4, 3.0, 4.7), (7.0, 9.6, 0.9, 2.6)):
    b.rect(a0, b0, a1, b1, LINE)
b.rect(-7.5, 3.9, -3.2, 4.6, SILVER)
# ---------------------------------------------------------------- the lettering's place: strokes down the middle of the curve
ye = lambda q: next(y0 + (y1 - y0) * (q - z0) / (z1 - z0) for (z0, y0), (z1, y1) in zip(dome, dome[1:]) if z0 <= q <= z1) + 0.02   # noqa: E731
for i in range(12):
    z = -8.6 + i * 1.3 + (1.0 if i == 11 else 0)         # the last, the figure, stands apart
    cuts = [z - 0.38] + [q for q, _ in dome if z - 0.38 < q < z + 0.38] + [z + 0.38]
    for q0, q1 in zip(cuts, cuts[1:]):
        m.polygon([(0.55, ye(q0), q0), (1.6, ye(q0), q0), (1.6, ye(q1), q1), (0.55, ye(q1), q1)], MARK, normal=(0, 1, 0))
even(m, SIDE, GLOSS)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    cx, y = (SX0 + SX1) / 2, (SY0 + SY1) / 2
    path = [((cx, 9.0, 27.0), (-62, 0, 0)), ((cx, y, 23.2), (-90, 0, 0)), ((cx, y, 9.4), (-90, 0, 0))]
    print(save_system('ps3', [30, 26], path, parts={'light': {'slide': [0, 0.08, 0]}},
                      steps=[{'time': 0.5, 'media': [0, 1]}, {'time': 0.9, 'media': [1, 2]}, {'time': 0.15, 'open': ['light']}]))
