# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64: low-poly console model.

Real size about 26.0 x 7.3 x 19.0 cm (w x h x d). From photos (Wikimedia
Commons):
  * a charcoal grey body with big rounded plan corners (the back ones the
    rounder); a low base deck all round, with a bevelled shoulder
  * the raised centre "hump" in the middle and back of the top, curving down
    to the deck, carrying the cartridge slot on its flat top (the slot is a
    broad opening, cartridge label to the front, with a low rim)
  * in front of the hump on the low deck: the memory expansion cover in the
    middle, the power slider on the left, the reset button on the right
  * the four controller ports side by side in the front face, each with a
    little colour mark above
Moving parts: the two spring dust flaps in the slot (flap_front,
flap_back), hinged on the long edges of the opening just under the top,
swinging down against the cavity walls.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, _area2

BODY = (70, 70, 74)        # charcoal plastic
SHOULDER = (84, 84, 90)    # bevels, a touch lighter
TOP = (96, 96, 102)         # top of the hump and the deck
DARK = (30, 30, 34)        # ports, recesses, grooves
VOID = (8, 8, 10)          # inside the slot
FLAP = (52, 52, 56)        # dust flaps
COVER = (92, 92, 98)       # expansion pak cover
LIGHT = (178, 178, 184)    # power slider knob, reset button
RED = (200, 40, 44)
BLUE = (50, 90, 200)
GREEN = (50, 160, 70)
YELLOW = (230, 190, 40)

W, D = 26.0, 19.0
X0, X1, ZB, ZF = -W / 2, W / 2, -D / 2, D / 2

m = Model('n64', 'console')


def plan(x0, x1, z0, z1, rb, rf, seg=3):
    """Rounded plan outline (x, z): front right, front left, back left, back right."""
    pts = []
    for cx, cz, r, a0 in ((x1 - rf, z1 - rf, rf, 0), (x0 + rf, z1 - rf, rf, 90),
                          (x0 + rb, z0 + rb, rb, 180), (x1 - rb, z0 + rb, rb, 270)):
        for s in range(seg + 1):
            a = math.radians(a0 + 90.0 * s / seg)
            pts.append((cx + r * math.cos(a), cz + r * math.sin(a)))
    return pts


def shrink(args, s, seg):
    x0, x1, z0, z1, rb, rf = args
    return plan(x0 + s, x1 - s, z0 + s, z1 - s, max(rb - s, 0.3), max(rf - s, 0.3), seg)


def ccw(pts):
    return pts if _area2([(x, -z) for x, z in pts]) >= 0 else pts[::-1]


def loft(a, ya, b, yb, color):
    """Side band from outline a (height ya) up to outline b (height yb)."""
    a, b = ccw(a), ccw(b)
    out = []
    n = len(a)
    for i in range(n):
        j = (i + 1) % n
        out += m.quad((a[i][0], ya, a[i][1]), (a[j][0], ya, a[j][1]),
                      (b[j][0], yb, b[j][1]), (b[i][0], yb, b[i][1]), color)
    return out


def clip(poly, fn):
    """Sutherland-Hodgman: keep the part where fn(p) >= 0 (fn linear)."""
    out = []
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]
        fa, fb = fn(a), fn(b)
        if fa >= 0:
            out.append(a)
        if fa * fb < 0:
            t = fa / (fa - fb)
            out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    return out


# ------------------------------------------------------------ the base
SEG = 3
BASE = (X0, X1, ZB, ZF, 4.2, 2.4)
Y_SH, Y_DECK = 3.3, 4.0
base_lo = plan(*BASE, seg=SEG)
base_sh = shrink(BASE, 0.0, SEG)
base_top = shrink(BASE, 0.8, SEG)
loft(base_lo, 0.0, base_sh, Y_SH, BODY)
loft(base_sh, Y_SH, base_top, Y_DECK, SHOULDER)

