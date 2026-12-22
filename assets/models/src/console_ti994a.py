# SPDX-License-Identifier: GPL-3.0-or-later
"""Texas Instruments TI-99/4A (1981), low-poly, front to +Z.

38.1 x 26.8 cm, 5.6 cm high at the back. Measured on Commons photos fitted
together, scaled by the keys (1.905 cm apart): "TI99-IMG 7139.jpg" (back
left), "TI99-IMG 7142.jpg" (right), "TI99-IMG 7143.jpg" (front right), with
the plan from "Texas Instruments TI-99-4A (white bg).jpg". Signature features:
  * the brushed metal top on a black base: level at the back, sloping down
    to the front, with a black line across it and seven long vents
  * the black well with the small keyboard and its white strip, a red dot at
    the end
  * the black cartridge bay beside it: its floor slopes gently up to a slot
    under the back
  * the slide switch and the red light in the front edge

The module lies on the bay's floor, label to the front, and slides back into
the slot. Its front half stays in sight. Then the switch slides on.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, left, level, rect, right, save_system, slope  # noqa: E402

METAL = (189, 186, 181)
RIM = (222, 219, 214)
BLACK = (49, 48, 49)
DARK = (24, 24, 24)
KEY = (74, 73, 74)
HOLE = (14, 14, 16)
STRIP = (239, 239, 231)
INK = (57, 56, 57)
RED = (222, 34, 38)
YELLOW, GREY = (222, 206, 74), (140, 158, 189)
SOCKET = (120, 122, 128)

W, ZF, ZB, ZC, ZG = 19.05, 13.4, -13.4, -1.45, -5.95      # half width, front, back, the crease, the black line
YF, YT, RH = 1.72, 5.64, 0.3                              # the metal's height at the front and the back; its edge
KX0, KX1, BX0, BX1 = -17.7, 5.2, 6.3, 17.8                # the keyboard's well, the bay
ZW0, ZW1, ZBAY = 12.6, 0.5, -5.2

m = Model('ti994a', 'console')
deck = slope(m, YF, ZF, YT, ZC)
top = level(m, YT)
L = deck.len


def sb(z):                                                # how far up the slope a given z is
    return (ZF - z) * L / (ZF - ZC)


def sy(z):                                                # the metal's height there
    return YF + (ZF - z) * (YT - YF) / (ZF - ZC) if z > ZC else YT


# ---------------------------------------------------------------- the metal top
deck.sheet([(-W, 0), (W, 0), (W, L), (BX1, L), (BX1, sb(ZW0)), (BX0, sb(ZW0)), (BX0, L), (-W, L)], [(KX0, sb(ZW0), KX1, sb(ZW1))], METAL)
top.sheet([(-W, -ZC), (BX0, -ZC), (BX0, -ZBAY), (BX1, -ZBAY), (BX1, -ZC), (W, -ZC), (W, -ZG - 0.12), (-W, -ZG - 0.12)], [], METAL)
top.rect(-W, -ZG - 0.12, W, -ZG + 0.12, DARK, -0.05)
top.rect(-W, -ZG + 0.12, W, -ZB, METAL, 0)
for i in range(7):
    top.rect(6.5, 6.95 + i * 0.81, 17.7, 7.33 + i * 0.81, DARK)
front(m, ZF).rect(-W, YF - RH, W, YF, RIM, 0)
for s in (-1, 1):
    m.polygon([(s * W, y, z) for z, y in ((ZF, YF - RH), (ZF, YF), (ZC, YT), (ZB, YT), (ZB, YT - RH), (ZC, YT - RH))], RIM, normal=(s, 0, 0))
    m.polygon([(s * W, y, z) for z, y in ((ZB, 0), (ZF - 0.4, 0), (ZF, 0.4), (ZF, YF - RH), (ZC, YT - RH), (ZB, YT - RH))], BLACK, normal=(s, 0, 0))
    m.polygon([(s * (W + 0.02), y, z) for z, y in ((ZB, 1.95), (ZB, 2.07), (ZF, 0.87), (ZF, 0.75))], DARK, normal=(s, 0, 0))
f = front(m, ZF)
f.rect(-W, 0.4, W, YF - RH, BLACK, 0)
f.rect(-W, 0.75, 14.4, 0.87, DARK)
m.polygon([(-W, 0.4, ZF), (W, 0.4, ZF), (W, 0, ZF - 0.4), (-W, 0, ZF - 0.4)], BLACK, normal=(0, -0.6, 1))

# ---------------------------------------------------------------- the keyboard in its well
D = 0.55
deck.walls(rect(KX0, sb(ZW0), KX1, sb(ZW1)), -D, 0, DARK, inward=True)
kb = Plane(m, deck.at(0, 0, -D), deck.u, deck.v)
kb.rect(KX0, sb(ZW0), KX1, sb(ZW1), DARK, 0)
U, Q, KH = 1.907, 0.8, 1.0
for z, x0, n in ((2.8, -17.29, 11), (4.67, -16.35, 11), (6.55, -15.85, 11), (8.42, -16.75, 10)):
    ws = [U] * n + ([2.3] if n == 10 else [])
    kb.keys(x0, sb(z) - Q, sb(z) + Q, ws, KEY, DARK, h=KH, inset=0.28, space=0.2)
b5 = sb(10.3)
kb.keys(-16.75, b5 - Q, b5 + Q, [U, U], KEY, DARK, h=KH, inset=0.28, space=0.2)
kb.block(-12.6, b5 - Q + 0.1, 1.85, b5 + Q - 0.1, KH, KEY, inset=0.28, skip=(2,))
kb.block(2.2, b5 - Q, 3.9, b5 + Q, KH, KEY, inset=0.28, skip=(2,))
for x, z, c in ((-13.9, 11.15, RED), (4.15, 7.4, YELLOW), (3.05, 11.15, GREY)):
    kb.disc(x, sb(z), 0.24, c, 0.06, seg=6)
kb.rect(-17.4, sb(1.95), 4.95, sb(0.95), STRIP, 0.3)
kb.rect(-17.4, sb(1.52), 4.95, sb(1.4), INK, 0.32)
kb.disc(3.75, sb(1.15), 0.24, RED, 0.34, seg=6)
deck.rect(-14.6, sb(-0.55), -8.0, sb(-0.8), INK)          # the maker's name and the model's, as plain bars
deck.rect(0.9, sb(-0.55), 4.6, sb(-1.0), INK)

# ---------------------------------------------------------------- the cartridge bay
CX, YM, ZS, ZH = (BX0 + BX1) / 2, 3.6, -3.6, -7.4         # its middle, the floor at the slot, the slot, the slot's end
for x, n in ((BX0, 1), (BX1, -1)):
    m.polygon([(x, y, z) for z, y in ((ZW0, 1.75), (ZW0, sy(ZW0)), (ZC, YT), (ZBAY, YT), (ZBAY, 5.45), (ZS, 5.45), (ZS, YM), (-0.2, YM))], BLACK, normal=(n, 0, 0))
m.polygon([(BX0, 1.75, ZW0), (BX1, 1.75, ZW0), (BX1, YM, -0.2), (BX0, YM, -0.2)], BLACK, normal=(0, 1, 0.14))
m.polygon([(BX0, YM, -0.2), (BX1, YM, -0.2), (BX1, YM, ZS), (BX0, YM, ZS)], BLACK, normal=(0, 1, 0))
level(m, 5.45).rect(BX0, -ZS, BX1, -ZBAY, KEY, 0)
front(m, ZBAY).rect(BX0, 5.45, BX1, YT, DARK, 0)
s_ = front(m, ZS)
s_.sheet([(BX0, YM), (CX - 5.0, YM), (CX - 5.0, 5.35), (CX + 5.0, 5.35), (CX + 5.0, YM), (BX1, YM), (BX1, 5.45), (BX0, 5.45)], [], DARK)
s_.walls(rect(CX - 5.0, YM, CX + 5.0, 5.35), ZH - ZS, 0, HOLE, inward=True)
s_.rect(CX - 5.0, YM, CX + 5.0, 5.35, HOLE, ZH - ZS)
fl = slope(m, 1.75, ZW0, YM, -0.2)
for a0, b0, a1, b1 in ((7.4, 1.3, 16.7, 1.42), (7.4, 2.3, 16.7, 2.42), (7.4, 1.42, 7.52, 2.3), (16.58, 1.42, 16.7, 2.3)):
    fl.rect(a0, b0, a1, b1, KEY)
fl.rect(9.2, 1.75, 14.9, 1.97, SOCKET)                    # its lettering, as a plain bar

# ---------------------------------------------------------------- the switch and light, the ports
f.disc(14.0, 0.85, 0.3, RED, seg=6)
f.rect(14.7, 0.25, 17.8, 1.35, DARK)
with m.part('switch'):
    f.block(14.8, 0.32, 16.8, 1.28, 0.3, KEY, base=0.03, inset=0.08)
r = right(m, W)
r.rect(2.9, 0.6, 9.9, 2.3, DARK)                          # the expansion port's door
r.rect(3.05, 0.75, 9.75, 2.15, BLACK, 0.04)
e = left(m, -W)
e.rect(-0.9, 1.9, 0.9, 2.95, SOCKET)                      # the joystick port
e.rect(-0.75, 2.05, 0.75, 2.8, HOLE, 0.04)
bk = back(m, ZB)                                          # (a = -x)
bk.rect(-W, 0, W, YT - RH, BLACK, 0)
bk.rect(-W, YT - RH, W, YT, RIM, 0)
for i in range(22):
    bk.rect(-18.2 + i * 1.69, 3.5, -17.4 + i * 1.69, 5.05, DARK)
for a0, a1, y0, y1 in ((-17.2, -15.1, 1.45, 2.5), (-13.6, -11.7, 1.95, 2.95)):
    bk.rect(a0, y0, a1, y1, SOCKET)
    bk.rect(a0 + 0.15, y0 + 0.15, a1 - 0.15, y1 - 0.15, HOLE, 0.04)
bk.disc(16.6, 2.6, 0.75, SOCKET, seg=8)
bk.disc(16.6, 2.6, 0.58, HOLE, 0.04, seg=8)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('ti994a', [22, 32], [((CX, YM + 6, 15), (0, 0, 0)), ((CX, YM + 0.06, 4.6), (0, 0, 0)), ((CX, YM + 0.06, ZS + 0.15), (0, 0, 0))],
                      parts={'switch': {'slide': [0.9, 0, 0]}},
                      steps=[{'time': 0.6, 'media': [0, 1]}, {'time': 0.5, 'media': [1, 2]}, {'time': 0.25, 'open': ['switch']}]))
