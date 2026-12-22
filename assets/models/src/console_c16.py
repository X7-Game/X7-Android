# SPDX-License-Identifier: GPL-3.0-or-later
"""Commodore 16 (1984), low-poly, front to +Z.

The Commodore 64's "breadbin" case (40.4 x 20.4 x 7 cm, see console_c64.py) in
charcoal with light grey keys. The keys, the badge and the power light are
measured on Commons "Commodore 16 002a.png", the back and the right end on
C64-Wiki's "C16_hinten.jpg" and "C16_rechts.jpg". Signature features:
  * the dark case with light keys: four rows, the long space bar, and the
    four function keys on their own at the right
  * the ribs along the back edge, broken by a dark badge with blue, green,
    yellow, orange and red bars, and the red power light at the right
  * small round joystick sockets, the reset button, the switch and the power
    socket in a brown panel in the right end

The cartridge lies flat, label up, and goes into the slot at the right of the
back; the wide part stays outside. Then the power switch goes to on.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, body, front, level, right, save_system, slope  # noqa: E402

CASE = (82, 81, 82)
LINE = (41, 40, 41)
KEY = (222, 219, 214)
GAP = (24, 24, 24)
HOLE = (14, 14, 16)
PANEL = (57, 44, 41)
SOCKET = (120, 122, 128)
PRINT = (198, 199, 198)
RED = (222, 34, 38)
BARS = [(62, 130, 206), (84, 172, 80), (244, 214, 60), (240, 146, 40), RED]

X = 20.2
#        z      y             the side profile, from the front's bottom edge over the top
PROF = [(8.85, 0), (9.83, 0.8), (10.2, 1.9), (10.2, 3.3), (9.7, 4.5), (8.4, 5.0), (-5.75, 6.55), (-8.7, 6.55),
        (-9.5, 6.05), (-10.1, 2.5), (-10.1, 0)]
U = 1.9
KX = -18.5
ROWS = [(9.36, [1] * 16), (7.5, [1.5] + [1] * 13 + [1.5]), (5.63, [1, 1] + [1] * 12 + [2]),
        (3.82, [1, 1.5] + [1] * 10 + [1.5, 1, 1])]
KH, KD = 1.2, 0.87

m = Model('c16', 'console')
body(m, PROF, -X, X, CASE, faces={5: None, 9: None, 10: None})
top = slope(m, 5.0, 8.4, 6.55, -5.75)
top.rect(-X, 0, X, top.len, CASE, 0)
front(m, 10.2).rect(-X, 2.42, X, 2.54, LINE)
for sx in (-1, 1):
    m.polygon([(sx * (X + 0.02), y, z) for z, y in ((10.2, 2.42), (10.2, 2.54), (-10.1, 2.54), (-10.1, 2.42))],
              LINE, normal=(sx, 0, 0))
# the keys: on a dark ground, rows from the back to the front, the space bar
kr = KX + 16 * U
sp0, sp1 = KX + 2.8 * U, KX + 11.8 * U
top.poly([(sp0 - 0.1, 1.05), (sp1 + 0.1, 1.05), (sp1 + 0.1, 2.85), (kr + 0.1, 2.85), (kr + 0.1, 10.4),
          (KX - 0.1, 10.4), (KX - 0.1, 2.85), (sp0 - 0.1, 2.85)], GAP, 0.02)
for b, ws in ROWS:
    top.keys(KX, b - KD, b + KD, [w * U for w in ws], KEY, GAP, h=KH, inset=0.2, space=0.24, skip=())
top.block(sp0, 2.06 - KD, sp1, 2.06 + KD, KH - 0.1, KEY, inset=0.2)
top.rect(13.6, 2.85, 16.65, 10.4, GAP)
for b, _ in ROWS:
    top.block(13.7, b - KD, 16.55, b + KD, KH, KEY, inset=0.2)
# the ribs, the badge with its bars, the power light
band = level(m, 6.55)
for z in (-6.1, -6.62, -7.14, -7.66, -8.18):
    band.rect(-X, -z - 0.09, X, -z + 0.09, LINE)
band.rect(-18.2, 6.7, -7.0, 7.65, HOLE, 0.04)
band.rect(-17.6, 6.98, -12.6, 7.34, PRINT, 0.06)          # the name, as a plain bar
for i, c in enumerate(BARS):
    band.rect(-12.2 + i * 0.76, 6.88, -11.44 + i * 0.76, 7.46, c, 0.06)
band.rect(-8.1, 6.98, -7.4, 7.34, PRINT, 0.06)
band.rect(14.0, 6.75, 16.6, 7.6, HOLE, 0.04)
band.stud(15.9, 7.18, 0.34, 0.25, RED, base=0.04, seg=6)
# the panel in the right end
e = right(m, X)
e.rect(-2.0, 0.5, 8.7, 2.3, PANEL)
for a in (-0.5, 1.2):
    e.disc(a, 1.2, 0.62, SOCKET, 0.04)
    e.disc(a, 1.2, 0.46, HOLE, 0.05)
e.rect(3.1, 0.75, 4.1, 1.45, HOLE, 0.04)
e.rect(3.4, 0.75, 3.8, 1.35, PRINT, 0.06)
e.rect(4.8, 0.6, 6.1, 1.75, HOLE, 0.04)
e.disc(7.4, 1.15, 0.55, HOLE, 0.05)
with m.part('switch'):
    e.block(4.9, 0.65, 5.5, 1.7, 0.3, SOCKET, base=0.05)

# the back below the seam (a = -x), with the cartridge slot open in it
SX0, SX1, SY = 8.8, 15.7, 1.75
B = back(m, -10.1)
for a0, b0, a1, b1 in ((-X, 0, -SX1, 2.5), (-SX0, 0, X, 2.5), (-SX1, SY, -SX0, 2.5), (-SX1, 0, -SX0, 0.1)):
    B.rect(a0, b0, a1, b1, CASE, 0)
B.well(-SX1, 0.1, -SX0, SY, 4.2, HOLE)
B.disc(-5.75, 1.2, 0.5, SOCKET, 0.02, seg=6)              # aerial, channel switch, two DIN sockets, cassette
B.rect(-4.7, 0.75, -3.8, 1.75, LINE)
for a, r in ((0.3, 0.95), (3.25, 0.95), (9.1, 0.6)):
    B.disc(a, 1.3, r, HOLE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    cx, cy, cz = (SX0 + SX1) / 2, 0.1 + 0.88, -10.1 + 3.45
    print(save_system('c16', [60, 34], [((cx, cy, cz - 16.0), (-90, 0, 0)), ((cx, cy, cz), (-90, 0, 0))],
                      parts={'switch': {'slide': [0, 0, -0.55]}},
                      steps=[{'time': 0.9, 'media': [0, 1]}, {'time': 0.25, 'open': ['switch']}]))