# ------------------------------------------------------------ the hump
HUMP = (-9.4, 9.4, -8.2, 4.9, 3.8, 3.0)
HS = 2
Y_TOP = 7.3
Y_MID = 6.0
h0 = shrink(HUMP, 0.0, HS)

# the deck: the base top with the hump's footprint cut out (the cavity runs
# under the hump, so no plate may cross it)
hx0, hx1, hz0, hz1 = HUMP[:4]
deck = ccw(base_top)
for fn in (lambda p: hx0 - p[0], lambda p: p[0] - hx1):                                  # left, right
    m.polygon([(x, Y_DECK, z) for x, z in clip(deck, fn)], TOP, normal=(0, 1, 0))
band = clip(clip(deck, lambda p: p[0] - hx0), lambda p: hx1 - p[0])
for fn in (lambda p: hz0 - p[1], lambda p: p[1] - hz1):                                  # back, front
    m.polygon([(x, Y_DECK, z) for x, z in clip(band, fn)], TOP, normal=(0, 1, 0))
for (cx, cz), arc in (((hx1, hz1), h0[0:3]), ((hx0, hz1), h0[3:6]), ((hx0, hz0), h0[6:9]), ((hx1, hz0), h0[9:12])):
    m.polygon([(cx, Y_DECK, cz)] + [(x, Y_DECK, z) for x, z in arc], TOP, normal=(0, 1, 0))
h1 = shrink(HUMP, 0.55, HS)
h2 = shrink(HUMP, 1.35, HS)
loft(h0, Y_DECK, h1, Y_MID, SHOULDER)
loft(h1, Y_MID, h2, Y_TOP, SHOULDER)

# the slot (plan): broad opening for the 11.6 x 1.9 cartridge
SX0, SX1 = -6.05, 6.05
SZ = -1.8
SZ0, SZ1 = SZ - 1.15, SZ + 1.15
Y_FLOOR = 3.3
top = ccw(h2)
for fn in (lambda p: SZ0 - p[1],                                                  # behind the slot
           lambda p: p[1] - SZ1):                                                 # in front of it
    poly = clip(top, fn)
    if len(poly) >= 3:
        m.polygon([(x, Y_TOP, z) for x, z in poly], TOP, normal=(0, 1, 0))
mid = clip(clip(top, lambda p: p[1] - SZ0), lambda p: SZ1 - p[1])
for fn in (lambda p: SX0 - p[0], lambda p: p[0] - SX1):
    poly = clip(mid, fn)
    if len(poly) >= 3:
        m.polygon([(x, Y_TOP, z) for x, z in poly], TOP, normal=(0, 1, 0))

# low rim round the opening
RW, RH = 0.45, 0.22
Y_RIM = Y_TOP + RH
m.box(SX0 - RW, Y_TOP, SZ0 - RW, SX1 + RW, Y_RIM, SZ0, SHOULDER, faces={'bottom': None})
m.box(SX0 - RW, Y_TOP, SZ1, SX1 + RW, Y_RIM, SZ1 + RW, SHOULDER, faces={'bottom': None})
m.box(SX0 - RW, Y_TOP, SZ0, SX0, Y_RIM, SZ1, SHOULDER, faces={'bottom': None, 'front': None, 'back': None})
m.box(SX1, Y_TOP, SZ0, SX1 + RW, Y_RIM, SZ1, SHOULDER, faces={'bottom': None, 'front': None, 'back': None})

# cavity: walls (inward facing) and floor
m.quad((SX1, Y_FLOOR, SZ1), (SX0, Y_FLOOR, SZ1), (SX0, Y_TOP, SZ1), (SX1, Y_TOP, SZ1), VOID)   # front wall faces -z
m.quad((SX0, Y_FLOOR, SZ0), (SX1, Y_FLOOR, SZ0), (SX1, Y_TOP, SZ0), (SX0, Y_TOP, SZ0), VOID)   # back wall faces +z
m.quad((SX0, Y_FLOOR, SZ1), (SX0, Y_FLOOR, SZ0), (SX0, Y_TOP, SZ0), (SX0, Y_TOP, SZ1), VOID)   # left wall faces +x
m.quad((SX1, Y_FLOOR, SZ0), (SX1, Y_FLOOR, SZ1), (SX1, Y_TOP, SZ1), (SX1, Y_TOP, SZ0), VOID)   # right wall faces -x
m.quad((SX0, Y_FLOOR, SZ1), (SX1, Y_FLOOR, SZ1), (SX1, Y_FLOOR, SZ0), (SX0, Y_FLOOR, SZ0), VOID)  # floor faces +y

