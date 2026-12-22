# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PlayStation 2 "slim" (SCPH-70001, 2004), black, low-poly, lying flat:
23.0 x 2.8 x 15.2 cm.

Measured on Commons "Sony-PlayStation-2-70001-Console-FL.jpg" (along its
front and back edges), with "...-FR.jpg" and "...-BR.jpg"; the open lid is
"PS2 Tray.jpg". What makes it the slim PS2:
  * a very thin slab of three fins, their rounded edges catching the light
    along the front and the right side; the base stands back under them, and
    on the left everything ends in one flat wall
  * the glossy band across the top, straight from front to back, between
    the fixed plate and the lid
  * the two memory card doors between the top and the bottom fin on the
    left, over the two controller ports
  * two USB ports, the vents and the switch along the base; the blue light
    of the open button and the little coloured mark on the middle fin

The right part of the top is the lid: it swings up at its back edge, the
disc goes in, label up, and the lid closes.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import Plane, back, front, left, level, ngon, right, even, save_system  # noqa: E402

PLATE = (66, 65, 66)          # the matt top
BAND = (99, 101, 99)          # the glossy band
FIN = (66, 65, 66)            # the fins' edges
SHEEN = (115, 117, 115)       # ... where they catch the light
BASE = (58, 57, 58)
DOOR = (49, 49, 49)           # the memory card doors
BLACK = (8, 8, 8)             # gaps, sockets, vents
PIN = (90, 89, 90)            # inside the sockets
TRAY = (49, 49, 49)           # under the lid
METAL = (165, 166, 173)
RED, YELLOW, BLUE = (222, 48, 41), (239, 190, 41), (49, 121, 206)            # the coloured mark
LED = glow((66, 150, 255))    # the open button's light

m = Model('ps2', 'console')
XL, XR, ZF, ZB = -11.5, 11.5, 7.6, -7.6
Y3, Y2, Y1, TH = 1.14, 1.76, 2.38, 0.42                  # the undersides of the three fins, their thickness
ZG, XG = ZF - 0.38, XR - 0.38                            # how deep the gaps between them are
B0, B1 = -3.4, -2.0                                      # the band
r = 0.13                                                 # the fins' rounding


def fin(x0, x1, y0, side=True, top=None, zb=ZB):
    """a fin's rounded front edge from x0 to x1 and, at the right end of the console, its side"""
    y1 = y0 + TH
    prof = ((r, y1), (0, y1 - r), (0, y0 + r), (r, y0))  # (how far in, height), top to bottom
    for (a, ya), (b, yb), c, n in zip(prof, prof[1:], (SHEEN, FIN, FIN), (1, 0, -1)):
        ea, eb = (a, b) if side else (0, 0)
        m.polygon([(x0, yb, ZF - b), (x1 - eb, yb, ZF - b), (x1 - ea, ya, ZF - a), (x0, ya, ZF - a)], c, normal=(0, n, 1))
        if side:
            m.polygon([(x1 - b, yb, ZF - b), (x1 - b, yb, zb), (x1 - a, ya, zb), (x1 - a, ya, ZF - a)], c, normal=(1, n, 0))
    if top:
        e = r if side else 0
        m.polygon([(x0, y1, ZF - r), (x1 - e, y1, ZF - r), (x1 - e, y1, zb), (x0, y1, zb)], top, normal=(0, 1, 0))


# ---------------------------------------------------------------- the fins, the gaps between them
fin(XL, XR, Y3)
fin(B1, XR, Y2)
fin(XL, B0, Y1, side=False, top=PLATE)
fin(B0 + 0.06, B1 - 0.06, Y1, side=False, top=BAND)
for y in (Y3 + TH, Y2 + TH):                             # the shadow in each gap: floor and wall
    x0 = XL if y < Y2 else B1
    m.polygon([(x0, y, ZF - r), (XR - r, y, ZF - r), (XG, y, ZG), (x0, y, ZG)], BLACK, normal=(0, 1, 0))
    m.polygon([(XR - r, y, ZF - r), (XR - r, y, ZB), (XG, y, ZB), (XG, y, ZG)], BLACK, normal=(0, 1, 0))
    m.polygon([(x0, y, ZG), (XG, y, ZG), (XG, y + 0.2, ZG), (x0, y + 0.2, ZG)], BLACK, normal=(0, 0, 1))
    m.polygon([(XG, y, ZG), (XG, y, ZB), (XG, y + 0.2, ZB), (XG, y + 0.2, ZG)], BLACK, normal=(1, 0, 0))
