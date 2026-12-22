# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Dreamcast (HKT-3020, 1998-99), white, low-poly, 19.0 x 7.55 x 19.55 cm.

The plan is off Commons "Dreamcast (top view).jpg"; the heights come from a
camera fitted to "Sega-Dreamcast-Console-FL.jpg" (the two buttons, the hinge
grooves and the corners as mirrored points), checked on "Sega Dreamcast
(front).jpg". What makes it a Dreamcast:
  * the big round lid, nearly level, that widens into its hinge at the back
    between two dark grooves
  * the shell falling away round it: 7.5 cm high at the back, 4.2 at the
    front corners, and arched to 5.5 in the middle of the front
  * the grey trapezoid on the lid's front edge pointing down at the dark
    triangle that lights up orange
  * the round power and open buttons in the front corners
  * the port panel standing out of the front, its four sockets each in an
    oval dish
  * the orange swirl's badge

The lid swings up, the disc goes in, label up, the lid closes and the
triangle lights.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import Plane, back, front, left, level, loft, ngon, right, save_system, tri_holes  # noqa: E402

WHITE = (239, 239, 239)
SHADE = (189, 190, 189)       # grooves' floor, dishes, seams
SEAM = (107, 109, 115)        # the dark gap round the lid
GREY = (206, 206, 206)        # buttons, the trapezoid
DARK = (33, 32, 36)           # sockets
PIN = (90, 89, 99)            # inside them
SMOKE = (74, 72, 82)          # the triangle, off
ORANGE = (239, 101, 57)
LIT = glow((255, 138, 41))
WELL = (165, 170, 177)        # the disc bay
METAL = (132, 134, 145)

m = Model('dreamcast', 'console')
R, N = 8.2, 20
lidy = lambda z: 6.68 - 0.07 * z                         # the lid's plane      # noqa: E731
P = lambda k, r=R: (r * math.cos(math.radians(18 * k)), r * math.sin(math.radians(18 * k)))      # (x, z), k steps from the right side to the front      # noqa: E731

# the lid's outline from the back right corner round the front to the back left (x, z)
HX, HZ = 8.83, -9.6
rim = [(HX, HZ)] + [P(k) for k in range(-2, 13)] + [(-HX, HZ)]
# the shell's outer edge beside each of those points: (x, z, y)
# (the measured heights, smoothed within the measuring error so that neighbouring facets turn evenly)
half = [(0, 9.87, 5.5), (2.9, 9.82, 5.33), (6.2, 9.65, 4.96), (9.1, 9.35, 4.13), (9.5, 8.9, 4.13), (9.5, 4.7, 4.97), (9.5, 1.2, 5.9),
        (9.47, -2.4, 6.45), (9.42, -5.6, 6.82), (9.35, -9.75, 7.28)]
CUT = [0, 1, 1, 1, 1, 0, 0, 1, 0]                        # which way each facet pair of the deck is split, from the back right to the front middle
edge = half[::-1] + [(-x, z, y) for x, z, y in half[1:]]                      # back right ... front ... back left
pair = [0, 1, 2, 3, 4, 5, 5, 6, 7, 8]                                          # which rim point each edge point belongs to
pair = pair + [16 - k for k in pair[:-1][::-1]]


def inset(q, d):
    x, z, y = q
    return (x - math.copysign(min(d, abs(x)), x) if abs(x) > 8.9 else x, z - d if z > 9.2 else z, y)


top = [(lambda q: (q[0], q[2] + 0.06, q[1]))(inset(q, 0.32)) for q in edge]   # where the deck ends and the rounded edge begins
low = [(x, y - 0.28, z) for x, z, y in edge]
rim3 = [(x, lidy(z), z) for x, z in rim]
for i in range(len(edge) - 1):                                                # the deck, from the lid's gap out to the edge
    a, b = rim3[pair[i]], rim3[pair[i + 1]]
    c, d = top[i + 1], top[i]
    if a == b:
        m.polygon([a, c, d], WHITE, normal=(0, 1, 0))
    elif CUT[i] if i < 9 else not CUT[17 - i]:
        m.polygon([a, b, d], WHITE, normal=(0, 1, 0))
        m.polygon([b, c, d], WHITE, normal=(0, 1, 0))
    else:
        m.polygon([a, b, c], WHITE, normal=(0, 1, 0))
        m.polygon([a, c, d], WHITE, normal=(0, 1, 0))
loft(m, top, low, WHITE, closed=False)
BOT = 0.62
foot = [(x * 0.985, BOT, z * 0.985) for x, y, z in low]
loft(m, low, foot, WHITE, closed=False)
m.polygon([low[0], low[-1], foot[-1], foot[0]], WHITE, normal=(0, 0, -1))
for s in (1, -1):                                                             # the corners beside the lid's hinge
    m.polygon([(s * HX, low[0][1], -9.75), (s * 9.35, low[0][1], -9.75), (s * 9.03, top[0][1], -9.75), (s * HX, lidy(HZ), -9.75)], WHITE, normal=(0, 0, -1))
    m.polygon([(s * HX, lidy(HZ), -9.6), (s * HX, lidy(HZ), -9.75), (s * 9.03, top[0][1], -9.75)], WHITE, normal=(0, 1, 0))
