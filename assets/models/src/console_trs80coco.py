# SPDX-License-Identifier: GPL-3.0-or-later
"""TRS-80 Color Computer (1980), the first model in grey, low-poly, front to
+Z.

36 x 34.3 cm, 8 cm high. The right side and the back are measured on Commons
"TRS-80 Color Computer 1 ports.jpg" (straight photos of both), the rest on
"TRS-80 Color Computer 1 front right.jpg", scaled by the keys (1.905 cm
apart). Signature features:
  * the big grey wedge with a rounded nose; behind the keyboard it steps up in
    a curve to a high flat back half with vents over both edges
  * small flat keys standing apart in a black well: grey, the function keys
    cream, BREAK red; a fine groove runs round it
  * the badge with its red, green and blue squares
  * the slot with a black flap in the right side

The Program Pak goes into the slot label up, its top first, and pushes the
flap in. The label stays outside, turned as on the real one.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, level, rect, right, save_system, slope  # noqa: E402

CASE = (140, 134, 132)
LINE = (82, 77, 74)
WELL = (33, 32, 33)
KEY = (181, 174, 156)
CREAM = (239, 231, 206)
RED, GREEN, BLUE = (222, 40, 49), (66, 162, 74), (49, 134, 206)
HOLE = (14, 14, 16)
FLAP = (49, 48, 49)
SOCKET = (120, 122, 128)
WHITE = (239, 239, 239)

W, C = 18.0, 0.6                                          # half width, the chamfer of its top edges
#        z       y            the profile above the seam, from the nose over the top
PROF = [(17.15, 1.98), (17.15, 2.75), (16.5, 3.4), (15.17, 3.86), (-0.1, 6.55), (-0.8, 7.0), (-1.2, 7.95), (-16.3, 7.95), (-17.15, 7.1), (-17.15, 1.98)]
LOW = [(17.15, 1.98), (16.7, 1.2), (15.1, 0.44), (-16.2, 0.44), (-17.15, 1.3), (-17.15, 1.98)]

m = Model('trs80coco', 'console')
top = level(m, 7.95)
deck = slope(m, 3.86, 15.17, 6.55, -0.1)


def sb(z):
    return (15.17 - z) * deck.len / 15.27


def edge(i, d):                                           # the profile lowered at the outside of the chamfer
    z, y = PROF[i]
    dz, dy = {0: (0, 0), 1: (-d, 0), 2: (-0.7 * d, -0.6 * d), 3: (-0.2 * d, -d), 4: (0, -d), 5: (-0.4 * d, -d), 6: (-0.5 * d, -d), 7: (0.3 * d, -d), 8: (d, -0.3 * d), 9: (0, 0)}[i]
    return z + dz, y + dy


# ---------------------------------------------------------------- the case
XI = W - C
WX0, WX1, WZ0, WZ1 = -13.8, 14.4, 14.35, 3.85             # the keyboard's black well
for i in range(9):
    (z0, y0), (z1, y1) = PROF[i], PROF[i + 1]
    n = (0, z0 - z1, y1 - y0)
    if i == 3:
        deck.sheet(rect(-XI, 0, XI, deck.len), [(WX0, sb(WZ0), WX1, sb(WZ1))], CASE)
    else:
        m.polygon([(-XI, y0, z0), (XI, y0, z0), (XI, y1, z1), (-XI, y1, z1)], CASE, normal=n)
    a, b = edge(i, 0.5), edge(i + 1, 0.5)
    for s in (-1, 1):
        m.polygon([(s * XI, y0, z0), (s * XI, y1, z1), (s * W, b[1], b[0]), (s * W, a[1], a[0])], CASE, normal=(s * 1.0, n[1] / (abs(n[1]) + abs(n[2])), n[2] / (abs(n[1]) + abs(n[2]))))
for i in range(5):
    (z0, y0), (z1, y1) = LOW[i], LOW[i + 1]
    if i != 2:
        m.polygon([(-W, y0, z0), (W, y0, z0), (W, y1, z1), (-W, y1, z1)], CASE, normal=(0, -0.4 if i < 4 else 0, 1 if i < 2 else -1))
side = [edge(i, 0.5) for i in range(10)]
SZ0, SZ1, SY0, SY1 = -4.55, -15.3, 2.02, 4.28             # the slot
m.polygon([(-W, y, z) for z, y in side], CASE, normal=(-1, 0, 0))
R = right(m, W)
R.sheet([(-z, y) for z, y in side], [(-SZ0, SY0, -SZ1, SY1)], CASE)
for s in (-1, 1):
    m.polygon([(s * W, y, z) for z, y in LOW], CASE, normal=(s, 0, 0))
    m.polygon([(s * (W + 0.02), y, z) for z, y in ((17.0, 1.9), (17.0, 2.0), (-17.1, 2.0), (-17.1, 1.9))], LINE, normal=(s, 0, 0))
    for (z0, y0), (z1, y1) in (((16.2, 3.0), (-3.5, 5.72)), ((-3.5, 5.72), (-15.8, 5.65)))[:2 if s > 0 else 0]:      # the crease in the side
        m.polygon([(s * (W + 0.02), y, z) for z, y in ((z0, y0), (z1, y1), (z1, y1 - 0.12), (z0, y0 - 0.12))], LINE, normal=(s, 0, 0))
m.polygon([(-W, 1.9, 17.17), (W, 1.9, 17.17), (W, 2.0, 17.17), (-W, 2.0, 17.17)], LINE, normal=(0, 0, 1))
for z, n in ((13.4, 1), (-14.0, -1)):                     # the foot plate
    m.polygon([(-15.4, 0, z), (15.4, 0, z), (15.4, 0.44, z), (-15.4, 0.44, z)], LINE, normal=(0, 0, n))
for s in (-1, 1):
    m.polygon([(s * 15.4, 0, 13.4), (s * 15.4, 0, -14.0), (s * 15.4, 0.44, -14.0), (s * 15.4, 0.44, 13.4)], LINE, normal=(s, 0, 0))
# the vents, over both upper edges
for i in range(8):
    z = -3.4 - i * 1.6
    for s in (-1, 1):
        x0, x1 = sorted((s * (W - 2.0), s * XI))
        top.rect(x0, -z - 0.28, x1, -z + 0.28, HOLE)
        m.polygon([(s * XI, 7.97, z + 0.28), (s * XI, 7.97, z - 0.28), (s * (W + 0.02), 7.46, z - 0.28), (s * (W + 0.02), 7.46, z + 0.28)], HOLE, normal=(s, 1, 0))
        m.polygon([(s * (W + 0.02), 7.46, z + 0.28), (s * (W + 0.02), 7.46, z - 0.28), (s * (W + 0.02), 7.05, z - 0.28), (s * (W + 0.02), 7.05, z + 0.28)], HOLE, normal=(s, 0, 0))

# ---------------------------------------------------------------- the keyboard
D = 0.25
deck.walls(rect(WX0, sb(WZ0), WX1, sb(WZ1)), -D, 0, LINE, inward=True)
kb = Plane(m, deck.at(0, 0, -D), deck.u, deck.v)
kb.rect(WX0, sb(WZ0), WX1, sb(WZ1), WELL, 0)
U, KH, G = 1.905, 0.62, 0.52


def row(z, x, widths, color):                             # keys standing apart: `x` is the first one's middle
    x0 = x - widths[0] * U / 2 + G / 2
    ws = [w * U for w in widths]
    ws[0] -= G / 2
    ws[-1] -= G / 2
    kb.keys(x0, sb(z) - 0.66, sb(z) + 0.66, ws, color, WELL, h=KH, inset=0.1, space=G, front=len(widths) > 1)


row(5.95, -11.03, [1] * 12, KEY)
row(5.95, 11.83, [1], RED)
row(7.78, -11.9, [1], CREAM)
row(7.78, -10.0, [1] * 11, KEY)
row(7.78, 10.9, [1, 1], CREAM)
row(9.62, -11.4, [1], CREAM)
row(9.62, -9.5, [1] * 10, KEY)
row(9.62, 10.45, [2], CREAM)
row(9.62, 13.2, [1], CREAM)
row(11.45, -10.8, [1.5], CREAM)
row(11.45, -8.42, [1] * 10, KEY)
row(11.45, 11.0, [1.5], CREAM)
kb.block(-4.5, sb(13.95), 5.8, sb(12.85), KH, KEY, inset=0.1, skip=(2,))
# the groove round it, the badge
g = 0.09
for a0, b0, a1, b1 in ((-16.3, sb(15.0), 16.5, sb(15.0) + 2 * g), (-16.3, sb(2.95), 16.5, sb(2.95) + 2 * g), (-16.75, sb(14.5), -16.75 + 2 * g, sb(3.4)), (16.75, sb(14.5), 16.75 + 2 * g, sb(3.4))):
    deck.rect(a0, b0, a1, b1, LINE)
deck.rect(-7.35, sb(1.85), 8.0, sb(0.4), WHITE)
deck.rect(-7.15, sb(1.7), -1.75, sb(0.55), WELL, 0.04)
deck.rect(2.45, sb(1.7), 7.8, sb(0.55), WELL, 0.04)
deck.rect(-6.4, sb(1.25), -2.5, sb(0.95), WHITE, 0.06)    # its lettering, as plain bars
deck.rect(3.6, sb(1.25), 6.6, sb(0.95), WHITE, 0.06)
for x, c in ((-1.4, RED), (-0.15, GREEN), (1.1, BLUE)):
    deck.rect(x, sb(1.65), x + 0.95, sb(1.1), c, 0.04)

# ---------------------------------------------------------------- the slot with its flap
DEEP = 4.6
R.walls(rect(-SZ0, SY0, -SZ1, SY1), -DEEP, 0, HOLE, inward=True)
R.rect(-SZ0, SY0, -SZ1, SY1, HOLE, -DEEP)
with m.part('flap'):
    R.rect(-SZ0 + 0.06, SY0 + 0.04, -SZ1 - 0.06, SY1 - 0.04, FLAP, -0.12)
    m.polygon([(W - 0.2, SY0 + 0.04, SZ0 - 0.06), (W - 0.2, SY0 + 0.04, SZ1 + 0.06), (W - 0.2, SY1 - 0.04, SZ1 + 0.06), (W - 0.2, SY1 - 0.04, SZ0 - 0.06)], FLAP, normal=(-1, 0, 0))
    for a in (6.0, 13.7):
        R.rect(a, SY0 + 0.5, a + 0.35, SY1 - 0.35, LINE, -0.1)

# ---------------------------------------------------------------- the back (a = -x)
bk = back(m, -17.15)
for a, y, r in ((-1.15, 2.95, 0.55), (4.7, 3.05, 0.82), (7.25, 3.05, 0.82), (11.0, 3.05, 0.82), (13.4, 3.05, 0.82)):
    bk.disc(a, y, r, HOLE, seg=8)
    bk.disc(a, y, r * 0.45, SOCKET, 0.04, seg=4)
bk.rect(1.0, 2.15, 3.4, 4.0, WHITE)
bk.rect(1.7, 2.2, 2.75, 3.0, HOLE, 0.04)
for a in (-10.8, 16.5):                                   # reset and power
    bk.stud(a, 2.6, 0.45, 0.9, HOLE, seg=5)
bk.rect(-W, 1.9, W, 2.0, LINE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    # it lies label up, its top to the left; `x` is where its lower edge ends up
    x, y, z = W - 3.5 + 7.35, SY0 + 0.13 + 0.97, (SZ0 + SZ1) / 2
    print(save_system('trs80coco', [40, 30], [((x + 14, y + 7, z), (-60, 90, 0)), ((x + 4.2, y, z), (-90, 90, 0)), ((x, y, z), (-90, 90, 0))],
                      parts={'flap': {'hinge': {'pivot': [W - 0.16, SY1 - 0.04, SZ0], 'axis': [0, 0, 1], 'angle': -88}}},
                      steps=[{'time': 0.6, 'media': [0, 1]}, {'time': 0.2, 'open': ['flap']}, {'time': 0.5, 'media': [1, 2]}]))
