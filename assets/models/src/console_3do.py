# SPDX-License-Identifier: GPL-3.0-or-later
"""Panasonic FZ-1 R.E.A.L. 3DO Interactive Multiplayer (1993), low-poly, front
to +Z.

30.2 x 9.35 x 29 cm. Both front photos (Commons "Panasonic-3DO-FZ1-Console-
FL.jpg" and "-FR.jpg") were fitted with the towers as circles; the size comes
from the 9-pin controller port. Signature features, in this order:
  * the shape: a flat square body hung between four fluted round towers that
    stand out at the corners and carry it as feet
  * the raised square lid with round corners, "Panasonic" cut into it
  * the wide disc door at the top of the front, gold lettering on it
  * the two champagne bars round the front towers: POWER, OPEN/CLOSE
  * the front folds back under at a crease, with the controller port on it
  * slanted vents along both sides; the sockets at the back

The disc door comes out with the tray; the disc is laid on it, label up, and
goes in with it.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, left, level, loft, right, save_system  # noqa: E402

BODY = (66, 65, 66)           # black plastic, lifted so that it shades
DOOR = (49, 48, 49)           # the glossy disc door
DARK = (24, 24, 24)           # vents, seams, cut letters
FOOT = (41, 40, 41)
TAN = (198, 178, 148)         # the champagne bars
GOLD = (231, 219, 132)        # the door's lettering
MARK = (156, 158, 156)        # printed marks
TRAY = (90, 89, 90)
RED, YELLOW, WHITE = (198, 40, 41), (231, 199, 41), (222, 222, 222)

m = Model('3do', 'console')
CX, CZ, R = 11.5, 10.9, 3.6                              # the towers
F, G = 13.75, 14.4                                       # the front's and sides' planes
YT, YC, YB, IN = 8.85, 3.0, 1.1, 1.0                     # top, crease, bottom edge, how far it folds back
YS = 5.6                                                 # the seam
AX, AZ = CX - math.sqrt(R * R - (F - CZ) ** 2), CZ - math.sqrt(R * R - (G - CX) ** 2)

# ---------------------------------------------------------------- the towers: fluted, on smooth feet
corners = ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270))    # (x, z, turn)


def around(sx, sz, turn, n, a0, a1, rad):
    """points on a tower from a0 to a1 degrees, 45 being straight out"""
    out = []
    for i in range(n + 1):
        t = math.radians(a0 + (a1 - a0) * i / n)
        out.append((sx * (CX + rad(i) * math.cos(t)), sz * (CZ + rad(i) * math.sin(t))))
    return out if sx * sz > 0 else out[::-1]


for sx, sz, turn in corners:
    ring = around(sx, sz, turn, 24, -62, 152, lambda i: R if i % 2 else R - 0.2)
    loft(m, [(x, 0.85, z) for x, z in ring], [(x, YT, z) for x, z in ring], BODY, closed=False)
    ring = around(sx, sz, turn, 6, -62, 152, lambda i: R - 0.12)
    loft(m, [(x, 0, z) for x, z in ring], [(x, 0.85, z) for x, z in ring], FOOT, closed=False)

# ---------------------------------------------------------------- the top: the margin round the lid, the lid
t = level(m, YT)
rim = []                                                 # (x, -z), counter-clockwise from the front right
u = math.degrees(math.acos((G - CX) / R))                # where a side meets the tower
w = 180 - math.degrees(math.asin((F - CZ) / R))          # where the front does
for cx, cy, a0, a1 in ((CX, -CZ, -w, u), (CX, CZ, -u, w), (-CX, CZ, 180 - w, 180 + u), (-CX, -CZ, 180 - u, 180 + w)):
    rim += [(cx + R * math.cos(math.radians(a0 + (a1 - a0) * i / 8)), cy + R * math.sin(math.radians(a0 + (a1 - a0) * i / 8))) for i in range(9)]
LX, LZ0, LZ1, LR = 12.75, -12.3, 11.9, 2.3               # the lid (b = -z)


def rounded(d, n=3):
    out = []
    for cx, cy, a0 in ((LX - LR, LZ0 + LR, -90), (LX - LR, LZ1 - LR, 0), (-LX + LR, LZ1 - LR, 90), (-LX + LR, LZ0 + LR, 180)):
        out += [(cx + (LR - d) * math.cos(math.radians(a0 + 90 * i / n)), cy + (LR - d) * math.sin(math.radians(a0 + 90 * i / n))) for i in range(n + 1)]
    return out


t.sheet(rim, [], BODY)
low, high = rounded(0), rounded(0.32)
loft(m, [(x, YT, -y) for x, y in low], [(x, YT + 0.5, -y) for x, y in high], FOOT)
T = level(m, YT + 0.5)
T.sheet(high, [], BODY)
for i in range(9):                                       # the cut letters' places
    if i in (6, 7):
        continue
    T.poly([(-7.2 + i * 1.6, -0.6), (-5.95 + i * 1.6, -0.6), (-5.75 + i * 1.6, 0.6 + (0.6 if i == 0 else 0)), (-7.0 + i * 1.6, 0.6 + (0.6 if i == 0 else 0))], DARK, 0.01)
T.poly([(2.5, -0.6), (3.7, -0.6), (3.85, 0.6), (2.65, 0.6)], DARK, 0.01)
T.poly([(4.15, -0.6), (4.7, -0.6), (4.9, 1.1), (4.35, 1.1)], DARK, 0.01)
T.rect(-3.5, -3.1, 3.5, -3.0, MARK)
for i in range(4):
    T.rect(-2.9 + i * 1.6, -2.7, -1.9 + i * 1.6, -2.0, MARK)

# ---------------------------------------------------------------- the front: the door's opening, the fold, the marks
f = front(m, F)
X0, X1, Y0, Y1 = -6.9, 7.0, 5.72, 8.3
f.sheet([(-AX, YC), (AX, YC), (AX, YT), (-AX, YT)], [(X0, Y0, X1, Y1)], BODY)
f.well(X0, Y0, X1, Y1, 14.6, DARK)
fold = Plane(m, (0, YB, F - IN), (1, 0, 0), (0, YC - YB, IN))
FL = math.hypot(YC - YB, IN)
fold.rect(-CX, 0, CX, FL, BODY, 0)
f.rect(-AX, YS - 0.04, X0 + 0.1, YS + 0.04, DARK)
f.rect(X1 - 0.1, YS - 0.04, AX, YS + 0.04, DARK)
f.rect(-7.85, 3.25, -7.1, 4.75, MARK)                    # the 3DO mark
f.rect(-7.75, 3.65, -7.2, 4.65, BODY, 0.03)
f.rect(-7.6, 3.85, -7.35, 4.5, MARK, 0.04)
f.rect(-3.5, 3.95, 3.5, 4.05, MARK)                      # the name's line
for i in range(4):
    f.rect(-1.5 + i * 0.8, 4.2, -1.0 + i * 0.8, 4.6, MARK)
f.rect(6.75, 3.3, 8.2, 4.0, MARK)                        # the disc mark
f.rect(6.95, 3.45, 8.0, 3.7, BODY, 0.03)
f.rect(2.95, YC, 4.8, YC + 0.2, DARK)                    # the controller port, on the crease
fold.poly([(3.15, FL - 0.72), (4.6, FL - 0.72), (4.8, FL), (2.95, FL)], DARK, 0.02)
fold.rect(3.3, FL - 0.3, 4.45, FL - 0.2, GOLD, 0.03)

# the bars round the front towers
for s in (-1, 1):
    a = [(s * CX + (R + 0.28) * math.sin(math.radians(g)), CZ + (R + 0.28) * math.cos(math.radians(g))) for g in (-24, -8, 8, 24)]
    loft(m, [(x, 5.45, z) for x, z in a], [(x, 6.05, z) for x, z in a], TAN, closed=False)
    b = [(s * CX + (R - 0.2) * math.sin(math.radians(g)), CZ + (R - 0.2) * math.cos(math.radians(g))) for g in (-24, -8, 8, 24)]
    for i in range(3):
        m.polygon([(a[i][0], 6.05, a[i][1]), (a[i + 1][0], 6.05, a[i + 1][1]), (b[i + 1][0], 6.05, b[i + 1][1]), (b[i][0], 6.05, b[i][1])], TAN, normal=(0, 1, 0))
    for i, n in ((0, -1), (3, 1)):
        m.polygon([(a[i][0], 5.45, a[i][1]), (a[i][0], 6.05, a[i][1]), (b[i][0], 6.05, b[i][1]), (b[i][0], 5.45, b[i][1])], TAN, normal=(n, 0, 0))

# ---------------------------------------------------------------- the tray
ZD = F - 6.75                                            # the disc's middle, tray in
with m.part('tray'):
    a0, a1, b0, b1, TH = X0 + 0.07, X1 - 0.07, Y0 + 0.07, Y1 - 0.07, 6.35
    f.rect(a0, b0, a1, b1, DOOR, 0)
    B = back(m, F - 0.35)
    B.rect(-a1, b0, -a0, b1, DOOR, 0)
    level(m, b1).rect(a0, -F, a1, -F + 0.35, DOOR, 0)
    for x, pl in ((a0, left(m, a0)), (a1, right(m, a1))):
        z0, z1 = (F - 0.35, F) if x == a0 else (-F, -F + 0.35)
        pl.rect(z0, b0, z1, b1, DOOR, 0)
    for i in range(9):                                   # the gold lettering's places
        w = 0.36 if i != 7 else 0.14
        f.rect(-2.42 + i * 0.52, 6.75, -2.42 + i * 0.52 + w, 7.2 + (0.18 if i in (0, 7) else 0), GOLD)
    p = level(m, TH)
    p.rect(X0 + 0.4, -F + 0.35, X1 - 0.4, -0.35, TRAY, 0)
    p.disc(0.05, -ZD, 6.2, FOOT, 0.01, seg=16)
    p.disc(0.05, -ZD, 2.0, TRAY, 0.02, seg=8)
    front(m, F - 0.36).rect(X0 + 0.4, TH - 0.5, X1 - 0.4, TH, TRAY, 0)

# ---------------------------------------------------------------- the sides and the back
r_, l_ = right(m, G), left(m, -G)
for pl in (r_, l_):
    pl.rect(-AZ, YC, AZ, YT, BODY, 0)
    pl.rect(-AZ, YS - 0.04, AZ, YS + 0.04, DARK)
    for i in range(4):                                   # the slanted vents, in four groups
        for j in range(3):
            a = -7.6 + i * 3.9 + j * 1.0
            pl.poly([(a, 6.2), (a + 0.45, 6.2), (a + 0.95, 8.1), (a + 0.5, 8.1)], DARK, 0.02)
for x, s in ((G, 1), (-G, -1)):
    m.polygon([(x, YC, -CZ), (x, YC, CZ), (x - s * IN, YB, CZ), (x - s * IN, YB, -CZ)], BODY, normal=(s, -0.4, 0))
r_.rect(-4.6, 4.2, -2.6, 4.9, DARK)
b_ = back(m, -F)
b_.rect(-AX, YC, AX, YT, BODY, 0)
m.polygon([(-CX, YC, -F), (CX, YC, -F), (CX, YB, -F + IN), (-CX, YB, -F + IN)], BODY, normal=(0, -0.4, -1))
b_.rect(-AX, YS - 0.04, AX, YS + 0.04, DARK)
b_.rect(-9.2, 3.3, -5.2, 4.7, DARK)                      # the expansion slot
for a, c, q in ((-2.9, DARK, 0.45), (-0.4, DARK, 0.6), (1.6, YELLOW, 0.42), (3.1, RED, 0.42), (4.6, WHITE, 0.42)):
    b_.disc(a, 4.2, q, c, 0.02, seg=8)
for i in range(6):                                       # the fan's grille
    b_.rect(4.3 + i * 0.75, 6.3, 4.75 + i * 0.75, 8.1, DARK)
b_.rect(5.6, 3.3, 8.6, 4.1, WHITE)
even(m, BODY, TRAY)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    OUT, y, x = 13.6, TH + 0.1, 0.05
    print(save_system('3do', [30, 28], [((x, y + 11.0, ZD + OUT + 14.0), (-72, 0, 0)), ((x, y + 2.5, ZD + OUT + 6.0), (-90, 0, 0)), ((x, y, ZD + OUT + 6.0), (-90, 0, 0)),
                                        ((x, y, ZD + 6.0), (-90, 0, 0))],
                      parts={'tray': {'slide': [0, 0, OUT]}},
                      steps=[{'time': 0.4, 'open': ['tray']}, {'time': 0.75, 'media': [0, 2]}, {'time': 0.5, 'close': ['tray'], 'media': [2, 3]}]))
