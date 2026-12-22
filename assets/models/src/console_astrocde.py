# SPDX-License-Identifier: GPL-3.0-or-later
"""Bally Professional Arcade, later Astrocade (1978), low-poly, front to +Z.

38 x 26 x 10 cm. Measured on the photos Commons "Bally-Professional-Arcade-
Console-FL.jpg" and "-FR.jpg", fitted together (2.5 pixels off in 1231); the
scale is that of the Videocade in its opening. Signature features:
  * the shape: a low wedge in wood grain, its band leaning back, the sides
    climbing to a knee and leaning in; a gold line along every edge
  * the black deck sinking between the sides, and the smoked cover of the
    cassette store at the back with the white and red badge
  * the gold calculator keypad with an orange column
  * the cassette opening: the ledge with the pins under it, the metal cradle
    that tips flat when the cassette is pressed down; RESET and EJECT
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, save_system  # noqa: E402

WOOD = (140, 81, 41)
GRAIN = (107, 57, 24)
GOLD = (222, 199, 123)        # trim, the keypad's plate
ORANGE = (239, 162, 41)
BLACK = (49, 48, 49)
PANEL = (82, 81, 82)          # around the cassette opening
KEY = (33, 32, 33)            # keys, the wells
SMOKE = (33, 28, 33)          # the cover's front
TOP = (66, 53, 41)            # its top
METAL = (189, 190, 189)
RED = (222, 24, 33)
WHITE = (239, 239, 239)

m = Model('astrocde', 'console')


def X(y, z):
    return 19.1 + 0.035 * (z - 10.81) - 0.23 * y


# ---------------------------------------------------------------- the wood
P = [(0, 10.81), (2.12, 9.44), (9.5, -3.24), (9.85, -11.75), (0, -15.09)]
Q = [(X(y, z), y, z) for y, z in P]
for s in (-1, 1):
    m.polygon([(s * x, y, z) for x, y, z in Q], WOOD, normal=(s, 0.2, 0))
    for y0, z0, y1, z1, w in ((1.0, 9.6, 6.6, -14.0, 0.28), (3.6, 6.0, 8.6, -12.6, 0.24), (0.7, 1.0, 2.2, -14.2, 0.26)):    # its grain
        e = 0.02
        m.polygon([(s * (X(y, z) + e), y, z) for y, z in ((y0, z0), (y1, z1), (y1 + w, z1 + 0.4), (y0 + w, z0 - 0.5))], GRAIN, normal=(s, 0.2, 0))
(xa, ya, za), (xb, yb, zb) = Q[0], Q[1]
m.polygon([(-xa, ya, za), (xa, ya, za), (xb, yb, zb), (-xb, yb, zb)], WOOD, normal=(0, 0.5, 1))
band = Plane(m, (0, ya, za), (1, 0, 0), (0, yb - ya, zb - za))
for a0, a1, b0, d in ((-18.2, 3.0, 0.75, 0.5), (-6.0, 18.4, 1.55, -0.3)):
    band.poly([(a0, b0), (a1, b0 + d), (a1, b0 + d + 0.2), (a0, b0 + 0.16)], GRAIN, 0.02)

# ---------------------------------------------------------------- the gold edges
G = 0.42
top = Q[1:4]
for s in (-1, 1):
    for (x0, y0, z0), (x1, y1, z1) in zip(top, top[1:]):
        m.polygon([(s * x0, y0, z0), (s * x1, y1, z1), (s * (x1 - G), y1, z1), (s * (x0 - G), y0, z0)], GOLD, normal=(0, 1, 0.3))
Y0, Z0 = 2.2, 9.05                                       # the deck's front edge
m.polygon([(-xb + G, yb, zb), (xb - G, yb, zb), (xb - G, Y0, Z0), (-xb + G, Y0, Z0)], GOLD, normal=(0, 1, 0))

# ---------------------------------------------------------------- the deck
SL = 0.221
n_ = math.hypot(1, SL)
D = Plane(m, (0, Y0, Z0), (1, 0, 0), (0, SL, -1))
B1 = 10.55                                               # the foot of the cover
FX, (FY, FZ) = 15.9, D.at(0, B1, 0)[1:]
KX, KY, KZ = Q[2][0] - G, 9.5, -3.24
A0, A1, B_, BL, BE = 0.0, 10.65, 3.7, 7.05, 8.85          # the cassette opening: sides, rim, lip, the ledge's end
D.sheet([(-xb + G, 0), (xb - G, 0), (FX, B1), (-FX, B1)], [(-1.77, 0.53, 12.18, 9.6)], BLACK)
D.sheet([(-1.77, 0.53), (12.18, 0.53), (12.18, 9.6), (-1.77, 9.6)], [(A0, B_ - 0.75, A1, BE)], PANEL)
for s in (-1, 1):                                        # its rising sides
    m.polygon([(s * (xb - G), Y0, Z0), (s * KX, KY, KZ), (s * FX, FY, FZ)], BLACK, normal=(-s, 1, 0))
for a0, b0, a1, b1 in ((-8.19, 0.45, 12.26, 0.63), (-8.19, 9.5, 12.26, 9.68), (-8.27, 0.45, -8.11, 9.68), (12.1, 0.45, 12.26, 9.68), (-1.85, 0.6, -1.69, 9.5)):
    D.rect(a0, b0, a1, b1, GOLD, 0.03)

# the keypad
D.rect(-8.1, 0.63, -1.85, 9.5, GOLD, 0.02)
D.rect(-3.5, 0.7, -2.1, 7.55, ORANGE, 0.03)
for i in range(4):
    for j in range(6):
        a, b = -6.72 + i * 1.29, 1.12 + j * 1.34
        w, d, h = 0.47, 0.3, 0.3
        D.poly([(a - w, b - d + 0.08), (a + w, b - d + 0.08), (a + w, b + d), (a - w, b + d)], KEY, h)
        m.polygon([D.at(a - w - 0.05, b - d, 0.03), D.at(a + w + 0.05, b - d, 0.03), D.at(a + w, b - d + 0.08, h), D.at(a - w, b - d + 0.08, h)], SMOKE, normal=(0, 0.3, 1))
# RESET and EJECT
D.block(1.05, 0.95, 2.6, 1.95, 0.45, KEY)
D.block(3.75, 0.95, 7.3, 1.95, 0.45, KEY)
D.rect(1.3, 1.3, 2.35, 1.6, GOLD, 0.47)
D.rect(4.3, 1.3, 6.75, 1.6, GOLD, 0.47)

# ---------------------------------------------------------------- the cassette opening
RIM, LIP = -0.45, -0.4
CB, CH, TILT = BL, -2.2, 26.0                            # the cradle's axis (b, h) and how far it stands up
END = 10.75
q = lambda pts, c, n: m.polygon([D.at(*p) for p in pts], c, normal=n)      # noqa: E731
q([(A0, B_ - 0.75, 0), (A1, B_ - 0.75, 0), (A1, B_, RIM), (A0, B_, RIM)], BLACK, (0, 1, -0.4))     # the scoop for the thumb
q([(A0, B_, RIM), (A1, B_, RIM), (A1, B_, -2.6), (A0, B_, -2.6)], KEY, (0, 0, -1))
q([(A0, BE, 0), (A1, BE, 0), (A1, BL, LIP + 0.06), (A0, BL, LIP + 0.06)], PANEL, (0, 1, 1))          # the ledge
q([(A0, BL, LIP + 0.06), (A1, BL, LIP + 0.06), (A1, BL, LIP), (A0, BL, LIP)], BLACK, (0, 0, 1))
for a, s in ((A0, 1), (A1, -1)):
    q([(a, B_ - 0.75, 0), (a, BE, 0), (a, BL, LIP), (a, B_, RIM)], BLACK, (s, 0, 0))
    q([(a, B_, RIM), (a, BL, LIP), (a, END, LIP), (a, END, -3.95), (a, B_, -2.6)], KEY, (s, 0, 0))
q([(A0, END, LIP), (A1, END, LIP), (A1, END, -3.95), (A0, END, -3.95)], KEY, (0, 0, 1))
q([(2.3, 7.7, LIP), (8.4, 7.7, LIP), (8.4, 7.7, LIP - 0.16), (2.3, 7.7, LIP - 0.16)], METAL, (0, 0, 1))      # the pins
ca, sa = math.cos(math.radians(TILT)), math.sin(math.radians(TILT))


def cradle(s, n, up=1.0):
    """(b, h) of a point on the cradle, s behind its axis, n above it"""
    c_, s_ = (ca, sa) if up else (1.0, 0.0)
    return CB + s * c_ + n * s_, CH - s * s_ + n * c_


with m.part('cradle'):
    f0, f1 = cradle(-3.28, 0), cradle(3.45, 0)
    q([(A0 + 0.1, *f0), (A1 - 0.1, *f0), (A1 - 0.1, *f1), (A0 + 0.1, *f1)], METAL, (0, 1, 0))
    g0, g1 = cradle(-2.6, 0.02), cradle(-1.9, 0.02)
    q([(5.0, *g0), (5.6, *g0), (5.75, *g1), (4.85, *g1)], KEY, (0, 1, 0))

# ---------------------------------------------------------------- the smoked cover
C = Plane(m, (0, FY, FZ), (1, 0, 0), (0, KY - FY, KZ - FZ))
H = math.hypot(KY - FY, KZ - FZ)
C.poly([(-FX, 0), (FX, 0), (KX, H), (-KX, H)], BLACK, 0)
C.rect(-15.2, 0.45, 15.2, H - 0.12, SMOKE, 0.03)
C.rect(-15.2, H - 0.12, 15.2, H, METAL, 0.03)            # the light on its edge
C.rect(-1.3, 1.15, 11.1, 4.2, METAL, 0.06)               # the badge
C.rect(-1.15, 1.3, 3.6, 4.05, WHITE, 0.075)
C.rect(3.6, 1.3, 10.95, 4.05, RED, 0.075)
C.poly([(-0.5, 1.9), (0.0, 1.9), (0.8, 3.5), (0.3, 3.5)], METAL, 0.09)
C.rect(0.5, 2.3, 2.9, 2.75, METAL, 0.09)
for a, w in ((4.2, 0.8), (5.3, 0.45), (6.05, 0.8), (7.15, 0.7), (8.15, 0.8), (9.25, 0.95)):
    C.rect(a, 1.85, a + w, 3.2, WHITE, 0.09)
    C.rect(a + w * 0.36, 1.85, a + w * 0.64, 2.5, RED, 0.105)
bx, by, bz = Q[3]
bx -= G
m.polygon([(-KX, KY, KZ), (KX, KY, KZ), (bx, by, bz), (-bx, by, bz)], TOP, normal=(0, 1, 0))
m.polygon([(-KX + 1.2, KY + 0.035, KZ - 0.5), (KX - 1.2, KY + 0.035, KZ - 0.5), (KX - 1.2, KY + 0.045, KZ - 0.85), (-KX + 1.2, KY + 0.045, KZ - 0.85)], SMOKE, normal=(0, 1, 0))
m.polygon([(-Q[3][0], by, bz), (Q[3][0], by, bz), (Q[4][0], 0, Q[4][2]), (-Q[4][0], 0, Q[4][2])], BLACK, normal=(0, 0.3, -1))
k = Plane(m, (0, 0, Q[4][2]), (-1, 0, 0), (0, by, bz - Q[4][2]))
k.rect(-14.6, 5.6, 14.6, 5.8, KEY, 0.03)
for a in (-9.5, -6.0, 4.5, 8.0):
    k.rect(a - 1.1, 1.6, a + 1.1, 3.0, KEY, 0.03)
even(m, BLACK, PANEL)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    A = (A0 + A1) / 2
    deck = math.degrees(math.atan(SL))
    N = 0.2 + 0.65                                       # the cassette's middle over the cradle

    def pose(s, up):
        b, h = cradle(s, N, up)
        return tuple(round(v, 3) for v in D.at(A, b, h)), (round(-90 + deck - (TILT if up else 0), 2), 0, 0)

    print(save_system('astrocde', [28, 34], [((A, 15.5, 17.5), (-62, 0, 0)), pose(-10.8, 1), pose(-3.05, 1), pose(-3.05, 0)],
                      parts={'cradle': {'hinge': {'pivot': [round(v, 3) for v in D.at(0, CB, CH)], 'axis': [1, 0, 0], 'angle': TILT}}},
                      steps=[{'time': 0.45, 'media': [0, 1]}, {'time': 0.4, 'media': [1, 2]}, {'time': 0.3, 'media': [2, 3], 'open': ['cradle']}]))
