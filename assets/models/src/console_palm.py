# SPDX-License-Identifier: GPL-3.0-or-later
"""Palm m505 / m515 (2001), 7.9 x 11.4 x 1.27 cm, standing upright with the
screen to +Z. The m515 is the Palm that the emulator copies.

Its front is measured on Commons "Palm-m505.jpg" (straight on, the outline
and every part of the face), with "Palmm505.JPG" for the look from the side.
What makes it this Palm:
  * the slim silver metal body: a waist three quarters of the way down and
    a foot that flares out again
  * the dark frame round the square screen and the writing area under it,
    with a round sign in each of its corners
  * four round buttons in silver rings and the up/down rocker between them
  * on the top: the card slot, the infrared window and the green power button

The top is sketched from memory of the real one; no photo of it was found.

A game came on an SD or MMC card. The card turns its contacts down and goes
into the slot on the top, label to the front.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import back, front, level, loft, rect, save_system, shrink  # noqa: E402

SILVER = (173, 178, 181)
EDGE = (140, 146, 150)        # the sides and the back
RING = (206, 211, 214)
BEZEL = (74, 77, 82)
DARK = (49, 52, 57)           # the buttons, the stylus, lettering
SLOT = (24, 24, 28)
SCREEN = glow((214, 222, 214))
NAVY = glow((33, 32, 140))
ICON = glow((74, 121, 198))
GRAF = (140, 150, 133)        # the writing area
PAD = (173, 182, 165)
IRED = (74, 16, 24)
GREEN = (82, 190, 115)

m = Model('palm', 'console')
H, ZF, ZB = 11.4, 0.55, -0.72
R = [(2.4, 0.0), (3.5, 0.3), (3.95, 0.8), (4.03, 1.3), (3.88, 2.2), (3.96, 6.0), (4.0, 10.6), (3.85, 11.1), (3.3, H)]
OUT = R + [(-x, y) for x, y in reversed(R)]                # counter-clockwise from the front; edge 8 is the top
Z1, Z2 = ZF - 0.18, ZB + 0.3
SX, SZ = -1.8, -0.03                                       # the card slot's middle


def ring(pts, z):
    return [(x, y, z) for x, y in pts]


face, rear = shrink(OUT, 0.18), shrink(OUT, 0.3)
f = front(m, ZF)
f.poly(face, SILVER, 0)
loft(m, ring(face, ZF), ring(OUT, Z1), RING)
loft(m, ring(OUT, Z1), ring(OUT, Z2), EDGE, skip=(8,))
loft(m, ring(OUT, Z2), ring(rear, ZB), EDGE)
b = back(m, ZB)
b.poly([(-x, y) for x, y in rear], SILVER, 0)

# ---------------------------------------------------------------- the top: slot, infrared window, power button, stylus
t = level(m, H)
hole = (SX - 1.3, -SZ - 0.15, SX + 1.3, -SZ + 0.15)
t.sheet(rect(-3.3, -Z1, 3.3, -Z2), [hole], EDGE)
t.well(*hole, depth=3.3, color=SLOT)
t.rect(-0.2, -0.3, 0.75, 0.15, IRED)
t.stud(1.75, -0.05, 0.3, 0.08, GREEN, seg=6, inset=0.06)
t.stud(2.85, 0.12, 0.24, 0.1, DARK, seg=6)

# ---------------------------------------------------------------- the face
f.poly([(-2.69, 2.32), (2.69, 2.32), (2.94, 2.57), (2.94, 9.89), (2.69, 10.14), (-2.69, 10.14), (-2.94, 9.89), (-2.94, 2.57)], BEZEL, 0.02)
f.rect(-2.73, 4.55, 2.73, 10.01, SCREEN, 0.04)
f.rect(-2.66, 9.5, -1.2, 9.93, NAVY, 0.06)
f.rect(-2.66, 9.42, 2.66, 9.5, NAVY, 0.06)
for x in (-1.6, 0.0, 1.6):
    for y in (8.45, 7.3, 6.15, 5.0):
        f.rect(x - 0.33, y - 0.2, x + 0.33, y + 0.46, ICON, 0.06)
f.rect(-2.73, 2.45, 2.73, 4.38, GRAF, 0.04)
f.rect(-1.93, 2.45, 1.93, 4.3, PAD, 0.06)
for x in (-2.34, 2.34):
    for y in (3.87, 2.93):
        f.disc(x, y, 0.34, PAD, 0.06, seg=6)
f.rect(-2.83, 10.4, -2.17, 10.72, DARK)                    # the name, as plain bars
f.rect(2.1, 10.5, 2.57, 10.66, EDGE)
for x, y in ((-2.86, 1.26), (-1.39, 1.09), (1.33, 1.09), (2.78, 1.29)):
    f.stud(x, y, 0.52, 0.12, RING, seg=8, inset=0.15, top=DARK)
f.block(-0.5, 0.28, 0.46, 1.66, 0.1, RING, inset=0.08)
for y in (1.33, 0.63):
    f.stud(-0.02, y, 0.29, 0.08, SILVER, seg=6, base=0.1, inset=0.06)

# ---------------------------------------------------------------- the back: the stylus in its channel, the connector
b.rect(-3.5, 3.2, -3.05, 11.0, DARK)
b.rect(-1.4, 0.4, 1.4, 0.8, DARK)
b.disc(2.2, 9.6, 0.12, SLOT, seg=4)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = H + 0.12
    print(save_system('palm', [25, 18], [((SX, y + 5.0, SZ), (0, 0, 180)), ((SX, y + 3.3, SZ), (0, 0, 180)), ((SX, y, SZ), (0, 0, 180))],
                      steps=[{'time': 1.0, 'media': [0, 2]}]))
