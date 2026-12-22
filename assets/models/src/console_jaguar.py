# SPDX-License-Identifier: GPL-3.0-or-later
"""Atari Jaguar (model J8001), low-poly: 24.1 x 5.9 x 25.0 cm.

Measured on five Commons photos at once: "Atari-Jaguar-Bare-HL.jpg",
"-Bare-LL.jpg" (front right, high and low), "-Bare-LR.jpg" (front left),
"Atari-Jaguar-Back.jpg" (from behind) and "Atari_jaguar4.jpg" (from above):
five cameras fitted together to 99 marks, 3.4 pixels off in 960. What makes
it a Jaguar:
  * the middle is a CHANNEL: a level floor 12.8 cm wide between two raised
    wings, open at the back, its front a half circle. The wings stand 1 cm
    above it at the back and come down to it at the front
  * a round bowl, 11 cm across, sunk into the channel's floor
  * the cartridge's pocket behind the bowl, 11 cm wide, its back wall bowed
  * the wings fall away to the sides and to the front, and end at the back
    in stacks of ribs; the two outer ribs run on along the sides as rails
  * the front bezel: a lens let into the front edge, hanging 1.4 cm over the
    two controller ports, with the big oval power button on its back edge

No moving parts: the cartridge drops into the pocket, label to the front.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, level, loft, ngon, save_system, skin  # noqa: E402

SHELL = (74, 73, 74)          # the charcoal shell, lifted so that it shades
WALL = (74, 73, 74)           # the channel's walls
BOWL = [(58, 57, 58), (66, 65, 66), (74, 73, 74), (82, 81, 82)]             # the bowl's floor, from its shaded side to its lit one
BEZEL = (58, 57, 58)          # the bezel: darker, glossier
RAIL = (49, 49, 49)           # the rails
GAP = (24, 24, 24)            # between the ribs, under the shell
SEAM = (16, 16, 16)           # seams, sockets
POCKET = (49, 48, 49)         # inside the pocket
BUTTON = (206, 45, 41)        # the power button
METAL = (140, 141, 140)       # the sockets' rims

m = Model('jaguar', 'console')
FL, W, Z0, ZB = 4.85, 6.4, 0.5, -12.6                    # the channel's floor, half its width, where it turns round, the back


def tri(a, b, c, color, up=(0, 1, 0)):
    """a triangle that faces the way up points"""
    e, f = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
    n = (e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0])
    m.tri(*((a, b, c) if sum(p * q for p, q in zip(n, up)) > 0 else (a, c, b)), color)


def quad(a, b, c, d, color, up):
    tri(a, b, c, color, up)
    tri(a, c, d, color, up)


def strip(p, q, color, up):
    """a band between two rows of points; up(i): the way its i-th piece faces"""
    for i in range(len(p) - 1):
        quad(p[i], p[i + 1], q[i + 1], q[i], color, up(i) if callable(up) else up)


# ---------------------------------------------------------------- the channel's floor, the bowl, the pocket
N = 12
arc = [(W * math.cos(math.pi * i / N), Z0 + W * math.sin(math.pi * i / N)) for i in range(N + 1)]
pocket = [(-5.5, -6.35), (5.5, -6.35), (5.5, -9.4), (3.6, -9.9), (1.2, -10.1), (-1.2, -10.1), (-3.6, -9.9), (-5.5, -9.4)]
DZ, SEG = 0.3, 18
ring = lambda r, y: [(r * math.cos(2 * math.pi * i / SEG), y, DZ - r * math.sin(2 * math.pi * i / SEG)) for i in range(SEG)]           # noqa: E731
f = level(m, FL)
f.sheet([(x, -z) for x, z in [(W, ZB)] + arc + [(-W, ZB)]], [[(x, -z) for x, y, z in ring(5.5, 0)], [(x, -z) for x, z in pocket]], SHELL)
rim, foot = ring(5.5, FL), ring(4.95, FL - 0.42)                          # a crisp lip, then a shallow bowl
for i in range(SEG):
    j = (i + 1) % SEG
    quad(rim[i], rim[j], foot[j], foot[i], SHELL, (0, 1, 0))
# its floor, in bands across the light: a 16-bit grey has too few steps to shade so flat a hollow by itself
LX, LZ = 0.63, -0.77                                     # away from the light
for k, (lo, hi) in enumerate(((-9, -2.3), (-2.3, 0.2), (0.2, 2.7), (2.7, 9))):
    band = [(x, z - DZ) for x, y, z in foot]
    for d, sign in ((lo, 1), (hi, -1)):                  # cut the outline to the band
        out = []
        for (xa, za), (xb, zb) in zip(band, band[1:] + band[:1]):
            ea, eb = sign * (xa * LX + za * LZ - d), sign * (xb * LX + zb * LZ - d)
            if ea >= 0:
                out.append((xa, za))
            if ea * eb < 0:
                t = ea / (ea - eb)
                out.append((xa + t * (xb - xa), za + t * (zb - za)))
        band = out
    m.polygon([(x, FL - 0.42, z + DZ) for x, z in band], BOWL[k], normal=(0, 1, 0))
PY = 2.1                                                 # the pocket's floor
for (xa, za), (xb, zb) in zip(pocket, pocket[1:] + pocket[:1]):
    quad((xa, PY, za), (xb, PY, zb), (xb, FL, zb), (xa, FL, za), POCKET, (-(xa + xb), 0, -8.0 - (za + zb) / 2 if abs(xa + xb) < 10 else 0))
f = level(m, PY)
f.poly([(x, -z) for x, z in pocket], GAP)
f.rect(-4.43, 7.95, 4.43, 8.85, SEAM)
f.rect(-4.1, 8.2, 4.1, 8.6, METAL, 0.04)

# ---------------------------------------------------------------- the wings: from the channel's rim out to the shell's edge
rimy = lambda a: 4.95 + 0.5 * (1 - math.sin(a)) ** 0.8                          # noqa: E731  its height round the half circle
half = [(x, rimy(math.pi * i / N), z) for i, (x, z) in enumerate(arc[:N // 2 + 1])]
O = [(11.35, 3.15, 4.4), (11.35, 3.12, 6.8), (11.0, 3.0, 8.7), (9.9, 3.0, 10.15), (8.4, 2.9, 10.85), (6.98, 2.82, 11.42)]             # the edge
E = [(6.98, 2.82, 11.42), (6.75, 3.45, 10.8), (6.4, 3.92, 10.0), (5.6, 4.22, 9.35), (4.2, 4.47, 8.78), (0, 4.74, 8.3)]                # round the bezel
RY = lambda x: 5.95 - 0.114 * (x - 6.2) - 0.064 * (x - 6.2) ** 2     # noqa: E731  the wings' height at the back: the ribs' tops
RD = 0.5                                                 # how deep the grooves between the ribs are
ZR = lambda x: -11.53 + 0.473 * (x - W)                  # noqa: E731  their back ends
ZW = lambda x: -7.3 + 0.487 * (x - W)                    # noqa: E731  ... their front ends, at the wing
for s in (-1, 1):
    M = lambda p: (s * p[0], p[1], p[2])                 # noqa: E731
    T = lambda a, b, c: tri(M(a), M(b), M(c), SHELL)     # noqa: E731
    h = half
    r0, r1 = (W, 5.9, ZW(W)), (W, 5.87, -4.0)
    crest = [(9.0, RY(9.0), ZW(9.0)), (9.0, 4.98, -1.0), (8.9, 4.72, 3.0), (8.35, 4.5, 6.0), (7.0, 4.42, 8.0)]             # half way down: the wing bulges
    q0, q1, q2 = (11.0, RY(11.0), ZW(11.0)), (11.0, 3.7, -1.0), (11.0, 3.38, 4.4)
    skin(m, [M(p) for p in [r0, r1] + h], [M(p) for p in crest + E[3:]], SHELL)
    skin(m, [M(p) for p in crest + [E[3]]], [M(p) for p in [q0, q1, q2] + O[1:4] + [E[2], E[3]]], SHELL)
    T(q2, O[0], O[1])
    T(E[2], O[3], O[4]); T(E[2], O[4], E[1]); T(E[1], O[4], O[5])              # the lip beside the bezel     # noqa: E702
    # the channel's wall
    wall = [(W, RY(W), ZR(W)), r0, r1] + h
    strip([M(p) for p in wall], [M((p[0], FL, p[2])) for p in wall], WALL, lambda i: (-s * (wall[i][0] + wall[i + 1][0]), 0, -max(0, wall[i][2] - Z0)))

    # ------------------------------------------------------------ the ribs and the rails
    for xa, xb, ya, yb in ((W, 9.2, 4.85, 3.6), (9.2, 11.52, 3.6, 2.5)):       # their bed, and what closes them behind
        quad(*[M(p) for p in ((xa, RY(xa) - RD, ZR(xa)), (xb, RY(xb) - RD, ZR(xb)), (xb, RY(xb) - RD, ZW(xb)), (xa, RY(xa) - RD, ZW(xa) + 0.1))], GAP, (0, 1, 0))
        quad(*[M(p) for p in ((xa, RY(xa), ZR(xa)), (xb, RY(xb), ZR(xb)), (xb, yb, ZR(xb)), (xa, ya, ZR(xa)))], GAP, (0, 0, -1))
    for i in range(10):
        x = 6.52 + i * 0.468
        a, b = x - 0.12, x + 0.12
        t = [(a, RY(a), ZR(a)), (b, RY(a), ZR(b)), (b, RY(a), ZW(b) + 0.06), (a, RY(a), ZW(a) + 0.06)]
        quad(*[M(p) for p in t], SHELL, (0, 1, 0))
        near, far = (t[2], t[1]) if s > 0 else (t[3], t[0])                    # the side that is seen
        quad(*[M(p) for p in (far, near, (near[0], RY(near[0]) - RD, near[2]), (far[0], RY(far[0]) - RD, far[2]))], RAIL, (1, 0, 0))
    strip([M(p) for p in (q0, q1, q2)], [M((11.52, 3.5 - 0.0536 * (p[2] + 8.85), p[2])) for p in (q0, q1, q2)], GAP, (0, 1, 0))                         # the groove beside the rails
    quad(M((11.08, 3.9, ZR(11.1))), M((11.35, 3.8, ZR(11.3))), M((11.35, 3.13, 4.4)), M((11.08, 3.27, 4.4)), SHELL, (0, 1, 0))         # the inner rail
    top = [(11.52, 3.5, -8.85), (12.05, 3.4, -8.85), (12.05, 2.72, 4.2), (11.52, 2.8, 4.2)]
    quad(*[M(p) for p in top], SHELL, (0, 1, 0))                               # the outer rail
    quad(*[M(p) for p in (top[1], top[2], (12.05, 0.9, 4.2), (12.05, 0.9, -8.85))], RAIL, (s, 0, 0))
    quad(*[M(p) for p in (top[2], top[3], (11.52, 0.9, 4.2), (12.05, 0.9, 4.2))], RAIL, (0, 0, 1))
    quad(*[M(p) for p in ((11.35, 0.95, 4.4), (11.52, 0.95, 4.2), (11.52, 2.8, 4.2), (11.35, 3.14, 4.4))], GAP, (0, 0, 1))
    # the back corner's deck, the side below
    deck = [(W, 4.85, ZB), (10.63, 2.85, -12.4), (10.63, 2.95, ZR(10.63)), (W, 4.85, ZR(W))]
    quad(*[M(p) for p in deck], SHELL, (0, 1, 0))
    quad(*[M(p) for p in (deck[1], deck[2], (10.63, 0.95, ZR(10.63)), (10.63, 0.95, -12.3))], RAIL, (s, 0, 0))
    quad(*[M(p) for p in ((10.2, 1.3, -11.5), (10.2, 1.3, 6.0), (10.2, 0, 6.0), (10.2, 0, -11.5))], GAP, (s, 0, 0))

    # ------------------------------------------------------------ the front's wall with its seam, the undercut
    way = lambda i: (s * (O[i][2] - O[i + 1][2]) * -1, 0, O[i][0] - O[i + 1][0])                 # noqa: E731
    strip([M(p) for p in O], [M((p[0], 0.95, p[2])) for p in O], SHELL, way)
    for i in range(5):
        n = way(i)
        l = math.hypot(n[0], n[2])
        d = [(s * O[k][0] + n[0] / l * 0.02, O[k][2] + n[2] / l * 0.02) for k in (i, i + 1)]
        quad((d[0][0], 2.2, d[0][1]), (d[1][0], 2.2, d[1][1]), (d[1][0], 2.1, d[1][1]), (d[0][0], 2.1, d[0][1]), SEAM, n)
    low = [(10.45, 0, 4.4), (10.45, 0, 6.6), (10.15, 0, 8.1), (9.3, 0, 9.3), (8.0, 0, 9.95), (6.98, 0, 10.4)]
    strip([M((p[0], 0.95, p[2])) for p in O], [M(p) for p in low], RAIL, lambda i: (way(i)[0], 0, way(i)[2]))
    quad(M(E[0]), M(E[1]), M((6.98, 0.6, 10.8)), M((6.98, 0.95, 11.42)), SEAM, (-s, 0, 0))                           # the notch beside the bezel

# ---------------------------------------------------------------- the bezel, the gap round it, the button
by = lambda z: 4.66 - 0.33 * (z - 8.4)                   # noqa: E731  its middle
bend = lambda x, z: by(z) - 0.2 * (0.95 * (x - 4.13) - 0.312 * (z - 8.92))      # noqa: E731  its ends, bent down
ends = [(4.13, 8.92), (5.05, 11.72), (6.6, 11.15), (6.6, 10.8), (6.25, 10.07), (5.5, 9.48)]
mid = [(-5.05, 11.72), (-2.6, 12.22), (0, 12.42), (2.6, 12.22), (5.05, 11.72), (4.13, 8.92), (0, 8.45), (-4.13, 8.92)]
m.polygon([(x, by(z), z) for x, z in mid], BEZEL, normal=(0, 1, 0.33))
for s in (-1, 1):
    m.polygon([(s * x, bend(x, z), z) for x, z in ends], BEZEL, normal=(s * 0.2, 1, 0.3))
    b = [(6.6, bend(6.6, 11.15), 11.15), (6.6, bend(6.6, 10.8), 10.8), (6.25, bend(6.25, 10.07), 10.07), (5.5, bend(5.5, 9.48), 9.48), (4.13, by(8.92), 8.92), (0, by(8.45), 8.45)]
    strip([(s * x, y, z) for x, y, z in b[1:]], [(s * x, y, z) for x, y, z in E[1:]], SEAM, (0, 1, 0))
    quad(*[(s * x, y, z) for x, y, z in (b[0], b[1], (6.6, 2.5, 10.8), (6.6, 2.5, 11.15))], SEAM, (s, 0, 0))
    quad(*[(s * x, y, z) for x, y, z in (b[1], E[1], (6.98, 2.5, 10.8), (6.6, 2.5, 10.8))], SEAM, (0, 0, 1))
edge = [(-6.6, 11.15), (-5.05, 11.72), (-2.6, 12.22), (0, 12.42), (2.6, 12.22), (5.05, 11.72), (6.6, 11.15)]
strip([(x, by(z) if abs(x) < 6 else bend(6.6, z), z) for x, z in edge], [(x, 2.84 - 0.0065 * x * x, z) for x, z in edge], BEZEL,
      lambda i: (edge[i][1] - edge[i + 1][1], 0, edge[i + 1][0] - edge[i][0]))
g = Plane(m, (0, by(8.45) + 0.02, 8.45), (1, 0, 0), (0, 0.33, -1))
low, high = [[g.at(a, b, h) for a, b in ngon(0, 0, rx, 10, 0.5, ry)] for rx, ry, h in ((1.2, 0.62, -0.1), (0.8, 0.36, 0.24))]
loft(m, low, high, BUTTON)
m.polygon(high, BUTTON, normal=(0, 1, 0.33))
g.disc(0, -1.25, 0.2, SEAM, 0.02, seg=6)
g.disc(0, -1.25, 0.1, BUTTON, 0.04, seg=4)

# ---------------------------------------------------------------- the ports under the bezel
for s in (-1, 1):                                        # the lower shell's feet, beside the ports
    M = lambda x, y, z: (s * x, y, z)                    # noqa: E731
    quad(M(5.7, 0.4, 11.4), M(6.98, 0.55, 11.25), M(6.98, 2.5, 11.25), M(5.7, 2.6, 11.4), SHELL, (0, 0, 1))
    quad(M(5.7, 0.4, 11.4), M(5.7, 2.6, 11.4), M(5.7, 2.6, 10.95), M(5.7, 0.4, 10.95), RAIL, (-s, 0, 0))
    quad(M(6.5, 2.53, 11.3), M(6.98, 2.5, 11.25), M(6.98, 2.5, 10.8), M(6.5, 2.53, 10.8), SEAM, (0, 1, 0))
f = front(m, 10.95)
f.poly([(-6.98, 0.35), (6.98, 0.35), (6.98, 3.0), (6.7, 3.4), (-6.7, 3.4), (-6.98, 3.0)], RAIL)
for x in (-2.1, 2.1):
    f.rect(x - 1.15, 0.95, x + 1.15, 2.0, SEAM)
    f.poly([(x - 0.8, 1.15), (x + 0.8, 1.15), (x + 0.95, 1.8), (x - 0.95, 1.8)], METAL, 0.04)
    f.poly([(x - 0.68, 1.27), (x + 0.68, 1.27), (x + 0.8, 1.7), (x - 0.8, 1.7)], SEAM, 0.06)

# ---------------------------------------------------------------- the back
k = back(m, ZB + 0.2)
k.poly([(-10.0, 0), (10.0, 0), (10.63, 0.95), (10.63, 2.85), (W, 4.85), (-W, 4.85), (-10.63, 2.85), (-10.63, 0.95)], RAIL, 0)
k.rect(-3.6, 0.3, 3.7, 1.75, SEAM)
k.rect(-6.1, 2.8, 6.1, 3.3, GAP)
k.disc(8.8, 1.45, 0.55, SEAM, 0.02, seg=8)
k.rect(-8.9, 0.8, -7.5, 2.2, METAL)
even(m, SHELL, twins=2)
even(m, BEZEL, RAIL)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print(save_system('jaguar', [28, 30], [((0, 16.0, -8.4), (0, 0, 0)), ((0, 6.5, -8.4), (0, 0, 0)), ((0, PY + 0.1, -8.4), (0, 0, 0))],
                      steps=[{'time': 0.45, 'media': [0, 1]}, {'time': 0.65, 'media': [1, 2]}]))
