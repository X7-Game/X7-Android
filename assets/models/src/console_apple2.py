# SPDX-License-Identifier: GPL-3.0-or-later
"""Apple IIe (1983) with a Disk II on its lid, low-poly, front to +Z.

The computer is 38.4 x 45.5 cm and 10.9 cm high, the drive 15.2 x 8.9 x 22.4
cm. Measured on the photos of the Charles Cros collection (Bibliotheque
nationale de France, on Commons: "Micro-ordinateur Apple IIe modele n
A2S2064P ... (01-22 of 23).jpg") fitted together. Signature features:
  * the wedge: a level top at the back, one long slope down over the keyboard
    to a thin front edge, and the dark base cut away under it
  * the lid with its seams, and the step in front of it
  * the slits that wrap over both top edges
  * the Disk II with its black face, the slot in a long groove, and the door in
    the middle that swings up into the drive
The 5.25" floppy goes in label up, the oval first; then the door shuts.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, drive_sa400, level, loft, rect, right, left, save_system, slope  # noqa: E402

CASE = (222, 211, 189)
SEAM = (107, 97, 82)
KEY = (165, 154, 129)
GAP = (57, 52, 41)
BASE = (82, 73, 66)           # the painted metal base and back plate
COVER = (107, 97, 90)
FACE = (49, 48, 49)           # the drive's front
LIP = (74, 73, 74)            # its rough finger plates
HOLE = (12, 12, 12)
METAL = (198, 194, 181)
LAMP = (189, 32, 33)
GREEN, YELLOW, RED, BLUE = (99, 182, 66), (247, 182, 41), LAMP, (57, 109, 181)

H, HW, B = 10.85, 19.2, -22.75
m = Model('apple2', 'console')


def w(z):
    """half the case's width: it narrows a little towards the front"""
    return HW if z <= -1 else HW - 0.8 * (z + 1) / 22


# ---------------------------------------------------------------- the case
T1, T0, D, E, F_ = (22.6, 4.75), (22.75, 3.7), (8.4, 8.0), (6.2, 8.95), (-1.0, H)     # (z, y) down the middle of the deck
ZC, XC = 21.0, 16.9                                       # the rounded front corners
yc = 4.75 + (T1[0] - ZC) * (D[1] - T1[1]) / (T1[0] - D[0])
yl = 3.7 * (ZC - 16.2) / (22.75 - 16.2)
for s in (-1, 1):
    n = (s, 0, 0)
    side = [(16.2, 0), (ZC, yl), (ZC, yc), D, E, F_, (-1.0, 0)]
    m.polygon([(s * w(z), y, z) for z, y in side], CASE, normal=n)
    m.polygon([(s * HW, y, z) for z, y in ((-1.0, 0), F_, (-20.6, H), (-21.4, 10.0), (-21.4, 0))], CASE, normal=n)
    m.polygon([(s * w(ZC), yl, ZC), (s * XC, *T0[::-1]), (s * XC, *T1[::-1]), (s * w(ZC), yc, ZC)], CASE, normal=(s, 0, 1))
    m.polygon([(s * HW, 0, -21.4), (s * HW, 10.0, -21.4), (s * 17.9, 10.0, B), (s * 17.9, 0, B)], CASE, normal=(s, 0, -1))
m.polygon([(-XC, *T0[::-1]), (XC, *T0[::-1]), (XC, *T1[::-1]), (-XC, *T1[::-1])], CASE, normal=(0, 0, 1))
m.polygon([(-w(16.2), 0, 16.2), (w(16.2), 0, 16.2), (w(ZC), yl, ZC), (XC, *T0[::-1]), (-XC, *T0[::-1]), (-w(ZC), yl, ZC)], BASE, normal=(0, -1, 1))
deck = slope(m, T1[1], T1[0], D[1], D[0])
step = slope(m, D[1], D[0], E[1], E[0])
ramp = slope(m, E[1], E[0], F_[1], F_[0])
top = level(m, H)
bc = math.hypot(T1[0] - ZC, yc - T1[1])
deck.poly([(-XC, 0), (XC, 0), (w(ZC), bc), (w(D[0]), deck.len), (-w(D[0]), deck.len), (-w(ZC), bc)], CASE)
step.poly([(-w(D[0]), 0), (w(D[0]), 0), (w(E[0]), step.len), (-w(E[0]), step.len)], CASE)
ramp.poly([(-w(E[0]), 0), (w(E[0]), 0), (HW, ramp.len), (-HW, ramp.len)], CASE)
t = [(HW, 20.6), (17.9, 21.6), (-17.9, 21.6), (-HW, 20.6)]
top.poly([(-HW, 1.0), (HW, 1.0)] + t, CASE)
loft(m, [(a, H, -b) for a, b in t], [(HW, 10.0, -21.4), (17.9, 10.0, B), (-17.9, 10.0, B), (-HW, 10.0, -21.4)], CASE, closed=False)

