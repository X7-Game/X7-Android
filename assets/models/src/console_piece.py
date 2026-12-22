# SPDX-License-Identifier: GPL-3.0-or-later
"""Aquaplus P/ECE (PME-001, 2001), standing upright with the screen to +Z.

About 6.8 x 10.2 x 1.95 cm: no source gives its size, so the width is an
estimate and the rest follows from Commons "Piece PME-001.jpg" (its front,
with the screen's 128 x 88 dots as the check on the proportions). This is
the first edition, silver and black. What makes it a P/ECE:
  * the black glossy panel over the upper half, with the grey LCD in it and
    the name above
  * the big round silver pad at the lower left, two small round buttons in
    the middle and the A and B buttons, each in a darker ring
  * the chin: the lowest part of the face slopes back
  * on the top: the square USB socket and the infrared window

The top is sketched: the socket's type is from the Japanese Wikipedia, its
place is not from a photo.

Its games came from a computer through a USB cable: the plug goes into the
socket on the top.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, level, loft, rect, save_system, shrink  # noqa: E402

SILVER = (206, 211, 222)
EDGE = (165, 170, 181)
RING = (123, 127, 140)
KNOB = (231, 235, 239)
BLACK = (24, 24, 28)
LCD = (140, 154, 128)
LINE = (198, 203, 206)
METAL = (165, 170, 173)
IRED = (74, 16, 24)

m = Model('piece', 'console')
H, ZF, ZB, CHIN, DROP = 10.2, 0.9, -1.05, 0.92, 0.45
OUT = [(-2.9, 0), (2.9, 0), (3.25, 0.15), (3.4, 0.5), (3.4, CHIN), (3.4, 9.7), (3.25, 10.05), (2.9, H),
       (-2.9, H), (-3.25, 10.05), (-3.4, 9.7), (-3.4, CHIN), (-3.4, 0.5), (-3.25, 0.15)]      # edge 7 is the top
Z2 = ZB + 0.3
SX, SZ = 0.0, 0.0                                          # the USB socket's middle


def zf(y):
    return ZF - DROP * max(0.0, CHIN - y) / CHIN


f = front(m, ZF)
f.poly(OUT[4:12], SILVER, 0)
m.polygon([(x, y, zf(y)) for x, y in OUT[11:] + OUT[:5]], KNOB, normal=(0, -0.4, 0.9))
loft(m, [(x, y, zf(y)) for x, y in OUT], [(x, y, Z2) for x, y in OUT], EDGE, skip=(7,))
rear = shrink(OUT, 0.3)
loft(m, [(x, y, Z2) for x, y in OUT], [(x, y, ZB) for x, y in rear], EDGE)
b = back(m, ZB)
b.poly([(-x, y) for x, y in rear], SILVER, 0)

# ---------------------------------------------------------------- the top: USB socket, infrared window
t = level(m, H)
hole = (SX - 0.66, -SZ - 0.6, SX + 0.66, -SZ + 0.6)
t.sheet(rect(-2.9, -ZF, 2.9, -Z2), [hole], EDGE)
t.well(*hole, depth=1.3, color=METAL, floor=BLACK)
t.rect(-2.4, -0.45, -1.2, 0.35, IRED)

# ---------------------------------------------------------------- the face
f.rect(-3.08, 4.18, 3.08, 9.95, BLACK)
f.rect(-2.45, 4.5, 2.45, 7.91, LCD, 0.04)
for a in (-0.75, 0.2, 0.55, 0.9):                          # the name, as plain bars
    f.rect(a, 8.85, a + 0.2, 9.17, LINE, 0.04)
f.poly([(-0.35, 8.8), (-0.25, 8.8), (-0.05, 9.22), (-0.15, 9.22)], LINE, 0.04)
f.rect(-0.8, 8.45, 1.0, 8.53, LINE, 0.04)
f.stud(-1.79, 3.01, 1.03, 0.12, RING, seg=10, inset=0.13, top=KNOB)
for x, y, r in ((0.95, 3.35, 0.43), (0.14, 2.57, 0.43), (2.69, 3.31, 0.52), (1.68, 2.42, 0.52)):
    f.stud(x, y, r, 0.1, RING, seg=8, inset=0.1, top=KNOB)

# ---------------------------------------------------------------- the back: the battery door
b.rect(-2.6, 0.6, 2.6, 2.6, EDGE)
b.rect(-0.5, 2.25, 0.5, 2.45, RING, 0.04)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('piece', [25, 18], [((SX, H + 4.0, SZ), (0, 0, 0)), ((SX, H - 1.05, SZ), (0, 0, 0))],
                      steps=[{'time': 0.9, 'media': [0, 1]}]))
