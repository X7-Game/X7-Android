# SPDX-License-Identifier: GPL-3.0-or-later
"""Vircon32 cartridge, 9.2 x 8.0 x 1.6 cm, standing on its contact end with
the label to +Z.

After the cartridge in the Vircon32 project's own picture of its console
(vircon32.com, "console-promo.jpg"); the size is an estimate from it.
Signature features: the plain grey shell, the label over the upper half
with the maker's black band and its green line at the left, and the
label's end showing on the top. The game's picture is beside the band.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, level  # noqa: E402

GREY = (173, 174, 173)
EDGE = (140, 142, 140)
BLACK = (24, 24, 28)
GREEN = (132, 239, 66)
LABEL = (231, 227, 214)       # plain label (picture fallback)

W, H, T = 4.6, 8.0, 0.8
m = Model('vircon32', 'media', shell=[GREY, EDGE])
m.extrude_xy([(-W, 0), (W, 0), (W, H - 0.35), (W - 0.35, H), (-W + 0.35, H), (-W, H - 0.35)], -T, T, GREY, side=EDGE)
f, b, t = front(m, T), back(m, -T), level(m, H)
f.rect(-4.1, 3.3, -2.9, 7.5, BLACK, 0.03)
f.rect(-3.3, 3.5, -3.15, 7.3, GREEN, 0.05)
m.image_xy(-2.9, 3.3, 4.1, 7.5, T, fallback=LABEL)
t.rect(-4.1, -0.5, 4.1, 0.5, LABEL)
t.rect(-4.1, -0.5, -2.9, 0.5, BLACK, 0.03)
b.rect(-3.6, 3.2, 3.6, 7.0, EDGE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
