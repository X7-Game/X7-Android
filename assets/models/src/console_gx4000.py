# SPDX-License-Identifier: GPL-3.0-or-later
"""Amstrad GX4000 (1990), low-poly, front to +Z.

26 x 18 x 4.7 cm. Measured on the photos Commons "Amstrad-GX4000-Console-
FL.jpg" and "-FR.jpg", fitted together (0.9 pixels off in 1231), and "-Front-
Flat.jpg"; the scale is that of its 9-pin sockets. Signature features, in
this order:
  * the shape: a pale grey lens, thin at the sides and arched in the middle,
    the front edge swinging forward over the sockets like an eyebrow
  * the two long round towers with cooling slots; the right one carries the
    red power switch and ends in the round pause button
  * a roll along each side, in a hollow
  * the slot between the towers, with its grey flaps; the grey and red badge
  * the row of ridges along the back edge
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, level, skin, save_system  # noqa: E402

BODY = (222, 223, 222)
LOW = (189, 190, 189)         # the front under the edge, the lower shell
LINE = (148, 150, 148)        # seams, ridges
SLOT = (57, 56, 57)
CAP = (198, 203, 206)         # the pause button, the slot's flaps
RED = (222, 24, 49)
DEEP = (140, 16, 41)
BADGE = (140, 154, 165)
WHITE = (239, 239, 239)
DARK = (24, 24, 24)

m = Model('gx4000', 'console')
SEAM = 1.42
YT = 4.05                                                # the middle's height
xs = [13.0, 12.6, 11.7, 10.7, 9.2, 6.2, 3.7, 0.0]        # the columns the shell is made of, right half
arch = [SEAM, 1.95, 2.4, 2.8, 3.25, 3.75, YT, YT]
sect = {                                                 # (y, z) for each column, front to back
    'edge': ([SEAM, 1.85, 2.25, 2.62, 3.05, 3.5, 3.6, 3.64], [5.79, 5.85, 5.95, 6.03, 6.05, 6.2, 6.9, 7.65]),
    'a': (arch, [4.6] * 8),
    'b': ([SEAM, 2.3, 2.68, 2.3, 2.85, 3.6, YT, YT], [3.3] * 8),
    'c': ([SEAM, 2.3, 2.68, 2.3, 2.85, 3.6, YT, YT], [-5.3] * 8),
    'd': (arch, [-6.4] * 8),
    'back': ([SEAM, 1.85, 2.2, 2.5, 2.9, 3.25, 3.4, 3.4], [-7.94, -8.1, -8.6, -9.15, -9.7, -10.25, -10.35, -10.4])}


def row(name, dy=0.0, dz=0.0):
    y, z = sect[name]
    r = [(x, b + dy, c + dz) for x, b, c in zip(xs, y, z)]
    return [(-x, b, c) for x, b, c in r[:-1]] + r[::-1]


names = list(sect)
for p, q in zip(names, names[1:]):
    a, b = row(p), row(q)
    if p == 'b':                                         # the slot's part of the middle is a sheet of its own
        skin(m, a[:7], b[:7], BODY, (0, 1, 0))
        skin(m, a[8:], b[8:], BODY, (0, 1, 0))
    else:
        skin(m, a, b, BODY, (0, 1, 0))
SX, Z0, Z1 = 3.5, -0.12, 1.32                            # the slot
t = level(m, YT)
t.sheet([(-3.7, -3.3), (3.7, -3.3), (3.7, 5.3), (-3.7, 5.3)], [(-SX, -Z1, SX, -Z0)], BODY)
for z in (2.35, -3.9, -5.25):
    t.rect(-4.5, -z - 0.05, 4.5, -z + 0.05, LINE, 0.015)
u = level(m, YT - 0.02)                                  # its shaft, a little wider for the flaps
u.well(-SX, -Z1 - 0.2, SX, -Z0 + 0.2, YT - 1.95, SLOT)

# ---------------------------------------------------------------- the front under the edge
edge = row('edge')
skin(m, [(x, max(y - 0.24, SEAM - 0.02), z - 0.03) for x, y, z in edge], edge, BODY, (0, 0, 1))
ZF = 5.7
f = front(m, ZF)
low = [(-13.0, SEAM), (-12.1, 0.75), (-9.7, 0.26), (-7.6, 0.05), (7.6, 0.05), (9.7, 0.26), (12.1, 0.75), (13.0, SEAM)]
f.sheet(low + [(x, y - 0.1) for x, y, z in edge[::-1][1:-1]], [], LOW)
f.rect(-12.9, SEAM - 0.04, 12.9, SEAM + 0.03, LINE)
f.disc(-8.32, 1.55, 0.42, DARK, 0.03, seg=8)
f.disc(-8.32, 1.55, 0.2, LOW, 0.04, seg=6)
for x, w, h in ((-4.6, 1.02, 0.58), (-0.07, 1.55, 0.65), (4.5, 1.02, 0.58)):
    f.poly([(x - w * 0.88, 1.6 - h), (x + w * 0.88, 1.6 - h), (x + w, 1.6 + h), (x - w, 1.6 + h)], LOW, 0.02)
    f.poly([(x - w * 0.8, 1.68 - h), (x + w * 0.8, 1.68 - h), (x + w * 0.92, 1.52 + h), (x - w * 0.92, 1.52 + h)], DARK, 0.03)
f.rect(7.25, 0.9, 8.75, 2.2, DARK, 0.03)

# ---------------------------------------------------------------- the back and the lower shell
b_ = row('back')
skin(m, b_, [(x, SEAM, z + 0.05) for x, y, z in b_], LOW, (0, 0, -1))
prof = lambda x: SEAM + (0.75 - SEAM) * (13 - x) / 0.9 if x > 12.1 else 0.75 + (0.26 - 0.75) * (12.1 - x) / 2.4 if x > 9.7 else 0.26 + (0.05 - 0.26) * min(1, (9.7 - x) / 2.1)      # noqa: E731
skin(m, [(x, SEAM, z + 0.05) for x, y, z in b_], [(x, min(prof(abs(x)), SEAM - 0.01), z + 0.05) for x, y, z in b_], LOW, (0, 0, -1))
for s in (-1, 1):                                        # its rising sides
    m.polygon([(s * 13.0, SEAM, ZF), (s * 13.0, SEAM, -7.9), (s * 12.1, 0.75, -8.3), (s * 12.1, 0.75, ZF)], LOW, normal=(s, -1, 0))
    m.polygon([(s * 12.1, 0.75, ZF), (s * 12.1, 0.75, -8.3), (s * 9.7, 0.26, -9.5), (s * 9.7, 0.26, ZF)], LOW, normal=(s * 0.3, -1, 0))
k = back(m, -10.4)
k.rect(-2.45, 1.35, 2.5, 3.1, DARK, 0.03)
k.disc(-4.7, 2.1, 0.85, DARK, 0.03, seg=8)
k.rect(4.0, 1.25, 4.8, 1.75, DARK, 0.03)
for z, a in ((-9.95, -7.3), (-9.35, -9.4)):
    back(m, z).rect(a - 0.5, 1.0, a + 0.5, 2.2, DARK, 0.03)
back(m, -9.45).disc(9.1, 1.75, 0.5, LOW, 0.03, seg=8)

# ---------------------------------------------------------------- the ridges at the back edge
def on(x, t):
    """a place on the shell's last band: t = 0 at the back edge, 1 at row d"""
    a, i = abs(x), next(i for i in range(7) if xs[i + 1] <= abs(x) + 1e-9)
    k_ = (xs[i] - a) / (xs[i] - xs[i + 1])
    (yb, zb), (yd, zd) = sect['back'], sect['d']
    y0, z0, y1, z1 = (v_[i] + (v_[i + 1] - v_[i]) * k_ for v_ in (yb, zb, yd, zd))
    return (x, y0 + (y1 - y0) * t + 0.05, z0 + (z1 - z0) * t)


