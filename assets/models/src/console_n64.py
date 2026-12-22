# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64 (NUS-001), charcoal, low-poly, 26 x 18.6 x 7.2 cm.

The plan is read off the photo of its underside (913 px across the lobes =
26 cm), the shape off Commons "Nintendo-64-Console-FL.jpg", "...-FR.jpg",
"...-BR.jpg" and "N64-Console-Set.png". The top is made of a few truly flat
planes, so that it reads as one smooth shell:
  * the DECK, one plane from the front lip up to the two SHOULDERS, which
    run level to the back
  * the sunken middle: the arc of vents falls from the deck to the slot, and
    behind the slot a band rises again to the back, nearly as high as
    the shoulders
  * the two big round LOBES at the front corners, standing out past the
    front and the sides
  * between them the front wall with four pale grey sockets and the dark
    badge, whose top edge pushes the deck's lip forward
  * on the deck the expansion cover in the middle, the POWER switch at the
    left, the RESET button at the right

The slot has two sprung flaps. The Game Pak pushes them down and seats just
deep enough for its label to stay in view, as on the real one; then the
power switch goes over.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, level, loft, ngon, rect, even, save_system  # noqa: E402

BODY = (82, 81, 82)           # charcoal plastic
LOW = (66, 65, 66)            # the lower body
SEAM = (41, 40, 45)           # grooves, vents
PAD = (99, 101, 99)           # switch, button
DARK = (24, 24, 28)           # badge, slot
FLAP = (173, 174, 178)        # the slot's pale flaps
GREY = (198, 199, 202)        # the sockets
RED, YELLOW, GREENC, BLUE = (222, 44, 41), (247, 198, 33), (41, 158, 74), (49, 81, 189)

m = Model('n64', 'console')
# ---------------------------------------------------------------- the deck: one plane, from the lip up to the shoulders
ZF, YF, ZS, YS = 7.4, 4.75, -2.6, 7.1
K = (YS - YF) / (ZF - ZS)
D = Plane(m, (0, YF, ZF), (1, 0, 0), (0, YS - YF, ZS - ZF))
dy = lambda z: YF + K * (ZF - z)                         # noqa: E731
db = lambda z: (ZF - z) * math.hypot(1, K)               # noqa: E731
lip = [(0.0, 7.35), (2.6, 7.3), (3.9, 7.0), (6.0, 6.7), (9.3, 6.95), (11.0, 6.35), (11.65, 4.9)]       # the front edge, (x, z)
crest = [(0.0, 1.0), (2.6, 0.65), (4.6, -0.4), (5.95, -1.9)]                                              # where the vents begin
right_ = [(x, z) for x, z in lip] + [(10.95, ZS), (6.55, ZS)] + crest[::-1]
for s in (-1, 1):
    pts = [(s * x, db(z)) for x, z in right_]
    D.poly(pts if s > 0 else pts[::-1], BODY)
# the shoulders, level to the back, and the bevel round the outside
ZB = -9.4
for s in (-1, 1):
    m.polygon([(s * 6.55, YS, ZS), (s * 10.95, YS, ZS), (s * 10.6, YS, -8.0), (s * 9.6, YS, -9.0), (s * 7.9, YS, -9.0), (s * 6.75, YS, -5.0)], BODY, normal=(0, 1, 0))
# ---------------------------------------------------------------- the sunken middle
SX, SZ0, SZ1, SY = 5.9, -2.5, -4.75, 5.45                # the slot: half width, front, back, height
YR = 6.8                                                 # the band behind it, at the back
for s in (-1, 1):
    c = [(s * x, dy(z), z) for x, z in crest]
    e = [(s * x, SY, SZ0) for x in (0.0, 2.2, 4.2, SX)]
    for i in range(3):                                   # the arc of vents
        for t in ((c[i], c[i + 1], e[i + 1]), (c[i], e[i + 1], e[i])):
            m.polygon(list(t), BODY, normal=(0, 1, -0.6))
    m.polygon([c[3], (s * 6.55, YS, ZS), (s * SX, SY, SZ0)], BODY, normal=(-s, 1, 0))
    m.polygon([(s * 6.55, YS, ZS), (s * 6.75, YS, -5.0), (s * SX, SY, SZ1), (s * SX, SY, SZ0)], BODY, normal=(-s, 0.5, 0))
    m.polygon([(s * 6.75, YS, -5.0), (s * 7.9, YS, -9.0), (s * 7.7, YR, -9.0), (s * SX, SY, SZ1)], BODY, normal=(-s, 0.5, 0.3))