for x in (B0, B1 - 0.06):                                # the seams beside the band
    m.polygon([(x, Y1 + TH, ZF - r), (x + 0.06, Y1 + TH, ZF - r), (x + 0.06, Y1 + TH, ZB), (x, Y1 + TH, ZB)], BLACK, normal=(0, 1, 0))
level(m, Y1 + TH).rect(-3.05, 5.2, -2.35, 7.0, PLATE, 0.015)                   # the raised marks: on the band, on the plate
level(m, Y1 + TH).rect(-11.0, 6.5, -8.9, 6.9, BAND, 0.015)

# ---------------------------------------------------------------- the memory card doors
f = front(m, ZG)
f.rect(XL + 0.02, Y3 + TH, B1, Y1, BLACK, 0.0)
for x0, x1 in ((-11.05, -6.85), (-6.25, -2.15)):
    f.block(x0, Y3 + TH + 0.06, x1, Y1 - 0.04, 0.14, DOOR, inset=0.03, skip=(0,))
    f.rect(x0 + 1.0, Y3 + TH + 0.3, x1 - 1.0, Y3 + TH + 0.5, FIN, 0.16)
f.block(-6.75, Y2 - 0.02, -6.35, Y2 + TH - 0.02, 0.3, FIN, inset=0.05)
f.block(XL + 0.02, Y2, -11.15, Y2 + TH, 0.36, FIN, inset=0.05)

# ---------------------------------------------------------------- the base and its sockets
ZS, XS = 7.22, 10.25
b = front(m, ZS)
b.rect(XL, 0, XS, Y3 + r, BASE, 0)
right(m, XS).rect(-ZS, 0, -ZB - 0.4, Y3 + r, BASE, 0)
for x in (-8.95, -4.0):
    b.poly([(x - 1.75, 0.18), (x + 1.75, 0.18), (x + 2.05, 0.48), (x + 2.05, 1.0), (x - 2.05, 1.0), (x - 2.05, 0.48)], BLACK, 0.02)
    for i in (-1, 0, 1):
        c = x + i * 1.24
        b.poly([(c - 0.54, 0.34), (c + 0.54, 0.34), (c + 0.54, 0.84), (c - 0.54, 0.84)] if i == 0 else
               [(c - 0.54 + (0.18 if i < 0 else 0), 0.34), (c + 0.54 - (0.18 if i > 0 else 0), 0.34), (c + 0.54, 0.52), (c + 0.54, 0.84), (c - 0.54, 0.84), (c - 0.54, 0.52)], FIN, 0.035)
        for j in (-1, 0, 1):
            b.rect(c + j * 0.32 - 0.07, 0.52, c + j * 0.32 + 0.07, 0.68, BLACK, 0.05)
for x in (-0.2, 2.45):
    b.rect(x - 0.82, 0.22, x + 0.82, 0.94, BLACK)
    b.rect(x - 0.6, 0.56, x + 0.6, 0.76, PIN, 0.035)
for i in range(3):
    for j in range(3):
        b.rect(4.15 + i * 1.5, 0.18 + j * 0.3, 5.45 + i * 1.5, 0.38 + j * 0.3, BLACK)
b.rect(8.95, 0.2, 9.85, 0.96, BLACK)
b.rect(9.03, 0.28, 9.77, 0.88, FIN, 0.035)

# ---------------------------------------------------------------- on the middle fin: the open button's light, the mark, reset
q = front(m, ZF)
q.rect(-1.0, Y2 + 0.14, -0.62, Y2 + 0.28, LED, 0.015)
q.rect(0.32, Y2 + 0.02, 0.38, Y2 + TH, BLACK, 0.015)
q.rect(2.9, Y2 + 0.02, 4.1, Y2 + TH - 0.02, BLACK, 0.015)
q.rect(3.42, Y2 + 0.12, 3.62, Y2 + TH + 0.12, RED, 0.03)
q.rect(3.15, Y2 + 0.04, 3.42, Y2 + 0.2, YELLOW, 0.03)
q.rect(3.62, Y2 + 0.04, 3.9, Y2 + 0.2, BLUE, 0.03)
q.rect(8.78, Y2 + 0.02, 8.84, Y2 + TH, BLACK, 0.015)
q.rect(10.0, Y2 + 0.14, 10.35, Y2 + 0.28, LED, 0.015)

