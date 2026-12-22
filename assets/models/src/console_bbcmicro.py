# SPDX-License-Identifier: GPL-3.0-or-later
"""BBC Micro Model B (Acorn, 1981) with Acorn's own disc drive beside it,
low-poly, front to +Z.

The computer is 40.9 x 33.9 cm and 6.3 cm high, the drive 15.6 x 8.8 x 24.5
cm. Measured on Commons photos fitted together, scaled by the keys (1.905 cm
apart): "BBC Micro Front Restored.jpg", "BBC Micro left.jpeg", "BBC Micro
rear.jpeg", "Acorn BBC Micro.jpg", "BBC Micro Left Modified.jpg"; the drive on
"Acorn AND01 100K Floppy Disc Drive (front|right|back).jpg".
Signature features:
  * the cream wedge: a level top, then one slope that holds the dark keyboard
    panel sunk into a cream frame
  * the row of ten red function keys, stepped in from the rows below
  * the strip above them with the loudspeaker's slots and two lines of print
  * the seam that runs down along the sides from the back to the front
The 5.25" floppy goes in label up, the oval first; then the door shuts.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, drive_sa400, front, left, level, loft, rect, right, save_system, slope  # noqa: E402

CREAM = (231, 223, 198)
SEAM = (132, 121, 99)
PANEL = (49, 44, 41)
STRIP = (90, 81, 74)
KEY = (66, 65, 66)
GREY = (90, 81, 74)           # the cursor and copy keys
GAP = (16, 16, 16)
RED = (222, 65, 41)
PRINT = (206, 203, 181)       # print, and the drive's greyer case
FACE = (49, 48, 49)
LIP = (74, 73, 74)
LAMP = (173, 32, 33)
METAL = (165, 166, 165)

m = Model('bbcmicro', 'console')
BX, DX = 8.6, -20.95                                      # the computer's and the drive's middle
W, ZB = 20.45, -17.0

# ---------------------------------------------------------------- the case
b0, b1 = 0.5, 16.9                                        # the edges' rounding; the front
hi = [(-W + b0, 3.95, b1 - 0.7), (W - b0, 3.95, b1 - 0.7), (W - b0, 6.3, 0), (W - b0, 6.2, ZB + b0), (-W + b0, 6.2, ZB + b0), (-W + b0, 6.3, 0)]
lo = [(-W, 3.2, b1), (W, 3.2, b1), (W, 5.8, 0), (W, 5.7, ZB), (-W, 5.7, ZB), (-W, 5.8, 0)]
at = lambda q: [(BX + x, y, z) for x, y, z in q]
loft(m, at(lo), at(hi), CREAM)
fr = slope(m, 3.95, b1 - 0.7, 6.3, 0)                     # the frame round the keyboard
L = fr.len


def fb(z):
    """the distance up the slope of the point at depth z"""
    return (b1 - 0.7 - z) * L / (b1 - 0.7)


pan = [(-18.3, fb(15.85)), (18.3, fb(15.85)), (18.45, fb(0.8)), (-18.45, fb(0.8))]
pan = [(BX + a, b) for a, b in pan]
fr.sheet([(BX - W + b0, 0), (BX + W - b0, 0), (BX + W - b0, L), (BX - W + b0, L)], [pan], CREAM)
top = Plane(m, (BX, 6.3, 0), (1, 0, 0), (0, -0.1, ZB + b0))
top.poly([(-W + b0, 0), (W - b0, 0), (W - b0, -ZB - b0), (-W + b0, -ZB - b0)], CREAM)
front(m, b1).rect(BX - W, 0, BX + W, 3.2, CREAM, 0)
for s, p in ((1, right(m, BX + W)), (-1, left(m, BX - W))):
    q = [(b1, 0), (b1, 3.2), (0, 5.8), (ZB, 5.7), (ZB, 0)]
    p.poly([(-s * z, y) for z, y in q], CREAM)
    p.poly([(-s * z, y) for z, y in ((b1, 0.45), (b1, 0.65), (ZB, 5.2), (ZB, 5.0))], SEAM, 0.02)

# ---------------------------------------------------------------- the keyboard's panel, 0.25 cm below the frame
fr.walls(pan, -0.25, 0, SEAM, inward=True)
fr.poly(pan, PANEL, -0.25)
P = -0.23
fr.rect(BX - 18.35, fb(3.55), BX + 18.35, fb(0.85), STRIP, P)
fr.rect(BX - 18.35, fb(3.75), BX + 18.35, fb(3.55), METAL, P)
for k in range(5):
    fr.rect(BX - 17.6 + k * 0.92, fb(2.9), BX - 17.2 + k * 0.92, fb(1.2), PRINT, P + 0.02)
fr.rect(BX + 9.6, fb(1.95), BX + 15.3, fb(1.65), PRINT, P + 0.02)
fr.rect(BX + 9.6, fb(3.05), BX + 15.3, fb(2.6), PRINT, P + 0.02)
fr.rect(BX + 15.9, fb(3.1), BX + 17.4, fb(1.5), PRINT, P + 0.02)
fr.rect(BX - 17.8, fb(11.4), BX - 15.0, fb(6.6), KEY, P)
for x in (-13.0, -11.0, -9.0):
    fr.rect(BX + x - 0.2, fb(15.3), BX + x + 0.2, fb(14.9), LAMP, P)
U = 1.905
K = Plane(m, fr.at(0, 0, -0.25), fr.u, fr.v)
for x, z, r, c in ((-9.65, 6.05, [1] * 10, RED), (-13.9, 8.0, [1] * 14, KEY), (-13.9, 9.95, [1.5] + [1] * 13, KEY), (-14.4, 11.9, [1] * 14 + [2], KEY),
                   (-14.4, 13.85, [1, 1.5] + [1] * 10 + [1.5, 1], KEY)):
    K.keys(BX + x, fb(z), fb(z) + 1.75, [u * U for u in r], c, GAP, h=1.1, inset=0.28, space=0.3)
for x, z, r in ((-9.65 + 10 * U, 6.05, 1), (-13.9 + 14 * U, 8.0, 2), (-13.9 + 14.5 * U, 9.95, 2), (-14.4 + 15 * U, 13.85, 1)):      # break, cursor, copy
    K.keys(BX + x, fb(z), fb(z) + 1.75, [U] * r, KEY if r == 1 and z < 7 else GREY, GAP, h=1.1, inset=0.28, space=0.3)
K.block(BX - 7.6, fb(15.7), BX + 7.6, fb(14.0), 1.0, KEY, inset=0.28, skip=(2,))

# ---------------------------------------------------------------- the back (a = -x)
r = back(m, ZB)
r.rect(-BX - W, 0, -BX + W, 5.7, CREAM, 0)
r.rect(-BX - W, 5.05, -BX + W, 5.25, SEAM)
o = -BX
r.poly([(o - 18.0, 0.4), (o + 9.3, 0.4), (o + 9.9, 5.0), (o - 18.9, 5.0)], PANEL, 0.02)
r.rect(o - 15.5, 4.35, o - 5.8, 4.85, GAP, 0.04)
r.rect(o - 3.6, 4.35, o + 6.4, 4.85, GAP, 0.04)
for a, y, q, c in ((-16.1, 1.8, 0.45, METAL), (-13.4, 1.5, 0.7, METAL), (-10.4, 1.8, 0.75, GAP), (-8.4, 1.8, 0.75, GAP), (-6.4, 1.8, 0.75, GAP), (7.3, 1.7, 0.75, GAP)):
    r.disc(o + a, y, q, c, 0.04, seg=6)
r.rect(o - 1.6, 0.9, o + 2.3, 2.1, METAL, 0.04)
r.rect(o + 12.7, 0.4, o + 18.8, 4.3, PANEL)
r.rect(o + 13.2, 0.8, o + 15.2, 2.9, STRIP, 0.04)

# ---------------------------------------------------------------- the drive
DW, DH, ZF, DZ = 7.8, 8.8, 8.0, -16.5
q = [(-DW, 0), (DW, 0), (DW, DH - 0.4), (DW - 0.4, DH), (-DW + 0.4, DH), (-DW, DH - 0.4)]
loft(m, [(DX + a, b, DZ) for a, b in q], [(DX + a, b, ZF) for a, b in q], PRINT, skip=(0,))
back(m, DZ).poly([(-DX - a, b) for a, b in q], PRINT)
back(m, DZ).rect(-DX - 7.0, 1.6, -DX + 7.0, 7.9, GAP)
back(m, DZ).rect(-DX - 6.3, 2.6, -DX - 1.2, 3.9, PRINT, 0.04)
f = Plane(m, (DX, 0, ZF), (1, 0, 0), (0, 1, 0))
i_ = [(-7.5, 0.3), (7.5, 0.3), (7.5, 8.2), (7.2, 8.5), (-7.2, 8.5), (-7.5, 8.2)]
f.sheet(q, [i_], PRINT)
R = -0.25
f.walls(i_, R, 0, SEAM, inward=True)
DOOR = drive_sa400(m, f, i_, R, slot=4.05, bottom=1.1, top=7.7, crease=3.75, foot=3.4, face=FACE, lip=LIP, hole=GAP)
f.disc(-4.3, 1.6, 0.36, LAMP, R + 0.02, seg=6)
f.rect(2.5, 6.35, 7.0, 6.75, PRINT, R + 0.02)
f.rect(5.8, 4.95, 7.0, 6.1, PRINT, R + 0.02)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('bbcmicro', [-22, 24], [((DX, 9.5, ZF + 13), (-50, 180, 0)), ((DX, 4.05, ZF + 2.5), (-90, 180, 0)), ((DX, 4.05, ZF - 14.1), (-90, 180, 0))],
                      parts={'door': DOOR},
                      steps=[{'time': 0.35, 'open': ['door']}, {'time': 0.5, 'media': [0, 1]}, {'time': 0.7, 'media': [1, 2]}, {'time': 0.35, 'close': ['door']}]))
