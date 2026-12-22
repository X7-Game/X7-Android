# SPDX-License-Identifier: GPL-3.0-or-later
"""PlayStation Vita (PCH-1000, 2011) in crystal black, low-poly, standing
upright, front to +Z.

18.2 x 8.35 x 1.86 cm. Measured on the photos Commons
"PlayStation-Vita-1101-FR.jpg", "-FL.jpg", "-BR.jpg" and iFixit's straight
photo of the top edge. Signature features, in this order:
  * the shape: straight along the top and bottom, both ends half circles
  * the big screen between the controls, lit: the home screen with its round
    bubbles in rows of three and four
  * clear shoulder buttons that cut into the face's upper corners, chrome
    loops with a hole in the lower ones, a thin silver line round the face
  * the cross over the left stick, the four buttons over the right one, each
    stick in a silver ring; six holes for each speaker; three oval buttons
  * the smooth back with its touch pad and two grips

The card slot is on the top edge, left of the middle: its cover opens, the
card goes down, the cover closes.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, level, loft, rect, save_system, shrink  # noqa: E402

BODY = (66, 65, 66)           # the black shell, lifted so that it shades
KEY = (33, 32, 33)            # buttons, sticks
LINE = (16, 16, 16)           # slots, holes, the screen's edge
SILVER = (189, 190, 189)      # the line round the face, the loops
CLEAR = (148, 154, 156)       # the shoulder buttons
SCREEN = (57, 82, 189)        # the home screen
WAVE = (90, 125, 222)
WHITE = (247, 247, 247)
RED, ORANGE, YELLOW, GREEN = (222, 65, 66), (247, 150, 41), (247, 211, 66), (90, 190, 99)

m = Model('psvita', 'console')
CX, R, H = 4.93, 4.175, 8.35
T = 0.93


def stadium(d):
    """the outline moved in by d, counter-clockwise from the lower right"""
    r, out = R - d, []
    for cx, a0 in ((CX, -90), (-CX, 90)):
        out += [(cx + r * math.cos(math.radians(a0 + 22.5 * i)), R + r * math.sin(math.radians(a0 + 22.5 * i))) for i in range(9)]
    return out


ring = [[(x, y, z) for x, y in stadium(d)] for d, z in ((0.1, T), (0.0, T - 0.1), (0.0, -0.32), (0.95, -T))]
p0 = [(x, y) for x, y, z in ring[0]]
# ---------------------------------------------------------------- the face, cut by the shoulder buttons and the loops
cut = {6: (7.62, 6.62), 7: (6.3, 7.48), 1: (6.45, 0.92), 2: (7.75, 1.75)}
cut.update({17 - i: (-x, y) for i, (x, y) in list(cut.items())})
F = front(m, T)
F.sheet([cut.get(i, p) for i, p in enumerate(p0)], [], BODY)
for i in (5, 9):
    q = [p0[i], p0[i + 1], p0[i + 2], p0[i + 3], cut[i + 2], cut[i + 1]]
    F.sheet(q, [], CLEAR)
for i in (0, 14):
    q = [p0[i], p0[i + 1], p0[i + 2], p0[i + 3], cut[i + 2], cut[i + 1]]
    F.sheet(q, [], SILVER)
    c = [sum(p[0] for p in q) / 6, sum(p[1] for p in q) / 6]
    F.sheet([(c[0] + (x - c[0]) * 0.72, c[1] + (y - c[1]) * 0.66) for x, y in q], [], LINE, 0.015)
loft(m, ring[0], ring[1], SILVER)
n = len(p0)
clear = {5, 6, 7, 9, 10, 11}
for i in range(n):                                       # round the outside, but not the top edge
    if i == 8:
        continue
    j = (i + 1) % n
    q = [ring[1][i], ring[1][j], ring[2][j], ring[2][i]]
    m.polygon(q, CLEAR if i in clear else BODY, normal=(q[1][1] - q[0][1], q[0][0] - q[1][0], 0))
loft(m, ring[2], ring[3], BODY)
B = back(m, -T)
B.poly([(-x, y) for x, y, z in ring[3]][::-1], BODY)
B.poly(shrink([(-x, y) for x, y in stadium(1.35)][::-1], 0.0), KEY, 0.01)          # the rear touch pad
for s in (-1, 1):
    B.disc(s * 6.4, R, 1.1, BODY, 0.02, seg=6, ry=2.1)
# ---------------------------------------------------------------- the top edge: slot, buttons, the other cover
t = level(m, H)
SX0, SX1, SB0, SB1 = -3.85, -1.5, -0.32, -0.04           # the card slot (b = -z)
t.sheet([(-CX, -T + 0.1), (CX, -T + 0.1), (CX, 0.32), (-CX, 0.32)], [(SX0, SB0, SX1, SB1)], BODY)
t.well(SX0, SB0, SX1, SB1, 3.3, LINE)
t.rect(-0.75, -0.62, 2.76, 0.18, KEY)                    # the accessory port's cover
for x in (-4.65, 3.45, 4.6):                             # power, volume
    t.disc(x, -0.22, 0.32, SILVER, seg=8)
HZ, HY = -0.16, H + 0.05
with m.part('cover'):
    g = level(m, H)
    g.poly(rect(-4.2, -0.62, -0.95, -HZ), KEY, 0.05)
    m.polygon([(-4.2, H + 0.01, 0.62), (-0.95, H + 0.01, 0.62), (-0.95, H + 0.01, HZ), (-4.2, H + 0.01, HZ)], LINE, normal=(0, -1, 0))
    m.polygon([(-4.2, H + 0.01, 0.62), (-0.95, H + 0.01, 0.62), (-0.95, HY, 0.62), (-4.2, HY, 0.62)], KEY, normal=(0, 0, 1))
    for x, s in ((-4.2, -1), (-0.95, 1)):
        m.polygon([(x, H + 0.01, 0.62), (x, H + 0.01, HZ), (x, HY, HZ), (x, HY, 0.62)], KEY, normal=(s, 0, 0))

# ---------------------------------------------------------------- the screen: the home screen's bubbles
Y0 = 1.18
F.rect(-5.68, Y0 - 0.12, 5.68, Y0 + 6.4, LINE, 0.01)
F.rect(-5.535, Y0, 5.535, Y0 + 6.28, SCREEN, 0.02)
F.poly([(-5.535, Y0), (5.535, Y0), (5.535, Y0 + 2.6), (-5.535, Y0 + 1.5)], WAVE, 0.03)
cols = [ORANGE, WHITE, GREEN, RED, YELLOW, WHITE, ORANGE, GREEN, RED, WHITE]
k = 0
for row, (num, y) in enumerate(((3, 5.0), (4, 3.15), (3, 1.3))):
    for i in range(num):
        F.disc((i - (num - 1) / 2) * 2.15, Y0 + y, 0.8, cols[k], 0.04, seg=7)
        k += 1
# ---------------------------------------------------------------- the controls
F.disc(-7.42, 5.28, 1.33, KEY, 0.01, seg=10)
F.rect(-8.4, 4.98, -6.44, 5.58, BODY, 0.1)
F.rect(-7.72, 4.3, -7.12, 6.26, BODY, 0.1)
for dx, dy in ((0, 0.82), (0.82, 0), (0, -0.82), (-0.82, 0)):
    F.disc(7.4 + dx, 5.35 + dy, 0.44, KEY, 0.1, seg=6)
for s in (-1, 1):
    F.disc(s * 6.92, 3.12, 1.02, SILVER, 0.01, seg=10)
    F.disc(s * 6.92, 3.12, 0.93, LINE, 0.02, seg=10)
    F.stud(s * 6.92, 3.12, 0.7, 0.55, KEY, seg=8, base=0.03, inset=0.08)
    F.disc(s * 6.92, 3.12, 0.42, BODY, 0.6, seg=6)
    for i in range(6):                                   # the speaker holes
        x, y = s * 8.4 + (i % 3 - 1) * 0.3, 2.75 + (i // 3) * 0.32
        F.rect(x - 0.08, y - 0.08, x + 0.08, y + 0.08, LINE)
for x, y, r, ry in ((-7.05, 1.62, 0.6, 0.36), (6.72, 1.95, 0.4, 0.24), (7.62, 2.02, 0.4, 0.24)):
    F.disc(x, y, r, KEY, 0.05, seg=8, ry=ry)
F.disc(6.3, 6.42, 0.17, SILVER, 0.02, seg=6)             # the camera
even(m, BODY)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    cx, cz = (SX0 + SX1) / 2, -(SB0 + SB1) / 2
    path = [((cx, H + 1.8, cz), (0, 0, 0)), ((cx, H - 3.12, cz), (0, 0, 0))]
    print(save_system('psvita', [26, 28], path,
                      parts={'cover': {'hinge': {'pivot': [cx, HY, HZ], 'axis': [1, 0, 0], 'angle': -100}}},
                      steps=[{'time': 0.35, 'open': ['cover']}, {'time': 0.7, 'media': [0, 1]}, {'time': 0.35, 'close': ['cover']}]))
