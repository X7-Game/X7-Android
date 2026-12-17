# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PSP UMD (Universal Media Disc), standing upright, printed side to +Z.

Real size 6.4 x 6.4 x 0.42 cm. From photos (Wikimedia Commons, "Universal
Media Disc plastic shell" for the front, a scan of a UMD for the back):

  * a "D": the top a full semicircle, the bottom squarer with rounded
    corners; the lower part is a touch wider than the upper, with a small
    step either side and a notch in the right edge
  * white plastic. The front has a big round clear window, almost the full
    width, concentric with the semicircle; through it you see the disc's
    printed face (the picture area: a ring round the white hub label)
  * two small holes in the lower part, near the bottom edge
  * the back has a big round opening: the bare silver disc with its hub

Insertion: into the bay in the back of the PSP behind the door, printed side
facing out (toward the back of the console), so the model is turned 180
degrees about Y.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

# greys are picked so that RGB565 keeps them neutral
CASE = (247, 247, 247)       # white plastic
EDGE = (222, 222, 222)       # the sides and the window rim
SILVER = (214, 214, 214)     # the bare disc, seen from the back
DATA = (165, 165, 165)          # its data area, dark
HUB = (239, 239, 239)        # the clear hub, the white hub label
HOLE = (49, 49, 49)          # holes, the hub's centre
LABEL = (189, 189, 189)      # picture fallback

W2, H, T2 = 3.2, 6.4, 0.21   # half width (the lower part), height, half thickness
WU = 3.1                     # half width of the upper part (the semicircle's radius)
CY = H - WU                  # the semicircle's and the disc's centre
RW = 2.95                    # the round window / opening

m = Model('psp', 'media', shell=[CASE, EDGE])


def circle(cx, cy, r, n=12):
    return [(cx + r * math.cos(2 * math.pi * i / n), cy + r * math.sin(2 * math.pi * i / n)) for i in range(n)]


# ---- the D: rounded bottom corners, the lower part wider, a notch on the right, a semicircular top
R = 0.7
outline = []
for k in range(3):                              # bottom left corner
    a = math.radians(180 + 90 * k / 2)
    outline.append((-W2 + R + R * math.cos(a), R + R * math.sin(a)))
for k in range(3):                              # bottom right corner
    a = math.radians(270 + 90 * k / 2)
    outline.append((W2 - R + R * math.cos(a), R + R * math.sin(a)))
outline += [(W2, 1.9), (W2 - 0.14, 1.9), (W2 - 0.14, 2.35), (W2, 2.35), (WU, 2.55), (WU, CY)]
for k in range(1, 8):                           # the semicircle, right to left
    a = math.pi * k / 8
    outline.append((WU * math.cos(a), CY + WU * math.sin(a)))
outline += [(-WU, CY), (-WU, 2.55), (-W2, 2.35)]
m.extrude_xy(outline, -T2, T2, CASE, side=EDGE)

# ---- the front: the rim of the window, the disc's picture ring, the hub label, the two holes
m.polygon([(x, y, T2 + 0.012) for x, y in circle(0, CY, RW + 0.1, 16)], EDGE, normal=(0, 0, 1))
m.image_ring(0, CY, T2 + 0.03, 1.2, RW, segments=16, fallback=LABEL)
m.polygon([(x, y, T2 + 0.03) for x, y in circle(0, CY, 1.2, 10)], HUB, normal=(0, 0, 1))
for x, w in ((-2.15, 0.2), (2.2, 0.3)):
    m.polygon([(x - w, 0.55, T2 + 0.015), (x + w, 0.55, T2 + 0.015), (x + w, 0.85, T2 + 0.015),
               (x - w, 0.85, T2 + 0.015)], HOLE, normal=(0, 0, 1))

# ---- the back: the big opening onto the bare disc, its data area, hub and centre
zb = -T2 - 0.012
m.polygon([(x, y, zb) for x, y in circle(0, CY, RW + 0.1, 16)], EDGE, normal=(0, 0, -1))
m.polygon([(x, y, zb - 0.015) for x, y in circle(0, CY, RW, 16)], SILVER, normal=(0, 0, -1))
m.polygon([(x, y, zb - 0.03) for x, y in circle(0, CY, 1.3, 10)], DATA, normal=(0, 0, -1))
m.polygon([(x, y, zb - 0.045) for x, y in circle(0, CY, 1.0, 10)], HUB, normal=(0, 0, -1))
m.polygon([(x, y, zb - 0.06) for x, y in circle(0, CY, 0.16, 6)], HOLE, normal=(0, 0, -1))
for x, w in ((-2.15, 0.2), (2.2, 0.3)):
    m.polygon([(x - w, 0.55, zb), (x - w, 0.85, zb), (x + w, 0.85, zb), (x + w, 0.55, zb)], HOLE,
              normal=(0, 0, -1))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