m.polygon([(HX, low[0][1], -9.75), (-HX, low[0][1], -9.75), (-HX, low[0][1], -9.6), (HX, low[0][1], -9.6)], SEAM, normal=(0, 1, 0))
g = level(m, 0.0)
g.raise_([(-8.6, -8.9), (8.6, -8.9), (8.6, 9.1), (-8.6, 9.1)], BOT + 0.1, SHADE, top=False)

# ---------------------------------------------------------------- the disc bay under the lid
TRAY, WR = 5.55, 6.4
m_rim = [(x, -z) for x, z in rim]                                              # as (a, b) on a level plane
for i in range(len(rim) - 1):                                                  # the opening's wall, from the lid's gap down to the tray
    (x0, z0), (x1, z1) = rim[i], rim[i + 1]
    m.polygon([(x0, lidy(z0), z0), (x1, lidy(z1), z1), (x1, TRAY, z1), (x0, TRAY, z0)], SEAM, normal=(-(x0 + x1), 0, -(z0 + z1)))
m.polygon([(HX, low[0][1], HZ), (-HX, low[0][1], HZ), (-HX, TRAY, HZ), (HX, TRAY, HZ)], SEAM, normal=(0, 0, 1))
t = level(m, TRAY)
bay = ngon(0, 0, WR, 14)
t.sheet(m_rim, [bay], WELL)
t.walls(bay, -1.2, 0, SHADE, inward=True)
t.poly(bay, WELL, -1.2)
t.rect(-0.55, -5.4, 0.55, -1.6, DARK, -1.17)                                   # the laser's slot
t.stud(0, 0, 0.7, 0.62, METAL, seg=6, base=-1.2, inset=0.08)

# ---------------------------------------------------------------- the lid
L = Plane(m, (0, lidy(0), 0), (1, 0, 0), (0, 0.07, -1))
with m.part('lid'):
    s = 0.98
    ring = [(P(k, R * s)[0], -P(k, R * s)[1]) for k in range(N)]
    dome = [(P(k, 6.5)[0], -P(k, 6.5)[1]) for k in range(N)]
    for i in range(N):
        j = (i + 1) % N
        L.m.polygon([L.at(*ring[i]), L.at(*ring[j]), L.at(*dome[j], 0.2), L.at(*dome[i], 0.2)], WHITE, normal=L.n)
    L.poly(dome[::-1], WHITE, 0.2)
    hb = [(HX - 0.4, -HZ - 0.05), (-HX + 0.4, -HZ - 0.05)]
    arc = [ring[k % N] for k in range(18, 11, -1)]                             # the back of the circle, right to left
    for tri in tri_holes([hb[0], hb[1]] + arc[::-1]):
        L.poly(list(tri), WHITE)
    out = [hb[0]] + [ring[k % N] for k in range(18, 33)] + [hb[1]]             # its outline, for the edge
    for i in range(len(out)):
        a, b = out[i], out[(i + 1) % len(out)]
        L.m.polygon([L.at(*a), L.at(*b), L.at(*b, -0.55), L.at(*a, -0.55)], SHADE, normal=tuple(x - y for x, y in zip(L.at((a[0] + b[0]) / 2, (a[1] + b[1]) / 2), L.at(0, 0))))
    for tri in tri_holes(out):
        L.m.polygon([L.at(*q, -0.55) for q in tri], GREY, normal=tuple(-c for c in L.n))
    L.poly([(-1.6, -6.03), (-0.72, -7.95), (0.72, -7.95), (1.6, -6.03)], GREY, 0.215)          # the trapezoid
    L.rect(-1.75, 1.75, 1.75, 2.55, GREY, 0.215)                               # the badge
    L.disc(0, 3.1, 1.2, GREY, 0.212, seg=8)
    L.disc(0, 3.12, 0.88, ORANGE, 0.23, seg=9)
    L.disc(0, 3.12, 0.5, GREY, 0.245, seg=6)
    L.disc(0, 3.12, 0.22, ORANGE, 0.26, seg=4)
    L.rect(-1.35, 2.0, 1.35, 2.25, SEAM, 0.23)

# ---------------------------------------------------------------- the triangle under the lid, and its light
def on(a, b, c, x, z):
    """the flat work surface through three points of the shell, at (x, z): a to the right, b to the back"""
    ux, uy, uz, vx, vy, vz = (*(q - p for p, q in zip(a, b)), *(q - p for p, q in zip(a, c)))
    nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
    gx, gz = -nx / ny, -nz / ny
    return Plane(m, (x, a[1] + gx * (x - a[0]) + gz * (z - a[2]), z), (1, gx, 0), (0, -gz, -1))


