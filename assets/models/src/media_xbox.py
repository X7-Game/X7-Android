# SPDX-License-Identifier: GPL-3.0-or-later
"""Xbox game disc: a 12 cm single-sided DVD-ROM (the original Xbox's format), standing upright, label side to +Z.

Real size (the DVD standard): 12.0 cm across, 1.2 mm thick, 1.5 cm centre
hole. The model is 12.0 x 12.0 x 0.12 (+0.02 for the picture ring).

References: Wikimedia Commons DVD-ROM_for_Xbox.jpg (the read side; copy in
out/reference/xbox/disc_back.jpg); the label side follows the DVD standard
layout (no Commons photo of a bare Xbox label side was found).

What makes it read as an Xbox disc, ranked:
  1. the silhouette: a 12 cm disc, 1.2 mm thick, its hole 1.5 across
  2. the printed label (the game's picture) on the label side: a ring from
     4.6 to 11.8 cm across, lifted 0.02 off the face
  3. the read side: plain silver, with a dark ring round the hub (the Xbox
     discs' black ring) from the 3.2 cm clear hub out to about 4.8 across
  4. the clear clamping hub round the hole on the label side, a narrow
     silver band, and a thin rim outside the print

Layout: centre at (0, 6, 0); the lowest outer vertex touches y = 0. The disc
body runs z = -0.06 .. +0.06. It goes into the console label side UP, laid
on the tray, which then closes (assets/models/systems/xbox.json).
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

HUB = (206, 210, 226)         # clear clamping hub (label side)
RIM = (214, 218, 232)         # plastic rim outside the print
UNDER = (200, 204, 216)       # the read side: plain silver
HUBRING = (40, 44, 40)        # the dark ring round the hub on the read side
EDGE = (150, 156, 176)        # outer edge and hole wall
LABEL = (110, 170, 60)        # picture fallback: a green printed label

R = 6.0
R_HOLE = 0.75
R_HUB = 1.6
R_LAB0, R_LAB1 = 2.3, 5.9
R_SIL = 2.42
CY = R
ZB, ZF = -0.06, 0.06
LIFT = 0.02
N = 24
NH = 8

m = Model('xbox', 'media')


def pt(r, i, n, z):
    a = -math.pi / 2 + 2 * math.pi * i / n
    return (r * math.cos(a), CY + r * math.sin(a), z)


def ring(r0, n0, r1, n1, z, color, normal):
    """Flat annulus r0 (n0 segments) .. r1 (n1 = n0 or 2 * n0 segments)."""
    k = n1 // n0
    for i in range(n0):
        outer = [pt(r1, k * i + j, n1, z) for j in range(k + 1)]
        m.polygon([pt(r0, i, n0, z), pt(r0, i + 1, n0, z)] + outer[::-1], color, normal=normal)


def wall(r, n, color, outward):
    for i in range(n):
        a = -math.pi / 2 + 2 * math.pi * (i + 0.5) / n
        d = 1 if outward else -1
        m.polygon([pt(r, i, n, ZB), pt(r, i + 1, n, ZB), pt(r, i + 1, n, ZF), pt(r, i, n, ZF)],
                  color, normal=(d * math.cos(a), d * math.sin(a), 0))


# label side (+Z): clear hub, plastic rim; the picture lies on top
ring(R_HOLE, NH, R_SIL, NH, ZF, HUB, (0, 0, 1))
ring(R_SIL, NH, R, N, ZF, RIM, (0, 0, 1))
# read side (-Z): the clear hub, the dark ring round it, then silver
ring(R_HOLE, NH, R_HUB, NH, ZB, HUB, (0, 0, -1))
ring(R_HUB, NH, R_SIL, NH, ZB, HUBRING, (0, 0, -1))
ring(R_SIL, NH, R, N, ZB, UNDER, (0, 0, -1))
wall(R, N, EDGE, True)
wall(R_HOLE, NH, EDGE, False)

# the printed label = the game's picture, upright (u = left to right, v = up)
m.image_ring(0, CY, ZF + LIFT, R_LAB0, R_LAB1, segments=N, fallback=LABEL)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
