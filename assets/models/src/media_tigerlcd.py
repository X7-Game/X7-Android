# SPDX-License-Identifier: GPL-3.0-or-later
"""The printed face plate of a Tiger LCD handheld, 11.9 x 8.1 x 0.3 cm,
standing upright, front to +Z.

A Tiger handheld has one game built in and no cartridge. What makes one
different from the next is the printed plate round its screen, so that is the
medium here: the game's picture is the print, with the screen's frame, the
maker's name and the four grey buttons over it (see console_tigerlcd.py,
which it goes into). Measured on the Handheld Museum's scan of Castlevania II.
Signature features: the outline, wide at the top and cut in at an angle below
to make room for the round control fields.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, even, front, ngon, shrink  # noqa: E402

RIM = (198, 199, 198)         # the edge of the clear plate
PRINT = (99, 32, 107)         # the print below the picture
ART = (189, 32, 57)           # plain print (picture fallback)
FRAME = (33, 36, 41)
KEY = (140, 142, 148)
NAME = (247, 211, 49)
METAL = (165, 170, 173)       # behind: the display's holding frame
BOARD = (57, 113, 74)

PLATE = [(-2.55, 0), (2.55, 0), (2.81, 0.26), (2.81, 1.23), (6.0, 3.08), (6.0, 7.85), (5.7, 8.15), (-5.7, 8.15), (-6.0, 7.85), (-6.0, 3.08), (-2.81, 1.23), (-2.81, 0.26)]


def marks(f, y, h, lcd=None):
    """what every plate has: the screen's frame, the name, the buttons"""
    x0, y0, x1, y1 = -2.8, y + 1.93, 2.8, y + 6.05
    if lcd:
        f.rect(x0, y0, x1, y1, lcd, h)
    for q in ((x0, y1 - 0.17, x1, y1), (x0, y0, x0 + 0.13, y1), (x1 - 0.09, y0, x1, y1), (x0, y0, x1, y0 + 0.09)):
        f.rect(*q, FRAME, h + 0.01)
    x = -2.74                                            # TIGER, with its tail
    for w, g in ((0.36, 'tc'), (0.12, 'l'), (0.36, 'ltbr'), (0.32, 'ltmb'), (0.34, 'ltmpk')):
        for s in g:
            a = {'t': (0, 0.31, w, 0.42), 'b': (0, 0, w, 0.11), 'm': (0, 0.155, w, 0.265), 'l': (0, 0, 0.12, 0.42), 'c': (w / 2 - 0.06, 0, w / 2 + 0.06, 0.42), 'r': (w - 0.12, 0, w, 0.25), 'p': (w - 0.12, 0.2, w, 0.42), 'k': (w - 0.17, 0, w - 0.03, 0.16)}[s]
            f.rect(x + a[0], y + 1.42 + a[1], x + a[2], y + 1.42 + a[3], NAME, h)
        x += w + 0.06
    f.rect(x - 0.05, y + 1.42, x + 0.42, y + 1.53, NAME, h)
    for x in (-1.97, -0.96, 0.07, 1.08):
        f.poly(ngon(x, y + 0.58, 0.38, 8, 0.5, 0.2), KEY, h)


if __name__ == '__main__':
    m = Model('tigerlcd', 'media', shell=[RIM, PRINT])
    T = 0.15
    out = [(x * 0.992, y + 0.03 if y < 1 else y - 0.03 if y > 8 else y) for x, y in PLATE]
    f, b = front(m, T), back(m, -T)
    f.walls(out, -2 * T, 0, RIM)
    f.poly(out, RIM)
    b.poly([(-x, y) for x, y in out][::-1], RIM)
    p = shrink(out, 0.05)
    f.poly([q for q in p if q[1] < 1.3] + [], PRINT, 0.015)
    cut = 1.95                                           # the picture: all above the maker's name
    k = 2.76 + (6.0 * 0.992 - 0.05 - 2.76) * (cut - 1.25) / (3.08 - 1.25)
    f.poly([(-2.75, 1.2), (2.75, 1.2), (k, cut), (-k, cut)], PRINT, 0.015)
    top = [q for q in p if q[1] > 3]
    x1, y1, z = 6.0 * 0.992 - 0.05, 8.07, T + 0.015
    m.image_polygon([(-k, cut, z), (k, cut, z)] + [(x, y, z) for x, y in top], ((-x1, cut, z), (x1, cut, z), (-x1, y1, z)), ART)
    marks(f, 0, 0.03)
    # behind: the board and the back of the display, in its metal frame, on two rubber strips
    b.poly([(-x, y) for x, y in shrink(out, 0.3)][::-1], BOARD, 0.015)
    b.rect(-3.0, 1.75, 3.0, 6.2, METAL, 0.03)
    b.rect(-2.7, 2.2, 2.7, 5.75, KEY, 0.045)
    b.rect(-2.9, 1.85, 2.9, 2.02, FRAME, 0.045)
    b.rect(-2.9, 5.93, 2.9, 6.1, FRAME, 0.045)
    even(m, RIM, KEY)
    print(m.stats())
    print(m.save())