# the lid's seams
step.rect(-14.8, 0, 14.8, 0.2, SEAM)
for s in (-1, 1):
    for p, n in ((step, step.len), (ramp, ramp.len)):
        p.rect(min(s * 14.75, s * 14.92), 0, max(s * 14.75, s * 14.92), n, SEAM)
    if s < 0:                                             # the drive hides the right one
        top.rect(-14.92, 1.0, -14.75, 21.6, SEAM)
    # the slits
    for k in range(12):
        z = -3.0 - k * 1.55
        top.rect(min(s * 17.8, s * HW), -z - 0.27, max(s * 17.8, s * HW), -z + 0.27, GAP)
        if s < 0:
            left(m, -HW).rect(z - 0.27, 7.1, z + 0.27, H, GAP)
        else:
            right(m, HW).rect(-z - 0.27, 7.1, -z + 0.27, H, GAP)
# the badge: two plates, a band of four colours, plain strokes
k = ramp.len / (E[0] - F_[0])
b0, b1 = (E[0] - 4.65) * k, (E[0] - 2.35) * k
ramp.rect(-13.9, b0, -7.7, b1, BASE)
ramp.rect(-7.4, b0, -5.0, b1, BASE)
for i, c in enumerate((BLUE, RED, YELLOW, GREEN)):
    ramp.rect(-13.4, b0 + 0.4 + i * 0.4, -12.0, b0 + 0.8 + i * 0.4, c, 0.04)
ramp.rect(-11.6, b0 + 0.85, -8.2, b1 - 0.85, METAL, 0.04)
ramp.rect(-6.8, b0 + 0.75, -5.6, b1 - 0.75, METAL, 0.04)

# ---------------------------------------------------------------- the keyboard
U = 1.905
X0 = -7.25 * U
R0, RP = 2.1, 1.93
deck.rect(X0 - 0.15, R0 - 0.05, -X0 + 0.15, R0 + 5 * RP + 0.1, GAP)
rows = ([2, 1, 1, 5.5, 1, 1, 1, 1, 1], [2.25] + [1] * 10 + [2.25], [1.75] + [1] * 11 + [1.75], [1.5] + [1] * 13, [1] * 13 + [1.5])
for i, r in enumerate(rows):
    b = R0 + 0.06 + i * RP
    deck.keys(X0, b, b + RP - 0.2, [u * U for u in r], KEY, GAP, h=0.85, inset=0.22, space=0.24)
deck.rect(14.35, 9.75, 16.15, 11.5, GAP)
deck.block(14.5, 9.9, 16.0, 11.35, 0.5, KEY, inset=0.15, skip=(2,))

# ---------------------------------------------------------------- the back (a = -x)
r = back(m, B)
for s in (-1, 1):
    r.rect(min(s * 15.3, s * 17.9), 0, max(s * 15.3, s * 17.9), 10.0, CASE, 0)
r.rect(-15.3, 8.0, 15.3, 10.0, CASE, 0)
r.walls([(15.3, 0), (15.3, 8.0), (-15.3, 8.0), (-15.3, 0)], -0.7, 0, SEAM, inward=True, skip=(3,))
p = back(m, B + 0.7)
p.rect(-15.3, 0, 15.3, 8.0, BASE, 0)
for a0, a1, y0, y1 in ((-14.0, -13.0, 3.8, 7.6), (-11.7, -10.7, 3.8, 7.6), (5.4, 6.4, 3.0, 7.6), (-14.3, -7.4, 1.0, 2.6)):
    p.rect(a0, y0, a1, y1, HOLE)