# dust flaps, closed: thin plates just under the top, meeting in the middle
FT = 0.08
Y_FL = Y_TOP - 0.18
FX0, FX1 = SX0 + 0.05, SX1 - 0.05
PZ_F, PZ_B = SZ1 - 0.06, SZ0 + 0.06       # hinge lines (just inside the walls)
with m.part('flap_front'):
    m.box(FX0, Y_FL - FT, SZ + 0.02, FX1, Y_FL, PZ_F, FLAP)
with m.part('flap_back'):
    m.box(FX0, Y_FL - FT, PZ_B, FX1, Y_FL, SZ - 0.02, FLAP)

# ------------------------------------------------------------ the front deck
# memory expansion cover (middle, in front of the hump)
CVX, CZ0, CZ1, CVH = 3.5, 5.7, 8.1, 0.14
m.box(-CVX, Y_DECK, CZ0, CVX, Y_DECK + CVH, CZ1, COVER, faces={'bottom': None})
m.decal_xz([(-CVX + 0.5, CZ1 - 0.35), (CVX - 0.5, CZ1 - 0.35), (CVX - 0.5, CZ1 - 0.65), (-CVX + 0.5, CZ1 - 0.65)],
           Y_DECK + CVH, DARK, lift=0.02)               # the finger grip
# power slider: a long slot with its light knob
m.decal_xz([(-9.2, 6.0), (-5.2, 6.0), (-5.2, 7.7), (-9.2, 7.7)], Y_DECK, DARK, lift=0.02)
m.box(-8.9, Y_DECK, 6.2, -7.3, Y_DECK + 0.5, 7.5, LIGHT, faces={'bottom': None})
m.decal_xz([(-8.7, 6.4), (-7.5, 6.4), (-7.5, 6.55), (-8.7, 6.55)], Y_DECK + 0.5, RED, lift=0.02)
# reset button
m.decal_xz([(6.0 + 1.05 * math.cos(a * math.pi / 4), 6.9 + 1.05 * math.sin(a * math.pi / 4)) for a in range(8)],
           Y_DECK, DARK, lift=0.02)
m.cylinder(6.0, 6.9, 0.8, Y_DECK, Y_DECK + 0.45, LIGHT, segments=8, bottom=False)

# ------------------------------------------------------------ front face: four controller ports
for k, col in enumerate((BLUE, GREEN, YELLOW, RED)):
    px = (-8.1, -2.7, 2.7, 8.1)[k]
    w = 1.85
    m.decal_xy([(px - w, 0.9), (px + w, 0.9), (px + w, 2.1), (px + w - 0.5, 2.5),
                (px - w + 0.5, 2.5), (px - w, 2.1)], ZF, DARK)
    m.decal_xy([(px - 1.3, 1.1), (px + 1.3, 1.1), (px + 1.3, 1.9), (px - 1.3, 1.9)], ZF, VOID, lift=0.04)
    m.decal_xy([(px - 0.9, 3.0), (px + 0.9, 3.0), (px + 0.9, 3.3), (px - 0.9, 3.3)], ZF, col)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print('slot centre x 0 z %.2f, opening %.2f x %.2f, top %.2f, floor %.2f' % (SZ, SX1 - SX0, SZ1 - SZ0, Y_TOP, Y_FLOOR))
    print('flap pivots: front (0, %.3f, %.3f) back (0, %.3f, %.3f)' % (Y_FL - FT / 2, PZ_F, Y_FL - FT / 2, PZ_B))
