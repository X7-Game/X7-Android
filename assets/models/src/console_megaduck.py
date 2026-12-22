# SPDX-License-Identifier: GPL-3.0-or-later
"""Mega Duck / Cougar Boy (1993), low-poly, standing upright, front to +Z.

10 x 15.2 x 3.2 cm. Measured on Commons "Mega-Duck-Handheld-FL.jpg" and "-FR"
(fitted together, under a pixel off) and "-04" (the back), at the scale of
the cartridge in its bay.
Signature features:
  * the white body, slightly waisted, with big round corners at the bottom
  * the dark slate screen surround, narrower at the bottom, turquoise print
  * the round turquoise pad with four separate nubs, two turquoise buttons
  * two slate ovals on the sides (volume, contrast), the ball shaped power
    switch on top
  * the short bay in the back: the cartridge stands 3 cm out of the top, its
    label to the back
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, left, level, loft, right, save_system  # noqa: E402

WHITE = (239, 239, 239)
LINE = (181, 182, 181)
PANEL = (41, 52, 66)
SLATE = (74, 89, 107)
TEAL = (0, 194, 189)
LCD = (115, 154, 90)
PRINT = (57, 65, 90)
PALE = (189, 190, 198)
DARK = (24, 24, 24)
BROWN = (99, 77, 57)
RED = (189, 48, 49)

m = Model('megaduck', 'console')
half = [(3.3, 0), (4.55, 0.65), (4.97, 2.2), (4.95, 6.2), (4.68, 8.3), (4.78, 13.7), (4.1, 15.0)]
BX, BY, TOP = 2.67, 12.94, 15.2                          # the bay
ZF = -0.62                                               # its floor


def ring(d, z, bay=False):
    s = [(x * (1 - d / 4.9), 7.6 + (y - 7.6) * (1 - d / 7.6)) for x, y in half]
    t = 7.6 + (TOP - 7.6) * (1 - d / 7.6)
    top = [(BX, t), (BX, BY), (-BX, BY), (-BX, t)] if bay else [(BX, t), (-BX, t)]
    return [(x, y, z) for x, y in s + top + [(-x, y) for x, y in s[::-1]]]


def band(p, q, col, nz, skip=()):
    for i in range(len(p)):
        j = (i + 1) % len(p)
        if i in skip:
            continue
        a, b = p[i], p[j]                                # the outline runs counter-clockwise
        m.polygon([a, b, q[j], q[i]], col, normal=(b[1] - a[1], a[0] - b[0], nz))


F, B = 1.6, -1.6
r0, r1, r2 = ring(0.42, F), ring(0.08, 1.15), ring(0, ZF)
band(r1, r0, WHITE, 1.0)
band(r2, r1, WHITE, 0, skip=(len(r1) - 1,))
f = front(m, F)
f.poly([(x, y) for x, y, z in r0], WHITE)
b0, b1, b2 = ring(0, ZF, True), ring(0.1, -1.2, True), ring(0.42, B, True)
n = len(half)
band(b0, b1, WHITE, 0, skip=(n + 1, len(b0) - 1))
band(b1, b2, WHITE, -1.0, skip=(n, n + 1, n + 2))
for s in (-1, 1):                                        # the bay's walls, up to the back
    m.polygon([(s * BX, BY, -1.2), (s * BX, b1[n][1], -1.2), (s * BX, b2[n][1], B), (s * BX, BY, B)], LINE, normal=(-s, 0, 0))
b = back(m, B)
b.poly([(-x, y) for x, y, z in b2][::-1], WHITE)
back(m, ZF).rect(-BX, BY, BX, TOP, WHITE, 0)
w = level(m, BY)
w.sheet([(-BX, -ZF), (BX, -ZF), (BX, -B), (-BX, -B)], [(-2.5, 0.78, 2.5, 1.32)], LINE)
w.well(-2.5, 0.78, 2.5, 1.32, 0.95, BROWN, DARK, skip=(1, 3))

# ---------------------------------------------------------------- the screen
f.poly([(-2.3, 7.45), (2.3, 7.45), (3.25, 8.0), (3.62, 9.5), (3.62, 12.6), (3.1, 13.55), (-3.1, 13.55), (-3.62, 12.6), (-3.62, 9.5), (-3.25, 8.0)], PANEL, 0.02)
f.rect(-2.35, 8.3, 2.35, 12.85, LCD, 0.04)
for x0, x1 in ((-1.95, 0.45), (0.6, 1.95)):
    f.rect(x0, 13.05, x1, 13.29, TEAL, 0.04)
for x0, x1 in ((-2.1, 0.1), (0.25, 2.05)):
    f.rect(x0, 7.86, x1, 8.03, TEAL, 0.04)
for x0, y, x1 in ((-3.2, 12.95, -2.3), (-3.3, 9.05, -2.55), (2.6, 10.5, 3.35)):
    f.rect(x0, y, x1, y + 0.14, PALE, 0.04)
f.disc(3.05, 10.15, 0.12, RED, 0.04, seg=4)
f.rect(-2.8, 14.2, 2.8, 14.32, LINE)

# ---------------------------------------------------------------- the pad and the buttons
cx, cy = -2.3, 4.95
f.disc(cx, cy, 1.27, TEAL, 0.03, seg=8)
for dx, dy in ((0, 1), (1, 0), (0, -1), (-1, 0)):
    a, c = cx + dx * 0.95, cy + dy * 0.95
    hx, hy = (0.27, 0.46) if dy else (0.46, 0.27)
    f.block(a - hx, c - hy, a + hx, c + hy, 0.26, TEAL, inset=0.1, skip=(0,) if dy else ())
for x, y in ((1.22, 5.5), (3.16, 5.78)):
    f.stud(x, y, 0.63, 0.24, TEAL, seg=8, inset=0.14)
f.poly([(0.28, 3.19), (4.04, 3.5), (4.04, 4.02), (0.28, 3.71)], LINE, 0.015)
for x0, y0, x1, y1 in ((0.4, 3.45, 2.07, 3.52), (2.28, 3.6, 3.92, 3.76)):
    f.poly([(x0, y0 - 0.15), (x1, y1 - 0.15), (x1, y1 + 0.15), (x0, y0 + 0.15)], PANEL, 0.03)
for i in range(4):                                       # the speaker
    x, y = 0.95 + i * 0.62, 0.75 + i * 0.04
    f.poly([(x - 0.2, y), (x + 0.16, y), (x + 0.86, y + 1.1), (x + 0.5, y + 1.1)], LINE, 0.015)
    if i:
        f.poly([(x + 0.06, y + 0.2), (x + 0.16, y + 0.2), (x + 0.6, y + 0.9), (x + 0.5, y + 0.9)], DARK, 0.03)


def pen(pts, t=0.15):                                    # the hand lettered name
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        L = math.hypot(xb - xa, yb - ya)
        ex, ey = (xb - xa) / L * t * 0.4, (yb - ya) / L * t * 0.4
        nx, ny = -(yb - ya) / L * t / 2, (xb - xa) / L * t / 2
        f.poly([(xa - ex - nx, ya - ey - ny), (xb + ex - nx, yb + ey - ny), (xb + ex + nx, yb + ey + ny), (xa - ex + nx, ya - ey + ny)], PRINT, 0.02)


pen([(-3.65, 2.2), (-3.5, 3.0), (-3.2, 2.45), (-2.85, 2.9), (-2.85, 2.1)])
pen([(-2.6, 2.4), (-2.2, 2.55), (-2.6, 2.65), (-2.3, 2.1)])
pen([(-1.7, 2.35), (-2.05, 2.4), (-1.75, 2.65), (-1.75, 1.85)])
pen([(-1.15, 2.6), (-1.5, 2.25), (-1.1, 2.25)])
pen([(-1.1, 2.65), (-1.0, 2.15)])
pen([(-3.05, 1.7), (-2.95, 0.95), (-2.35, 1.3), (-3.15, 1.75)])
pen([(-2.1, 1.5), (-1.9, 1.0), (-1.6, 1.5)])
pen([(-1.0, 1.5), (-1.35, 1.25), (-1.0, 1.0)])
pen([(-0.75, 1.65), (-0.7, 0.95)])
pen([(-0.35, 1.5), (-0.7, 1.25), (-0.3, 1.0)])

# ---------------------------------------------------------------- the sides: two dials, a cover, a socket
for s, side in ((1, right(m, 4.64)), (-1, left(m, -4.64))):
    o1 = [(-0.05 * s + 1.12 * math.cos(math.tau * i / 8), 9.0 + 1.5 * math.sin(math.tau * i / 10)) for i in range(10)]
    o2 = [(-0.05 * s + 0.85 * math.cos(math.tau * i / 8), 9.0 + 1.2 * math.sin(math.tau * i / 10)) for i in range(10)]
    loft(m, [side.at(*p, 0) for p in o1], [side.at(*p, 0.34) for p in o2], SLATE)
    side.poly(o2, SLATE, 0.34)
    side.rect(-0.05 * s - 0.27, 8.2, -0.05 * s + 0.27, 9.8, DARK, 0.36)
q = right(m, 4.8)
q.rect(-0.25, 11.75, 0.6, 13.2, LINE, 0.01)
q.rect(-0.17, 11.83, 0.52, 13.12, WHITE, 0.03)
left(m, -4.8).rect(-0.35, 12.0, 0.05, 12.8, DARK, 0.01)

# ---------------------------------------------------------------- the back: battery door, label, screws
for a0, c0, a1, c1 in ((-3.05, 0.87, 3.05, 6.85), (-2.37, 8.9, 2.37, 10.6)):
    b.rect(a0, c0, a1, c1, LINE)
    b.rect(a0 + 0.1, c0 + 0.1, a1 - 0.1, c1 - 0.1, WHITE, 0.035)
for x, y in ((3.55, 14.0), (4.05, 6.6), (3.7, 1.7)):
    for s in (-1, 1):
        b.disc(s * x, y, 0.24, LINE, seg=4)

with m.part('switch'):                                   # the power switch, a ball on the top edge
    t = level(m, TOP + 0.01)
    t.raise_([(-3.35, -0.45), (-2.85, -0.45), (-2.85, 0.05), (-3.35, 0.05)], 0.32, SLATE, inset=0.12)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y, z = BY + 0.03 - 0.78, ZF - 0.03 - 0.41
    print(save_system('megaduck', [-150, 26], [((0, y + 6.5, z), (0, 180, 0)), ((0, y, z), (0, 180, 0))],
                      steps=[{'time': 0.9, 'media': [0, 1]}, {'time': 0.25, 'open': ['switch']}], parts={'switch': {'slide': [0.45, 0, 0]}}))
