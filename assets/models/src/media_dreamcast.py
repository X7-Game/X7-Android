# SPDX-License-Identifier: GPL-3.0-or-later
"""Dreamcast GD-ROM game disc: a bare 12 cm disc standing upright, label
side to +Z.

Real size: 12.0 cm across, 1.2 mm thick, 1.5 cm centre hole (the CD's
size). What makes it a GD-ROM rather than a CD is its read side, as in the
Commons photos GD-ROM.jpg and Gdrom.jpg: round the clear hub, a narrow
low-density (CD) band in a warmer, duller silver, then a visible dark
ring (the gap that separates the two areas) and the high-density area,
bright silver out to the edge. Seen from the label side: the clear hub (it reads dark, being
see-through) and the printed label (the game's picture) from 4.6 cm across
out to the edge.

Layout: centre at (0, 6, 0); the lowest outer vertex touches y = 0. The
disc runs z = -0.06 .. +0.06 (1.2 mm). It goes into the console label side
UP (the round lid opens, the disc drops onto the spindle, the lid closes);
that path is in assets/models/systems/dreamcast.json, made with the console.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model

LABEL = (200, 202, 210)       # picture fallback: a plain silver-grey printed label
HUB = (104, 110, 122)         # clear polycarbonate hub (reads dark: see-through)
LOW = (186, 180, 160)         # read side: the low-density (CD) band, a warmer, duller silver
RING = (78, 80, 92)           # read side: the dark ring between the two areas
HIGH = (216, 220, 230)        # read side: the high-density area, bright silver
EDGE = (156, 166, 184)        # clear outer edge of the disc

R = 6.0                       # outer radius
R_HOLE = 0.75                 # 1.5 cm centre hole
R_HUB = 2.1                   # clear hub (read side)
R_LAB = 2.3                   # printed label starts here (label side)
R_RING0, R_RING1 = 3.3, 3.6   # the dark ring on the read side
CY = R                        # centre height: lowest vertex on y = 0
ZB, ZF = -0.06, 0.06          # read side / label side (1.2 mm)

N = 24                        # outer segments (a vertex straight down)
NH = 12                       # inner segments

m = Model('dreamcast', 'media')


def pt(r, i, n, z):
    a = -math.pi / 2 + 2 * math.pi * i / n
    return (r * math.cos(a), CY + r * math.sin(a), z)


def ring(r0, n0, r1, n1, z, color, normal):
    """Flat annulus r0 (n0 segments) .. r1 (n1 = n0 or 2 * n0 segments)."""
    k = n1 // n0
    for i in range(n0):
        outer = [pt(r1, k * i + j, n1, z) for j in range(k + 1)]
        m.polygon([pt(r0, i, n0, z), pt(r0, i + 1, n0, z)] + outer[::-1], color, normal=normal)


# label side (+Z): the clear hub, then the picture out to the edge (its
# inner edge has the picture ring's 24 vertices, so the two meet exactly)
ring(R_HOLE, NH, R_LAB, N, ZF, HUB, (0, 0, 1))
m.image_ring(0, CY, ZF, R_LAB, R, segments=N, fallback=LABEL)
# read side (-Z): hub, the low-density band, the dark ring, the high-density area
ring(R_HOLE, NH, R_HUB, NH, ZB, HUB, (0, 0, -1))
ring(R_HUB, NH, R_RING0, NH, ZB, LOW, (0, 0, -1))
ring(R_RING0, NH, R_RING1, NH, ZB, RING, (0, 0, -1))
ring(R_RING1, NH, R, N, ZB, HIGH, (0, 0, -1))
# outer edge (the 1.2 mm hole wall is left out: too thin to see)
for i in range(N):
    a = -math.pi / 2 + 2 * math.pi * (i + 0.5) / N
    m.polygon([pt(R, i, N, ZB), pt(R, i + 1, N, ZB), pt(R, i + 1, N, ZF), pt(R, i, N, ZF)],
              EDGE, normal=(math.cos(a), math.sin(a), 0))

print(m.stats())
m.save()
