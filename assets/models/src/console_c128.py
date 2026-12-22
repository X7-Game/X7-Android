# SPDX-License-Identifier: GPL-3.0-or-later
"""Commodore 128 (1985) with its 1571 disk drive beside it, low-poly, front to
+Z.

The computer is 42.4 cm wide and 31 cm deep, the drive 20.6 x 6.1 x 34 cm.
Measured on Commons photos fitted together, scaled by the keys (1.905 cm
apart): "Commodore-128.jpg" (front), "Commodore-128-Computer-BL-Low.jpg"
(back); the drive on "Commodore 1571.png", "Commodore 1541C and Commodore 1571
disk drives.jpg" and "1571 CIMG0090.jpg". Signature features:
  * the thin wedge that rises over the keyboard to a ridge in its middle and
    falls gently from there to the back
  * the fine grooves across the back half and the small grey name plate
  * light keys with a number pad, and four groups of grey keys above them
  * the low drive with the slot at half height, the gap down its front where
    the fingers reach the disk, and the lever that turns down over the slot
The 5.25" floppy goes in label up, the oval first; then the lever turns down.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, left, loft, rect, right, save_system, slope  # noqa: E402

CASE = (214, 207, 198)
SHADE = (165, 158, 148)       # grooves, recesses
SEAM = (107, 101, 90)
KEY = (239, 235, 222)
GREY = (148, 142, 132)        # the keys at the top
GAP = (57, 52, 49)
PLATE = (173, 170, 173)
PRINT = (239, 239, 239)
HOLE = (16, 16, 16)
METAL = (140, 138, 140)
RED, GREEN = (222, 49, 41), (66, 134, 82)

m = Model('c128', 'console')
BX, DX, Z0 = 10.9, -21.8, 2.8                             # the computer's and the drive's middle; the computer's z = 0
W = 21.2

# ---------------------------------------------------------------- the case
YF, ZK, YR, ZR, YB, ZB = 1.6, 15.0, 5.4, -0.1, 3.85, -15.0   # the deck's front edge, the ridge, the back's top edge


def P(x, y, z):
    return (BX + x, y, Z0 + z)


deck = slope(m, YF, Z0 + ZK, YR, Z0 + ZR)
back_ = slope(m, YR, Z0 + ZR, YB, Z0 + ZB)
L, L2 = deck.len, back_.len


def fb(z):
    return (ZK - z) * L / (ZK - ZR)


def rb(z):
    return (ZR - z) * L2 / (ZR - ZB)


yc = YR + (YB - YR) * (ZR + 2.4) / (ZR - ZB)              # the back slope's height where the corner facet ends
deck.poly([(BX - W, 0), (BX + W, 0), (BX + W, L), (BX - W, L)], CASE)
back_.poly([(BX - W, 0), (BX + W, 0), (BX + W - 0.7, rb(-2.4)), (BX + W - 0.7, L2), (BX - W + 0.7, L2), (BX - W + 0.7, rb(-2.4))], CASE)
m.polygon([P(-W, YF, ZK), P(W, YF, ZK), P(W, 1.1, 15.6), P(-W, 1.1, 15.6)], CASE, normal=(0, 0.6, 1))
m.polygon([P(-W, 1.1, 15.6), P(W, 1.1, 15.6), P(W, 0.4, 15.4), P(-W, 0.4, 15.4)], SHADE, normal=(0, -0.2, 1))
m.polygon([P(-W, 0.4, 15.4), P(W, 0.4, 15.4), P(W, 0.0, 10.6), P(-W, 0.0, 10.6)], SHADE, normal=(0, -1, 0.2))
for s in (-1, 1):
    m.polygon([P(s * W, y, z) for z, y in ((-15.4, 0), (10.6, 0), (15.4, 0.4), (15.6, 1.1), (ZK, YF), (ZR, YR), (-2.4, 4.4), (-15.4, 3.4))], CASE, normal=(s, 0, 0))
    m.polygon([P(s * W, YR, ZR), P(s * (W - 0.7), yc, -2.4), P(s * W, 4.4, -2.4)], CASE, normal=(s, 0.6, -0.3))
    m.polygon([P(s * W, 4.4, -2.4), P(s * (W - 0.7), yc, -2.4), P(s * (W - 0.7), YB, ZB), P(s * W, 3.4, -15.4)], CASE, normal=(s, 0.8, 0))
    for (z0, y0), (z1, y1) in (((-15.4, 2.7), (11.0, 1.35)), ((11.0, 1.35), (15.6, 0.85))):
        m.polygon([P(s * (W + 0.02), y, z) for z, y in ((z0, y0), (z1, y1), (z1, y1 - 0.2), (z0, y0 - 0.2))], SEAM, normal=(s, 0, 0))
m.polygon([P(-W + 0.7, YB, ZB), P(W - 0.7, YB, ZB), P(W, 3.4, -15.4), P(-W, 3.4, -15.4)], CASE, normal=(0, 1, -1))
# the grooves, the name plate, the lamp
for k in range(5):
    z = -7.1 - k * 1.2
    back_.rect(BX - W + 0.7, rb(z), BX + W - 0.7, rb(z - 0.45), SHADE)
back_.rect(BX + 12.6, rb(-1.0), BX + 20.2, rb(-2.3), PLATE)
back_.rect(BX + 14.0, rb(-1.45), BX + 19.4, rb(-1.85), PRINT, 0.04)
deck.rect(BX - 19.6, fb(0.55), BX - 18.0, fb(0.2), GAP)
deck.rect(BX - 20.4, fb(3.9), BX + 20.4, fb(3.72), SHADE)

# ---------------------------------------------------------------- the keys
U = 1.905
for x in (-20.0, -8.3, 3.05, 12.1):
    deck.rect(BX + x - 0.15, fb(3.4), BX + x + 4 * U + 0.15, fb(0.95), GAP)
    deck.keys(BX + x, fb(3.3), fb(3.3) + 1.95, [U] * 4, GREY, GAP, h=0.95, inset=0.25, space=0.28)
deck.rect(BX - 19.75, fb(11.35), BX + 10.85, fb(4.0), GAP)
deck.rect(BX - 13.0, fb(13.15), BX + 4.4, fb(11.35), GAP)
for i, r in enumerate(([1, 1.5] + [1] * 10 + [1.5, 1, 1], [1] * 14 + [2], [1.5] + [1] * 13 + [1.5], [1] * 16)):
    b = fb(11.25) + i * 1.905
    deck.keys(BX - 19.65, b, b + 1.72, [u * U for u in r], KEY, GAP, h=0.95, inset=0.25, space=0.28)
deck.block(BX - 12.9, fb(13.05), BX + 4.25, fb(11.45), 0.95, KEY, inset=0.25, skip=(2,))
deck.rect(BX + 12.0, fb(11.35), BX + 19.75, fb(4.0), GAP)
for i, r in enumerate(([2, 1, 1], [1] * 4, [1] * 4, [1] * 4)):
    b = fb(11.25) + i * 1.905
    deck.keys(BX + 12.1, b, b + 1.72, [u * U for u in r], KEY, GAP, h=0.95, inset=0.25, space=0.28)

# ---------------------------------------------------------------- the back (a = -x) and the right side's sockets
r = back(m, Z0 - 15.4)
o = -BX
r.rect(o - W, 0, o + W, 3.4, CASE, 0)
r.rect(o - W, 2.6, o + W, 2.75, SEAM)
for a0, a1, y0, y1 in ((-14.8, -7.7, 0.15, 2.15), (-7.0, -1.9, 0.15, 1.4), (12.0, 19.3, 0.15, 1.7)):
    r.rect(o + a0, y0, o + a1, y1, HOLE)
    r.rect(o + a0 + 0.8, (y0 + y1) / 2 - 0.15, o + a1 - 0.8, (y0 + y1) / 2 + 0.15, METAL, 0.04)
r.rect(o + 8.2, 0.3, o + 11.6, 2.0, METAL)
r.rect(o + 9.0, 0.7, o + 10.8, 1.6, HOLE, 0.04)
for a in (-0.75, 1.25):
    r.disc(o + a, 1.45, 0.75, HOLE, seg=8)
r.disc(o + 6.5, 1.6, 0.45, METAL, seg=6)
r.rect(o + 3.6, 1.1, o + 4.4, 1.7, HOLE)
q = right(m, BX + W)
for z in (-5.2, -8.0, -12.0):
    q.rect(-(Z0 + z) - 0.95, 0.55, -(Z0 + z) + 0.95, 1.65, HOLE)

# ---------------------------------------------------------------- the 1571
HW, Y0, H, ZF, ZE = 10.3, 0.7, 5.4, 15.2, -18.8
rim = [(-HW, 0.4), (-HW + 0.4, 0), (HW - 0.4, 0), (HW, 0.4), (HW, H - 0.5), (HW - 0.5, H), (-HW + 0.5, H), (-HW, H - 0.5)]
loft(m, [(DX + a, Y0 + b, ZF - 2.2) for a, b in rim], [(DX + a, Y0 + b, ZF) for a, b in rim], CASE, skip=(0, 1, 2))
box = [(-HW + 0.2, 0), (HW - 0.2, 0), (HW - 0.2, H - 0.5), (HW - 0.6, H - 0.1), (-HW + 0.6, H - 0.1), (-HW + 0.2, H - 0.5)]
loft(m, [(DX + a, Y0 + b, ZE) for a, b in box], [(DX + a, Y0 + b, ZF - 2.2) for a, b in box], CASE, skip=(0,))
back(m, ZE).poly([(-DX - a, Y0 + b) for a, b in box], CASE)
Plane(m, (DX, Y0 + H - 0.1, 0), (1, 0, 0), (0, 0, -1)).rect(-HW + 0.6, 11.0, HW - 0.6, 11.3, SHADE)
for a in (-8.2, 8.2):                                     # the feet
    for z in (ZF - 4, ZE + 3):
        front(m, z).rect(DX + a - 0.9, 0, DX + a + 0.9, Y0, GAP, 0)
right(m, DX + HW - 0.2).rect(-ZF + 2.2, 0.3, -ZE, Y0, GAP, 0)       # the dark gap under it
front(m, ZF - 2.2).rect(DX - HW + 0.4, 0.0, DX + HW - 0.4, Y0, GAP, 0)
f = Plane(m, (DX, Y0, ZF), (1, 0, 0), (0, 1, 0))
S0, S1, C0, C1, X0, X1 = 3.05, 3.55, 1.3, 4.2, -5.2, 8.5      # the slot; the gap; the slot's ends
f.sheet([(-HW + 0.4, 0), (C0, 0), (C0, S0), (X0, S0), (X0, S1), (C0, S1), (C0, H), (-HW + 0.5, H), (-HW, H - 0.5), (-HW, 0.4)], [], CASE)
f.sheet([(C1, 0), (HW - 0.4, 0), (HW, 0.4), (HW, H - 0.5), (HW - 0.5, H), (C1, H), (C1, S1), (X1, S1), (X1, S0), (C1, S0)], [], CASE)
D = -0.7
sh = rect(X0, S0, X1, S1)
f.walls(sh, -15.0, D, HOLE, inward=True)
f.poly(sh, HOLE, -15.0)
for a0, a1 in ((X0, C0), (C1, X1)):
    m.polygon([f.at(a0, S0, 0), f.at(a1, S0, 0), f.at(a1, S0, D), f.at(a0, S0, D)], HOLE, normal=(0, 1, 0))
f.rect(C0, S1, C1, H, CASE, D)                            # the gap's floor: flat above the slot, a scoop below it
m.polygon([f.at(C0, 0.9, -0.3), f.at(C1, 0.9, -0.3), f.at(C1, S0, -1.4), f.at(C0, S0, -1.4)], CASE, normal=(0, 0.6, 1))
f.rect(C0, 0, C1, 0.9, CASE, -0.3)
for a, n in ((C0, 1), (C1, -1)):
    m.polygon([f.at(a, 0, 0), f.at(a, S0, 0), f.at(a, S0, -1.4), f.at(a, 0.9, -0.3), f.at(a, 0, -0.3)], SHADE, normal=(n, 0, 0))
    m.polygon([f.at(a, S1, 0), f.at(a, H, 0), f.at(a, H, D), f.at(a, S1, D)], SHADE, normal=(n, 0, 0))
f.rect(-9.4, S0 + 0.05, -7.8, S1 - 0.05, RED)
f.rect(-7.2, S0 + 0.05, -5.7, S1 - 0.05, GREEN)
f.rect(5.2, 1.0, 9.5, 1.95, PLATE)
f.rect(5.9, 1.35, 8.8, 1.65, PRINT, 0.04)
f.raise_(rect(8.2, 3.85, 9.6, 5.0), 0.12, PLATE)
b_ = back(m, ZE)
b_.rect(-DX - 8.5, Y0 + 1.0, -DX - 5.3, Y0 + 3.2, HOLE)
b_.rect(-DX - 4.4, Y0 + 1.2, -DX - 2.8, Y0 + 3.0, HOLE)
for a in (2.6, 5.2):
    b_.disc(-DX + a, Y0 + 2.2, 0.75, HOLE, seg=8)
with m.part('lever'):                                     # closed: it points down over the slot
    LX, LY = -1.9, 4.3
    arm = [(LX - 0.42, 1.2), (LX + 0.42, 1.2), (LX + 0.42, LY + 0.2), (LX, LY + 0.45), (LX - 0.42, LY + 0.2)]
    f.raise_(arm, 0.9, KEY, base=0.12, inset=0.12)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    MX, MY = DX + (X0 + X1) / 2, Y0 + (S0 + S1) / 2
    print(save_system('c128', [-22, 24], [((MX, MY + 5.5, ZF + 13), (-50, 180, 0)), ((MX, MY, ZF + 2.5), (-90, 180, 0)), ((MX, MY, ZF - 13.9), (-90, 180, 0))],
                      parts={'lever': {'hinge': {'pivot': [DX + LX, Y0 + LY, ZF], 'axis': [0, 0, 1], 'angle': 90}}},
                      steps=[{'time': 0.3, 'open': ['lever']}, {'time': 0.5, 'media': [0, 1]}, {'time': 0.7, 'media': [1, 2]}, {'time': 0.3, 'close': ['lever']}]))
