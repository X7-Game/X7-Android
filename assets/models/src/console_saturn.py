# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Saturn, the black Western model 1 (MK-80000), low-poly:
26.0 x 8.3 x 23.0 cm.

Measured on Commons "Sega-Saturn-Console-NA-Mk-I-FL.jpg" (a camera fitted to
20 points of it, 6 pixels off on average in 1920); the front on three photos
of the grey Japanese one, the same shell, "Sega-Saturn-JP-Console-Mk1-01.jpg",
"-03.jpg" and, from below, "-05.jpg" (three cameras fitted together, 1.6
pixels off in 960); "-02.jpg" for the back. What makes it a Saturn:
  * a low, wide box with round shoulders; its top is level and falls away a
    little over the front third
  * the big rounded-square lid, its front reaching almost to the front edge,
    with the long eyebrow across it and the dark finger hollow under the
    eyebrow's right half
  * the glossy black band round the lid's front: it bends over the front
    edge and carries the two pointed oval buttons and the long OPEN button
  * an upright front, hanging over a little, and the seam that swoops down
    it from both corners
  * the controller ports in a panel of their own between the two corner
    blocks: upright, set back under the shell's edge, with a lip below them
  * ribbed sides with five groups of vents above them, and the cartridge
    door behind the lid

The lid swings up at its back edge, the disc goes in, label up, and the lid
closes.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, left, level, loft, ngon, right, even, save_system, shrink, slope  # noqa: E402

BODY = (66, 65, 66)           # the matt black shell, lifted so that it shades
FRONT = (58, 61, 58)          # ... its front and the lower body
PANEL = (74, 69, 74)          # the ports' panel
LID = (74, 73, 74)            # the lid, a step lighter
BAND = (25, 24, 25)           # the glossy band
SHEEN = (132, 134, 140)       # ... its bright front edge, the eyebrow
SEAM = (16, 16, 16)           # seams, sockets, vents, hollows
RIB = (33, 36, 33)            # between the ribs, under the shell
BUTTON = (82, 81, 90)
DOOR = (49, 45, 49)           # the cartridge door
METAL = (165, 166, 173)       # the sockets' frames, the spindle
TRAY = (49, 45, 49)           # under the lid
LENS = (70, 110, 220)

m = Model('saturn', 'console')
HX, HZ, R = 13.0, 11.1, 1.5                              # half the width and the depth at the seam, its corners
YT, ZK, YF, ZF = 7.76, 3.0, 6.6, 10.25                   # the level top, where it starts to fall, its front edge
YS = 4.95                                                # the seam round the shell
F0, F1 = level(m, YT), slope(m, YF, ZF, YT, ZK)
bz = lambda z: (ZF - z) * F1.len / (ZF - ZK)             # noqa: E731  how far up the slope z is
top = lambda z: YT if z <= ZK else YT - (z - ZK) * (YT - YF) / (ZF - ZK)      # noqa: E731


def on(f, pts):
    """(x, z) points as the plane's own coordinates"""
    return [(x, -z if f is F0 else bz(z)) for x, z in pts]


def ring(d, y, zf=None):
    """the shell's outline d further in, y below the top (or at the height y())"""
    r, X, Z = R, HX - d, HZ - d
    F = zf if zf is not None else Z
    k = r * 0.293
    p = [(X, ZK), (X, F - r), (X - k, F - k), (X - r, F), (-X + r, F), (-X + k, F - k), (-X, F - r), (-X, ZK),
         (-X, -Z + r), (-X + k, -Z + k), (-X + r, -Z), (X - r, -Z), (X - k, -Z + k), (X, -Z + r)]
    return [(x, y(z), z) for x, z in p]


