# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo Switch (HAC-001, 2017) in handheld mode with its neon blue and
neon red Joy-Cons, low-poly, standing upright, front to +Z.

23.9 x 10.2 x 1.4 cm, the tablet alone 17.3 cm wide. Measured on the photos
Commons "Nintendo-Switch-wJoyCons-BlRd-Standing-FL.jpg" and
"Nintendo-Switch-Console-Flat-Top.jpg". Signature features, in this order:
  * the wide black tablet between two bright Joy-Cons, blue on the left and
    red on the right, whose outer corners are big quarter circles, the lower
    ones bigger than the upper ones, black shoulder buttons round the upper
  * the sticks out of line: high on the left, low on the right; the four
    round buttons in a diamond under or over them
  * the screen in its broad black frame, lit: the HOME menu's row of games
    and round buttons
  * along the top edge power, volume, five vents, the headphone socket and
    the game card's flap at the right

The flap swings up and back, the card goes down with its label to the
front, and the flap closes over it.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, level, loft, rect, save_system  # noqa: E402

BLUE = (49, 219, 255)
RED = (255, 84, 66)
BODY = (66, 65, 66)           # the matt black tablet, lifted so that it shades
GLASS = (24, 24, 24)          # the front glass
LINE = (16, 16, 16)           # slots, vents
KEY = (41, 40, 41)            # buttons, sticks, shoulders
CAP = (74, 73, 74)            # the sticks' tops
SCREEN = (239, 239, 239)
GREY = (173, 174, 173)
GREEN, YELLOW = (82, 190, 99), (255, 203, 57)

m = Model('switch', 'console')
X, H, T = 8.65, 10.2, 0.695
XJ = X + 3.3                                             # a Joy-Con's outer side

# ---------------------------------------------------------------- the tablet
F = front(m, T)
F.poly(rect(-X, 0, X, H), BODY)
F.rect(-X + 0.12, 0.12, X - 0.12, H - 0.12, GLASS)
F.rect(-6.86, 1.24, 6.86, 8.96, SCREEN, 0.03)            # the HOME menu
F.disc(-6.05, 8.3, 0.32, RED, 0.04, seg=6)
for i, c in enumerate((BLUE, YELLOW, RED, GREEN)):
    F.rect(-6.3 + i * 3.05, 4.15, -3.55 + i * 3.05, 6.9, c, 0.04)
F.rect(5.9, 4.15, 6.86, 6.9, GREY, 0.04)
for i in range(6):
    F.disc(-2.5 + i * 1.0, 2.6, 0.36, GREY if i else RED, 0.04, seg=6)
B = back(m, -T)
B.poly(rect(-X, 0, X, H), BODY)
B.rect(-7.6, 0.0, -5.6, 4.6, KEY, 0.02)                  # the stand
for a0, a1 in ((-4.6, -0.7), (0.7, 4.6)):                # the vents
    B.rect(a0, 0.75, a1, 0.9, LINE, 0.02)
t = level(m, H)                                          # the top edge
RX0, RX1, RZ0, RZ1 = 5.13, 7.6, -0.2, 0.6                # the recess under the flap: b = -z
S0, S1 = -0.12, 0.3                                      # the slot in it
t.sheet(rect(-X, -T, X, T), [(RX0, RZ0, RX1, RZ1)], BODY)
t.walls(rect(RX0, RZ0, RX1, RZ1), -0.14, 0, LINE, inward=True)
t.sheet(rect(RX0, RZ0, RX1, RZ1), [(RX0 + 0.1, S0, RX1 - 0.1, S1)], KEY, -0.14)
w = level(m, H - 0.14)
w.well(RX0 + 0.1, S0, RX1 - 0.1, S1, 3.2, LINE)
t.disc(-7.0, 0.05, 0.27, KEY, seg=6)
t.rect(-6.4, -0.16, -4.9, 0.26, KEY)
for i in range(5):
    t.rect(-0.3 + i * 0.79, -0.24, 0.4 + i * 0.79, 0.24, LINE)