# in two halves, each exactly along its own facet of the shell, so that the light can come up through it
MID = (0, lidy(8.2), 8.2), (0, top[9][1], top[9][2])
for s in (1, -1):
    T = on(*MID, (s * P(4)[0], lidy(P(4)[1]), P(4)[1]), 0, 8.32)
    half_ = lambda k: [(0, 0), (s * 0.64 * k, 0), (0, -1.12 * k)]              # noqa: E731
    T.poly(half_(1.0) if s < 0 else half_(1.0)[::-1], SMOKE, 0.05)
    with m.part('light'):
        T.poly(half_(0.94) if s < 0 else half_(0.94)[::-1], LIT, -0.16)

# ---------------------------------------------------------------- the buttons
for s in (1, -1):
    q = on((s * P(2)[0], lidy(P(2)[1]), P(2)[1]), (s * 6.2, top[7][1], 9.33), (s * 8.9, top[6][1], 9.03), s * 7.25, 7.5)
    q.disc(0, 0, 1.4, SHADE, 0.06, seg=10)
    q.stud(0, 0, 1.0, 0.28, GREY, seg=10, base=0.03, inset=0.1)

# ---------------------------------------------------------------- the port panel
f = front(m, 10.02)
top_, bot = [(6.4, 3.7), (-6.4, 3.7)], [(-6.25, 0.48), (6.25, 0.48)]
pan = bot + top_
f.poly(pan, WHITE)
f.walls(pan, -0.75, 0, WHITE)
for x in (-4.63, -1.55, 1.55, 4.63):
    f.disc(x, 2.02, 1.08, SHADE, 0.02, seg=10, ry=1.16)
    f.poly([(x - 0.5, 1.72), (x + 0.5, 1.72), (x + 0.76, 2.02), (x + 0.76, 2.9), (x - 0.76, 2.9), (x - 0.76, 2.02)], DARK, 0.04)
    f.rect(x - 0.42, 2.2, x + 0.42, 2.55, PIN, 0.055)
f.rect(-1.0, 4.35, 1.0, 4.75, METAL, -0.13)                                    # the maker's mark, on the shell over it
for s in (1, -1):                                                              # the shell's seam beside the panel
    m.polygon([(s * 6.4, 1.62, 9.66), (s * 9.05, 1.62, 9.33), (s * 9.05, 1.72, 9.33), (s * 6.4, 1.72, 9.66)], SEAM, normal=(0, 0, 1))

# ---------------------------------------------------------------- the sides: vents, seams, the row of dots
for s, side in ((1, right), (-1, left)):
    q = side(m, s * 9.5)
    A = lambda z: -s * z                                                       # noqa: E731
    for i in range(6):
        z = 4.0 + i * 0.6
        yt = 4.0 - (z - 4.0) * 0.06
        a0, a1 = sorted((A(z), A(z + 0.26)))
        q.rect(a0, 2.05, a1, yt, SEAM, 0.02)
    for z0, h0, z1, h1 in ((9.0, 1.4, 1.1, 1.75), (1.1, 1.75, 1.1, 3.7), (1.1, 3.7, -9.6, 4.25)):
        a0, a1 = A(z0), A(z1)
        if abs(z0 - z1) < 0.01:
            q.rect(a0 - 0.04, h0, a0 + 0.04, h1, SHADE, 0.02)
        else:
            q.poly(sorted([(a0, h0 - 0.05), (a1, h1 - 0.05)]) + sorted([(a0, h0 + 0.05), (a1, h1 + 0.05)], reverse=True), SHADE, 0.02)

# ---------------------------------------------------------------- the back
b = back(m, -9.76)
b.rect(-9.2, 1.2, -7.6, 3.6, SHADE)                                            # the modem's side, its socket
b.rect(-8.9, 1.9, -7.9, 2.9, DARK, 0.03)
for i in range(6):
    b.rect(-5.9 + i * 0.82, 1.7, -5.5 + i * 0.82, 2.7, SEAM)
b.rect(0.2, 1.6, 2.4, 2.4, DARK)
b.rect(3.2, 1.6, 4.8, 2.4, DARK)
b.rect(3.4, 3.2, 5.6, 4.3, DARK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = TRAY - 1.2 + 0.45
    print(save_system('dreamcast', [30, 32], [((0, y + 12.0, 15.8), (-75, 0, 0)), ((0, y + 4.0, 6.6), (-90, 0, 0)), ((0, y, 6.0), (-90, 0, 0))],
                      parts={'lid': {'hinge': {'pivot': [0, round(lidy(HZ), 3), HZ + 0.06], 'axis': [1, 0, 0], 'angle': -80}},
                             'light': {'slide': [0, 0.27, 0]}},
                      steps=[{'time': 0.35, 'open': ['lid']}, {'time': 0.8, 'media': [0, 2]}, {'time': 0.35, 'close': ['lid']},
                             {'time': 0.15, 'open': ['light']}]))
