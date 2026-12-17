# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64: low-poly console model.

Real size about 26.0 x 7.3 x 19.0 cm (w x h x d). From photos (Wikimedia
Commons, File:Nintendo-64-wController-L.jpg):
  * one soft charcoal grey, rounded all over: a lower body with a broad
    rounded "wing" at each front corner, the four controller ports between
    them in a recessed front face under the overhanging ledge of the top shell
  * the top shell: a low deck, with the broad raised hump that carries the
    cartridge slot near its back (the slot runs left to right) and a row of
    vent slots in the hump's sloping front
  * on the deck in front: the power slider top left, the memory expansion
    cover in the middle, the reset button top right
  * the ports: four small light grey rounded sockets, two left and two right
    of a dark badge panel (no logo)
Moving parts: the two spring dust flaps in the slot (flap_front,
flap_back), hinged on the long edges of the opening just under the top,
swinging down against the cavity walls.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, _area2

BODY = (66, 66, 66)        # charcoal plastic (a grey RGB565 keeps neutral)
PAD = (82, 82, 82)         # the raised pads: reset, slider knob, expansion cover
DARK = (26, 26, 30)        # recesses, badge panel, vents, grooves
INSIDE = (122, 122, 128)   # inside the slot (pale grey, as in the photos)
FLAP = (150, 150, 156)        # dust flaps
LIGHT = (176, 176, 182)    # port sockets
FOOT = (34, 34, 38)        # feet

W, D = 26.0, 19.0
X0, X1, ZB = -W / 2, W / 2, -D / 2

m = Model('n64', 'console')


def arc(cx, cz, r, a0, a1, n):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cz + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def plan(x0, x1, z0, z1, rb, rf, seg=3):
    """Rounded plan outline (x, z): front right, front left, back left, back right."""
    pts = []
    for cx, cz, r, a0 in ((x1 - rf, z1 - rf, rf, 0), (x0 + rf, z1 - rf, rf, 90),
                          (x0 + rb, z0 + rb, rb, 180), (x1 - rb, z0 + rb, rb, 270)):
        pts += arc(cx, cz, r, a0, a0 + 90, seg)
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


def oval(cx, cz, rx, rz, n=8):
    return [(cx + rx * math.cos(2 * math.pi * i / n), cz + rz * math.sin(2 * math.pi * i / n)) for i in range(n)]


# ------------------------------------------------------------ the lower body, with its front wings
Y_LO = 3.2                       # top of the lower body = bottom of the shell
ZR = 7.8                         # the recessed front face (ports)
WX, WZ = 9.9, 9.4                # the wing: inner x, front z
low = []
low += arc(8.0, ZB + 5.0, 5.0, 270, 360, 3)                 # back right
low += arc(X1 - 3.1, WZ - 3.1, 3.1, 0, 90, 3)               # front right wing
low += [(WX - 0.6, ZR + 0.4), (WX - 1.0, ZR)]
low += [(-(WX - 1.0), ZR), (-(WX - 0.6), ZR + 0.4)]
low += [(-x, z) for x, z in reversed(arc(X1 - 3.1, WZ - 3.1, 3.1, 0, 90, 3))]    # front left wing
low += [(-x, z) for x, z in reversed(arc(8.0, ZB + 5.0, 5.0, 270, 360, 3))]      # back left
low = ccw(low)
m.prism(low, 0.0, Y_LO, BODY, top=BODY, bottom=False)

# feet (dark rounded lumps under the wings, just visible)
# (left out: the underside is not seen from the frontend's cameras)

# ------------------------------------------------------------ the top shell
SEG = 3
L0 = (X0 + 0.7, X1 - 0.7, ZB + 0.3, 8.6, 5.0, 4.2)
Y_SH, Y_DECK = 4.3, 4.9
l0 = plan(*L0, seg=SEG)
l1 = shrink(L0, 0.4, SEG)
l2 = shrink(L0, 1.0, SEG)
loft(l0, Y_LO, l1, Y_SH, BODY)
loft(l1, Y_SH, l2, Y_DECK, BODY)

