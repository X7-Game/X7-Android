# SPDX-License-Identifier: GPL-3.0-or-later
"""Philips CD-i 220 (1992, the European CD-i 910), low-poly, front to +Z.

42 x 8.8 x 28.4 cm, a hi-fi unit's size. Measured on the photos Commons
"Philips-CDi-220-Console-FL.jpg" and "-FR.jpg", fitted together (2 pixels off
in 1231). Signature features, in this order:
  * the shape: a wide flat metal-grey box, the front a separate piece with a
    rolled top edge, parted in four by dark gaps
  * the left block is the disc drawer, PHILIPS in silver under it
  * the wide dark red display that runs over the rolled edge
  * the small lozenge buttons: OPEN and a column of three left of the
    display, ON/OFF, PAUSE and STOP right of it
  * three rows of slots along the right edge of the top
  * the black back with the magenta sticker over the extension slot

The drawer comes out; the disc is laid on it, label up, and goes in with it.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, left, level, right, save_system  # noqa: E402

CASE = (107, 105, 107)        # the metal case, the tray
FACE = (99, 97, 99)           # the front
KEY = (156, 158, 156)         # buttons
SILVER = (231, 231, 231)      # lettering
DARK = (24, 24, 24)           # gaps, slots
BLACK = (41, 40, 41)          # the back
GLASS = (57, 24, 33)          # the display
GLOW = (99, 40, 57)
PINK = (222, 40, 123)
RED, YELLOW = (198, 40, 41), (231, 199, 41)

m = Model('cdimono1', 'console')
W, ZB, YT = 21.0, -15.7, 8.76                            # half the width, the back, the top
ZT, ZC, YC = 9.74, 11.3, 8.3                             # the top's bend, the case's front
F, Y0, YG = 12.7, 1.32, 2.48                             # the front's face, its lower edge, the groove
XA, XB, XC = -2.9, 2.1, 16.6                             # the gaps
roll = [(F, 7.7), (12.35, 8.1), (ZC, YC)]                # the front's rolled top edge (z, y)


def across(a, b, x0, x1, color, h=0.0):
    """a strip between two (z, y) points, facing up and to the front"""
    (z0, y0), (z1, y1) = a, b
    Plane(m, (0, y0, z0), (1, 0, 0), (0, y1 - y0, z1 - z0)).rect(x0, 0, x1, ((y1 - y0) ** 2 + (z1 - z0) ** 2) ** 0.5, color, h)


# ---------------------------------------------------------------- the case
t = level(m, YT)
t.rect(-W, -ZT, W, -ZB, CASE, 0)
across((ZC, YC), (ZT, YT), -W, W, CASE)
end = [(ZB, 0), (ZC, 0), (ZC, YC), (ZT, YT), (ZB, YT)]
left(m, -W).sheet(end, [], CASE)
right(m, W).sheet([(-z, y) for z, y in end][::-1], [], CASE)
for pl, s in ((left(m, -W), 1), (right(m, W), -1)):
    for z in (-10.5, 7.0):
        pl.disc(s * z, 3.2, 0.42, DARK, 0.02, seg=6)
for x in (15.45, 17.2, 18.95):                           # the slots in the top
    for i in range(12):
        t.rect(x, -3.7 + i * 1.46, x + 1.1, -3.0 + i * 1.46, DARK)
front(m, ZC).rect(-W, 0, W, Y0, DARK, 0)

# ---------------------------------------------------------------- the front: buttons, display, buttons
f = front(m, F)
f.rect(XA, YG, W, 7.7, FACE, 0)
f.rect(-W, Y0, W, YG, FACE, 0)
f.rect(-W, YG - 0.08, W, YG + 0.04, DARK)
for a, b in zip(roll, roll[1:]):
    across(a, b, XA, W, FACE)
    across(a, b, XB, XC, GLASS, 0.02)
right(m, W).sheet([(-F, Y0), (-ZC, Y0), (-ZC, YC), (-12.35, 8.1), (-F, 7.7)], [], FACE)
left(m, -W).rect(ZC, Y0, F, YG, FACE, 0)
f.rect(XB, 3.75, XC, 7.7, GLASS)
f.rect(XB + 3.2, 4.6, XC - 1.0, 6.9, GLOW, 0.03)
f.rect(XB + 4.0, 5.2, XC - 1.8, 5.32, PINK, 0.04)
f.rect(XB, 3.62, XC, 3.75, DARK)
f.rect(XB + 0.6, 2.95, XB + 4.6, 3.1, SILVER)
f.rect(XC - 2.4, 2.95, XC - 0.6, 3.1, SILVER)
for x in (XA, XB, XC):                                   # the gaps between the blocks
    f.rect(x - 0.06, Y0, x + 0.06, 7.7, DARK, 0.03)
    for a, b in zip(roll, roll[1:]):
        across(a, b, x - 0.06, x + 0.06, DARK, 0.03)
for x, y, w in ((0.9, 6.8, 0.62), (0.9, 5.1, 0.62), (0.9, 3.4, 0.62), (-1.75, 3.4, 0.62), (18.95, 6.75, 1.9), (17.75, 3.45, 0.62), (20.05, 3.45, 0.62)):
    f.rect(x - w - 0.08, y - 0.4, x + w + 0.08, y + 0.32, DARK, 0.015)
    f.block(x - w, y - 0.3, x + w, y + 0.3, 0.22, KEY, inset=0.1)
    f.rect(x - 0.4, y + 0.5, x + 0.4, y + 0.62, SILVER)
for i in range(7):                                       # the maker's name
    f.rect(-19.6 + i * 0.44, 1.55, -19.25 + i * 0.44 - (0.15 if i in (2, 4) else 0), 2.1, SILVER)

# ---------------------------------------------------------------- the drawer and what is behind it
HX0, HX1, HY0, HY1, ZE, ZP = -18.7, -5.2, 3.5, 7.4, -2.0, 11.9
b = front(m, ZC)
b.sheet([(-W, YG), (XA, YG), (XA, YC), (-W, YC)], [(HX0, HY0, HX1, HY1)], BLACK)
b.well(HX0, HY0, HX1, HY1, ZC - ZE, DARK)
level(m, YG).rect(-W, -F, XA, -ZC, BLACK, 0)
left(m, XA).sheet([(ZC, YG), (F, YG), (F, 7.7), (12.35, 8.1), (ZC, YC)], [], BLACK)
DX, DZ, TH = (HX0 + HX1) / 2, 5.1, 4.5
with m.part('drawer'):
    x0, x1, y0 = -W, XA - 0.07, YG + 0.07
    f.rect(x0, y0, x1, 7.7, FACE, 0)
    for a_, b_ in zip(roll, roll[1:]):
        across(a_, b_ if b_ != roll[-1] else (ZC + 0.05, YC), x0, x1, FACE)
    prof = [(ZC + 0.05, y0), (F, y0), (F, 7.7), (12.35, 8.1), (ZC + 0.05, YC)]
    left(m, x0).sheet(prof, [], FACE)
    right(m, x1).sheet([(-z, y) for z, y in prof][::-1], [], BLACK)
    back(m, ZC + 0.05).rect(-x1, y0, -x0, YC, BLACK, 0)
    for i in range(6):
        f.rect(-19.5 + i * 0.6, 6.75, -19.35 + i * 0.6, 6.9, SILVER)
    f.rect(-18.75, 3.4, -17.35, 4.1, SILVER)
    f.rect(-18.6, 3.55, -17.5, 3.8, FACE, 0.03)
    p = level(m, TH)
    p.rect(HX0 + 0.15, -ZC - 0.05, HX1 - 0.15, 1.6, CASE, 0)
    p.disc(DX, -DZ, 6.15, BLACK, 0.01, seg=16)
    p.disc(DX, -DZ, 2.0, CASE, 0.02, seg=8)

# ---------------------------------------------------------------- the back
k = back(m, ZB)
k.rect(-W, 0, W, YT, CASE, 0)
k.rect(-W + 0.4, 0.4, W - 0.4, YT - 0.4, BLACK, 0.01)
k.rect(-9.7, 3.4, 5.4, 8.2, PINK, 0.02)
for y, x0, x1 in ((6.9, -7.4, 3.2), (5.6, -8.2, 4.0), (4.4, -4.6, 0.6)):
    k.rect(x0, y, x1, y + 0.55, SILVER, 0.03)
k.rect(-18.9, 5.9, -14.8, 7.7, SILVER, 0.02)
k.rect(-18.6, 6.2, -15.1, 7.4, BLACK, 0.03)
k.rect(-17.4, 2.6, -15.4, 4.2, DARK, 0.02)
k.rect(-17.2, 2.8, -15.6, 4.0, KEY, 0.03)
k.rect(-16.9, 3.0, -15.9, 3.8, DARK, 0.04)
for a, c in ((-7.6, KEY), (-5.8, YELLOW), (-3.8, RED), (-2.6, SILVER), (-1.2, SILVER), (0.0, YELLOW), (1.6, KEY)):
    k.disc(a, 2.2, 0.5, c, 0.02, seg=6)
for y in (4.0, 6.2):
    k.disc(12.4, y, 0.6, KEY, 0.02, seg=6)
k.rect(6.6, 6.6, 10.6, 7.9, SILVER, 0.02)
k.rect(15.0, 3.4, 18.8, 8.0, SILVER, 0.02)
even(m, CASE, FACE, BLACK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    OUT, y = 13.4, TH + 0.1
    print(save_system('cdimono1', [30, 28], [((DX, y + 11.0, DZ + OUT + 14.0), (-72, 0, 0)), ((DX, y + 4.2, DZ + OUT + 6.0), (-90, 0, 0)),
                                             ((DX, y, DZ + OUT + 6.0), (-90, 0, 0)), ((DX, y, DZ + 6.0), (-90, 0, 0))],
                      parts={'drawer': {'slide': [0, 0, OUT]}},
                      steps=[{'time': 0.4, 'open': ['drawer']}, {'time': 0.75, 'media': [0, 2]}, {'time': 0.5, 'close': ['drawer'], 'media': [2, 3]}]))
