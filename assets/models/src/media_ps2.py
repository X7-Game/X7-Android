# SPDX-License-Identifier: GPL-3.0-or-later
"""PlayStation 2 game disc: a bare 12 cm DVD standing upright, label side to +Z.

Real size (DVD): 12.0 cm across, 1.2 mm thick, 1.5 cm centre hole. A silver
disc: the read side (-Z) is a mirror silver with a blue-violet tinge, the
printed side (+Z) is the game's label. Seen from the label side: the clear
clamping hub around the hole (out to ~3.8 cm across), a narrow silver band,
the printed label (the game's picture) from 4.6 cm to 11.8 cm across, and a
thin rim.

Layout: centre at (0, 6, 0); the lowest outer vertex touches y = 0. The disc
body runs z = -0.06 .. +0.06 (1.2 mm); the picture is a ring lifted 0.02 cm
off the label side (z = +0.08), so the model spans 12.0 x 12.0 x 0.14 cm. It
goes into the console label side UP (the lid opens, the disc drops onto the
spindle, the lid closes); that path is in assets/models/systems/ps2.json.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

HUB = (206, 210, 226)         # clear clamping hub (label side)
SILVER = (232, 234, 242)      # metal band between the hub and the print
RIM = (214, 218, 232)         # plastic rim outside the print
UNDER = (172, 186, 236)       # the read side: silver with a blue tinge
EDGE = (150, 158, 196)        # outer edge and hole wall

LABEL = (190, 192, 204)       # picture fallback: a plain light-grey printed label

R = 6.0                       # outer radius
R_HOLE = 0.75                 # 1.5 cm centre hole
R_HUB = 1.9                   # clamping hub
R_LAB0, R_LAB1 = 2.3, 5.9     # printed label ring (the picture)
R_SIL = 2.42                  # silver band runs on under the print
CY = R                        # centre height: lowest vertex on y = 0
ZB, ZF = -0.06, 0.06          # read side / label side (1.2 mm)
LIFT = 0.02                   # picture above the label side

N = 24                        # outer segments (a vertex straight down)
NH = 12                       # hub and hole segments

m = Model('ps2', 'media')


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


# label side (+Z): clear hub, silver band, plastic rim; the picture lies on top
ring(R_HOLE, NH, R_HUB, NH, ZF, HUB, (0, 0, 1))
ring(R_HUB, NH, R_SIL, NH, ZF, SILVER, (0, 0, 1))
ring(R_SIL, NH, R, N, ZF, RIM, (0, 0, 1))
# read side (-Z): blue-tinged silver all over
ring(R_HOLE, NH, R, N, ZB, UNDER, (0, 0, -1))
# outer edge and the centre hole's wall
wall(R, N, EDGE, True)
wall(R_HOLE, NH, EDGE, False)

# the printed label = the game's picture, upright (u = left to right, v = up)
m.image_ring(0, CY, ZF + LIFT, R_LAB0, R_LAB1, segments=N, fallback=LABEL)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
