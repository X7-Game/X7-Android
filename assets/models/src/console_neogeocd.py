# SPDX-License-Identifier: GPL-3.0-or-later
"""Neo Geo CD, the first one, with the front tray (SNK, 1994), low-poly, front
to +Z.

33.4 x 10.05 x 28.4 cm. Width and height from the straight back view Commons
"Neo-Geo-CD-FL-Flat-Back.jpg", depth from "-FL-FL.jpg" and "-FL-FR.jpg", both
fitted (2.1 pixels off in 1600); the scale so that the tray takes a disc.
Signature features, in this order:
  * the shape: a low broad body whose top half is bevelled in all round, its
    corners rounded, on four big feet with a gap between them on every side
  * the large raised plate on top with the cream badge, flush with the back
  * the disc drawer in the middle of the front: it takes in part of the
    bevel; gold lettering
  * the round lilac POWER button on the bevel at the left
  * two joystick ports on the panel that leans back under the drawer
  * ribs between the feet at the sides, a row of slots in the back's bevel

The drawer comes out; the disc is laid on it, label up, and goes in with it.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, left, level, loft, right, save_system  # noqa: E402

BODY = (66, 65, 66)           # black plastic, lifted so that it shades
LOW = (49, 48, 49)            # the lower shell with the feet
DARK = (24, 24, 24)           # slots, seams, the drawer's tunnel
RIB = (33, 32, 33)
CREAM = (231, 227, 198)       # the badge
GOLD, DIM = (198, 182, 107), (107, 97, 57)
LILAC, RING = (181, 174, 189), (90, 89, 90)
TRAY = (90, 89, 90)
RED, YELLOW, WHITE = (189, 57, 41), (231, 211, 41), (222, 222, 222)

m = Model('neogeocd', 'console')
Y1, Y2, Y3, YL = 5.65, 7.15, 9.6, 10.05                  # seam, the bevel's foot and top, the plate
W, F, B = 16.7, 13.5, -14.9                              # half the width, front, back
W3, F3, B3 = 15.15, 11.9, -13.75                         # the same at the bevel's top


def ring(w, f, b, r, y, n=3):
    """the outline at one height, from the front right corner, counter-clockwise from above"""
    out = []
    for cx, cz, a0 in ((w - r, f - r, 90), (w - r, b + r, 0), (-w + r, b + r, -90), (-w + r, f - r, -180)):
        out += [(cx + r * math.cos(math.radians(a0 - 90 * i / n)), y, cz + r * math.sin(math.radians(a0 - 90 * i / n))) for i in range(n + 1)]
    return out


R1, R3 = 2.0, 1.5
r0, r1, r2, r3 = ring(W - 0.3, F - 0.3, B + 0.2, R1, 0), ring(W, F, B, R1, Y1), ring(W, F, B, R1, Y2), ring(W3, F3, B3, R3, Y3)
for lo, hi, c in ((r0, r1, LOW), (r1, r2, BODY), (r2, r3, BODY)):      # the four corners
    for k in range(4):
        loft(m, lo[4 * k:4 * k + 4], hi[4 * k:4 * k + 4], c, closed=False)

# ---------------------------------------------------------------- the front: the drawer's opening
TX, T0, T1 = 6.46, 4.22, 8.56                            # half its width, bottom, top
bz = lambda y: F - (y - Y2) * (F - F3) / (Y3 - Y2)       # noqa: E731  the bevel's face
FX = W - R1
f = front(m, F)
bev = Plane(m, (0, Y2, F), (1, 0, 0), (0, Y3 - Y2, F3 - F))
LB = math.hypot(Y3 - Y2, F - F3)
tb = (T1 - Y2) * LB / (Y3 - Y2)
foot = Plane(m, (0, 0, F - 0.3), (1, 0, 0), (0, Y1, 0.3))
fl = math.hypot(Y1, 0.3) / Y1
for s in (-1, 1):
    q = [(s * x, y) for x, y in ((TX, T0), (10.4, T0), (11.9, Y1), (FX, Y1), (FX, Y2), (TX, Y2))]
    f.poly(q if s > 0 else q[::-1], BODY)
    q = [(s * x, y * fl) for x, y in ((10.55, 0), (FX - 0.3, 0), (FX, Y1), (11.9, Y1), (10.4, T0))]
    foot.poly(q if s > 0 else q[::-1], LOW)
    m.polygon([(s * 10.4, T0, F), (s * 10.5, 0, F - 0.3), (s * 10.5, 0, F - 3), (s * 10.5, 0.72, F - 1.4)], LOW, normal=(-s, 0, 0))
    m.polygon([(s * TX, T0, F), (s * TX, Y2, F), (s * TX, T1, bz(T1)), (s * TX, T1, -1.6), (s * TX, T0, -1.6)], DARK, normal=(-s, 0, 0))
bev.sheet([(-FX, 0), (-TX, 0), (-TX, tb), (TX, tb), (TX, 0), (FX, 0), (W3 - R3, LB), (-W3 + R3, LB)], [], BODY)
m.polygon([(-TX, T0, F), (TX, T0, F), (TX, T0, -1.6), (-TX, T0, -1.6)], DARK, normal=(0, 1, 0))
m.polygon([(-TX, T1, bz(T1)), (TX, T1, bz(T1)), (TX, T1, -1.6), (-TX, T1, -1.6)], DARK, normal=(0, -1, 0))
m.polygon([(-TX, T0, -1.6), (TX, T0, -1.6), (TX, T1, -1.6), (-TX, T1, -1.6)], DARK, normal=(0, 0, 1))
bev.disc(-10.8, 1.55, 1.25, RING, 0.02, seg=10)          # POWER
bev.stud(-10.8, 1.55, 0.98, 0.2, LILAC, seg=10, inset=0.12)
low = Plane(m, (0, 0.72, F - 1.4), (1, 0, 0), (0, T0 - 0.72, 1.4))     # the panel under the drawer
LL = math.hypot(T0 - 0.72, 1.4)
low.rect(-10.5, 0, 10.5, LL, LOW, 0)
for x in (-4.45, 3.35):                                  # the joystick ports
    low.poly([(x, 1.55), (x + 2.85, 1.55), (x + 2.85, 2.55), (x, 2.55)], RING, 0.01)
    low.poly([(x + 0.2, 1.65), (x + 2.65, 1.65), (x + 2.8, 2.45), (x + 0.05, 2.45)], DARK, 0.02)
    low.rect(x + 0.4, 2.0, x + 2.45, 2.1, GOLD, 0.03)

# ---------------------------------------------------------------- the drawer
ZP, ZD, TH = F - 1.3, 6.0, 5.9                           # its front's back, the disc's middle, the tray
with m.part('drawer'):
    x, y0, y1 = TX - 0.06, T0 + 0.06, T1 - 0.06
    f.rect(-x, y0, x, Y2, BODY, 0)
    bev.rect(-x, 0, x, tb - 0.07, BODY, 0)
    for s in (-1, 1):
        m.polygon([(s * x, y0, F), (s * x, Y2, F), (s * x, y1, bz(y1)), (s * x, y1, ZP), (s * x, y0, ZP)], LOW, normal=(s, 0, 0))
    m.polygon([(-x, y1, bz(y1)), (x, y1, bz(y1)), (x, y1, ZP), (-x, y1, ZP)], LOW, normal=(0, 1, 0))
    back(m, ZP).rect(-x, y0, x, y1, LOW, 0)
    for i in range(7):                                   # the gold lettering's places
        if i == 3:
            f.rect(-0.95, 6.1, -0.75, 6.3, GOLD)
            continue
        a = -3.3 + (i if i < 3 else i - 0.62) * 0.76
        f.rect(a, 5.75, a + 0.6, 6.7 if i in (0, 4) else 6.62, GOLD)
    f.rect(1.82, 5.75, 2.5, 6.62, DIM)
    f.rect(2.6, 5.75, 3.3, 6.62, DIM)
    f.rect(-1.0, 5.4, 1.1, 5.48, WHITE)
    f.rect(-2.4, 5.18, 2.4, 5.26, WHITE)
    f.rect(4.6, 4.5, 5.9, 5.0, WHITE)
    f.rect(4.75, 4.62, 5.75, 4.78, BODY, 0.03)
    p = level(m, TH)
    p.rect(-x + 0.08, -ZP, x - 0.08, 0.9, TRAY, 0)
    p.disc(0, -ZD, 6.15, RIB, 0.01, seg=16)
    p.disc(0, -ZD, 2.0, TRAY, 0.02, seg=8)

# ---------------------------------------------------------------- the top: the raised plate, the badge
t = level(m, Y3)
t.sheet([(x, -z) for x, y, z in r3][::-1] if sum(a[0] * -b[2] - b[0] * -a[2] for a, b in zip(r3, r3[1:] + r3[:1])) < 0 else [(x, -z) for x, y, z in r3], [], BODY)
lo = [(11.35, Y3, 7.3), (11.35, Y3, B3), (-11.35, Y3, B3), (-11.35, Y3, 7.3)]
hi = [(11.0, YL, 6.95), (11.0, YL, B3 + 0.1), (-11.0, YL, B3 + 0.1), (-11.0, YL, 6.95)]
loft(m, lo, hi, BODY)
T = level(m, YL)
T.rect(-11.0, -6.95, 11.0, -B3 - 0.1, BODY, 0)
for a0, b0, a1, b1 in ((-10.6, -6.65, 10.6, -6.57), (-10.6, 12.47, 10.6, 12.55), (-10.6, -6.57, -10.52, 12.47), (10.52, -6.57, 10.6, 12.47)):
    T.rect(a0, b0, a1, b1, DARK, 0.01)
T.rect(-1.6, 1.15, 1.6, 4.35, DARK, 0.01)
T.rect(-1.42, 1.33, 1.42, 4.17, CREAM, 0.02)
T.disc(-0.45, 3.1, 0.55, DARK, 0.03, seg=6)
T.disc(0.45, 3.2, 0.55, DARK, 0.03, seg=6)
T.rect(-0.9, 1.75, 0.9, 1.87, DARK, 0.03)

# ---------------------------------------------------------------- the sides: feet, ribs between them
for s, plane in ((1, right), (-1, left)):
    k = -1 if s > 0 else 1                               # a = -z on the right, z on the left
    u = Plane(m, (s * (W - 0.3), 0, 0), (0, 0, -s), (s * 0.3, Y1, 0))
    q = [(k * z, y * fl) for z, y in ((B + R1 + 0.2, 0), (-9.2, 0), (-9.2, 4.0), (6.4, 4.0), (6.6, 0), (F - R1 - 0.3, 0), (F - R1, Y1), (B + R1, Y1))]
    u.sheet(q if s < 0 else q[::-1], [], LOW)
    plane(m, s * W).rect(min(k * (F - R1), k * (B + R1)), Y1, max(k * (F - R1), k * (B + R1)), Y2, BODY, 0)
    m.polygon([(s * W, Y2, F - R1), (s * W, Y2, B + R1), (s * W3, Y3, B3 + R3), (s * W3, Y3, F3 - R3)], BODY, normal=(s, 0.6, 0))
    v = Plane(m, (s * 15.3, 1.2, 0), (0, 0, -s), (s * 0.7, 2.8, 0))
    v.rect(min(k * 6.5, k * -9.2), 0, max(k * 6.5, k * -9.2), 2.95, RIB, 0)
    for i in range(12):
        c = k * (-8.6 + i * 1.28)
        v.rect(c - 0.3, 0, c + 0.3, 2.9, LOW, 0.03)
    for z, n in ((6.5, -1), (-9.2, 1)):
        m.polygon([(s * 16.55, 4.0, z), (s * 16.4, 0, z), (s * 14.4, 0, z), (s * 14.4, 4.0, z)], LOW, normal=(0, 0, n))

# ---------------------------------------------------------------- the back
bl = Plane(m, (0, 0, B + 0.2), (-1, 0, 0), (0, Y1, -0.2))
bl.sheet([(-FX + 0.3, 0), (-10.6, 0), (-10.4, 0.8), (10.4, 0.8), (10.6, 0), (FX - 0.3, 0), (FX, Y1), (-FX, Y1)], [], LOW)
k = back(m, B)
k.rect(-FX, Y1, FX, Y2, BODY, 0)
bb = Plane(m, (0, Y2, B), (-1, 0, 0), (0, Y3 - Y2, B3 - B))
lb = math.hypot(Y3 - Y2, B3 - B)
bb.poly([(-FX, 0), (FX, 0), (W3 - R3, lb), (-W3 + R3, lb)], BODY)
for i in range(15):                                      # the slots
    bb.rect(-10.0 + i * 1.38, 0.05, -9.35 + i * 1.38, lb - 0.35, DARK)
bl.rect(-8.7, 2.3, -4.0, 4.6, DARK, 0.01)                # the type plate
bl.rect(-6.9, 2.7, -4.4, 3.15, WHITE, 0.02)
bl.rect(-2.5, 2.9, -1.2, 4.1, DARK, 0.01)
bl.disc(2.1, 3.85, 0.85, DARK, 0.01, seg=8)
bl.disc(4.1, 3.65, 0.62, DARK, 0.01, seg=8)
for a, c in ((6.0, YELLOW), (7.5, RED), (9.0, WHITE)):
    bl.disc(a, 3.7, 0.45, c, 0.01, seg=6)
even(m, BODY, LOW, TRAY)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    OUT, y = 13.6, TH + 0.1
    print(save_system('neogeocd', [30, 28], [((0, y + 11.0, ZD + OUT + 14.0), (-72, 0, 0)), ((0, y + 3.2, ZD + OUT + 6.0), (-90, 0, 0)),
                                             ((0, y, ZD + OUT + 6.0), (-90, 0, 0)), ((0, y, ZD + 6.0), (-90, 0, 0))],
                      parts={'drawer': {'slide': [0, 0, OUT]}},
                      steps=[{'time': 0.4, 'open': ['drawer']}, {'time': 0.75, 'media': [0, 2]}, {'time': 0.5, 'close': ['drawer'], 'media': [2, 3]}]))
