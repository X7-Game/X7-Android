# SPDX-License-Identifier: GPL-3.0-or-later
"""Dragon 32 (1982), low-poly, front to +Z.

32.6 cm wide, 38.3 cm deep, 9.7 cm high. The sides are measured on Commons
"Dragon 32 right side.jpg" and "Dragon 32 left side.jpg" (both straight), the
top on "Dragon 32.jpg" fitted to them, scaled by the keys (1.905 cm apart);
the vents at the back on "Dragon 64, back view.jpg". Signature features:
  * a cream case that is deeper than wide: the sloping keyboard, a sharp step
    up to the flat back half, a long bevel at the very back
  * the black badge with a red mark and letters in six colours, plain bars
    here, and the fine ribs behind it
  * black typewriter keys with a wide space bar
  * the blue-grey base under the cream, with the framed cartridge bay in the
    right side

The cartridge goes into the bay label up. How far is an estimate: it stops
where the label is still in sight.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, left, level, rect, right, save_system, slope  # noqa: E402

CREAM = (222, 219, 198)
LINE = (156, 150, 132)
BASE = (148, 158, 165)
KEY = (57, 56, 66)
GAP = (16, 16, 24)
HOLE = (14, 14, 16)
INNER = (90, 89, 90)
SOCKET = BASE
WHITE = (239, 239, 239)
RED = (222, 40, 41)
RAINBOW = [RED, (239, 121, 33), (239, 211, 49), (57, 162, 66), (0, 138, 148), (33, 93, 198)]

W, WB = 16.3, 15.7                                        # half widths of the cream case and the base
A, B, C, D = (19.18, 2.9), (18.87, 4.79), (2.54, 8.46), (1.7, 9.6)      # (z, y) of the upper shell, from the front
E, F, G = (-14.28, 9.6), (-19.14, 6.43), (-19.0, 5.87)
K = (2.74, 5.8)                                           # where the line round the case bends

m = Model('dragon', 'console')


def strip(p, q, w, color, n):
    m.polygon([(-w, p[1], p[0]), (w, p[1], p[0]), (w, q[1], q[0]), (-w, q[1], q[0])], color, normal=n)


deck = slope(m, B[1], B[0], C[1], C[0])
top = level(m, D[1])


def sb(z):
    return (B[0] - z) * deck.len / (B[0] - C[0])


# ---------------------------------------------------------------- the upper shell
KH_ = [(-14.35, sb(15.02)), (-8.7, sb(15.02)), (-8.7, sb(17.0)), (7.1, sb(17.0)), (7.1, sb(15.02)), (11.85, sb(15.02)), (11.85, sb(13.15)), (13.55, sb(13.15)),
       (13.55, sb(11.2)), (13.2, sb(11.2)), (13.2, sb(9.35)), (12.25, sb(9.35)), (12.25, sb(7.4)), (-13.0, sb(7.4)), (-13.0, sb(9.35)), (-13.9, sb(9.35)), (-13.9, sb(11.2)), (-14.35, sb(11.2))]
deck.rect(-W, 0, W, deck.len, CREAM, 0)
deck.poly(KH_, GAP, 0.03)                                 # the dark ground the keys stand on
strip(A, B, W, CREAM, (0, 0, 1))
strip(C, D, W, CREAM, (0, 1, 1))
top.rect(-W, -D[0], W, -E[0], CREAM, 0)
strip(E, F, W, CREAM, (0, 1, -1))
strip(F, G, W, CREAM, (0, 0, -1))
for s in (-1, 1):
    m.polygon([(s * W, y, z) for z, y in (A, B, C, D, E, F, G, K)], CREAM, normal=(s, 0, 0))
    for p, q in ((A, K), (K, G)):
        m.polygon([(s * (W + 0.02), y, z) for z, y in (p, q, (q[0], q[1] - 0.13), (p[0], p[1] - 0.13))], LINE, normal=(s, 0, 0))
# the lower cream band, with the bay's frame on the right
L0, L1, L2, L3 = (18.76, 1.38), (15.86, 1.45), (3.73, 3.2), (-18.86, 3.57)
strip(L0, A, W, CREAM, (0, 0, 1))
strip(G, L3, W, CREAM, (0, 0, -1))
strip(L0, L1, W, LINE, (0, -1, 0))
m.polygon([(-W, y, z) for z, y in (A, K, G, L3, L2, L1, L0)], CREAM, normal=(-1, 0, 0))
R = right(m, W)
SZ0, SZ1, SY0, SY1 = 2.95, -7.75, 1.22, 3.5
FR = [(-8.7, 3.57), (-8.2, 0.73), (3.38, 0.73)]           # the frame below the band
R.sheet([(-z, y) for z, y in (A, K, G, L3, *FR, L2, L1, L0)], [(-SZ0, SY0, -SZ1, SY1)], CREAM)
for (z0, y0), (z1, y1) in (((4.1, 5.5), (3.73, 3.3)), ((-9.1, 5.75), (-8.7, 3.6))):
    m.polygon([(W + 0.02, y0, z0 + 0.05), (W + 0.02, y0, z0 - 0.05), (W + 0.02, y1, z1 - 0.05), (W + 0.02, y1, z1 + 0.05)], LINE, normal=(1, 0, 0))
for (z0, y0), (z1, y1), n in ((FR[0], FR[1], (0, 0, -1)), (FR[2], L2, (0, 0, 1)), (FR[1], FR[2], (0, -1, 0))):
    m.polygon([(W, y0, z0), (W, y1, z1), (WB, y1, z1), (WB, y0, z0)], CREAM, normal=n)

# ---------------------------------------------------------------- the base and its feet
bp = [(18.5, 1.42), (15.86, 0.62), (-17.74, 0.62), (-18.0, 3.57), (3.73, 3.2)]
m.polygon([(-WB, y, z) for z, y in bp], BASE, normal=(-1, 0, 0))
for q_ in ([bp[0], bp[1], (3.2, 0.62), (3.2, 3.2), bp[4]], [(-8.0, 0.62), bp[2], bp[3], (-8.0, 3.57)]):     # the bay is between them
    m.polygon([(WB, y, z) for z, y in q_], BASE, normal=(1, 0, 0))
strip(bp[0], bp[1], WB, BASE, (0, -0.5, 1))
strip(bp[2], bp[3], WB, BASE, (0, 0, -1))
for z in (12.6, -14.5):
    for s in (-1, 1):
        for z_, n in ((z + 0.9, 1), (z - 0.9, -1)):
            m.polygon([(s * 13.2, 0, z_), (s * 15.2, 0, z_), (s * 15.2, 0.62, z_), (s * 13.2, 0.62, z_)], GAP, normal=(0, 0, n))
        m.polygon([(s * 15.2, 0, z - 0.9), (s * 15.2, 0, z + 0.9), (s * 15.2, 0.62, z + 0.9), (s * 15.2, 0.62, z - 0.9)], GAP, normal=(s, 0, 0))

# ---------------------------------------------------------------- the keys
U, Q, H = 1.908, 0.8, 0.95
for z, x0, ws in ((8.45, -12.8, [1] * 13), (10.3, -13.74, [1] * 14), (12.15, -13.28, [1] * 11 + [2, 1]), (13.95, -13.28, [1.5] + [1] * 10 + [1.6])):
    deck.keys(x0, sb(z) - Q, sb(z) + Q, [w * U for w in ws], KEY, GAP, h=H, inset=0.28, space=0.24)
deck.block(-8.45, sb(16.85), 6.95, sb(15.25), H - 0.1, KEY, inset=0.28, skip=(2,))
for a0, b0, a1, b1 in ((-14.75, sb(17.3), 14.55, sb(17.15)), (-14.75, sb(5.85), 14.55, sb(5.7)), (-14.75, sb(17.3), -14.65, sb(5.7)), (14.45, sb(17.3), 14.55, sb(5.7))):
    deck.rect(a0, b0, a1, b1, LINE)

# ---------------------------------------------------------------- the badge, the ribs, the vents
top.rect(-14.6, -0.85, 2.9, 1.3, HOLE)
top.poly([(-13.8, -0.3), (-12.2, -0.55), (-10.4, -0.5), (-11.2, 0.0), (-10.1, 0.95), (-11.6, 0.55), (-12.9, 1.0), (-12.4, 0.35)], RED, 0.04)
for i, c in enumerate(RAINBOW):
    top.rect(-7.6 + i * 1.23, -0.3, -6.62 + i * 1.23, 0.75, c, 0.04)
top.rect(0.05, -0.3, 1.9, 0.75, WHITE, 0.04)
for i in range(6):
    top.rect(-W, 2.6 + i * 0.86, W, 2.92 + i * 0.86, LINE)
bev = Plane(m, (0, F[1], F[0]), (-1, 0, 0), (0, E[1] - F[1], E[0] - F[0]))      # the bevel at the back (a = -x)
for a0 in (-12.1, 3.7):
    for i in range(7):
        bev.rect(a0 + i * 1.45, 1.3, a0 + 0.45 + i * 1.45, 4.6, HOLE)

# ---------------------------------------------------------------- the cartridge bay
DEEP = 5.0
R.walls(rect(-SZ0, SY0, -SZ1, SY1), -DEEP, 0, INNER, inward=True)
R.rect(-SZ0, SY0, -SZ1, SY1, HOLE, -DEEP)
R.block(-0.1, 1.6, 5.0, 2.65, 0.9, SOCKET, base=-DEEP, inset=0.0)
R.rect(0.2, 2.0, 4.7, 2.25, HOLE, -DEEP + 0.92)

# ---------------------------------------------------------------- the left side's sockets and the back's
e = left(m, -WB)                                          # (a = z)
e.disc(-10.6, 2.25, 0.62, SOCKET, seg=8)
e.disc(-10.6, 2.25, 0.3, HOLE, 0.04, seg=6)
e.disc(-8.1, 2.1, 0.45, HOLE, seg=6)
e.rect(-6.25, 1.35, 1.64, 2.95, INNER)
for z in (-5.27, -3.22, -1.3):
    e.disc(z, 2.2, 0.7, HOLE, 0.04, seg=8)
e.rect(2.3, 1.1, 6.35, 2.25, HOLE)
bk = back(m, -18.0)
bk.rect(3.6, 1.1, 6.4, 2.7, HOLE)
bk.disc(8.2, 1.9, 0.55, HOLE, seg=6)
bk.disc(-6.0, 1.9, 0.75, HOLE, seg=8)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    x, y, z = W - 2.6, SY0 + 0.15 + 0.97, (SZ0 + SZ1) / 2
    print(save_system('dragon', [40, 30], [((x + 14, y + 7, z), (-60, -90, 0)), ((x + 3.4, y, z), (-90, -90, 0)), ((x, y, z), (-90, -90, 0))],
                      steps=[{'time': 0.7, 'media': [0, 1]}, {'time': 0.5, 'media': [1, 2]}]))
