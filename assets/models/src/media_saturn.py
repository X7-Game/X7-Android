# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Saturn game disc: a bare 12 cm CD standing upright, label side to +Z.

Real size (Red Book CD): 12.0 cm across, 1.2 mm thick, 1.5 cm centre hole.
What makes it a Saturn disc is its read side: the copy-protection ring
pressed outside the data area, a visible duller band round the outer edge
(about the last 4.5 mm). Otherwise a silver CD: the clear hub round the
hole, the silver data area. Seen from the label side: the clear hub (it
reads dark, being see-through) and the printed label (the game's picture)
from 4.6 cm across out to the edge; the fallback is a dark print, like the
early full-colour Saturn labels. (Commons has no photo of a Saturn disc:
the ring is from descriptions of the format, so its colour is a guess.)

Layout: centre at (0, 6, 0); the lowest outer vertex touches y = 0. The
disc runs z = -0.06 .. +0.06 (1.2 mm). It goes into the console label side
UP (the lid opens, the disc drops onto the spindle, the lid closes); that
path is in assets/models/systems/saturn.json, made with the console.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model

LABEL = (72, 72, 80)          # picture fallback: a dark printed label
HUB = (104, 110, 122)         # clear polycarbonate hub (reads dark: see-through)
SILVER = (208, 212, 224)      # read side: silver data area
RING = (150, 146, 140)        # read side: the protection ring at the edge, duller
EDGE = (156, 166, 184)        # clear outer edge of the disc

R = 6.0                       # outer radius
R_HOLE = 0.75                 # 1.5 cm centre hole
R_HUB = 2.1                   # clear hub (read side)
R_LAB = 2.3                   # printed label starts here (label side)
R_RING = 5.55                 # protection ring: R_RING .. R
CY = R                        # centre height: lowest vertex on y = 0
ZB, ZF = -0.06, 0.06          # read side / label side (1.2 mm)

N = 24                        # outer segments (a vertex straight down)
NH = 12                       # inner segments

m = Model('saturn', 'media')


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
# read side (-Z): hub, silver data area, the protection ring
ring(R_HOLE, NH, R_HUB, NH, ZB, HUB, (0, 0, -1))
ring(R_HUB, NH, R_RING, N, ZB, SILVER, (0, 0, -1))
ring(R_RING, N, R, N, ZB, RING, (0, 0, -1))
# outer edge (the 1.2 mm hole wall is left out: too thin to see)
for i in range(N):
    a = -math.pi / 2 + 2 * math.pi * (i + 0.5) / N
    m.polygon([pt(R, i, N, ZB), pt(R, i + 1, N, ZB), pt(R, i + 1, N, ZF), pt(R, i, N, ZF)],
              EDGE, normal=(math.cos(a), math.sin(a), 0))

print(m.stats())
m.save()