m.polygon([(-SX, SY, SZ1), (SX, SY, SZ1), (7.7, YR, -9.0), (-7.7, YR, -9.0)], BODY, normal=(0, 1, 0.3))
vp = lambda x, t: (x, dy(0.75 - 0.055 * x * x) * (1 - t) + SY * t + 0.03, (0.75 - 0.055 * x * x) * (1 - t) + SZ0 * t)   # noqa: E731
for i in range(13):                                      # the vents
    x = -4.8 + i * 0.8
    a, b_, c, d = vp(x - 0.2, 0.42), vp(x + 0.2, 0.42), vp(x * 0.94 + 0.2, 0.86), vp(x * 0.94 - 0.2, 0.86)
    m.polygon([a, d, c], SEAM, normal=(0, 1, -0.6))
    m.polygon([a, c, b_], SEAM, normal=(0, 1, -0.6))
t = level(m, SY)
t.well(-SX, -SZ0, SX, -SZ1, 3.0, DARK)
FH = (SZ0 + SZ1) / 2
for n, z0, z1 in (('flap_front', SZ0, FH), ('flap_back', FH, SZ1)):
    with m.part(n):
        a0, a1 = z0 - (0.12 if z0 == SZ0 else 0.02), z1 + (0.12 if z1 == SZ1 else 0.02)
        t.rect(-SX + 0.06, -a0, SX - 0.06, -a1, FLAP, -0.12)
        Plane(m, (0, SY - 0.17, 0), (1, 0, 0), (0, 0, 1)).rect(-SX + 0.06, a1, SX - 0.06, a0, SEAM, 0)
Plane(m, (0, SY, SZ1), (1, 0, 0), (0, YR - SY, -9.0 - SZ1)).poly(ngon(0, 2.3, 1.6, 8, ry=0.45), SEAM, 0.02)

# ---------------------------------------------------------------- the walls
half = [(x, dy(z), z) for x, z in lip] + [(10.95, YS, ZS), (10.6, YS, -8.0), (9.6, YS, -9.0), (7.9, YS, -9.0)]
rim = [(x + (0.2 if x > 9.5 else 0), y - 0.5, 6.72 if z > 6 and x < 10 else z + (0.1 if z > 4 else -0.3 if z < -7 else 0)) for x, y, z in half]
low = [(x, 0.3, z) for x, z in ((0.0, 6.7), (2.6, 6.7), (3.9, 6.7), (6.0, 6.7), (9.3, 6.7), (11.0, 5.9), (11.6, 4.7), (11.2, -2.6), (10.8, -8.3),
                                (9.7, -9.5), (7.9, -9.5))]
for s in (-1, 1):
    a, b_, c = ([(s * x, y, z) for x, y, z in q] for q in (half, rim, low))
    for i in range(len(a) - 1):
        for p, q, col in ((a, b_, BODY), (b_, c, LOW)):
            for tri in ((p[i], p[i + 1], q[i + 1]), (p[i], q[i + 1], q[i])):
                mx, mz = sum(v[0] for v in tri) / 3, sum(v[2] for v in tri) / 3
                u, v = [tri[1][k] - tri[0][k] for k in range(3)], [tri[2][k] - tri[0][k] for k in range(3)]
                n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
                if sum(k * k for k in n) < 1e-9:
                    continue
                out = n[0] * mx + n[2] * (mz + 1.0) * 1.6
                m.polygon(list(tri), col, normal=n if out > 0 else tuple(-k for k in n))
bk = back(m, -9.0)
m.polygon([(-7.9, YS, -9.0), (-7.7, YR, -9.0), (7.7, YR, -9.0), (7.9, YS, -9.0), (7.9, 0.3, -9.5), (-7.9, 0.3, -9.5)], LOW, normal=(0, 0, -1))
back(m, -9.5).rect(-6.2, 0.5, 6.0, 4.0, DARK, 0.12)

