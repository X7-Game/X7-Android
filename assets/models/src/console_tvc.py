# SPDX-License-Identifier: GPL-3.0-or-later
"""Videoton TV-Computer (1986) with a cassette recorder beside it, low-poly.

The computer is about 45 x 27.4 cm: the width follows from the keys' 19 mm
pitch, the plan from Commons "Videoton TVC 01.JPG" (from above) and
"Videoton TV-Computer (1986) (37650450314).jpg". The heights are read by eye
from "Videoton TVC.jpg", a low view from the front: no photo shows the side.
What makes it a TVC:
  * a long brown wedge with a thick rounded front edge, and a dark groove
    across it between the keyboard and the back half
  * four raised covers side by side on the back half's left: its expansion
    slots; a row of slanted vents and the name to their right
  * pale keys with dark grey keys at the ends of the rows
  * the black joystick built in at the keyboard's right

Its games came on cassettes: the recorder is the one of console_zx81.py, in
black. Its lid swings up, the cassette goes in flat, label up, the lid closes.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import body, save_system, slope  # noqa: E402
from console_zx81 import recorder  # noqa: E402

BODY = (115, 97, 86)
COVER = (140, 121, 107)
DARK = (57, 56, 61)           # the groove, the plinth, the dark keys, the recorder
GAP = (33, 32, 33)            # between the keys, the vents, the joystick
PALE = (214, 211, 198)
KEYLID = (82, 77, 74)         # the recorder's lid
SLAT = (148, 150, 156)
WHITE = (231, 231, 231)

m = Model('tvc', 'console')
OX = 7.6                                                  # the computer's middle; the recorder is to its left
W = 22.5
ZN, ZK, ZS, ZT, ZB = 12.2, -0.1, -0.9, -13.0, -13.7       # nose top, deck's back, back half's front, its back, the back
YN, YK, YS, YT = 3.0, 4.3, 4.9, 6.2

body(m, [(13.2, 0), (13.7, 0.9), (13.7, 1.8), (13.3, 2.6), (ZN, YN), (ZK, YK), (ZS, YS), (ZT, YT), (ZB, 5.5), (ZB, 0)], OX - W, OX + W, BODY,
     faces={0: DARK, 5: GAP, 9: None})

# ---------------------------------------------------------------- the back half: covers, vents, the name
bp = slope(m, YS, ZS, YT, ZT)
for a in (-17.4, -14.3, -11.3, -8.1):
    bp.block(OX + a, 0.15, OX + a + 2.3, bp.len, 0.3, COVER, inset=0.12, skip=(2,))
for i in range(7):
    a = OX - 4.2 + i * 2.35
    bp.poly([(a, bp.len - 1.5), (a + 0.9, bp.len - 1.5), (a + 1.7, bp.len - 0.5), (a + 0.8, bp.len - 0.5)], GAP, 0.02)
nb = (ZS + 10.5) * bp.len / (ZS - ZT)
bp.rect(OX + 10.5, nb - 0.25, OX + 14.3, nb + 0.25, WHITE)
bp.rect(OX + 14.7, nb - 0.25, OX + 19.6, nb + 0.25, WHITE)

# ---------------------------------------------------------------- the keyboard
kb = slope(m, YN, ZN, YK, ZK)


def zb(z):
    return (ZN - z) * kb.len / (ZN - ZK)


Q = 0.85
for z, a0, a1 in ((2.2, -18.3, 16.6), (4.1, -17.35, 15.55), (6.0, -16.8, 13.3), (7.9, -16.8, 10.6), (9.8, -12.8, 8.75)):
    kb.rect(OX + a0, zb(z + Q + 0.25), OX + a1, zb(z - Q - 0.25), GAP)
for z, x0, ws, c in ((2.2, -17.99, [1.911] * 16, PALE), (2.2, 12.59, [1.87, 1.79], DARK),
                     (4.1, -17.05, [1.9] * 16, PALE), (4.1, 13.35, [1.89], DARK),
                     (6.0, -16.52, [1.914] * 14, PALE), (6.0, 10.28, [2.68], DARK),
                     (7.9, -16.47, [2.0, 2.74], DARK), (7.9, -11.73, [1.924] * 10, PALE), (7.9, 7.51, [2.79], DARK),
                     (9.8, -12.52, [2.9], DARK), (9.8, -9.62, [15.3], PALE), (9.8, 5.68, [2.76], DARK)):
    kb.keys(OX + x0, zb(z + Q), zb(z - Q), ws, c, GAP, h=0.9, inset=0.22, space=0.2)

# ---------------------------------------------------------------- the joystick
ja, jb = OX + 17.6, zb(7.0)
kb.disc(ja, jb, 1.25, GAP, seg=8)
kb.stud(ja, jb, 0.45, 3.4, GAP, seg=5, base=0.02, top=False)
kb.stud(ja, jb, 0.75, 1.5, DARK, seg=6, base=3.4, inset=0.15)

path, parts, steps = recorder(m, OX - W - 2.0 - 13.2, DARK, SLAT, KEYLID)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('tvc', [-18, 40], path, parts=parts, steps=steps))