# ---------------------------------------------------------------- the top, with the lid's opening
back_half = [(7.4, ZK), (7.35, -2.2), (6.8, -3.9), (5.6, -4.7), (3.0, -5.05)]
front_half = [(7.4, ZK), (7.05, 4.9), (6.1, 6.3), (4.3, 7.5), (2.2, 8.25)]
mir = lambda p: [(-x, z) for x, z in reversed(p)]        # noqa: E731
hole0, hole1 = back_half + mir(back_half), front_half + mir(front_half)
A = ring(1.7, top, ZF)
a0 = [(p[0], p[2]) for p in A[7:]] + [(A[0][0], ZK)]     # the shell's top outline behind the bend, before it
a1 = [(p[0], p[2]) for p in A[:8]]
F0.sheet(on(F0, a0 + hole0), [], BODY)
F1.sheet(on(F1, a1 + hole1[::-1]), [], BODY)
YW = 6.12                                                # the tray
for pts in (hole0, hole1):
    q = [(x, top(z), z) for x, z in pts]
    n = len(q)
    for i in range(n - 1):
        (xa, ya, za), (xb, yb, zb) = q[i], q[i + 1]
        if za + zb < 2 * 6.0:                            # the front of the wall is never seen
            m.polygon([(xa, YW, za), (xb, YW, zb), (xb, yb, zb), (xa, ya, za)], TRAY,
                      normal=(-(xa + xb) or 0.0, 0, 3.0 - (za + zb)))
g = level(m, YW)
CZ = 1.65                                                # the disc's middle
g.poly([(x, -z) for x, z in hole0 + hole1[::-1][1:-1]], TRAY)
g.disc(0, -CZ, 6.3, RIB, 0.02, seg=12)
g.disc(0, -CZ, 2.0, DOOR, 0.04, seg=8)
g.rect(-0.9, -CZ - 5.4, 0.9, -CZ - 2.0, SEAM, 0.04)
g.rect(-0.3, -CZ - 3.5, 0.3, -CZ - 2.9, LENS, 0.06)
g.stud(0, -CZ, 0.66, 0.42, METAL, seg=8, inset=0.08)

# ---------------------------------------------------------------- the shoulders and the front
ZS = 0.065                                               # the front hangs over a little
zf = lambda y: 10.78 + ZS * y                            # noqa: E731
XE = HX - R
swoop = [(5.35, 2.2), (7.2, 2.95), (9.6, 3.8), (XE, 4.2)]                      # the seam from the ports to the corner
yb = YF - 0.72
B = ring(0.5, lambda z: top(min(z, ZF)) - 0.72, zf(yb))
D = [(x, y if z < 9 else 4.7 if z < 10 else 4.3 if abs(x) > XE + 0.1 else 4.2, z) for x, y, z in ring(0.0, lambda z: YS, zf(4.2))]
loft(m, A, B, BODY, skip=(3,))
m.polygon([A[4], A[3], B[3], B[4]], FRONT, normal=(0, 1, 1))
loft(m, B, D, FRONT, skip=(3,))
f = Plane(m, (0, 0, zf(0)), (1, 0, 0), (0, 1, ZS))
fb = lambda p: [(x, y * math.hypot(1, ZS)) for x, y in p]                      # noqa: E731
f.sheet(fb([(-x, y) for x, y in swoop[:1]] + swoop + [(XE - 0.5, yb), (-XE + 0.5, yb)] + [(-x, y) for x, y in reversed(swoop[1:])]), [], FRONT)

# ---------------------------------------------------------------- the lower body: the front corners, the ribbed sides, the back corners
def corner(u0, u1, u2, d0, d2):
    """the ground point under u1 that makes both faces of a corner flat"""
    def nrm(a, b, c):
        e, g = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
        return e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]
    (ax, ay, az), (bx, by, bz_) = nrm(u0, u1, d0), nrm(u1, u2, d2)
    det = ax * bz_ - az * bx
    return (u1[0] + u1[1] * (ay * bz_ - az * by) / det, 0.0, u1[2] + u1[1] * (ax * by - ay * bx) / det)