# the hump: stages (y, x half width, back z, front z, back radius, front radius)
Y_TOP = 7.3
HSTAGES = [(Y_DECK, 10.6, -7.7, 4.0, 4.5, 3.0), (6.5, 9.9, -7.3, 2.2, 4.2, 3.0), (Y_TOP, 9.0, -6.7, 0.4, 3.6, 2.5)]
HS = 2
rings = [(y, plan(-hx, hx, zb, zf, rb, rf, HS)) for y, hx, zb, zf, rb, rf in HSTAGES]
for (ya, a), (yb, b) in zip(rings, rings[1:]):
    loft(a, ya, b, yb, BODY)
h0, h2 = rings[0][1], rings[-1][1]

# the deck: the shell's top with the hump's footprint cut out (the slot cavity
# runs under the hump, so no plate may cross it)
hx = HSTAGES[0][1]
hz0, hz1 = HSTAGES[0][2], HSTAGES[0][3]
deck = ccw(l2)
for fn in (lambda p: -hx - p[0], lambda p: p[0] - hx):                                   # left, right
    poly = clip(deck, fn)
    if len(poly) >= 3:
        m.polygon([(x, Y_DECK, z) for x, z in poly], BODY, normal=(0, 1, 0))
band = clip(clip(deck, lambda p: p[0] + hx), lambda p: hx - p[0])
for fn in (lambda p: hz0 - p[1], lambda p: p[1] - hz1):                                  # back, front
    poly = clip(band, fn)
    if len(poly) >= 3:
        m.polygon([(x, Y_DECK, z) for x, z in poly], BODY, normal=(0, 1, 0))
for (cx, cz), arc_pts in (((hx, hz1), h0[0:3]), ((-hx, hz1), h0[3:6]), ((-hx, hz0), h0[6:9]), ((hx, hz0), h0[9:12])):
    m.polygon([(cx, Y_DECK, cz)] + [(x, Y_DECK, z) for x, z in arc_pts], BODY, normal=(0, 1, 0))

# ------------------------------------------------------------ the slot (near the back of the hump)
SX0, SX1 = -6.05, 6.05
SZ = -4.0
SZ0, SZ1 = SZ - 1.15, SZ + 1.15
Y_FLOOR = 3.3
top = ccw(h2)
for fn in (lambda p: SZ0 - p[1], lambda p: p[1] - SZ1):                                  # behind / in front of the slot
    poly = clip(top, fn)
    if len(poly) >= 3:
        m.polygon([(x, Y_TOP, z) for x, z in poly], BODY, normal=(0, 1, 0))
mid = clip(clip(top, lambda p: p[1] - SZ0), lambda p: SZ1 - p[1])
for fn in (lambda p: SX0 - p[0], lambda p: p[0] - SX1):
    poly = clip(mid, fn)
    if len(poly) >= 3:
        m.polygon([(x, Y_TOP, z) for x, z in poly], BODY, normal=(0, 1, 0))

# cavity: walls (inward facing) and floor
m.quad((SX1, Y_FLOOR, SZ1), (SX0, Y_FLOOR, SZ1), (SX0, Y_TOP, SZ1), (SX1, Y_TOP, SZ1), INSIDE)   # front wall faces -z
m.quad((SX0, Y_FLOOR, SZ0), (SX1, Y_FLOOR, SZ0), (SX1, Y_TOP, SZ0), (SX0, Y_TOP, SZ0), INSIDE)   # back wall faces +z
m.quad((SX0, Y_FLOOR, SZ1), (SX0, Y_FLOOR, SZ0), (SX0, Y_TOP, SZ0), (SX0, Y_TOP, SZ1), DARK)     # left wall faces +x
m.quad((SX1, Y_FLOOR, SZ0), (SX1, Y_FLOOR, SZ1), (SX1, Y_TOP, SZ1), (SX1, Y_TOP, SZ0), DARK)     # right wall faces -x
m.quad((SX0, Y_FLOOR, SZ1), (SX1, Y_FLOOR, SZ1), (SX1, Y_FLOOR, SZ0), (SX0, Y_FLOOR, SZ0), DARK)  # floor faces +y

# dust flaps, closed: thin plates just under the top, meeting in the middle
FT = 0.08
Y_FL = Y_TOP - 0.18
FX0, FX1 = SX0 + 0.05, SX1 - 0.05
PZ_F, PZ_B = SZ1 - 0.06, SZ0 + 0.06       # hinge lines (just inside the walls)
with m.part('flap_front'):
    m.box(FX0, Y_FL - FT, SZ + 0.02, FX1, Y_FL, PZ_F, FLAP)