t.disc(4.45, 0.02, 0.27, LINE, seg=6)
PZ = -0.585                                              # the flap's hinge
with m.part('flap'):
    g = level(m, H)
    g.block(RX0 + 0.02, RZ0 + 0.02, RX1 - 0.02, -PZ, 0.03, BODY, skip=(1, 2, 3))
    u = [(RX0 + 0.02, H - 0.08, -RZ0 - 0.02), (RX1 - 0.02, H - 0.08, -RZ0 - 0.02), (RX1 - 0.02, H - 0.08, PZ), (RX0 + 0.02, H - 0.08, PZ)]
    m.polygon(u, KEY, normal=(0, -1, 0))
    m.polygon([u[0], u[1], (u[1][0], H, u[1][2]), (u[0][0], H, u[0][2])], BODY, normal=(0, 0, 1))
    for x in (u[0][0], u[1][0]):
        m.polygon([(x, H - 0.08, u[0][2]), (x, H - 0.08, PZ), (x, H + 0.03, PZ), (x, H + 0.03, u[0][2])], BODY, normal=(x - 6.3, 0, 0))


# ---------------------------------------------------------------- the Joy-Cons
def arc(cx, cy, rx, ry, a0, a1, n):
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def outline(d):
    """the right one's outline, d in from the edge, but not along the tablet"""
    return ([(X, d), ] + arc(XJ - 2.6, 2.9, 2.6 - d, 2.9 - d, -90, 0, 6) + arc(XJ - 2.3, H - 2.3, 2.3 - d, 2.3 - d, 0, 90, 5) + [(X, H - d)])


for s, col in ((-1, BLUE), (1, RED)):
    face, full = ([(s * x, y) for x, y in outline(d)] for d in (0.24, 0.0))
    F.poly(face if s > 0 else face[::-1], col)
    B.poly([(-x, y) for x, y in full][::-1 if s > 0 else 1], col)
    r0, r1, r2 = ([(x, y, z) for x, y in q] for q, z in ((face, T), (full, T - 0.24), (full, -T)))
    n = len(full)
    loft(m, r0, r1, col, closed=False)
    for i in range(n - 1):                               # the side; round the upper corner the shoulder button
        (x0, y0), (x1, y1) = full[i], full[i + 1]
        m.polygon([r1[i], r1[i + 1], r2[i + 1], r2[i]], KEY if i >= 8 else col, normal=(s * (y1 - y0) * s, -(x1 - x0) * s, 0))
    f = F
    sx, sy, bx, by = (10.42, 7.62, 10.35, 4.85) if s < 0 else (10.2, 4.6, 10.26, 7.48)
    f.disc(s * sx, sy, 0.93, LINE, 0.02, seg=10)
    f.stud(s * sx, sy, 0.78, 0.7, KEY, seg=8, base=0.03, inset=0.05)
    f.disc(s * sx, sy, 0.56, CAP, 0.75, seg=8)
    for dx, dy in ((0, 0.77), (0.77, 0), (0, -0.77), (-0.77, 0)):
        f.disc(s * bx + dx, by + dy, 0.36, KEY, 0.06, seg=8)
f = F
f.rect(-9.85, 9.2, -9.3, 9.36, KEY)                      # minus, plus, capture, HOME
f.rect(9.0, 9.05, 9.56, 9.21, KEY)
f.rect(9.2, 8.85, 9.36, 9.41, KEY)
f.rect(-9.98, 2.72, -9.42, 3.28, KEY)
f.disc(9.62, 2.71, 0.36, GREY, 0.02, seg=8)
f.disc(9.62, 2.71, 0.26, KEY, 0.03, seg=6)
even(m, BODY)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    cx, cz = (RX0 + RX1) / 2, -(S0 + S1) / 2
    path = [((cx, H + 1.9, cz), (0, 0, 0)), ((cx, H - 0.14 - 3.13, cz), (0, 0, 0))]
    print(save_system('switch', [26, 28], path,
                      parts={'flap': {'hinge': {'pivot': [cx, H + 0.03, PZ], 'axis': [1, 0, 0], 'angle': -96}}},
                      steps=[{'time': 0.35, 'open': ['flap']}, {'time': 0.7, 'media': [0, 1]}, {'time': 0.35, 'close': ['flap']}]))
