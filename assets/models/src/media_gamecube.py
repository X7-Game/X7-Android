# SPDX-License-Identifier: GPL-3.0-or-later
"""The disc systems' discs, standing upright on their edge, printed side to
+Z: the GameCube's 8 cm one, and the 12 cm ones of the Wii, Dreamcast,
Saturn, PlayStation 2, PlayStation 3 and Xbox.

What tells them apart is the size, the clear hub and the data side: the
GameCube's and the Wii's hub is wide and clear, the Dreamcast's GD-ROM has
its two rings on the data side, a PlayStation 2 game (a DVD, like the Wii's
and the Xbox's) has a silver data side, the Saturn's CD a silver one with a
faint cast, and a PlayStation 3 game, a Blu-ray disc, a dark blue one. The
printed ring is the game's picture.

This writes media/gamecube, wii, dreamcast, saturn, ps2, ps3, 3do,
amigacd32, cdimono1, neogeocd and xbox.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

RIM = (206, 210, 219)         # the bare rim
EDGE = (156, 162, 173)
HUB = (140, 150, 165)         # the clear hub
DEEP = (57, 60, 74)           # the hole's wall, the ring where discs stack
LABEL = (41, 45, 57)          # plain print (picture fallback)


def disc(name, r, hub, inner, outer, data, bands=()):
    """r: radius; hub: the clear part's; inner, outer: the print's; data: the
    data side's colour; bands: (r0, r1, colour) rings on it"""
    m = Model(name, 'media')
    T, RH, N = 0.06, 0.75, 20
    ring = lambda rad, z, n=N: [(rad * math.cos(2 * math.pi * i / n), r + rad * math.sin(2 * math.pi * i / n), z) for i in range(n)]   # noqa: E731

    def annulus(r0, r1, z, col, front_, n=N):
        a, b = ring(r0, z, n), ring(r1, z, n)
        for i in range(n):
            j = (i + 1) % n
            m.polygon([a[i], b[i], b[j], a[j]], col, normal=(0, 0, 1 if front_ else -1))

    annulus(RH, hub, T, HUB, True, 10)
    annulus(hub, r, T, RIM, True)
    m.image_ring(0, r, T + 0.02, inner, outer, segments=N, fallback=LABEL)
    annulus(RH, hub, -T, HUB, False, 10)
    annulus(hub, r, -T, data, False)
    for r0, r1, c in bands:
        annulus(r0, r1, -T - 0.01, c, False, 10)
    a, b = ring(r, T), ring(r, -T)
    c, d = ring(RH, T, 10), ring(RH, -T, 10)
    for i in range(N):
        j = (i + 1) % N
        m.polygon([a[i], a[j], b[j], b[i]], EDGE, normal=(a[i][0] + a[j][0], a[i][1] + a[j][1] - 2 * r, 0))
    for i in range(10):
        j = (i + 1) % 10
        m.polygon([c[i], c[j], d[j], d[i]], DEEP, normal=(-c[i][0] - c[j][0], 2 * r - c[i][1] - c[j][1], 0))
    return m


DISCS = (('gamecube', 4.0, 1.65, 1.75, 3.88, (165, 158, 189), ()),
         ('wii', 6.0, 1.95, 2.1, 5.85, (189, 194, 206), ()),
         ('dreamcast', 6.0, 1.95, 2.1, 5.85, (198, 186, 165), ((3.0, 3.25, (132, 121, 107)),)),
         ('saturn', 6.0, 1.95, 2.1, 5.85, (206, 206, 214), ((5.4, 5.55, (140, 142, 150)),)),
         ('ps2', 6.0, 1.95, 2.1, 5.85, (181, 186, 206), ()),
         ('ps3', 6.0, 1.95, 2.1, 5.85, (99, 113, 173), ()),
         ('3do', 6.0, 1.95, 2.1, 5.85, (206, 206, 214), ()),
         ('amigacd32', 6.0, 1.95, 2.1, 5.85, (206, 206, 214), ()),
         ('cdimono1', 6.0, 1.95, 2.1, 5.85, (206, 206, 214), ()),
         ('neogeocd', 6.0, 1.95, 2.1, 5.85, (206, 206, 214), ()),
         ('xbox', 6.0, 1.95, 2.1, 5.85, (189, 198, 189), ()))

if __name__ == '__main__':
    for d in DISCS:
        m = disc(*d)
        print(m.stats())
        print(m.save())
