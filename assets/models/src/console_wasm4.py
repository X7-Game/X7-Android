# SPDX-License-Identifier: GPL-3.0-or-later
"""WASM-4, low-poly, 9 x 14.2 x 2.4 cm, standing upright with the screen to
+Z.

WASM-4 is a program, not a machine, so this handheld is made up from what
it is made of:
  * its four colours, the default palette, and no others
  * the square 160 x 160 screen
  * the pad it shows on a telephone: a cross at the left, two round
    buttons at the right

The cartridge drops into the slot on top, label to the front, and stays in
view; then the light comes on.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from x7model import Model, glow  # noqa: E402
from x7shapes import back, front, level, loft, rect, save_system, shrink  # noqa: E402
from console_doom import Screen  # noqa: E402

INK = (7, 24, 33)
DEEP = (48, 104, 80)
MID = (134, 192, 108)
LIGHT = (224, 248, 207)

m = Model('wasm4', 'console')
H, ZF, ZB, BV, SZ = 14.2, 1.2, -1.2, 0.25, -0.2
OUT = Model.rounded_rect(-4.5, 0, 4.5, H, 0.9, segments=2)             # edge 2 is the top
IN = shrink(OUT, BV)
f, b, t = front(m, ZF), back(m, ZB), level(m, H)


def ring(pts, z):
    return [(x, y, z) for x, y in pts]


f.poly(IN, DEEP, 0)
loft(m, ring(IN, ZF), ring(OUT, ZF - BV), DEEP)
loft(m, ring(OUT, ZF - BV), ring(OUT, ZB + BV), DEEP, skip=(2,))
loft(m, ring(OUT, ZB + BV), ring(IN, ZB), DEEP)
b.poly([(-x, y) for x, y in IN], DEEP, 0)
hole = (-2.95, -SZ - 0.55, 2.95, -SZ + 0.55)
t.sheet(rect(-3.6, -(ZF - BV), 3.6, -(ZB + BV)), [hole], DEEP)
t.well(*hole, depth=3.7, color=INK)

f.poly(Model.rounded_rect(-3.95, 5.9, 3.95, 13.5, 0.45, segments=1), INK, 0.02)      # the screen in its frame
s = Screen(front(m, ZF + 0.03), -3.2, 6.5, 3.2, 12.9)
li, mi, de, ink = glow(LIGHT), glow(MID), glow(DEEP), glow(INK)
s.rect(0, 0, 1, 1, li)
s.disc(0.78, 0.8, 0.08, mi, 1)
s.poly([(0, 0.3), (0.55, 0.3), (0.3, 0.55)], mi, 1)
s.poly([(0.4, 0.3), (1, 0.3), (1, 0.42), (0.75, 0.62)], mi, 1)
s.rect(0, 0, 1, 0.3, de, 1)
s.rect(0.58, 0.45, 0.86, 0.5, de, 2)
s.rect(0.7, 0.55, 0.76, 0.62, ink, 2)
s.rect(0.3, 0.3, 0.4, 0.42, ink, 2)                        # a small figure
s.rect(0.285, 0.42, 0.415, 0.54, ink, 2)
for i in range(3):
    s.rect(0.06 + i * 0.08, 0.88, 0.11 + i * 0.08, 0.94, de, 2)
f.block(-3.35, 3.05, -1.05, 3.75, 0.18, INK, inset=0.05)   # the cross, the two buttons
f.block(-2.55, 2.25, -1.85, 4.55, 0.18, INK, inset=0.05)
f.stud(1.55, 2.85, 0.65, 0.18, MID, seg=8, inset=0.08)
f.stud(3.05, 3.85, 0.65, 0.18, MID, seg=8, inset=0.08)
f.rect(-1.2, 5.2, 1.2, 5.45, MID)                          # the name, a plain bar
for x in (2.2, 2.75, 3.3):
    f.rect(x, 0.75, x + 0.25, 1.65, INK)                   # the loudspeaker
f.rect(-3.7, 5.2, -3.2, 5.45, INK)
with m.part('light'):
    f.rect(-3.7, 5.2, -3.2, 5.45, mi, -0.1)
b.rect(-3.0, 5.0, 3.0, 5.15, INK)                          # the battery door
b.rect(-0.6, 4.4, 0.6, 4.6, INK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('wasm4', [25, 18], [((0, H + 7.0, SZ), (0, 0, 0)), ((0, H - 3.5, SZ), (0, 0, 0))],
                      parts={'light': {'slide': [0, 0, 0.14]}},
                      steps=[{'time': 0.9, 'media': [0, 1]}, {'time': 0.2, 'open': ['light']}]))
