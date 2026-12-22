# SPDX-License-Identifier: GPL-3.0-or-later
"""WASM-4 cartridge, 5.6 x 6.6 x 0.9 cm, standing on its contact end with
the label to +Z.

WASM-4 has no cartridges: a game is one small file. This one is made up to
go with console_wasm4.py, in the same four colours: a light green shell
with two cut corners, the label over the upper part, three grip lines on
the back.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, level  # noqa: E402

DEEP = (48, 104, 80)
MID = (134, 192, 108)
LIGHT = (224, 248, 207)       # plain label (picture fallback)

W, H, T = 2.8, 6.6, 0.45
m = Model('wasm4', 'media', shell=[MID, DEEP])
m.extrude_xy([(-W, 0), (W, 0), (W, H - 0.5), (W - 0.5, H), (-W + 0.5, H), (-W, H - 0.5)], -T, T, MID, side=DEEP)
m.image_xy(-2.3, 3.8, 2.3, 6.2, T, fallback=LIGHT)
b = back(m, -T)
for y in (3.9, 4.6, 5.3):
    b.rect(-2.3, y, 2.3, y + 0.25, DEEP)
level(m, H).rect(-1.6, -0.2, 1.6, 0.2, DEEP)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
