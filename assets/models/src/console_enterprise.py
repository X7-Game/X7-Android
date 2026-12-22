# SPDX-License-Identifier: GPL-3.0-or-later
"""Enterprise 64 (1985) with a cassette recorder beside it, low-poly.

The computer is 40 x 26.6 cm. Its plan is measured on Commons "Enterprise128
01 (edited).jpg", a photo from straight above, the back and the sides on
"Enterprise128 02.jpg", "03" and "04" (the 128 has the 64's case). What makes
it an Enterprise:
  * a flat box at the back and a wider keyboard in front of it, whose front
    edge is cut away on the right round the built-in joystick
  * blue function keys under a clear strip, green keys round the dark ones,
    one red key
  * the black finned heat sink at the back left, the edge connector that
    sticks out on the right, the cartridge bay in the left side

Its games came on cassettes: the recorder is the one of console_zx81.py, in
black. Its lid swings up, the cassette goes in flat, label up, the lid closes.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, left, level, right, save_system, slope  # noqa: E402
from console_zx81 import recorder  # noqa: E402

CASE = (99, 101, 107)
EDGE = (82, 85, 94)           # the darker edges, the heat sink's fins (the recorder's grille)
GAP = (33, 32, 33)            # between the keys (the recorder's keys)
KEY = (66, 69, 74)            # the dark keys, the recorder's lid
GREEN = (57, 170, 115)
BLUE = (66, 105, 206)
RED = (206, 34, 38)
STRIP = (148, 154, 156)       # the clear strip, sockets, the recorder's slats
SINK = (57, 56, 61)           # the heat sink, the joystick, the recorder
HOLE = (24, 24, 28)
GOLD = (214, 178, 82)
WHITE = (231, 231, 231)
FIN, METAL = EDGE, STRIP

m = Model('enterprise', 'console')
OX = 7.6                                                  # the computer's middle; the recorder is to its left
ZF, ZM, ZB = 13.3, -3.3, -13.3                            # front edge, where the box begins, back
YF, YM, YBOX = 2.0, 3.5, 3.3
BL, BR = OX - 18.06, OX + 16.97                           # the box's sides


def ytop(z):
    return YF + (ZF - z) / (ZF - ZM) * (YM - YF)


# ---------------------------------------------------------------- the keyboard part
kb = slope(m, YF, ZF, YM, ZM)


def zb(z):
    return (ZF - z) * kb.len / (ZF - ZM)


out = [(-20, ZM), (-20, 9.8), (-19.3, 11.9), (-17.7, 13.0), (-15.5, ZF), (7.6, ZF), (13.8, 11.0), (18.4, 9.4), (20, 7.3), (20, ZM)]
kb.poly([(OX + x, zb(z)) for x, z in out], CASE, 0)
for i in range(len(out)):
    (x0, z0), (x1, z1) = out[i], out[(i + 1) % len(out)]
    m.polygon([(OX + x0, 0, z0), (OX + x1, 0, z1), (OX + x1, ytop(z1), z1), (OX + x0, ytop(z0), z0)], EDGE if i in (4, 9) else CASE,
              normal=(z1 - z0, 0, x0 - x1))

# ---------------------------------------------------------------- the box behind it, heat sink, connector, bay
m.box(BL, 0, ZB, BR, YBOX, ZM, CASE, faces={'bottom': None, 'front': None})
m.box(OX - 17.1, 0.2, ZB - 0.2, OX - 9.6, YBOX + 0.15, ZB + 2.1, SINK, faces={'bottom': None})
t = level(m, YBOX + 0.15)
b = back(m, ZB - 0.2)
for i in range(5):
    t.rect(OX - 16.7 + i * 1.5, -ZB - 2.1, OX - 16.1 + i * 1.5, -ZB + 0.2, FIN)
    b.rect(-OX + 10.0 + i * 1.5, 0.4, -OX + 10.6 + i * 1.5, YBOX, FIN)
m.box(BR, 0.3, -12.3, OX + 19.8, 2.3, -3.5, EDGE, faces={'bottom': None, 'left': None})
r = right(m, OX + 19.8)
r.rect(3.9, 0.7, 11.9, 1.9, HOLE)
r.rect(4.3, 1.15, 11.5, 1.45, GOLD, 0.04)
left(m, BL).rect(-10.3, 0.6, -5.0, 2.7, HOLE)
t = level(m, YBOX)
t.rect(OX + 11.4, 4.3, OX + 16.1, 6.1, HOLE)               # the badge
t.rect(OX + 11.7, 5.1, OX + 15.8, 5.75, WHITE, 0.04)
t.rect(OX + 11.7, 4.6, OX + 15.8, 4.8, RED, 0.04)
b = back(m, ZB)
b.disc(-OX - 15.5, 1.7, 0.55, RED, seg=6)
for i in range(4):
    b.rect(-OX - 13.8 + i * 2.6, 1.0, -OX - 11.7 + i * 2.6, 2.1, METAL)
b.rect(-OX - 3.0, 0.8, -OX + 0.8, 2.6, HOLE)
b.disc(-OX + 4.5, 1.7, 0.5, METAL, seg=6)

# ---------------------------------------------------------------- the keys
kb.rect(OX - 15.9, zb(-1.85), OX + 11.3, zb(-3.15), STRIP, 0.03)
kb.rect(OX - 17.0, zb(2.3), OX + 17.0, zb(-1.75), GAP, 0.02)
kb.rect(OX - 18.0, zb(8.7), OX + 13.1, zb(2.3), GAP, 0.02)
kb.rect(OX - 10.5, zb(10.75), OX + 6.2, zb(8.85), GAP, 0.02)
Q = 0.82
for z, x0, ws, c in ((-0.78, -16.0, [3.42] * 8, BLUE), (-0.78, 11.84, [1.76], GREEN), (-0.78, 13.8, [2.9], RED),
                     (1.27, -16.6, [1.77], GREEN), (1.27, -14.68, [1.968] * 12, KEY), (1.27, 9.13, [2.71, 2.92, 1.77], GREEN),
                     (3.37, -16.9, [2.8], GREEN), (3.37, -13.98, [1.997] * 12, KEY),
                     (5.5, -17.5, [1.85, 1.85], GREEN), (5.5, -13.7, [1.99] * 12, KEY),
                     (7.59, -17.75, [2.8], GREEN), (7.59, -14.83, [2.036] * 11, KEY), (7.59, 7.88, [2.92, 1.83], GREEN),
                     (9.81, -10.3, [16.3], KEY)):
    kb.keys(OX + x0, zb(z + Q), zb(z - Q), ws, c, GAP, h=0.7, inset=0.2, space=0.2)
kb.block(OX + 10.2, zb(6.45), OX + 12.55, zb(2.45), 0.7, GREEN, inset=0.2)      # the tall enter key

# ---------------------------------------------------------------- the joystick
ja, jb = OX + 16.4, zb(6.1)
kb.disc(ja, jb, 2.5, SINK, seg=10)
kb.stud(ja, jb, 1.7, 0.35, EDGE, seg=8, base=0.02, inset=0.5)
kb.stud(ja, jb, 0.4, 2.9, SINK, seg=5, base=0.35, top=False)
kb.stud(ja, jb, 0.65, 1.3, GAP, seg=6, base=3.2, inset=0.15)

path, parts, steps = recorder(m, OX - 20 - 2.0 - 13.2, SINK, STRIP, KEY)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('enterprise', [-18, 40], path, parts=parts, steps=steps))
