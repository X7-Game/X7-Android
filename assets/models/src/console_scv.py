# SPDX-License-Identifier: GPL-3.0-or-later
"""Epoch Super Cassette Vision (1984), low-poly, front to +Z.

26.7 x 19.6 x 4.7 cm. Measured on the photos Commons "Super-Cassette-Vision-
FL.jpg" and "-FR.jpg", fitted together (1.7 pixels off in 1231); the scale is
that of the phono socket on its back. Signature features:
  * the shape: a flat pale case that bends down to the front, on a narrower
    foot
  * the big smoked lid over the controllers, bent with the case
  * the black panel with the green band, the red and white name, the slot in
    its white frame on an olive plate, three switches and the white keypad
  * the fine ribs across the back of the top, with five fields of slots
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, level, save_system  # noqa: E402

BODY = (222, 223, 222)
FOOT = (189, 190, 189)
RIB = (165, 166, 165)         # the fields of slots, the sockets
BLACK = (24, 24, 24)
LID = (49, 48, 49)            # the lid where it catches the light
GREEN = (74, 199, 33)
OLIVE = (107, 105, 90)
KEY = (115, 117, 115)
SLOT = (57, 60, 66)           # the slot's flaps
WHITE = (239, 239, 239)
RED = (222, 48, 41)

m = Model('scv', 'console')
W, YT, Y1, YF = 13.2, 4.66, 2.1, 3.0
ZB, ZF, ZK, ZP, ZW = -12.26, 7.23, 0.8, -8.6, -1.85       # back, front, the bend, the panel's back edge, the lid's hinge
PX = 12.4
side = [(YF, ZF), (YT, ZK), (YT, ZB), (Y1, ZB - 0.12), (Y1, ZF + 0.14)]
for s in (-1, 1):                                        # the upper shell
    m.polygon([(s * (W if y > Y1 else W + 0.15), y, z) for y, z in side], BODY, normal=(s, 0, 0))
    m.polygon([(s * PX, YT, ZP), (s * W, YT, ZP), (s * W, YT, ZK), (s * PX, YT, ZK)], BODY, normal=(0, 1, 0))
    m.polygon([(s * PX, YT, ZK), (s * W, YT, ZK), (s * W, YF, ZF), (s * PX, YF, ZF)], BODY, normal=(0, 1, 0.3))
m.polygon([(-W, YF, ZF), (W, YF, ZF), (W + 0.15, Y1, ZF + 0.14), (-W - 0.15, Y1, ZF + 0.14)], BODY, normal=(0, 0, 1))
m.polygon([(-W, YT, ZB), (W, YT, ZB), (W + 0.15, Y1, ZB - 0.12), (-W - 0.15, Y1, ZB - 0.12)], BODY, normal=(0, 0, -1))
t = level(m, YT)
t.rect(-W, -ZP, W, -ZB, BODY, 0)
# the foot
zf, zr, fx, bx = ZF - 0.05, ZB + 0.25, W - 0.1, W - 0.35
top_, bot = [(-fx, zf), (fx, zf), (fx, zr), (-fx, zr)], [(-bx, 6.13), (bx, 6.13), (bx, zr + 0.1), (-bx, zr + 0.1)]
for i in range(4):
    (x0, z0), (x1, z1), (u0, v0), (u1, v1) = top_[i], top_[(i + 1) % 4], bot[i], bot[(i + 1) % 4]
    m.polygon([(x0, Y1, z0), (x1, Y1, z1), (u1, 0, v1), (u0, 0, v0)], FOOT, normal=((0, -0.5, 1), (1, 0, 0), (0, 0, -1), (-1, 0, 0))[i])
f = front(m, ZF + 0.07)
for a0, a1 in ((-2.5, -1.95), (2.3, 2.8)):               # where the cables leave
    f.rect(a0, 2.3, a1, 2.95, BLACK, 0.03)

# ---------------------------------------------------------------- the ribs across the back
for i in range(3):
    t.rect(-12.6, 10.35 + i * 0.62, 12.6, 10.6 + i * 0.62, FOOT, 0.015)
for i in range(5):
    x = -8.95 + i * 1.08
    t.rect(x, 10.3, x + 0.66, 11.95, RIB, 0.025)
    for j in range(2):
        t.rect(x + 0.06, 10.55 + j * 0.72, x + 0.6, 10.75 + j * 0.72, KEY, 0.035)

# ---------------------------------------------------------------- the lid, bent with the case
m.polygon([(-PX, YT, ZW), (PX, YT, ZW), (PX, YT, ZK), (-PX, YT, ZK)], BLACK, normal=(0, 1, 0))
m.polygon([(-PX, YT, ZK), (PX, YT, ZK), (PX, YF + 0.06, ZF - 0.24), (-PX, YF + 0.06, ZF - 0.24)], LID, normal=(0, 1, 0.3))
m.polygon([(-PX, YF + 0.06, ZF - 0.24), (PX, YF + 0.06, ZF - 0.24), (PX, YF, ZF), (-PX, YF, ZF)], BLACK, normal=(0, 1, 0.3))

# ---------------------------------------------------------------- the panel
p = t
SX0, SX1, S0, S1 = -10.42, -2.86, 3.42, 5.12               # the slot (b runs to the back)
p.sheet([(-PX, -ZW), (PX, -ZW), (PX, -ZP), (-PX, -ZP)], [(SX0, S0, SX1, S1)], BLACK)
p.rect(-PX, 1.86, PX, 2.0, BODY, 0.03)
p.rect(-PX, 7.92, PX, 8.42, GREEN, 0.02)
for q_ in ((-11.27, 2.25, SX0, 6.32), (SX1, 2.25, 1.75, 6.32), (SX0, 2.25, SX1, S0), (SX0, S1, SX1, 6.32)):
    p.rect(*q_, OLIVE, 0.02)
p.rect(-11.2, 6.66, 1.7, 6.78, RED, 0.03)
# the name: "Super" in red, "Cassette Vision" in white
for a, w in ((-9.4, 0.36), (-8.96, 0.36), (-8.52, 0.36), (-8.08, 0.3), (-7.7, 0.3)):
    p.poly([(a, 6.95), (a + w, 6.95), (a + w + 0.08, 7.32), (a + 0.08, 7.32)], RED, 0.03)
for a, w, h in ((-7.1, 0.5, 0.62), (-6.45, 0.38, 0.42), (-5.95, 0.34, 0.42), (-5.5, 0.34, 0.42), (-5.05, 0.38, 0.42), (-4.55, 0.2, 0.62), (-4.2, 0.2, 0.62), (-3.85, 0.38, 0.42), (-3.0, 0.5, 0.62), (-2.35, 0.16, 0.42), (-2.05, 0.34, 0.42), (-1.55, 0.16, 0.42), (-1.25, 0.42, 0.42), (-0.7, 0.42, 0.42)):
    p.poly([(a, 6.95), (a + w, 6.95), (a + w + h * 0.2, 6.95 + h), (a + h * 0.2, 6.95 + h)], WHITE, 0.03)
for a0, a1, b in ((-0.6, 1.5, 4.9), (-0.3, 1.2, 4.5), (-0.6, 1.4, 4.1)):
    p.rect(a0, b, a1, b + 0.14, WHITE, 0.03)
# the slot's frame
BZ = 0.2
fr = level(m, YT + BZ)
o = [(-10.92, 2.9), (-2.72, 2.9), (-2.45, 3.1), (-2.45, 5.6), (-2.72, 5.82), (-10.65, 5.82), (-10.92, 5.6)]
fr.sheet(o, [(SX0, S0, SX1, S1)], WHITE)
fr.walls(o, -BZ, 0, BODY)
for a0, b0, a1, b1, n in ((SX0, S0, SX1, S0, (0, 0, -1)), (SX0, S1, SX1, S1, (0, 0, 1)), (SX0, S0, SX0, S1, (1, 0, 0)), (SX1, S0, SX1, S1, (-1, 0, 0))):
    m.polygon([(a0, YT + BZ, -b0), (a1, YT + BZ, -b1), (a1, YT - 0.1, -b1), (a0, YT - 0.1, -b0)], BODY, normal=n)
level(m, YT - 0.1).well(SX0 - 0.05, S0 - 0.2, SX1 + 0.05, S1 + 0.2, YT - 0.1 - 1.5, BLACK)
# POWER, RESET, PAUSE
for b0 in (6.36, 4.22, 2.6):
    p.rect(2.62, b0, 5.2, b0 + 1.1, WHITE, 0.04)
    p.rect(2.86, b0 + 0.22, 4.96, b0 + 0.88, OLIVE, 0.055)
p.block(3.75, 6.62, 4.25, 7.2, 0.3, KEY)
# the keypad
p.rect(6.68, 2.3, 11.25, 7.7, WHITE, 0.04)
for i in range(3):
    for j in range(4):
        p.block(7.12 + i * 1.33, 2.7 + j * 1.24, 8.0 + i * 1.33, 3.44 + j * 1.24, 0.24, KEY, inset=0.07)
        p.rect(7.42 + i * 1.33, 2.95 + j * 1.24, 7.7 + i * 1.33, 3.2 + j * 1.24, WHITE, 0.26)

# ---------------------------------------------------------------- the back
k = back(m, ZB - 0.05)
k.rect(-7.4, Y1 + 0.05, 3.7, 4.05, BLACK, 0.03)
for a, rr in ((-5.5, 0.35), (-1.45, 0.78), (0.35, 0.55)):
    k.disc(a, 3.0, rr, RIB, 0.045, seg=8)
    k.disc(a, 3.0, rr * 0.72, BLACK, 0.06, seg=8)

# ---------------------------------------------------------------- the slot's two flaps
mid = (S0 + S1) / 2
for name, e, i_ in (('front', S0 + 0.03, mid - 0.01), ('rear', S1 - 0.03, mid + 0.01)):
    with m.part(name):
        b0, b1 = sorted((e, i_))
        level(m, YT + 0.02).rect(SX0 + 0.03, b0, SX1 - 0.03, b1, SLOT, 0)
even(m, BODY, FOOT, RIB, KEY, LID)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    x, z, y = (SX0 + SX1) / 2, -mid, 1.78
    hinge = lambda z_, a: {'hinge': {'pivot': [0, YT + 0.02, z_], 'axis': [1, 0, 0], 'angle': a}}       # noqa: E731
    print(save_system('scv', [28, 36], [((x, 14.5, z + 5), (-16, 0, 0)), ((x, 6.4, z), (0, 0, 0)), ((x, y, z), (0, 0, 0))],
                      parts={'front': hinge(-S0 - 0.03, -89), 'rear': hinge(-S1 + 0.03, 89)},
                      steps=[{'time': 0.5, 'media': [0, 1]}, {'time': 0.15, 'open': ['front', 'rear']}, {'time': 0.45, 'media': [1, 2]}]))
