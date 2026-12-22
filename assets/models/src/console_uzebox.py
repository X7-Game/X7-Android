# SPDX-License-Identifier: GPL-3.0-or-later
"""Uzebox (2008), the open console on one bare board, low-poly, front to +Z.

This is the kit board "Uzebox GameCard rev 1.0" with its AVCore module, from
Commons "Uze open console 02.jpg" (a labelled photo from the front right).
The board is taken as 9 x 7.6 cm: two SNES sockets side by side give the
width. What makes it a Uzebox:
  * a green board with nothing round it
  * two grey SNES controller sockets hanging over the front edge
  * the red AVCore module standing over the middle on black pin strips,
    with the metal microSD slot on its left end
  * along the back: power jack, S-Video socket and the red block of the
    video and sound sockets
  * two push buttons with pale blue caps, reset and power, and the pins of
    the programming port

A game is a file on a microSD card: the card lies flat, label up, and goes
into the slot from the left.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, level, save_system  # noqa: E402

PCB = (33, 121, 66)
RED = (206, 40, 41)
BLACK = (33, 32, 33)
GREY = (132, 130, 132)
DARK = (66, 65, 66)
METAL = (181, 186, 189)
GOLD = (214, 178, 82)
CAP = (165, 206, 222)
WHITE = (222, 227, 222)

m = Model('uzebox', 'console')
BY, BT = 0.6, 0.76                                         # the board's underside and top
m.box(-4.5, BY, -3.8, 4.5, BT, 3.8, PCB, faces={'bottom': None})
t = level(m, BT)
for x in (-4.0, 4.0):
    for z in (-3.3, 3.3):
        m.box(x - 0.25, 0, z - 0.25, x + 0.25, BY, z + 0.25, METAL, faces={'bottom': None, 'top': None})
        t.disc(x, -z, 0.3, METAL, seg=6)
        t.disc(x, -z, 0.13, BLACK, 0.03, seg=4)

# ---------------------------------------------------------------- two SNES sockets over the front edge
for x0 in (-4.4, 0.3):
    m.box(x0, BT, 1.9, x0 + 4.1, 2.0, 4.7, GREY, faces={'bottom': None})
    f = front(m, 4.7)
    f.rect(x0 + 0.3, 1.0, x0 + 3.8, 1.78, BLACK)
    f.rect(x0 + 0.45, 1.12, x0 + 3.65, 1.66, DARK, 0.04)
    for i in range(7):
        a = x0 + 0.72 + i * 0.4 + (0.18 if i > 3 else 0)
        f.rect(a - 0.09, 1.3, a + 0.09, 1.48, BLACK, 0.06)

# ---------------------------------------------------------------- the AVCore module on its pin strips, the microSD slot
MY = 2.06                                                  # the module's top
m.box(-2.0, BT, -1.45, 3.2, 1.9, 0.25, BLACK, faces={'bottom': None, 'top': None})
m.box(-2.6, 1.9, -1.65, 3.4, MY, 0.45, RED)
u = level(m, MY)
u.rect(-0.9, 1.5, 3.3, 1.58, METAL)                        # the pins' solder points, two rows
u.rect(-0.9, -0.38, 3.3, -0.3, METAL)
u.rect(0.9, 0.3, 1.9, 1.3, BLACK)                          # the processor
u.rect(2.3, 0.75, 2.6, 0.95, GOLD)
u.rect(2.3, 0.35, 2.6, 0.55, GOLD)
u.rect(-2.42, 0.2, -1.1, 1.5, BLACK)                       # inside the slot
m.box(-2.45, MY, -1.55, -1.05, MY + 0.2, -0.15, METAL, faces={'bottom': None, 'left': None})

# ---------------------------------------------------------------- along the back
m.box(-2.4, BT, -3.9, -1.4, 1.85, -2.5, BLACK, faces={'bottom': None})
m.box(-0.7, BT, -3.9, 0.7, 2.0, -2.6, DARK, faces={'bottom': None})
level(m, 2.0).rect(-0.6, 2.7, 0.6, 3.8, METAL)
m.box(1.5, BT, -3.3, 4.2, 2.2, -1.95, RED, faces={'bottom': None})
b = back(m, -3.3)
for a in (-2.2, -3.5):
    b.stud(a, 1.5, 0.42, 0.8, METAL, seg=6, inset=0.05, top=BLACK)

# ---------------------------------------------------------------- buttons, programming pins, lamp, printing
for x, z in ((-1.5, 1.25), (0.95, 1.35)):
    m.box(x - 0.32, BT, z - 0.32, x + 0.32, BT + 0.35, z + 0.32, BLACK, faces={'bottom': None})
    level(m, BT + 0.35).stud(x, -z, 0.2, 0.26, CAP, seg=5)
m.box(3.2, BT, 0.3, 3.75, BT + 0.25, 1.15, BLACK, faces={'bottom': None})
for x in (3.33, 3.62):
    m.box(x - 0.04, BT + 0.25, 0.4, x + 0.04, BT + 0.85, 1.05, GOLD, faces={'bottom': None})
t.rect(-0.35, -1.45, -0.05, -1.3, GOLD)                    # the power lamp
t.rect(-2.6, -0.85, -1.95, -0.75, WHITE)
t.rect(1.45, -1.5, 2.4, -1.38, WHITE)
t.rect(2.2, -3.4, 4.1, -3.28, WHITE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y, z, r = MY + 0.075, -0.85, (-90, -90, 0)
    print(save_system('uzebox', [-30, 32], [((-8.0, y + 3.0, z), r), ((-4.6, y, z), r), ((-2.75, y, z), r)],
                      steps=[{'time': 1.0, 'media': [0, 2]}]))