for i in range(14):
    x = -7.0 + i * 1.0
    m.polygon([on(x - 0.12, 0.0), on(x + 0.2, 0.0), on(x + 0.45, 0.42), on(x + 0.13, 0.42)], LINE, normal=(0, 1, 0))


# ---------------------------------------------------------------- the towers
def tower(cx, stations, color, cap=None):
    """a long round back: (z, half width, height over its foot)"""
    foot, rows = 3.15, []
    for z, w, h in stations:
        rows.append([(cx + w * a, foot + h * c, z) for a, c in ((-1, 0), (-0.84, 0.55), (-0.45, 0.92), (0, 1.0), (0.45, 0.92), (0.84, 0.55), (1, 0))])
    for i, (p, q) in enumerate(zip(rows, rows[1:])):
        skin(m, p, q, DARK if cap and not i else cap if cap and stations[i + 1][0] >= 2.5 else color, (0, 1, 0))


ends = [(-5.7, 2.15, 1.35), (-7.0, 1.7, 0.95), (-7.9, 0.7, 0.42)]
tower(-6.95, [(4.85, 0.8, 0.35), (4.35, 1.6, 0.85), (3.2, 2.15, 1.3)] + ends, BODY)
tower(6.95, [(5.12, 1.0, 0.2), (5.0, 0.95, 0.36), (4.45, 1.75, 0.95), (3.3, 2.25, 1.35), (2.5, 2.25, 1.4), (2.45, 2.15, 1.35)] + ends, BODY, CAP)
y = 3.15 + 1.36
v = level(m, y)
for x0, x1, zz in ((-8.3, -6.6, (-5.1, -4.35, -3.0, -2.2, -1.4, 0.2, 1.0, 1.8)), (5.5, 7.2, (-5.3, -4.5, -3.1, -2.3, -1.5))):
    for z in zz:                                         # the cooling slots, bent over the tower's back
        xm = -6.95 if x0 < 0 else 6.95
        xa = xm - 0.45 * 2.15
        ya = 3.15 + 0.92 * 1.35
        dy = 0.03
        m.polygon([(xa, ya + dy, z + 0.17), (min(x1, xm), y + dy, z + 0.17), (min(x1, xm), y + dy, z - 0.17), (xa, ya + dy, z - 0.17)], LINE, normal=(0, 1, 0))
        m.polygon([(xa - 0.5, ya - 0.32, z + 0.17), (xa, ya + dy, z + 0.17), (xa, ya + dy, z - 0.17), (xa - 0.5, ya - 0.32, z - 0.17)], LINE, normal=(-1, 1, 0))
