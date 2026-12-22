# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Visual Memory unit (1998), 4.7 x 8.0 x 1.6 cm, upright, the screen to
+Z; here the clear blue one.

A VMU's games are files. One VMU copies them to another when the two are
plugged together, so a second VMU is the medium: the game's picture is on its
screen (see console_vmu.py). Measured on Commons "Sega-Dreamcast-VMU.jpg" and
"-VMU-Blue.jpg". Signature features: the case with the curved foot and the
arched top, a seam down each side of the front, the big nearly square screen,
the round pad at the left, two small and two bigger round buttons, the black
plug on top.

The plug has two halves, a tongue and a socket, so that it fits another one
turned upside down.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, left, level, loft, right  # noqa: E402

PLUG = (49, 48, 49)
HOLE = (24, 24, 24)
LCD = (115, 158, 140)
DOTS = (41, 57, 74)
T = 0.8                                                  # half the thickness
half = [(0, 0), (0.95, 0.09), (1.78, 0.33), (2.35, 0.64), (2.35, 7.12), (1.78, 7.12), (0.95, 7.36), (0, 7.45)]
outline = half + [(-x, y) for x, y in half[::-1] if x]
SCREEN = (-1.5, 3.14, 1.5, 5.8)
TOP = 7.5                                                # the collar's top, where the plug starts


def inset(p, d):
    x, y = p
    return (x - math.copysign(d, x) if abs(x) > 2 else x, y + d * (1 if y < 1 else -1))


def unit(m, body, edge, line, pad, key, ink, plain=False):
    """the VMU without its picture or its screen's contents; returns the
    plane of the screen. plain: flat buttons and a square back edge"""
    f, b = front(m, T), back(m, T * -1)
    face = [inset(p, 0.16) for p in outline]
    rim, back_ = [(x, y, 0.58) for x, y in outline], -T if plain else -0.58
    loft(m, rim, [(x, y, T) for x, y in face], body)
    loft(m, [(x, y, back_) for x, y in outline], rim, edge)
    if not plain:
        loft(m, [(x, y, -T) for x, y in face], [(x, y, -0.58) for x, y in outline], edge)
    f.sheet(face, [SCREEN], body)
    f.well(*SCREEN, 0.14, edge, False)
    b.poly([(-x, y) for x, y in (outline if plain else face)][::-1], edge)
    b.rect(-1.5, 1.2, 1.5, 4.6, line)
    b.rect(-1.42, 1.28, 1.42, 4.52, body, 0.03)
    b.disc(0, 1.7, 0.16, line, 0.045, seg=6)
    for s in (-1, 1):                                    # the seams down the front
        f.rect(s * 1.78 - 0.03, 0.5, s * 1.78 + 0.03, 6.96, line)
    f.disc(-1.15, 1.85, 0.74, line, 0.015, seg=12)       # the pad
    if plain:
        f.disc(-1.15, 1.85, 0.66, pad, 0.05, seg=10)
    else:
        f.stud(-1.15, 1.85, 0.66, 0.12, pad, seg=10)
    for a0, b0, a1, b1 in ((-1.7, 1.67, -0.6, 2.03), (-1.33, 1.3, -0.97, 2.4)):
        f.rect(a0, b0, a1, b1, key, 0.065 if plain else 0.135)
    for a, c, r in ((0.12, 2.3, 0.18), (0.86, 2.24, 0.18), (0.47, 1.45, 0.34), (1.45, 1.58, 0.34)):
        f.disc(a, c, r + 0.06, line, 0.015, seg=8)
        if plain:
            f.disc(a, c, r, key, 0.05, seg=8)
        else:
            f.stud(a, c, r, 0.12, key, seg=8)
    f.disc(-1.0, 6.5, 0.24, ink, 0.02, seg=8)            # the maker's sign and name
    f.disc(-1.0, 6.5, 0.12, body, 0.03, seg=6)
    for i in range(5):
        f.rect(-0.62 + i * 0.36, 6.36, -0.36 + i * 0.36, 6.66 if i in (0, 4) else 6.56, ink)
    for a in (-0.12, 0.62):
        f.rect(a, 2.6, a + 0.48, 2.7, ink)
    for a in () if plain else (0.4, 1.38):
        f.rect(a, 0.86, a + 0.14, 1.02, ink)
    # the collar, and on it the plug: a tongue at the left, a socket at the right
    for pl, a in ((front(m, 0.42), 2.12), (back(m, -0.42), 2.12), (right(m, 2.12), 0.42), (left(m, -2.12), 0.42)):
        pl.rect(-a, 7.0, a, TOP, body if a > 1 else edge, 0)
    t = level(m, TOP)
    t.rect(-2.12, -0.42, 2.12, 0.42, edge, 0)
    t.block(-1.36, -0.12, -0.18, 0.12, 0.44, PLUG)
    s = level(m, TOP + 0.45)
    t.walls([(0.04, -0.36), (1.5, -0.36), (1.5, 0.36), (0.04, 0.36)], 0.0, 0.45, PLUG)
    s.sheet([(0.04, -0.36), (1.5, -0.36), (1.5, 0.36), (0.04, 0.36)], [(0.12, -0.2, 1.42, 0.2)], PLUG)
    s.well(0.12, -0.2, 1.42, 0.2, 0.44, HOLE)
    return front(m, T - 0.14)


if __name__ == '__main__':
    BLUE, DEEP = (41, 105, 181), (24, 69, 132)
    m = Model('vmu', 'media', shell=[BLUE, DEEP])
    unit(m, BLUE, DEEP, (16, 40, 82), (173, 182, 189), (206, 211, 222), (239, 239, 239), plain=True)
    x0, y0, x1, y1 = SCREEN
    z = T - 0.14
    m.image_polygon([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], ((x0, y0, z), (x1, y0, z), (x0, y1, z)), LCD)
    print(m.stats())
    print(m.save())
