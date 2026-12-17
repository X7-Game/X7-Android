# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo Wii Optical Disc (the RVL-xxxx-USA game discs, 12 cm), upright, label to +Z.

Real size (DVD): 12.0 cm across, 1.2 mm thick, 1.5 cm centre hole. Laid out
after the Commons photos Wii game disc.jpg, Disco Wii (dietro).JPG and
Nintendo GameCube Game Disc and Wii Optical Disc.jpg. A silver disc: the
read side (-Z) is a mirror silver with a blue-violet tinge and a dark ring
round the hole, the printed side (+Z) is the game's label, mostly white.
Seen from the label side: the clear clamping hub round the hole (out to
about 4.8 cm across), the printed label (the game's picture) from 4.6 cm to
11.8 cm across, and a thin rim.

Layout: centre at (0, 6, 0); the lowest outer vertex touches y = 0. The disc
body runs z = -0.06 .. +0.06 (1.2 mm); the picture is a ring lifted 0.02 cm
off the label side (z = +0.08), so the model spans 12.0 x 12.0 x 0.14 cm. It
slides edge first into the slot of the Wii lying flat, label side up (it
is turned flat on the way in); that path is in
assets/models/systems/wii.json.

Recognition list, ranked (cm, from the centre):
  1. A 12.0 cm disc, 0.12 thick: the size of a DVD.
  2. The printed label, mostly white, from 4.6 to 11.8 across. Flush.
  3. The clear hub round the 1.5 cm hole, out to 4.8 across, and a thin rim.
  4. The mirror-silver read side with a blue-violet tinge and a dark ring
     round the hole.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

HUB = (206, 210, 226)         # clear clamping hub (label side)
RIM = (214, 218, 232)         # plastic rim outside the print
UNDER = (172, 186, 236)       # the read side: silver with a blue tinge
EDGE = (150, 158, 196)        # outer edge and hole wall

LABEL = (236, 236, 240)       # picture fallback: a plain white printed label (most Wii discs)
RING = (92, 92, 102)          # the dark ring round the hole on the read side
R_RING = 2.2                  # its outer edge

R = 6.0                       # outer radius
R_HOLE = 0.75                 # 1.5 cm centre hole
R_LAB0, R_LAB1 = 2.3, 5.9     # printed label ring (the picture)
R_SIL = 2.42                  # the hub runs on under the print
CY = R                        # centre height: lowest vertex on y = 0
ZB, ZF = -0.06, 0.06          # read side / label side (1.2 mm)
LIFT = 0.02                   # picture above the label side

N = 24                        # outer segments (a vertex straight down)
NH = 12                       # hub and hole segments

m = Model('wii', 'media')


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
# read side (-Z): the dark ring round the hole, blue-tinged silver outside it
ring(R_HOLE, NH, R_RING, NH, ZB, RING, (0, 0, -1))
ring(R_RING, NH, R, N, ZB, UNDER, (0, 0, -1))
# outer edge and the centre hole's wall
wall(R, N, EDGE, True)
wall(R_HOLE, NH, EDGE, False)

# the printed label = the game's picture, upright (u = left to right, v = up)
m.image_ring(0, CY, ZF + LIFT, R_LAB0, R_LAB1, segments=N, fallback=LABEL)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