v.rect(-7.2, -2.95, -6.7, -2.75, DARK, 0.0)
v.rect(6.2, -2.05, 7.5, 0.35, DEEP, 0.0)                 # the switch, in its trough
v.block(6.85, -1.95, 7.4, 0.25, 0.3, RED)
v.rect(6.55, -3.35, 6.72, -2.85, LINE, 0.06)
v.rect(6.95, -3.35, 7.12, -2.85, LINE, 0.06)

# ---------------------------------------------------------------- the badge, on the slope to the front
g = Plane(m, (0, 3.63, 7.65), (1, 0, 0), (0, 0.42, -3.05))
g.rect(-1.7, 1.7, 1.7, 3.0, BADGE, 0.03)
g.poly([(0.15, 1.7), (0.75, 1.7), (1.5, 3.0), (0.75, 3.0)], RED, 0.045)
for i in range(6):
    g.rect(-1.45 + i * 0.5, 1.9, -1.08 + i * 0.5, 2.5, WHITE, 0.06)

# ---------------------------------------------------------------- the two flaps over the slot
M = 0.72                                                 # where they meet
for name, a, b in (('front', Z1 - 0.03, M), ('rear', Z0 + 0.03, M)):
    with m.part(name):
        lo_, hi_ = sorted((a, b))
        level(m, YT - 0.02).rect(-SX + 0.05, -hi_ + 0.01, SX - 0.05, -lo_ - 0.01, CAP, 0)
even(m, BODY, LOW, LINE, SLOT)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    z = 0.6
    hinge = lambda z_, a: {'hinge': {'pivot': [0, YT - 0.02, z_], 'axis': [1, 0, 0], 'angle': a}}       # noqa: E731
    print(save_system('gx4000', [30, 34], [((0, 13.5, 4.5), (-14, 0, 0)), ((0, 6.2, z), (0, 0, 0)), ((0, 2.15, z), (0, 0, 0))],
                      parts={'front': hinge(Z1 - 0.03, -88), 'rear': hinge(Z0 + 0.03, 88)},
                      steps=[{'time': 0.5, 'media': [0, 1]}, {'time': 0.15, 'open': ['front', 'rear']}, {'time': 0.45, 'media': [1, 2]}]))