# ---------------------------------------------------------------- the lobes
CX, CZ, R = 10.45, 6.4, 2.55
for s in (-1, 1):
    ang = [math.radians(a) for a in (-62, -32, -4, 24, 52, 80, 108, 136, 164)]
    arc = lambda r, y: [(s * (CX + r * math.cos(a)), y, CZ + r * math.sin(a)) for a in ang]       # noqa: E731
    levels = [(R - 0.08, 0.0, None), (R - 0.08, 0.75, SEAM), (R, 0.8, SEAM), (R, 3.55, LOW), (R - 0.12, 4.05, BODY)]
    for (r0, y0, _), (r1, y1, col) in zip(levels, levels[1:]):
        a, b_ = arc(r0, y0), arc(r1, y1)
        for i in range(len(ang) - 1):
            am = (ang[i] + ang[i + 1]) / 2
            m.polygon([a[i], a[i + 1], b_[i + 1], b_[i]], col, normal=(s * math.cos(am), (r0 - r1) / (y1 - y0), math.sin(am)))
    top = arc(R - 0.12, 4.05)
    peak = (s * (CX - 0.6), 4.75, CZ - 1.2)              # it slopes up to the deck
    for i in range(len(top) - 1):
        q, r = top[i], top[i + 1]
        u, v = [r[k] - q[k] for k in range(3)], [peak[k] - q[k] for k in range(3)]
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        m.polygon([q, r, peak], BODY, normal=n if n[1] > 0 else tuple(-k for k in n))

# ---------------------------------------------------------------- the front: badge, sockets
f = front(m, 6.72)
f.rect(-8.0, 2.0, 8.0, 2.12, SEAM, 0.0)
g = Plane(m, (0, 1.75, 6.8), (1, 0, 0), (0, 2.8, 0.58))
g.poly([(-1.75, 0.0), (1.75, 0.0), (2.15, 0.45), (2.6, 2.5), (2.35, 2.78), (-2.35, 2.78), (-2.6, 2.5), (-2.15, 0.45)], DARK, 0.03)
g.rect(-1.7, 1.95, 1.7, 2.3, GREY, 0.05)
for a, b_, c in ((-0.62, 0.95, GREENC), (0.02, 0.95, BLUE), (-0.62, 0.4, RED), (0.02, 0.4, YELLOW)):
    g.rect(a, b_, a + 0.6, b_ + 0.5, c, 0.05)
for x in (-6.25, -3.75, 3.75, 6.25):
    f.stud(x, 2.25, 1.02, 0.32, GREY, seg=10, inset=0.12)
    f.poly([(x - 0.62, 2.1), (x + 0.62, 2.1), (x + 0.62, 2.45), (x + 0.35, 2.78), (x - 0.35, 2.78), (x - 0.62, 2.45)], DARK, 0.34)

# ---------------------------------------------------------------- on the deck
b0, b1 = db(5.0), db(1.7)
ex = [(-3.0, b0 + 0.5), (-2.3, b0), (2.3, b0), (3.0, b0 + 0.5), (2.55, b1), (-2.55, b1)]
D.poly(ex, SEAM, 0.02)
D.poly([(x * 0.965, b0 + (b - b0) * 0.94 + 0.1) for x, b in ex], BODY, 0.04)
D.rect(-0.65, b1 - 0.75, 0.65, b1 - 0.2, SEAM, 0.06)
for x, z in ((-6.9, 2.6), (6.9, 2.6)):
    D.poly(ngon(x, db(z), 1.0, 8, ry=1.75), SEAM, 0.02)
D.stud(6.9, db(2.6), 0.8, 0.22, PAD, seg=8, base=0.02, inset=0.12)
with m.part('power'):
    D.block(-7.5, db(3.8), -6.3, db(2.3), 0.45, PAD, base=0.03, inset=0.15)
for s in (-1, 1):                                        # the slits in the sides
    for i in range(8):
        z = -0.6 - i * 0.95
        x = s * (11.2 + (z + 2.6) * 0.07 + 0.03)
        m.polygon([(x, 2.0, z), (x, 2.0, z - 0.4), (x, 4.4, z - 0.4), (x, 4.4, z)], SEAM, normal=(s, 0.05, 0))
even(m, BODY, LOW)


if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    zc = (SZ0 + SZ1) / 2
    print(save_system('n64', [28, 32], [((0, 15.0, zc), (0, 0, 0)), ((0, SY + 0.05, zc), (0, 0, 0)), ((0, SY - 1.25, zc), (0, 0, 0))],
                      parts={'flap_front': {'hinge': {'pivot': [0, SY - 0.12, SZ0 - 0.06], 'axis': [1, 0, 0], 'angle': -90}},
                             'flap_back': {'hinge': {'pivot': [0, SY - 0.12, SZ1 + 0.06], 'axis': [1, 0, 0], 'angle': 90}},
                             'power': {'slide': [round(v * 1.1, 3) for v in D.v]}},
                      steps=[{'time': 0.6, 'media': [0, 1], 'open': ['flap_front', 'flap_back']}, {'time': 0.4, 'media': [1, 2]},
                             {'time': 0.2, 'open': ['power']}]))