for a0, a1, y0 in ((-9.6, -8.0, 3.4), (-7.2, -5.7, 3.4), (-4.6, -3.1, 1.8), (-2.2, -0.7, 2.7), (0.2, 1.7, 1.8), (2.8, 4.3, 2.7), (8.5, 13.7, 5.9)):
    p.rect(a0, y0, a1, 7.6, COVER)
p.rect(-10.4, 1.15, -7.6, 2.45, METAL, 0.04)
p.rect(7.6, 0.5, 15.0, 4.8, METAL)
p.rect(8.3, 0.8, 12.3, 3.1, HOLE, 0.04)
p.rect(13.3, 1.4, 14.4, 4.2, HOLE, 0.04)

# ---------------------------------------------------------------- the Disk II
CX, ZF, ZB = 10.6, -0.2, -22.6
SY = H + 5.32
o = [(-7.6, 0), (7.6, 0), (7.6, 8.35), (7.1, 8.85), (-7.1, 8.85), (-7.6, 8.35)]
loft(m, [(CX + a, H + b, ZB) for a, b in o], [(CX + a, H + b, ZF) for a, b in o], CASE, skip=(0,))
back(m, ZB).poly([(-CX - a, H + b) for a, b in o], CASE)
q = back(m, ZB)
q.rect(-CX - 0.6, H + 1.6, -CX + 6.6, H + 7.6, LAMP)
q.rect(-CX, H + 2.0, -CX + 6.0, H + 2.9, METAL, 0.04)
q.rect(-CX, H + 4.6, -CX + 4.0, H + 7.0, METAL, 0.04)
q.rect(-CX - 5.2, H + 5.6, -CX - 1.6, H + 7.0, HOLE)
f = Plane(m, (CX, H, ZF), (1, 0, 0), (0, 1, 0))
i_ = [(-7.4, 0.2), (7.4, 0.2), (7.4, 8.3), (7.1, 8.6), (-7.1, 8.6), (-7.4, 8.3)]
f.sheet(o, [i_], CASE)
R = -0.2                                                  # the black face sits back in the case
f.walls(i_, R, 0, SEAM, inward=True)
DOOR = drive_sa400(m, f, i_, R, slot=5.32, bottom=2.1, top=8.2, crease=5.9, foot=4.5, face=FACE, lip=LIP, hole=HOLE)
f.disc(-4.5, 2.55, 0.36, LAMP, R + 0.02, seg=6)
f.rect(-6.8, 0.85, -4.1, 1.45, METAL, R + 0.02)
for i, c in enumerate((BLUE, RED, YELLOW, GREEN)):
    f.rect(3.8, 1.0 + i * 0.52, 5.75, 1.52 + i * 0.52, c, R + 0.02)
for s in (-1, 1):                                         # its slits
    for k in range(6):
        z = -11.6 - k * 1.6
        u0, u1 = sorted((CX + s * 5.9, CX + s * 7.1))
        level(m, H + 8.85).rect(u0, -z - 0.22, u1, -z + 0.22, GAP)
        m.polygon([(CX + s * (7.1 + d), H + 8.85 - d + 0.015, z + e) for d, e in ((0, -0.22), (0.515, -0.22), (0.515, 0.22), (0, 0.22))], GAP, normal=(s, 1, 0))
        if s < 0:
            left(m, CX - 7.6).rect(z - 0.22, H + 5.9, z + 0.22, H + 8.35, GAP)
        else:
            right(m, CX + 7.6).rect(-z - 0.22, H + 5.9, -z + 0.22, H + 8.35, GAP)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('apple2', [24, 18], [((CX, SY + 6.0, ZF + 14), (-50, 180, 0)), ((CX, SY, ZF + 2.5), (-90, 180, 0)), ((CX, SY, ZF - 14.1), (-90, 180, 0))],
                      parts={'door': DOOR},
                      steps=[{'time': 0.35, 'open': ['door']}, {'time': 0.5, 'media': [0, 1]}, {'time': 0.7, 'media': [1, 2]}, {'time': 0.35, 'close': ['door']}]))
