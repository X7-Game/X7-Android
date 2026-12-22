# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Visual Memory unit (1998), white, 4.7 x 8.0 x 1.6 cm, standing up with
its screen to +Z. See media_vmu.py for its shape.

A VMU has no slot for games: they are files, and one VMU copies them to
another. For that the two are plugged together at the top, one of them upside
down, and so the game comes in here: on a second VMU, which turns over and
plugs in from above.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from x7model import Model  # noqa: E402
from x7shapes import even, save_system  # noqa: E402
from media_vmu import DOTS, LCD, SCREEN, TOP, unit  # noqa: E402

WHITE = (239, 239, 239)
EDGE = (214, 215, 214)
LINE = (132, 130, 132)
PAD = (140, 154, 181)
KEY = (156, 170, 198)
INK = (107, 105, 107)

m = Model('vmu', 'console')
s = unit(m, WHITE, EDGE, LINE, PAD, KEY, INK)
s.rect(*SCREEN, LCD, 0)
D = 3.0 / 48                                             # one of the screen's 48 dots
for x, y, w, h in ((3, 4, 42, 1), (9, 5, 6, 5), (11, 10, 2, 3), (7, 7, 2, 2), (15, 7, 2, 2), (28, 5, 5, 8), (37, 5, 5, 4),
                   (31, 26, 2, 2), (38, 22, 2, 2), (22, 29, 2, 2), (4, 34, 12, 3)):
    s.rect(SCREEN[0] + x * D, SCREEN[1] + y * D, SCREEN[0] + (x + w) * D, SCREEN[1] + (y + h) * D, DOTS, 0.01)
even(m, EDGE, LINE, INK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = TOP + 0.47 + TOP
    print(save_system('vmu', [22, 14], [((0, 10.4, 4.5), (0, 0, 0)), ((4.0, 14.6, 3.0), (0, 0, 90)), ((0, 18.8, 0), (0, 0, 180)), ((0, y, 0), (0, 0, 180))],
                      steps=[{'time': 0.7, 'media': [0, 2]}, {'time': 0.45, 'media': [2, 3]}]))
