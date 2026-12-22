# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo Wii (RVL-001, 2006), white, low-poly, standing in its grey cradle:
the console 4.4 x 15.7 x 21.5 cm (Nintendo's own figures), 22 cm high with
the cradle.

From Commons "Wii-console.jpg" (measured; the tilt from the way its upper
edge falls away), "Wii-Console.png" and "Wii with blue light.JPG". What
makes it a Wii:
  * the slim white tower, tipped back 9 degrees so that it sinks into its
    level grey cradle toward the back; the clear round foot under it
  * the long black disc slot down the right of the front, in a shallow
    channel; a blue light runs round it once a disc is in
  * the power and reset buttons at the top left with the long flap over the
    SD card slot under them, the eject button at the bottom
  * the two flaps of the GameCube sockets and the vents on top

The disc goes into the slot on edge, printed side to the right, as it does
when the Wii stands; then the slot lights up.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import Plane, loft, save_system  # noqa: E402

WHITE = (239, 239, 239)
SHADE = (181, 182, 181)       # seams, the back
SLOT = (24, 24, 28)
GREY = (165, 166, 165)        # the cradle
GREY2 = (107, 109, 107)       # inside it
CLEAR = (189, 198, 206)       # its round foot
BLUE = glow((74, 173, 255))   # the slot's light
GREEN = (90, 214, 90)

m = Model('wii', 'console')
TILT = math.radians(9)                                   # how far the cradle tips it back
W, H, L = 2.2, 15.7, 21.5                                # half width, height, length
U, V = (0, math.cos(TILT), -math.sin(TILT)), (0, math.sin(TILT), math.cos(TILT))         # up and forward on the tipped console
O = (0.0, 0.65, -9.6)                                    # its lower back edge
at = lambda x, u, v: (x, O[1] + U[1] * u + V[1] * v, O[2] + U[2] * u + V[2] * v)         # noqa: E731
E = 0.32                                                 # the rounded edges
ring = lambda e, v: [at(x, u, v) for x, u in ((-W + e, 0), (W - e, 0), (W, e), (W, H - e), (W - e, H), (-W + e, H), (-W, H - e), (-W, e))]   # noqa: E731
F = Plane(m, at(0, 0, L), (1, 0, 0), U)                  # the front
K = 0.24
FACE = [(-W + E, K), (W - E, K), (W - K, E), (W - K, H - E), (W - E, H - K), (-W + E, H - K), (-W + K, H - E), (-W + K, E)]
SX, S0, S1, SW = 1.02, 1.35, 14.25, 0.26                 # the slot: x, bottom, top, half width


def pill(w, y0, y1):
    """an upright slot's outline with rounded ends"""
    c = w * 0.65
    return [(SX - w + c, y0), (SX + w - c, y0), (SX + w, y0 + c), (SX + w, y1 - c), (SX + w - c, y1), (SX - w + c, y1), (SX - w, y1 - c), (SX - w, y0 + c)]


outer, inner = pill(SW + 0.24, S0 - 0.24, S1 + 0.24), pill(SW, S0, S1)
F.sheet(FACE, [outer], WHITE)
loft(m, [F.at(a, b, -0.14) for a, b in inner], [F.at(a, b) for a, b in outer], WHITE, inward=True)      # the channel's sloping sides
F.walls(inner, -13.0, -0.14, SLOT, inward=True)
F.poly(inner, SLOT, -13.0)
with m.part('light'):                                    # under the channel's sides until a disc is in
    loft(m, [F.at(a, b, -0.34) for a, b in inner], [F.at(a, b, -0.2) for a, b in outer], BLUE, inward=True)
loft(m, [F.at(a, b) for a, b in FACE], ring(E, L - 0.3), WHITE)
loft(m, ring(E, L - 0.3), ring(E, 0.0), WHITE, skip=(0,))
m.polygon(ring(E, 0.0), SHADE, normal=(0, 0, -1))
for b0, b1 in ((13.65, 14.35), (12.2, 12.9), (1.5, 2.2)):            # power, reset, eject
    F.rect(-1.96, b0 - 0.1, -0.78, b1 + 0.1, SHADE, 0.015)
    F.block(-1.96, b0, -0.88, b1, 0.12, WHITE, inset=0.04)
F.rect(-1.86, 13.93, -1.72, 14.07, GREEN, 0.14)
F.rect(-1.92, 4.7, -0.72, 11.1, SHADE)                   # the SD card flap
F.rect(-1.83, 4.79, -0.81, 11.01, WHITE, 0.035)
F.rect(-0.8, 0.5, -0.2, 0.95, SHADE)                     # the mark
F.rect(0.0, 0.5, 0.2, 0.95, SHADE)
F.rect(0.36, 0.5, 0.56, 0.95, SHADE)
T = Plane(m, at(0, H, 0), (1, 0, 0), tuple(-c for c in V))           # the top: the flaps of the GameCube sockets, the vents
for v0, v1 in ((4.2, 11.6), (12.0, 18.4)):
    T.rect(-1.5, -v1, 1.5, -v0, SHADE)
    T.rect(-1.4, -v1 + 0.1, 1.4, -v0 - 0.1, WHITE, 0.035)
for i in range(5):
    T.rect(-1.4, -3.3 + i * 0.6, 1.4, -3.05 + i * 0.6, SHADE)
for s in (1, -1):                                        # the sides: the line where the shell joins the front and the top
    q = Plane(m, at(s * W, 0, 0), tuple(-s * c for c in V), U)
    a0, a1 = sorted((-s * (L - 1.5), -s * (L - 1.62)))
    q.rect(a0, E, a1, H - 0.5, SHADE)
    a0, a1 = sorted((-s * (L - 1.5), -s * 0.4))
    q.rect(a0, H - 0.62, a1, H - 0.5, SHADE)

# ---------------------------------------------------------------- the cradle: a level box, open at the top
CW, CF, CB, C0, C1 = 3.0, 12.15, -10.3, 0.35, 4.15
c = 0.45
plan = [(-CW + c, -CF), (CW - c, -CF), (CW, -CF + c), (CW, -CB), (-CW, -CB), (-CW, -CF + c)]                   # (x, -z)
g = Plane(m, (0, 0, 0), (1, 0, 0), (0, 0, -1))
g.walls(plan, C0, C1, GREY)
front_at = at(0, 0, L)[2] + 0.02
g.sheet(plan, [(-W - 0.12, -front_at - 0.1, W + 0.12, -CB - 0.25)], GREY, C1)
g.poly([(-W - 0.12, -front_at - 0.1), (W + 0.12, -front_at - 0.1), (W + 0.12, -CB - 0.25), (-W - 0.12, -CB - 0.25)], GREY2, C1 - 0.5)
g.walls([(-W - 0.12, -front_at - 0.1), (W + 0.12, -front_at - 0.1), (W + 0.12, -CB - 0.25), (-W - 0.12, -CB - 0.25)], C1 - 0.5, C1, GREY2, inward=True)
g.raise_([(5.6 * math.cos(math.pi * i / 8), -0.6 + 5.6 * math.sin(math.pi * i / 8)) for i in range(16)], 0.33, CLEAR, inset=0.25)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    # the disc on edge, its printed side to the right; a round disc looks the same however it is
    # rolled, so it needs no tilt of its own: only its middle follows the slot
    mid = (S0 + S1) / 2
    path = [((at(SX, mid, v)[0], at(SX, mid, v)[1] - 6.0, at(SX, mid, v)[2]), (0, 90, 0)) for v in (L + 14.0, L - 6.25)]
    print(save_system('wii', [35, 20], path, parts={'light': {'slide': [round(c * 0.22, 4) for c in F.n]}},
                      steps=[{'time': 1.0, 'media': [0, 1]}, {'time': 0.25, 'open': ['light']}]))