PF = lambda y: zf(y) + 0.03                              # noqa: E731  the blocks' front
ZP = 10.72                                               # the ports' panel
for s in (-1, 1):
    low = [(swoop[0][0], 0.0), (XE, 0.0)]
    pts = low + [(x, y) for x, y in reversed(swoop)]
    m.polygon([(s * x, y, PF(y)) for x, y in pts], FRONT, normal=(0, 0, 1))
    for (x0, y0), (x1, y1) in zip(swoop, swoop[1:]):     # the dark seam above it
        f.poly(fb([(s * x0, y0), (s * x1, y1), (s * x1, y1 + 0.17), (s * x0, y0 + 0.17)]), SEAM, 0.05)
    x, y = swoop[0]
    m.polygon([(s * x, 0, PF(0)), (s * x, y, PF(y)), (s * x, y, ZP), (s * x, 0, ZP)], SEAM, normal=(-s, 0, 0))
    for zs, y0, y1 in ((1, swoop[-1][1], 4.85), (-1, YS + 0.2, YS + 0.2)):               # round the corner and along the side
        Z = HZ if zs > 0 else HZ
        up = [(XE, y0, zs * PF(y0)), (HX - R * 0.293 + 0.1, (y0 + y1) / 2, zs * (Z - R * 0.293 + 0.1)), (HX + 0.12, y1, zs * (Z - R)), (HX + 0.12, y1, zs * 6.6)]
        dn = [(XE, 0, zs * PF(0)), (HX - R * 0.293 - 0.45, 0, zs * (Z - R * 0.293 - 0.45)), (HX - 0.5, 0, zs * (Z - R)), (HX - 0.5, 0, zs * 6.6)]
        dn[1] = corner(up[0], up[1], up[2], dn[0], dn[2])
        for i in range(3):
            c = (up[i][0] + up[i + 1][0], 0.4, (up[i][2] + up[i + 1][2]) * (0 if i == 2 else 1))
            m.polygon([(s * x, y, z) for x, y, z in (dn[i], dn[i + 1], up[i + 1], up[i])], FRONT, normal=(s * c[0], c[1], c[2] if i == 1 else 0.02 * c[2]))
            m.polygon([(s * x, y, z) for x, y, z in (up[i], up[i + 1], (up[i + 1][0], up[i + 1][1] + 0.17, up[i + 1][2]), (up[i][0], up[i][1] + 0.17, up[i][2]))],
                      SEAM, normal=(s * c[0], 0, c[2] if i == 1 else 0.02 * c[2])) if zs > 0 else None
        m.polygon([(s * x, y, z) for x, y, z in (up[3], dn[3], (12.0, 0, zs * 6.6), (12.0, y1, zs * 6.6))], FRONT, normal=(0, 0, -zs))
    side = (right if s > 0 else left)(m, s * 12.6)
    side.rect(-6.6, 1.6, 6.6, 5.4, FRONT, 0)
    for i in range(8):
        side.rect(-6.2 + i * 1.62, 1.65, -5.55 + i * 1.62, 5.3, RIB, 0.02)
    (right if s > 0 else left)(m, s * 11.6).rect(-6.6, 0, 6.6, 1.7, RIB, 0)
    e = Plane(m, (s * HX, YS, 0), (0, 0, -s), (-s * 0.5, YT - 0.72 - YS, 0))   # the shell's side, with the vents
    for i in range(5):
        for j in range(3):
            z = 2.0 - i * 2.1 - j * 0.42
            a = -s * z
            e.rect(a - 0.085, 0.75, a + 0.085, 1.85, SEAM, 0.02)
    e.rect(-s * 2.75 - 0.03, 0.0, -s * 2.75 + 0.03, 2.05, SEAM, 0.015)
back(m, -HZ).rect(-HX + R, 0.0, HX - R, YS + 0.1, RIB, 0)