# ---------------------------------------------------------------- the flat left wall, the back
w = left(m, XL)
w.rect(ZB, 0, ZG, Y1 + TH, BASE, 0)
w.rect(ZB, Y3 + 0.02, ZG, Y3 + 0.08, BLACK, 0.015)
for y0 in (Y3, Y2, Y1):
    w.poly([(ZG, y0), (ZF - r, y0), (ZF, y0 + r), (ZF, y0 + TH - r), (ZF - r, y0 + TH), (ZG, y0 + TH)], FIN)
k = back(m, ZB)
k.rect(-XS, 0, -XL, Y3, BASE, 0)
k.rect(-XR + 0.4, Y3, -XL, Y1, BASE, 0)
k.rect(-B1, Y1, -XL, Y1 + TH, BASE, 0)
k.rect(0.2, 0.5, 1.6, 1.7, BLACK)
k.rect(2.4, 0.6, 3.2, 1.4, PIN)
k.rect(4.4, 0.6, 6.6, 1.3, BLACK)
k.disc(8.6, 0.95, 0.4, YELLOW, 0.02, seg=8)
for i in range(4):
    k.rect(-8.6 + i * 1.3, 0.5, -7.6 + i * 1.3, 0.8, BLACK)

# ---------------------------------------------------------------- under the lid
CX, CZ, RW = 4.75, 0.0, 6.35
g = level(m, Y1 - 0.05)
hole = ngon(CX, -CZ, RW, 16)
g.sheet([(B1, ZB), (XG, ZB), (XG, -ZB), (B1, -ZB)], [hole], TRAY)
g.walls(hole, -0.95, 0, BLACK, inward=True)
g.poly(hole, TRAY, -0.95)
g.poly([(CX - 0.75, 0.6), (CX + 0.75, 0.6), (CX + 0.75, 5.2), (CX - 0.75, 5.2)], BLACK, -0.93)        # the laser's slot
g.rect(CX - 0.6, 1.6, CX + 0.6, 3.0, METAL, -0.9)
g.disc(CX, 2.3, 0.28, BLUE, -0.88, seg=6)
g.disc(CX, 0, 1.3, FIN, -0.9, seg=10)
g.stud(CX, 0, 0.7, 0.5, METAL, seg=8, base=-0.9, inset=0.08)
with m.part('lid'):
    fin(B1, XR, Y1, top=PLATE)
    m.polygon([(B1, Y1, ZB), (B1, Y1, ZF - r), (B1, Y1 + TH, ZF - r), (B1, Y1 + TH, ZB)], FIN, normal=(-1, 0, 0))
    m.polygon([(B1, Y1, ZB), (XR - r, Y1, ZB), (XR - r, Y1 + TH, ZB), (B1, Y1 + TH, ZB)], BASE, normal=(0, 0, -1))
    m.polygon([(B1, Y1, ZB), (XR - r, Y1, ZB), (XR - r, Y1, ZF - r), (B1, Y1, ZF - r)], TRAY, normal=(0, -1, 0))
    u = Plane(m, (0, Y1, 0), (1, 0, 0), (0, 0, 1))       # the lid's ribbed inside
    u.disc(CX, 0, 5.4, FIN, 0.015, seg=16)
    u.disc(CX, 0, 1.4, BLACK, 0.03, seg=10)
even(m, PLATE, BASE)


if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = Y1 - 0.05 - 0.9 + 0.35
    print(save_system('ps2', [30, 30], [((CX, y + 12.0, CZ + 13.0), (-75, 0, 0)), ((CX, y + 4.0, CZ + 6.6), (-90, 0, 0)), ((CX, y, CZ + 6.0), (-90, 0, 0))],
                      parts={'lid': {'hinge': {'pivot': [0, Y1 + TH, ZB + 0.02], 'axis': [1, 0, 0], 'angle': -82}}},
                      steps=[{'time': 0.35, 'open': ['lid']}, {'time': 0.8, 'media': [0, 2]}, {'time': 0.35, 'close': ['lid']}]))