with m.part('flap_back'):
    m.box(FX0, Y_FL - FT, PZ_B, FX1, Y_FL, SZ - 0.02, FLAP)

# ------------------------------------------------------------ vents: a row of slots on the hump's sloping front
VZ0, VZ1 = 0.75, 2.0                      # on the upper slope (z 2.2 -> 0.4, y 6.5 -> 7.3)
SL = 0.8 / 1.8


def yv(z):
    return 6.5 + (2.2 - z) * SL


nl = math.sqrt(1 + SL * SL)
nrm = (0, 1 / nl, SL / nl)
for k in range(16):
    xc = -6.0 + 0.8 * k
    pts = [(xc - 0.14, VZ1), (xc + 0.14, VZ1), (xc + 0.14, VZ0), (xc - 0.14, VZ0)]
    m.polygon([(x, yv(z) + 0.03 * nrm[1], z + 0.03 * nrm[2]) for x, z in pts], DARK, normal=nrm)

# ------------------------------------------------------------ the deck in front: slider, cover, reset
# memory expansion cover (middle): a raised trapezoid plate
cover = [(-2.3, 5.0), (2.3, 5.0), (3.5, 6.3), (3.0, 7.0), (-3.0, 7.0), (-3.5, 6.3)]
m.prism(cover, Y_DECK, Y_DECK + 0.14, PAD, bottom=False)
m.decal_xz([(-1.2, 6.5), (1.2, 6.5), (1.2, 6.7), (-1.2, 6.7)], Y_DECK + 0.14, DARK, lift=0.02)   # finger grip
# power slider (top left): a recessed track with its knob
m.decal_xz(oval(-7.7, 6.1, 2.0, 0.95), Y_DECK, DARK, lift=0.02)
m.box(-8.7, Y_DECK, 5.65, -7.2, Y_DECK + 0.45, 6.55, PAD, faces={'bottom': None})
for gx in (-8.35, -7.95, -7.55):
    m.decal_xz([(gx, 5.75), (gx + 0.14, 5.75), (gx + 0.14, 6.45), (gx, 6.45)], Y_DECK + 0.45, DARK, lift=0.02)
# reset button (top right): a raised rounded pad in a recess
m.decal_xz(oval(7.4, 6.1, 1.7, 1.05), Y_DECK, DARK, lift=0.02)
m.prism(oval(7.4, 6.1, 1.35, 0.8), Y_DECK, Y_DECK + 0.4, PAD, bottom=False)

# ------------------------------------------------------------ the front face: ports and the badge panel
ZP = ZR + 0.02
m.decal_xy([(-2.0, 0.55), (2.0, 0.55), (2.0, 2.65), (-2.0, 2.65)], ZR, DARK)          # the dark badge panel
for px in (-7.0, -3.6, 3.6, 7.0):
    c = [(px + 1.3 * math.cos(a), 1.65 + 1.2 * math.sin(a)) for a in [i * math.pi / 4 + math.pi / 8 for i in range(8)]]
    m.decal_xy(c, ZR, LIGHT, lift=0.03)
    for dx in (-0.55, 0.0, 0.55):                                                     # the three slots
        m.decal_xy([(px + dx - 0.11, 1.2), (px + dx + 0.11, 1.2), (px + dx + 0.11, 2.1), (px + dx - 0.11, 2.1)],
                   ZR, DARK, lift=0.05)

# ------------------------------------------------------------ side vents (low on both sides, towards the back)
for sx in (-1, 1):
    for k in range(4):
        y = 0.95 + 0.45 * k
        m.polygon([(sx * (X1 + 0.02), y, 1.5), (sx * (X1 + 0.02), y + 0.2, 1.5),
                   (sx * (X1 + 0.02), y + 0.2, -4.0), (sx * (X1 + 0.02), y, -4.0)], DARK, normal=(sx, 0, 0))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print('slot centre x 0 z %.2f, opening %.2f x %.2f, top %.2f, floor %.2f' % (SZ, SX1 - SX0, SZ1 - SZ0, Y_TOP, Y_FLOOR))
    print('flap pivots: front (0, %.3f, %.3f) back (0, %.3f, %.3f)' % (Y_FL - FT / 2, PZ_F, Y_FL - FT / 2, PZ_B))
