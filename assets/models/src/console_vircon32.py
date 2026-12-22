# SPDX-License-Identifier: GPL-3.0-or-later
"""Vircon32, low-poly, 20 x 6.4 x 19 cm.

Vircon32 is a console that exists as a specification and an emulator, but
its makers drew what it looks like: this follows their picture
(vircon32.com, "console-promo.jpg"). The sizes are estimates from it. What
makes it a Vircon32:
  * the low grey box with round corners, a seam round it a third of the
    way up
  * on top the pale panel with the dark cartridge slot, the cartridge
    standing in it
  * in front of the panel: the dark power button with its red lamp at the
    left, the wide eject bar in the middle, the dark reset button at the
    right
  * on the front two pale panels: four small controller sockets, and the
    blue slot for the memory card

The back is not in the picture and is sketched. The cartridge drops into
the slot, label to the front, and stays in view; then the lamp lights.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import back, front, left, level, rect, right, save_system, shrink  # noqa: E402

BODY = (206, 203, 198)
LOW = (181, 178, 173)         # the lower shell
CREAM = (239, 231, 214)       # the panels
DARK = (57, 56, 61)           # buttons, sockets, lettering
MID = (99, 97, 102)           # the buttons' tops
SLOT = (33, 32, 36)
METAL = (165, 170, 173)
BLUE = (41, 81, 165)
OFF = (132, 24, 24)
RED = glow((255, 56, 41))

m = Model('vircon32', 'console')
W, D, H, SEAM, BV = 10.0, 9.5, 6.4, 1.9, 0.7
SZ = -1.3                                                  # the slot's middle
o = Model.rounded_rect(-W, -D, W, D, 1.6, segments=2)      # from above: x, -z
g, t = level(m, 0.0), level(m, H)
g.raise_(o, SEAM, LOW, top=False)
g.raise_(o, H - BV - SEAM, BODY, base=SEAM, top=False)
g.raise_(o, BV, BODY, base=H - BV, inset=BV, top=False)
panel, rim, hole = (-7.2, -1.6, 7.2, 8.3), (-5.3, -SZ - 1.3, 5.3, -SZ + 1.3), (-4.8, -SZ - 1.0, 4.8, -SZ + 1.0)
t.sheet(shrink(o, BV), [panel], BODY)
t.sheet(rect(*panel), [rim], CREAM)
t.sheet(rect(*rim), [hole], DARK)
t.well(*hole, depth=3.4, color=SLOT)
t.block(-8.3, -6.4, -5.7, -4.4, 0.25, DARK, inset=0.15, top=MID)      # power, its lamp
t.disc(-7.0, -3.4, 0.32, OFF, seg=6)
with m.part('light'):
    t.disc(-7.0, -3.4, 0.32, RED, -0.1, seg=6)
t.rect(-3.4, -6.2, 4.6, -3.8, LOW)                         # eject
t.block(-3.2, -6.0, 4.4, -4.0, 0.12, BODY, inset=0.1, base=0.02)
t.block(5.7, -4.0, 8.3, -2.0, 0.25, DARK, inset=0.15, top=MID)        # reset
t.rect(-2.4, -3.0, 2.6, -2.5, DARK)                        # the name, a plain bar

f = front(m, D)
f.rect(-6.9, 2.2, 2.5, 4.9, CREAM)                         # four controller sockets
for x in (-5.7, -3.5, -1.3, 0.9):
    f.rect(x, 2.9, x + 1.4, 3.5, DARK, 0.04)
    f.rect(x + 0.4, 4.0, x + 1.0, 4.2, DARK, 0.04)
f.rect(3.5, 2.2, 8.3, 4.9, CREAM)                          # the memory card's slot
f.rect(4.6, 2.9, 7.2, 3.6, METAL, 0.04)
f.rect(4.8, 3.05, 7.0, 3.45, BLUE, 0.06)
f.rect(4.6, 4.05, 7.2, 4.3, DARK, 0.04)
lf, rt = left(m, -W), right(m, W)
for z in (-6.6, -5.4, -4.2, -3.0):                         # vents in both sides
    lf.rect(z, 2.6, z + 0.5, 5.0, DARK)
    rt.rect(-z - 0.5, 2.6, -z, 5.0, DARK)
b = back(m, -D)
b.rect(-6.5, 2.5, -4.5, 3.9, DARK)
b.disc(1.5, 3.2, 0.7, DARK, seg=6)
b.rect(4.6, 2.7, 6.0, 3.7, DARK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('vircon32', [-28, 28], [((0, H + 8.0, SZ), (0, 0, 0)), ((0, H - 3.0, SZ), (0, 0, 0))],
                      parts={'light': {'slide': [0, 0.14, 0]}},
                      steps=[{'time': 0.9, 'media': [0, 1]}, {'time': 0.2, 'open': ['light']}]))
