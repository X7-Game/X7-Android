# SPDX-License-Identifier: GPL-3.0-or-later
"""Sharp X68000 (1987), the black twin tower, low-poly, front to +Z.

15.7 cm wide, 28 cm deep, 38 cm high. Measured on Commons "Sharp X68030 and
X68000 Expert.jpg" (a studio photo from the front left), fitted with the
height; the depth and the overall size agree with the 4/10 scale replica
(64 x 151 x 114 mm). The back is sketched from "Sharp X68000 XVI back.jpg".
Signature features:
  * two slim towers on one base with a gap between them, and the carrying
    handle that pops up out of the gap
  * the left tower's two upright 5.25" slots, with the half-round bar across
    them and an eject button under each
  * the right tower's scooped band with three lamps near the top; two round
    buttons on its top
  * the base's front: phones, joystick, the orange power switch in the gap,
    volume, keyboard and mouse

The game goes into drive 0, the left slot, standing on edge with the read
slot first. Its label faces right: the slots sit nearer the right of each
drive, as the top of a drive does. That is reasoned, not seen in a photo.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, body, front, level, rect, save_system  # noqa: E402

BODY = (90, 89, 90)
BASE = (74, 73, 74)
BAR = (107, 105, 107)
DARK = (41, 40, 41)           # the gap, the grilles
RIB = (66, 65, 66)
SLOT = (16, 16, 16)
LINE = (148, 146, 148)        # lettering, buttons
METAL = (156, 158, 165)
GOLD = (206, 174, 99)
ORANGE = (231, 97, 49)
GREEN = (82, 211, 107)
LAMP = (115, 36, 33)

m = Model('x68000', 'console')
XL, XA, XB, XR = -7.86, -0.96, 0.96, 7.86
H, BH, D, C = 38.0, 3.3, 28.0, 0.8
S0, S1, SY0, SY1 = -5.74, -2.65, 6.3, 20.55               # the slots
f = front(m, 0)


def tower(x0, x1, holes):
    f.sheet(rect(x0 + C, BH, x1 - C, H), holes, BODY)
    m.polygon([(x0, BH, -C), (x0 + C, BH, 0), (x0 + C, H, 0), (x0, H, -C)], BODY, normal=(-1, 0, 1))
    m.polygon([(x1 - C, BH, 0), (x1, BH, -C), (x1, H, -C), (x1 - C, H, 0)], BODY, normal=(1, 0, 1))
    for x, s in ((x0, -1), (x1, 1)):
        m.polygon([(x, BH, -C), (x, BH, -D), (x, H, -D), (x, H, -C)], BODY, normal=(s, 0, 0))
    m.polygon([(x0, BH, -D), (x1, BH, -D), (x1, H, -D), (x0, H, -D)], BODY, normal=(0, 0, -1))
    m.polygon([(x0, H, -C), (x0 + C, H, 0), (x1 - C, H, 0), (x1, H, -C), (x1, H, -D), (x0, H, -D)], BODY, normal=(0, 1, 0))


# ---------------------------------------------------------------- base, towers, the spine in the gap
m.box(XL, 0, -D, XR, BH, 0, BASE, faces={'bottom': None})
tower(XL, XA, [(S0 - 0.25, SY0, S0 + 0.25, SY1)])
tower(XB, XR, [(XB + C + 0.25, 30.6, XR - C - 0.25, 32.7)])
m.box(XA, BH, -D + 3.5, XB, H - 1.2, -3.5, DARK, faces={'bottom': None, 'left': None, 'right': None})

# ---------------------------------------------------------------- the drive tower
f.well(S0 - 0.25, SY0, S0 + 0.25, SY1, depth=14.6, color=SLOT)
f.rect(S1 - 0.25, SY0, S1 + 0.25, SY1, SLOT)
for a0, a1 in ((XL + 0.5, S0 - 0.4), (S0 + 0.4, S1 - 0.4), (S1 + 0.4, XA - 0.5)):
    body(m, [(0.85, 13.0), (0.85, 14.05), (0, 14.5), (0, 12.55)], a0, a1, BAR, faces={2: None})
for s, c in ((S0, GREEN), (S1, LAMP)):
    f.rect(s - 0.2, 21.6, s + 0.2, 21.9, c)                # the lamp over each slot
    f.rect(s - 0.3, 4.3, s + 0.1, 5.1, LINE)               # eject
f.rect(-6.3, 31.45, -2.4, 32.35, GOLD)                     # the name, as plain bars
f.rect(-5.4, 30.85, -3.3, 31.1, LINE)

# ---------------------------------------------------------------- the lamp tower
f.well(XB + C + 0.25, 30.6, XR - C - 0.25, 32.7, depth=0.45, color=DARK, floor=(132, 130, 132))
s = front(m, -0.45)
for x, c in ((2.5, LAMP), (4.45, LAMP), (6.4, GREEN)):
    s.rect(x - 0.2, 31.5, x + 0.2, 31.8, c)
f.rect(3.7, 4.9, 6.5, 5.35, LINE)                          # the maker's name

# ---------------------------------------------------------------- the base's front
f.disc(-5.8, 1.4, 0.32, SLOT, seg=6)
f.rect(-3.7, 0.75, -1.7, 1.8, METAL)
f.rect(-3.45, 0.95, -1.95, 1.6, SLOT, 0.04)
f.block(-0.5, 0.5, 0.5, 2.9, 0.35, ORANGE, inset=0.1)
f.stud(2.5, 1.85, 0.6, 0.5, BAR, seg=8, inset=0.1)
for x in (4.4, 6.4):
    f.disc(x, 2.0, 0.62, SLOT, seg=8)

# ---------------------------------------------------------------- the tops: grilles, two buttons, the handle
t = level(m, H)
for a0, a1, b0 in ((XL + 1.0, XA - 1.0, 2.8), (XB + 1.0, XR - 1.0, 8.5)):
    t.rect(a0, b0, a1, D - 0.9, RIB)
for b in (3.7, 6.4):
    t.stud(3.2, b, 0.55, 0.15, LINE, seg=8)
for z in (-5.3, -21.5):
    m.box(-0.65, H - 1.2, z - 0.65, 0.65, H + 4.5, z + 0.65, DARK, faces={'bottom': None, 'top': None})
m.box(-0.65, H + 4.5, -22.15, 0.65, H + 5.8, -4.65, DARK, faces={'bottom': None})

# ---------------------------------------------------------------- the back, sketched
b = back(m, -D)
b.rect(-6.4, 22.0, -2.4, 36.5, METAL)                      # expansion slots
b.rect(-4.6, 22.6, -4.2, 35.9, SLOT, 0.04)
for i in range(3):
    b.disc(-4.4, 19.2 - i * 2.2, 0.55, SLOT, seg=6)
b.rect(-5.0, 6.0, -3.8, 11.0, SLOT)
b.rect(2.0, 29.0, 6.9, 36.0, DARK)                         # the fan
b.rect(3.0, 21.5, 5.6, 23.3, SLOT)
b.rect(5.6, 17.8, 6.4, 20.0, SLOT)
for a in (2.6, 4.6):
    b.rect(a, 6.5, a + 0.9, 13.5, METAL)
b.rect(-4.0, 0.8, 0.5, 2.2, METAL)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = (SY0 + SY1) / 2
    print(save_system('x68000', [30, 16], [((S0, y, 4.0), (-90, 180, -90)), ((S0, y, -13.85), (-90, 180, -90))],
                      steps=[{'time': 1.0, 'media': [0, 1]}]))