# ---------------------------------------------------------------- the glossy band
F1.sheet(on(F1, [(-9.15, 7.2), (-5.2, 8.4), (-1.75, 9.0), (1.75, 9.0), (5.2, 8.4), (9.15, 7.2), (9.4, 9.3), (9.2, ZF), (-9.2, ZF), (-9.4, 9.3)][::-1]), [], BAND, 0.02)
e = Plane(m, (0, B[3][1], B[3][2]), (1, 0, 0), (0, YF - B[3][1], ZF - B[3][2]))
L = math.hypot(YF - B[3][1], ZF - B[3][2])
e.poly([(-6.4, 0), (6.4, 0), (8.7, L * 0.45), (9.2, L), (-9.2, L), (-8.7, L * 0.45)], BAND, 0.02)
e.rect(-9.1, L - 0.2, 9.1, L - 0.03, SHEEN, 0.04)
f.poly(fb([(-4.4, 5.65), (-1.2, 5.45), (1.2, 5.45), (4.4, 5.65), (6.4, yb), (-6.4, yb)]), BAND, 0.02)
for x in (-6.75, 6.6):                                   # the pointed oval buttons
    c, s = math.cos(math.radians(24)), math.sin(math.radians(24))
    b = bz(9.5)
    lens = [(-1.2, 0), (-0.45, -0.5), (0.45, -0.5), (1.2, 0), (0.45, 0.5), (-0.45, 0.5)]
    F1.poly([(x + a * 1.12 * c - v * 1.25 * s, b + a * 1.12 * s + v * 1.25 * c) for a, v in lens], SEAM, 0.04)
    F1.poly([(x + a * c - v * s, b + a * s + v * c) for a, v in lens], BUTTON, 0.12)
F1.raise_([(-1.75, bz(9.75)), (0, bz(9.9)), (1.75, bz(9.75)), (1.85, bz(9.05)), (-1.85, bz(9.05))], 0.16, BUTTON, base=0.02, inset=0.1)

# ---------------------------------------------------------------- the seams, the cartridge door
for s in (-1, 1):
    F0.rect(s * 9.2 - 0.04, -ZK, s * 9.2 + 0.04, 9.4, SEAM)
    F1.rect(s * 9.2 - 0.04, bz(7.2), s * 9.2 + 0.04, F1.len, SEAM)
    F0.rect(min(s * 9.2, s * 11.3), -2.75, max(s * 9.2, s * 11.3), -2.69, SEAM)
F0.poly([(-6.0, 6.7), (6.0, 6.7), (6.6, 9.4), (-6.6, 9.4)], LID, 0.015)
F0.block(-5.5, 7.95, 5.5, 9.38, 0.12, DOOR, inset=0.08, base=0.02)
F0.rect(-3.4, 8.55, 3.4, 8.95, BODY, 0.16)
for x0, x1 in ((-5.5, -4.45), (4.45, 5.5)):
    F0.rect(x0 + 0.1, 8.95, x1, 9.3, SEAM, 0.16)

# ---------------------------------------------------------------- the ports' panel: upright, under the shell's edge
f = front(m, ZP)
f.rect(-5.35, 0.13, 5.35, 2.25, PANEL, 0)
f.rect(-5.35, 1.98, 5.35, 2.25, RIB, 0.02)               # the shell's shadow on it
f.rect(-4.95, 0.13, 4.95, 0.72, PANEL, 0.14)             # the lip below, its top
m.polygon([(-4.95, 0.72, ZP), (4.95, 0.72, ZP), (4.95, 0.72, ZP + 0.14), (-4.95, 0.72, ZP + 0.14)], LID, normal=(0, 1, 0))
for x in (-2.25, 2.25):
    f.poly([(x - 1.25, 0.95), (x + 1.25, 0.95), (x + 1.25, 1.62), (x + 1.02, 1.88), (x - 1.02, 1.88), (x - 1.25, 1.62)], METAL, 0.03)
    f.rect(x - 1.07, 1.07, x + 1.07, 1.74, SEAM, 0.05)
    f.rect(x - 0.8, 1.28, x + 0.8, 1.44, METAL, 0.07)

