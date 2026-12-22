# SPDX-License-Identifier: GPL-3.0-or-later
"""Microsoft Xbox, the original 2001 console, black with the green jewel,
low-poly: 32.4 x 8.7 x 26.2 cm.

The plan is measured on Commons "Xbox-Console-Flat-Top.jpg" (28.1 pixels per
cm); the heights come from a camera fitted to 14 points of
"Xbox-Console-FL.jpg" (2.6 pixels off in 960); the front, the sides and the
back from "Xbox-Console-Front.jpg", "-Side-R.jpg" and "-Back-Flat.jpg". What
makes it the Xbox:
  * the X: four broad flat arms from the corners to the middle. Together
    they are one very shallow pyramid, 7.4 cm high at the corners and 8.6 in
    the middle
  * the round green jewel in its dish in the middle of the X
  * between the arms at the sides the sunk ramps, covered in fins that run
    over the edge and down the whole side
  * the front bows a little and has a column in the middle, set back half a
    centimetre between the two port panels, its top a small triangle in the
    notch of the X
  * the groove lines across the front, the disc drive's front between them
    (the plate at the left and the left half of the column), four oval ports,
    the round eject button in its green ring over the small power button

The disc drive's front comes out with the tray; the disc is laid on it, label
up, and goes in with it. The silver behind the side slots shows only from
straight at the side, so it is left out.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, left, level, ngon, right, even, save_system, tri_holes  # noqa: E402

BODY = (66, 65, 66)           # the matt black shell
EDGE = (99, 101, 99)          # its edges, where they catch the light
FIN = (90, 89, 90)            # the fins
LINE = (16, 16, 16)           # grooves, openings, between the fins
PLATE = (49, 49, 49)          # the drive's front, the ledge, the dish
JEWEL = (123, 190, 58)
JEWEL2 = (74, 130, 33)        # its rim
METAL = (181, 182, 189)       # the buttons, the pins
RING = (173, 255, 90)         # the light round the eject button
TRAY = (58, 57, 58)

m = Model('xbox', 'console')
Y0 = 0.35                                                # the shell's lower edge
XC, ZC, XN, ZN = 16.2, 11.75, 3.65, 13.1                 # the corners; the notch's corners
XE, ZE = 15.6, 12.35                                     # the corners are cut
ZV = 10.1                                                # where the arms end at the sides
VT, NT = 6.45, 9.4                                       # the tips of the side vents (x) and of the notches (z)
top = lambda x, z: 8.6 - 0.044 * abs(x) - 0.041 * abs(z)                       # noqa: E731
RD, RJ = 4.17, 3.43                                      # the dish, the jewel
YR, XR = 6.95, 15.3                                      # the ramps' outer edge

# ---------------------------------------------------------------- the X
arc = [(RD * math.cos(math.radians(a)), RD * math.sin(math.radians(a))) for a in (0, 30, 60, 90)]
arm = [(0, NT), (XN, ZN), (XE, ZE), (XC, ZC), (XC, ZV), (VT, 0)] + arc
for sx in (-1, 1):
    for sz in (-1, 1):
        for t in tri_holes(arm):
            m.polygon([(sx * x, top(x, z), sz * z) for x, z in t], BODY, normal=(0, 1, 0))
        for (xa, za), (xb, zb), n in (((0, NT), (XN, ZN), (-1, 0.8)), ((XC, ZV), (VT, 0), (1, -1))):           # its edges over the notches and the vents
            m.polygon([(sx * xa, top(xa, za) - 0.62, sz * za), (sx * xb, top(xb, zb) - 0.62, sz * zb), (sx * xb, top(xb, zb), sz * zb), (sx * xa, top(xa, za), sz * za)],
                      LINE, normal=(sx * n[0], 0, sz * n[1]))
ring = lambda r, y, n=12: [(r * math.cos(math.radians(a * 360 / n)), y, r * math.sin(math.radians(a * 360 / n))) for a in range(n)]          # noqa: E731
o, i0 = [(x, top(x, z), z) for x, _, z in ring(RD, 0)], ring(RJ + 0.12, 8.05)
for k in range(12):
    j = (k + 1) % 12
    mx, mz = o[k][0] + o[j][0], o[k][2] + o[j][2]
    m.polygon([o[k], o[j], i0[j], i0[k]], PLATE, normal=(-mx * 0.1, 1, -mz * 0.1))
j0, j1 = ring(RJ + 0.12, 8.05), ring(RJ - 0.15, 8.5)
for k in range(12):
    j = (k + 1) % 12
    m.polygon([j0[k], j0[j], j1[j], j1[k]], JEWEL2, normal=(j0[k][0] + j0[j][0], 1, j0[k][2] + j0[j][2]))
m.polygon(j1, JEWEL, normal=(0, 1, 0))

# ---------------------------------------------------------------- the ramps and the sides, with the fins over both
FW, FP = 0.46, 0.955                                       # a fin's width, their pitch
for s in (-1, 1):
    y1 = top(VT, 0) - 0.55
    m.polygon([(s * VT, y1, 0), (s * XR, YR, 9.2), (s * XR, YR, -9.2)], LINE, normal=(0, 1, 0))
    w = (right if s > 0 else left)(m, s * XR)
    w.rect(-9.7, 0.2, 9.7, YR, LINE, 0)
    slope = lambda x: y1 + (YR - y1) * (x - VT) / (XR - VT) + 0.24             # noqa: E731
    for k in range(-9, 10):
        z = k * FP
        za, zb = z - FW / 2, z + FW / 2
        xa, xb = (VT + 0.12 + abs(v) * (XC - VT) / ZV for v in (za, zb))
        m.polygon([(s * xa, slope(xa), za), (s * xb, slope(xb), zb), (s * (XR + 0.24), slope(XR), zb), (s * (XR + 0.24), slope(XR), za)], FIN, normal=(0, 1, 0))
        w.rect(-s * z - FW / 2, 0.15, -s * z + FW / 2, slope(XR), FIN, 0.24)
    for z in (-1, 1):                                    # the corner blocks
        P = [(XE, ZE), (XC, ZC), (XC, ZV), (XR, 9.45)]
        for (xa, za), (xb, zb), n in zip(P, P[1:], ((1, 1), (1, 0), (0.6, -1))):
            m.polygon([(s * xa, Y0, z * za), (s * xb, Y0, z * zb), (s * xb, top(xb, zb) - (0.6 if xb == XR else 0), z * zb), (s * xa, top(xa, za), z * za)],
                      BODY, normal=(s * n[0], 0, z * n[1]))
    (right if s > 0 else left)(m, s * 14.9).rect(-12.4, 0, 12.4, Y0 + 0.02, LINE, 0)

# ---------------------------------------------------------------- the front
L = math.hypot(XE - XN, ZN - ZE)
fl, fr = Plane(m, (-XE, 0, ZE), (XE - XN, 0, ZN - ZE), (0, 1, 0)), Plane(m, (XN, 0, ZN), (XE - XN, 0, ZE - ZN), (0, 1, 0))
la = lambda x: (x + XE) * L / (XE - XN)                  # noqa: E731  a place along each
ra = lambda x: (x - XN) * L / (XE - XN)                  # noqa: E731
G0, G1 = 5.25, 6.6                                       # the two grooves
XT = -12.85                                              # the drive's front starts here
YA, YB = top(XN, ZN), top(XE, ZE)
fl.sheet([(0, Y0), (L, Y0), (L, G0), (la(XT), G0), (la(XT), G1), (L, G1), (L, YA), (0, YB)], [], BODY)
fr.poly([(0, Y0), (L, Y0), (L, YB), (0, YA)], BODY)
ZK = 12.55                                               # the column
f = front(m, ZK)
YL = 7.6
f.sheet([(-XN, Y0), (XN, Y0), (XN, YL), (-XN, YL), (-XN, G1), (0, G1), (0, G0), (-XN, G0)], [], BODY)
m.polygon([(-XN, YL, ZK), (XN, YL, ZK), (0, YL + 0.04, NT)], PLATE, normal=(0, 1, 0))
for s in (-1, 1):                                        # the panels' ends beside it
    e = (right if s < 0 else left)(m, s * XN)
    a0, a1 = (-ZN, -ZK) if s < 0 else (ZK, ZN)
    for y0, y1 in ((Y0, G0), (G1, YA)) if s < 0 else ((Y0, YA),):
        e.rect(a0, y0, a1, y1, LINE, 0)
for y in (G0, G1):
    fl.rect(0, y - 0.05, la(XT), y + 0.05, LINE)
    fl.rect(la(XT), y - 0.02 if y == G1 else y - 0.1, L, y + 0.1 if y == G1 else y + 0.02, LINE)
    fr.rect(0, y - 0.05, L, y + 0.05, LINE)
    f.rect(-XN, y - 0.05 if y == G0 else y, XN, y + (0 if y == G0 else 0.05), LINE)
fl.poly([(0, YB - 0.13), (L, YA - 0.13), (L, YA), (0, YB)], EDGE, 0.02)        # the lit upper edge
fr.poly([(0, YA - 0.13), (L, YB - 0.13), (L, YB), (0, YA)], EDGE, 0.02)
f.rect(-XN, YL - 0.1, XN, YL, EDGE)
for q, at in ((fl, la(-9.4)), (fl, la(-5.85)), (fr, ra(5.85)), (fr, ra(9.4))):                   # the four ports
    q.poly([(at - 0.75, 1.1), (at + 0.75, 1.1), (at + 1.2, 1.5), (at + 1.2, 2.0), (at + 0.75, 2.4), (at - 0.75, 2.4), (at - 1.2, 2.0), (at - 1.2, 1.5)], LINE)
    q.rect(at - 0.65, 1.55, at + 0.65, 1.8, EDGE, 0.04)
f.disc(0, 3.55, 1.0, RING, 0.02, seg=10)
f.stud(0, 3.55, 0.78, 0.16, METAL, seg=10, base=0.03, inset=0.1)
f.disc(0, 1.6, 0.62, LINE, 0.02, seg=8)
f.stud(0, 1.6, 0.46, 0.12, METAL, seg=8, base=0.03, inset=0.08)
front(m, 12.0).rect(-14.9, 0, 14.9, Y0 + 0.02, LINE, 0)

# ---------------------------------------------------------------- the drive: the tunnel, and the tray that comes out
ZT0 = -1.0
zl = lambda x: ZE + (x + XE) * (ZN - ZE) / (XE - XN)      # noqa: E731  the left panel's face
mouth = [(XT, zl(XT)), (-XN, ZN), (-XN, ZK), (0, ZK), (0, ZT0), (XT, ZT0)]
for y, n in ((G0, 1), (G1, -1)):
    m.polygon([(x, y, z) for x, z in mouth], LINE, normal=(0, n, 0))
m.polygon([(XT, G0, zl(XT)), (XT, G1, zl(XT)), (XT, G1, ZT0), (XT, G0, ZT0)], LINE, normal=(1, 0, 0))
m.polygon([(0, G0, ZK), (0, G1, ZK), (0, G1, ZT0), (0, G0, ZT0)], LINE, normal=(-1, 0, 0))
m.polygon([(XT, G0, ZT0), (0, G0, ZT0), (0, G1, ZT0), (XT, G1, ZT0)], LINE, normal=(0, 0, 1))
XD, ZD = -6.42, 5.95                                     # the disc's middle, tray in
with m.part('tray'):
    b0, b1, x1 = G0 + 0.06, G1 - 0.06, -0.06
    YT = 5.72
    fl.rect(la(XT) + 0.06, b0, L, b1, PLATE, 0)          # the front: the plate, its end, the column's half
    right(m, -XN).rect(-ZN, b0, -ZK, b1, LINE, 0)
    f.rect(-XN, b0, x1, b1, PLATE, 0)
    fl.rect(la(-11.9), 5.65, la(-6.6), 6.15, METAL, 0.02)                      # where the name stands
    zl = lambda x: ZE + (x + XE) * (ZN - ZE) / (XE - XN)                       # noqa: E731
    m.polygon([(XT + 0.06, b1, zl(XT)), (-XN, b1, ZN), (-XN, b1, ZK), (x1, b1, ZK), (x1, b1, 12.2), (XT + 0.06, b1, 12.2)], TRAY, normal=(0, 1, 0))
    m.polygon([(XT + 0.06, YT, 12.2), (x1, YT, 12.2), (x1, b1, 12.2), (XT + 0.06, b1, 12.2)], TRAY, normal=(0, 0, -1))
    m.polygon([(x1, b0, ZK), (x1, b0, 12.2), (x1, b1, 12.2), (x1, b1, ZK)], TRAY, normal=(1, 0, 0))
    u = level(m, YT)
    u.rect(XT + 0.25, -12.2, -0.25, 0.4, TRAY, 0)
    u.disc(XD, -ZD, 6.15, LINE, 0.02, seg=14)
    u.disc(XD, -ZD, 5.95, PLATE, 0.03, seg=14)
    u.disc(XD, -ZD, 1.9, LINE, 0.045, seg=8)
    for s in (-1, 1):
        x = -0.25 if s > 0 else XT + 0.25
        (right if s > 0 else left)(m, x).rect(*((-12.2, b0, 0.4, YT) if s > 0 else (-0.4, b0, 12.2, YT)), PLATE, 0)
    m.polygon([(XT + 0.25, b0, -0.4), (-0.25, b0, -0.4), (-0.25, YT, -0.4), (XT + 0.25, YT, -0.4)], PLATE, normal=(0, 0, -1))

# ---------------------------------------------------------------- the back
bl, br = Plane(m, (XE, 0, -ZE), (XN - XE, 0, ZE - ZN), (0, 1, 0)), Plane(m, (-XN, 0, -ZN), (XN - XE, 0, ZN - ZE), (0, 1, 0))
bl.poly([(0, Y0), (L, Y0), (L, YA), (0, YB)], BODY)
br.poly([(0, Y0), (L, Y0), (L, YB), (0, YA)], BODY)
k = back(m, -ZK - 0.35)
k.rect(-XN, Y0, XN, 6.6, BODY, 0)
k.rect(-XN, 6.6, XN, YL, PLATE, 0)
m.polygon([(-XN, YL, -ZK - 0.35), (XN, YL, -ZK - 0.35), (0, YL + 0.04, -NT)], PLATE, normal=(0, 1, 0))
for y in (4.0, 4.75, 5.5, 6.25):
    bl.rect(L - 8.4, y, L, y + 0.4, LINE)
    br.rect(0, y, 8.4, y + 0.4, LINE)
    k.rect(-XN, y, XN, y + 0.25, LINE)
for i in range(4):
    bl.rect(L - 4.3, 0.75 + i * 0.75, L - 0.3, 1.15 + i * 0.75, METAL)
bl.rect(L - 7.9, 1.2, L - 5.3, 2.8, LINE)
k.rect(0.6, 1.2, 3.6, 2.3, LINE)
br.rect(5.6, 1.1, 7.2, 2.7, METAL)
br.rect(5.85, 1.4, 6.95, 2.4, LINE, 0.04)
back(m, -12.0).rect(-14.9, 0, 14.9, Y0 + 0.02, LINE, 0)
even(m, BODY, TRAY)


if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    OUT, y = 13.6, YT + 0.13
    print(save_system('xbox', [30, 28], [((XD, y + 11.0, ZD + OUT + 14.0), (-72, 0, 0)), ((XD, y + 2.5, ZD + OUT + 6.0), (-90, 0, 0)), ((XD, y, ZD + OUT + 6.0), (-90, 0, 0)),
                                         ((XD, y, ZD + 6.0), (-90, 0, 0))],
                      parts={'tray': {'slide': [0, 0, OUT]}},
                      steps=[{'time': 0.4, 'open': ['tray']}, {'time': 0.75, 'media': [0, 2]}, {'time': 0.5, 'close': ['tray'], 'media': [2, 3]}]))