# ---------------------------------------------------------------- the back
k = back(m, -HZ)
k.block(-12.3, 0.2, -5.6, YS - 0.1, 0.18, FRONT, inset=0.05)                      # the battery's door
k.rect(-5.5, 0.1, -4.9, YS, SEAM, 0.02)
k.rect(-4.5, 0.9, 4.3, 4.6, DOOR, 0.02)
k.rect(-2.0, 1.2, 1.4, 1.7, METAL, 0.04)
k.block(5.0, 0.2, 11.0, YS - 0.1, 0.18, FRONT, inset=0.05)
k.rect(7.0, 3.0, 9.4, 4.2, SEAM, 0.2)
k.rect(5.5, 1.0, 7.7, 1.8, SEAM, 0.2)
k.disc(9.2, 1.5, 0.6, SEAM, 0.2, seg=8)
q = Plane(m, (0, YS, -HZ), (-1, 0, 0), (0, YT - 0.72 - YS, 0.5))
for x0, x1 in ((-5.3, -4.5), (-3.6, -2.2), (0.0, 0.8), (3.0, 4.4)):
    q.rect(x0, 0.9, x1, 1.75, SEAM, 0.02)

# ---------------------------------------------------------------- the lid
HL, HU = 0.3, -0.12                                      # its top above the shell, its underside
with m.part('lid'):
    o0, o1 = [(x, z) for x, z in hole0], [(x, z) for x, z in hole1]
    full = shrink(hole0 + hole1[::-1][1:-1], 0.1)
    n0 = len(hole0)
    p0 = full[:n0]
    p1 = [full[n0 - 1]] + full[n0:] + [full[0]]
    bend = lambda x, z, h: (F0 if z <= ZK + 1e-6 else F1).at(x, -z if z <= ZK + 1e-6 else bz(z), h)            # noqa: E731
    m.polygon([bend(x, z, HL) for x, z in p0], LID, normal=F0.n)
    m.polygon([bend(x, z, HL) for x, z in p1], LID, normal=F1.n)
    n = len(full)
    for i in range(n):
        (xa, za), (xb, zb) = full[i], full[(i + 1) % n]
        m.polygon([bend(xa, za, HU), bend(xb, zb, HU), bend(xb, zb, HL), bend(xa, za, HL)], FRONT, normal=(xa + xb, 0, za + zb - 2 * CZ))
    for pf, pp in ((F0, p0), (F1, p1)):
        m.polygon([bend(x, z, HU) for x, z in pp], TRAY, normal=tuple(-c for c in pf.n))
    u = level(m, YT + HU - 0.015)
    m.polygon([u.at(a, b) for a, b in ngon(0, -CZ + 1.4, 1.5, 8)], RIB, normal=(0, -1, 0))
    # the eyebrow and the hollow under it
    arc = [(-6.3, 1.1), (-4.9, 0.3), (-3.3, -0.25), (0, -0.85), (1.9, -0.75), (3.8, -0.42), (6.2, 1.05)]
    for (xa, za), (xb, zb) in zip(arc, arc[1:]):
        F0.poly(on(F0, [(xa, za), (xb, zb), (xb, zb - 0.16), (xa, za - 0.16)]), SHEEN if xa > -4 else BUTTON, HL + 0.02)
    F0.poly(on(F0, [(-6.3, 1.1), (-0.8, 0.75), (0, -0.85), (-3.3, -0.25), (-4.9, 0.3)]), BODY, HL + 0.02)
    F0.poly(on(F0, [(-0.8, 0.75), (6.2, 1.05), (3.8, -0.42), (1.9, -0.75), (0.3, -0.35)]), BAND, HL + 0.03)
    for x in (-1.15, -0.25, 0.65):
        F1.poly(on(F1, [(x - 0.28, 7.45), (x - 0.12, 7.45), (x + 0.3, 6.85), (x + 0.14, 6.85)]), SEAM, HL + 0.02)
even(m, BODY, LID)


if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    y = YW + 0.17
    print(save_system('saturn', [30, 32], [((0, y + 12.0, CZ + 15.0), (-75, 0, 0)), ((0, y + 3.0, CZ + 6.0), (-90, 0, 0)), ((0, y, CZ + 6.0), (-90, 0, 0))],
                      parts={'lid': {'hinge': {'pivot': [0, YT + HL, -5.0], 'axis': [1, 0, 0], 'angle': -86}}},
                      steps=[{'time': 0.35, 'open': ['lid']}, {'time': 0.8, 'media': [0, 2]}, {'time': 0.35, 'close': ['lid']}]))
