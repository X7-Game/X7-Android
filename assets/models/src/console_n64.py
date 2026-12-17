# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64 (NUS-001), charcoal. Real size about 26 x 18.6 x 7.3 cm.

Built from measurements on photos (Wikimedia Commons, kept in the reference
folder): N64-Console-Bottom.jpg (the plan, read on a 20 px grid at 35.1 px
per cm: 913 px across the lobes = 26.0 cm), Nintendo-64-Console-FL / -FR
(heights, read against the 5.1 cm lobes and the controller sockets; camera
pitch about 29 degrees, from the lobes' bottom ellipses), N64-front.jpg (the
deck seen from above: slot, vents, expansion cover, power, reset), BL / BR
and "Nintendo 64 with NUS-006 (JPN) rear view 20210313.jpg" (the top seen
from behind: the slot's trough, the back band, the shoulders).

The shape, from the bottom up:
  * a thick lower body, 4 cm at the front, with two big round LOBES at the
    front corners that bulge 1.6 cm past the sides; between them the front
    face is set back (four light grey controller sockets, a dark badge
    panel), under the overhanging lip of the top
  * the top shell: low WINGS over the lobes, the deck stepping up behind
    them; the deck is a SADDLE - high SHOULDERS left and right of the slot
    (7.3 cm), the front deck sloping down to the front lip (5 cm)
  * the cartridge slot is NOT on a hump: it sits at the bottom of a sunken
    TROUGH (floor 5.0 cm, below the expansion cover in front of it). The
    trough's front wall is the vent slope, rising forward to an arch-shaped
    crest; its back wall rises to the back band (6.3 cm); its ends rise to
    the shoulders
  * the whole outer surface is one tube of matching rings (13 stations per
    half, the same in every ring), from the floor up the walls, over the
    deck, down into the trough and the slot

Moving parts: the slot's two spring dust flaps (flap_front, flap_back),
closed flush under the trough floor, hinged on the slot's long edges and
swinging down (systems/n64.json). No logos or text.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, _area2  # noqa: E402

# RGB565-neutral greys
BODY = (66, 66, 66)        # the charcoal plastic
PAD = (82, 82, 82)         # the expansion cover, power knob, reset
DARK = (33, 33, 33)        # vents, grooves, badge panel, openings
INSIDE = (148, 148, 148)   # inside the slot
FLAP = (173, 173, 173)     # dust flaps
LIGHT = (181, 181, 181)    # controller sockets
FOOT = (49, 49, 49)        # the lobes' foot ring

m = Model('n64', 'console')

# ------------------------------------------------------------------ the plan
# N64-Console-Bottom.jpg, 35.1 px/cm, centre x = 477 px, back edge y = 28 px
# (z = -9.5): left side x 100 px at y 100 (10.75 cm), 78 px at y 480
# (11.4 cm); left lobe centre (112, 578) px, radius 90 px -> (10.45, 6.2) cm,
# r 2.55; front face between the lobes set back 0.8 cm (FL: the lobes stand
# out in front of the sockets); back corners r 1.2.
LOBE_C, LOBE_R = (10.45, 6.4), 2.55
LOBE_A = (105, 70, 35, 0, -35)          # the stations round the lobe (degrees, 90 = front)
ZF = 7.0                                # the front face (sockets), set back between the lobes


def lobe(r, a):
    return (LOBE_C[0] + r * math.cos(math.radians(a)), LOBE_C[1] + r * math.sin(math.radians(a)))


def lobe_join(r, z):
    """x where the line z = const meets the lobe circle of radius r (inner side)."""
    s = (z - LOBE_C[1]) / r
    return LOBE_C[0] - r * math.sqrt(max(0.0, 1 - s * s))


# --------------------------------------------------------------- the rings
# Each ring: 13 stations (x >= 0), from the front centre (0) round the right
# side to the back centre (12), as (x, z, y). Stations 2..8 are the lobe in
# the lower rings and the deck's front corner in the upper ones.
SIDE = [(11.95, 3.5), (11.15, -1.45), (10.85, -7.6), (10.2, -9.05), (0.0, -9.5)]   # stations 8..12 (back corners r 1.2)


def base_ring(y, r=2.5, inset=0.0):
    pts = [(0.0, ZF, y), (4.6, ZF, y), (lobe_join(r, ZF), ZF, y)]
    pts += [lobe(r, a) + (y,) for a in LOBE_A]
    pts += [(x - inset if x else 0.0, z + (inset if z < -9 else 0.0), y) for x, z in SIDE]
    return pts


# FL, the near lobe on a 3x grid (32 px/cm, pitch 29 degrees): the foot
# groove 1.1 cm up, the crease between the pod and the wing 3.2 cm, the
# wing's top 4.3 cm; the lip over the sockets continues the wing's top. BR:
# the same crease runs round the sides and back, the shell standing proud
B0 = base_ring(0.0, inset=0.12)
B1 = base_ring(3.2, inset=0.12)          # the crease between the lower body and the shell
Y_CR = 3.2
# E: the top of the walls - the lip over the sockets, the wings' rim over the lobes
ZL = 7.6
E = ([(0.0, ZL, 4.3), (4.6, ZL, 4.3), (lobe_join(LOBE_R, ZL), ZL, 4.3)] +
     [lobe(LOBE_R, a) + (4.3,) for a in LOBE_A] +
     [(11.95, 3.5, 4.9), (11.15, -1.45, 5.4), (10.85, -7.6, 5.6), (10.2, -9.05, 5.6), (0.0, -9.45, 5.6)])
# T: the deck's outer edge (the top of the rounded edge); over the lobes it
# steps back - the wings lie a step below it (FL: the deck's front corner curve)
T = [(0.0, 7.3, 5.0), (4.6, 7.2, 5.05), (7.4, 6.7, 5.2), (8.6, 6.0, 5.35), (9.6, 5.0, 5.55), (10.2, 3.9, 5.8),
     (10.55, 2.5, 6.1), (10.75, 0.8, 6.4), (10.85, -3.0, 6.6), (10.4, -7.4, 6.45), (9.8, -8.65, 6.3),
     (5.0, -9.0, 6.3), (0.0, -9.0, 6.3)]
# D: across the deck - the front deck sloping up towards the trough (the
# expansion cover lies on it), the broad tops of the shoulders, the back band
D = [(0.0, 4.0, 5.75), (3.9, 3.8, 5.8), (6.6, 3.3, 5.95), (7.9, 2.6, 6.2), (8.9, 0.8, 6.6), (9.5, -1.0, 6.9),
     (9.7, -3.0, 7.15), (9.6, -4.8, 7.2), (9.3, -6.3, 7.05), (8.4, -7.4, 6.75), (6.0, -7.9, 6.4), (3.5, -7.9, 6.32),
     (0.0, -7.9, 6.3)]
# C: the trough's rim. Front: the arch-shaped crest above the vent slope, a
# ridge (BR) (N64-front: the vents' front edge 0.74 of the way from the slot
# to the cover); sides: the shoulders' tops (7.3, the highest); back: the
# back band (6.3)
C = [(0.0, 1.2, 6.3), (3.0, 1.0, 6.3), (5.2, 0.5, 6.4), (6.8, -0.6, 6.6), (7.6, -2.2, 7.0), (8.3, -3.6, 7.3),
     (8.3, -4.6, 7.3), (8.0, -5.6, 7.2), (7.3, -6.3, 6.9), (6.0, -6.6, 6.5), (4.0, -6.6, 6.35), (2.0, -6.6, 6.3),
     (0.0, -6.6, 6.3)]
# F: the trough's bottom, which is the slot itself (BR: the slot opens right
# at the foot of the vent slope), below the expansion cover's level. The Game
# Pak is 11.6 x 1.9 cm. Centre z -4.0 (bottom photo: connector window
# z -4.5..-1.75; rear photo: a 4 cm band behind the cartridge; N64-front:
# further back - the mean of the three)
YF = 5.0
SZ, SW, ST = -4.0, 6.2, 1.2
SZ0, SZ1 = SZ - ST, SZ + ST
F = [(0.0, SZ1, YF), (2.5, SZ1, YF), (4.5, SZ1, YF), (SW, SZ1, YF), (SW, SZ1 - 0.4, YF), (SW, SZ + 0.4, YF),
     (SW, SZ, YF), (SW, SZ - 0.4, YF), (SW, SZ0 + 0.4, YF), (SW, SZ0, YF), (4.5, SZ0, YF), (2.5, SZ0, YF),
     (0.0, SZ0, YF)]
Y_CAV = 2.2                               # the bottom of the slot's cavity


def full(ring):
    """13 half-ring stations -> 24 points, counter-clockwise seen from above."""
    right = [(x, y, z) for x, z, y in ring]
    left = [(-x, y, z) for x, y, z in reversed(right[1:-1])]
    pts = right + left
    if _area2([(p[0], -p[2]) for p in pts]) < 0:
        pts.reverse()
    return pts


def _unit_normal(p, q, r):
    n = [(q[1] - p[1]) * (r[2] - p[2]) - (q[2] - p[2]) * (r[1] - p[1]),
         (q[2] - p[2]) * (r[0] - p[0]) - (q[0] - p[0]) * (r[2] - p[2]),
         (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])]
    l = math.sqrt(sum(c * c for c in n)) or 1.0
    return [c / l for c in n]


def fold(t1, t2):
    """How flat two triangles of a quad lie (1 = coplanar, -1 = folded back)."""
    n1, n2 = _unit_normal(*t1), _unit_normal(*t2)
    return sum(n1[k] * n2[k] for k in range(3))


def band(a, b, color, only=None):
    """The surface from ring a to ring b (a below / outside b)."""
    a, b = full(a), full(b)
    n = len(a)
    out = []

    def d2(p, q):
        return sum((p[k] - q[k]) ** 2 for k in range(3))
    for i in range(n):
        j = (i + 1) % n
        if only and not only(a[i], a[j]):
            continue
        s1 = ((a[i], a[j], b[j]), (a[i], b[j], b[i]))
        s2 = ((a[i], a[j], b[i]), (a[j], b[j], b[i]))
        f1, f2 = fold(*s1), fold(*s2)
        # the split that folds less; on a near tie, the shorter diagonal
        if abs(f1 - f2) > 0.02:
            pick = s1 if f1 > f2 else s2
        else:
            pick = s1 if d2(a[i], b[j]) <= d2(a[j], b[i]) else s2
        for t in pick:
            out += m.tri(*t, color)
    return out


body_tris = []
body_tris += band(B0, B1, BODY)
body_tris += band(B1, E, BODY)
body_tris += band(E, T, BODY)
body_tris += band(T, D, BODY)
body_tris += band(D, C, BODY)
body_tris += band(C, F, BODY)

# the slot's cavity: four walls down from the opening and a floor
for (x0, z0), (x1, z1), c in (((SW, SZ1), (-SW, SZ1), INSIDE), ((-SW, SZ0), (SW, SZ0), INSIDE),
                              ((-SW, SZ1), (-SW, SZ0), DARK), ((SW, SZ0), (SW, SZ1), DARK)):
    m.quad((x0, Y_CAV, z0), (x1, Y_CAV, z1), (x1, YF, z1), (x0, YF, z0), c)
m.quad((-SW, Y_CAV, SZ1), (SW, Y_CAV, SZ1), (SW, Y_CAV, SZ0), (-SW, Y_CAV, SZ0), DARK)


# ---------------------------------------------------------- surface heights
def surface_y(x, z):
    """The height of the outer surface at (x, z) (a vertical ray down on the body)."""
    best = None
    for t in body_tris:
        a, b, c = (m.verts[i] for i in m.tris[t][:3])
        d = (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2])
        if abs(d) < 1e-9:
            continue
        u = ((x - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (z - a[2])) / d
        v = ((b[0] - a[0]) * (z - a[2]) - (x - a[0]) * (b[2] - a[2])) / d
        if u < -1e-6 or v < -1e-6 or u + v > 1 + 1e-6:
            continue
        y = a[1] + u * (b[1] - a[1]) + v * (c[1] - a[1])
        if best is None or y > best:
            best = y
    return best


def drape(pts, lift, color):
    """A flat-coloured area lying on the deck: each corner `lift` above it."""
    return m.polygon([(x, surface_y(x, z) + lift, z) for x, z in pts], color, normal=(0, 1, 0))


def plate(pts, lift, height, color, side=None):
    """A raised plate on the deck: top `height` above it, sides down into it."""
    top = [(x, surface_y(x, z) + height, z) for x, z in pts]
    bot = [(x, surface_y(x, z) - 0.05, z) for x, z in pts]
    if _area2([(p[0], -p[2]) for p in top]) < 0:
        top.reverse()
        bot.reverse()
    m.polygon(top, color, normal=(0, 1, 0))
    for i in range(len(top)):
        j = (i + 1) % len(top)
        m.quad(bot[i], bot[j], top[j], top[i], side or color)


def oval(cx, cz, rx, rz, n=8, rot=0.0):
    return [(cx + rx * math.cos(2 * math.pi * (i + rot) / n), cz + rz * math.sin(2 * math.pi * (i + rot) / n))
            for i in range(n)]


def rrect(x0, z0, x1, z1, r, seg=2):
    return [(x, z) for x, z in Model.rounded_rect(x0, z0, x1, z1, r, seg)]


# ----------------------------------------------------- the deck: cover, power, reset
# N64-front.jpg: the expansion cover 7 x 4.6 cm, from 1.5 cm behind the
# crest's front... to 1.2 cm short of the lip; power (left) and reset (right)
# 7.4 cm out, level with the cover's middle, each an oval well longer than wide
drape(rrect(-3.25, 1.65, 3.25, 5.75, 0.7), 0.02, DARK)                    # the cover's groove
plate(rrect(-3.0, 1.9, 3.0, 5.5, 0.5), 0.0, 0.12, PAD)                    # the cover
drape([(-0.6, 2.1), (0.6, 2.1), (0.6, 2.5), (-0.6, 2.5)], 0.14, DARK)    # its catch
for sx in (-1, 1):
    drape(oval(sx * 7.3, 4.7, 1.25, 1.6, 10), 0.02, DARK)                   # the wells
plate([(-7.95, 4.1), (-6.65, 4.1), (-6.65, 5.3), (-7.95, 5.3)], 0.0, 0.42, PAD)  # power: a knob in its well
drape([(-7.85, 4.45), (-6.75, 4.45), (-6.75, 4.6), (-7.85, 4.6)], 0.44, DARK)    # its rib
plate(oval(7.3, 4.7, 0.95, 1.3, 8), 0.0, 0.3, PAD)                          # reset

# ---------------------------------------------------------- the vents
# a fan of 14 slots on the trough's front wall, between the floor's front
# edge and the crest (BR: radial, following the arch)
def front_arc(ring_half, t):
    """Point on the front arc of a half ring (stations 0..4), t in -1..1."""
    k = abs(t) * 4
    i = min(int(k), 3)
    f = k - i
    a, b = ring_half[i], ring_half[i + 1]
    x = a[0] + (b[0] - a[0]) * f
    z = a[1] + (b[1] - a[1]) * f
    y = a[2] + (b[2] - a[2]) * f
    return (x if t >= 0 else -x, y, z)


def lerp(p, q, f):
    return tuple(p[i] + (q[i] - p[i]) * f for i in range(3))


NV = 14
for k in range(NV):
    t = -0.74 + 1.48 * k / (NV - 1)
    w = 0.028
    p0, p1 = front_arc(F, t - w), front_arc(F, t + w)
    q0, q1 = front_arc(C, t - w * 0.9), front_arc(C, t + w * 0.9)
    # from 0.22 to 0.8 of the way up the slope (it faces back and up), lifted off it
    a0, a1, b1, b0 = lerp(p0, q0, 0.22), lerp(p1, q1, 0.22), lerp(p1, q1, 0.8), lerp(p0, q0, 0.8)
    m.polygon([(p[0], p[1] + 0.03, p[2] - 0.016) for p in (a0, a1, b1, b0)], DARK, normal=(0, 1, -0.53))

# ---------------------------------------------------------- the dust flaps
# closed: two pale plates just under the trough floor, meeting in the middle
FT = 0.08
FI = 0.12          # the hinge lines' inset from the slot's walls
YFL = YF - 0.04
FX = SW - 0.05
with m.part('flap_front'):
    m.box(-FX, YFL - FT, SZ + 0.02, FX, YFL, SZ1 - FI, FLAP, faces={'bottom': None})
with m.part('flap_back'):
    m.box(-FX, YFL - FT, SZ0 + FI, FX, YFL, SZ - 0.02, FLAP, faces={'bottom': None})

# ---------------------------------------------------------- the front face
# FL (3x grid): sockets 60 px across, 70 px apart, the badge 133 px; the face
# 123 px from floor to lip -> sockets 2.3 cm, centres 2.0 cm up, x +-3.75 and
# +-6.4; the badge 5 x 2.6 cm
ZS = ZF
m.decal_xy(Model.rounded_rect(-2.45, 0.7, 2.45, 3.0, 0.35, 2), ZS, DARK)
for px in (-6.4, -3.75, 3.75, 6.4):
    ring = [(px + 1.15 * math.cos(a), 1.95 + 1.1 * math.sin(a)) for a in [i * math.pi / 4 + math.pi / 8 for i in range(8)]]
    m.decal_xy(ring, ZS, LIGHT, lift=0.03)
    m.decal_xy([(px - 0.6, 1.7), (px + 0.6, 1.7), (px + 0.6, 2.3), (px - 0.6, 2.3)], ZS, DARK, lift=0.05)

# the lobes: the foot groove and the crease under the wing, dark lines round
# the pod (FL), on chords just outside the pod's faces
A_J = 180 - math.degrees(math.asin((ZF - LOBE_C[1]) / 2.5))      # where the front face meets the pod
for sx in (-1, 1):
    angles = (A_J,) + LOBE_A
    for a0, a1 in zip(angles[:-1], angles[1:]):
        (pa, qa), (pb, qb) = lobe(2.5, a0), lobe(2.5, a1)
        nx, nz = qb - qa, -(pb - pa)                     # the face's outward normal (x, z)
        nl = math.hypot(nx, nz)
        if nx * (pa - LOBE_C[0]) + nz * (qa - LOBE_C[1]) < 0:
            nx, nz = -nx, -nz
        nx, nz = 0.006 * nx / nl, 0.006 * nz / nl
        xa, za = pa + (pb - pa) * 0.03 + nx, qa + (qb - qa) * 0.03 + nz      # stopped short of the face's ends
        xb, zb = pa + (pb - pa) * 0.97 + nx, qa + (qb - qa) * 0.97 + nz
        for y0, y1 in ((1.0, 1.2), (Y_CR - 0.18, Y_CR)):
            p = [(sx * xa, y0, za), (sx * xb, y0, zb), (sx * xb, y1, zb), (sx * xa, y1, za)]
            m.polygon(p if sx > 0 else p[::-1], DARK)

# ---------------------------------------------------------- sides and back
# side vents: a row of slits low on each side, towards the back (BL, BR)
for sx in (-1, 1):
    for k in range(6):
        z = -7.0 + 0.85 * k
        x = sx * (10.85 + (11.15 - 10.85) * (z + 7.6) / 6.15 - 0.12 + 0.02)
        p = [(x, 0.9, z), (x, 0.9, z + 0.32), (x, 2.7, z + 0.32), (x, 2.7, z)]
        m.polygon(p if sx > 0 else p[::-1], DARK, normal=(sx, 0, 0))
# the back: the expansion port opening (x1 rear photo: 11.9 cm wide, 2.2 cm
# to the -x side) and the power socket
# the lower body's back is two planes, from the middle out to the rounded
# corners; the openings lie on them (split at x = 0)
B11, B12 = B0[11], B0[12]


def zback(x):
    return B12[1] + (B11[1] - B12[1]) * abs(x) / B11[0] - 0.02


def back_decal(x0, x1, y0, y1):
    for a, b in ((x0, min(x1, 0.0)), (max(x0, 0.0), x1)):
        if b - a > 1e-6:
            m.polygon([(b, y0, zback(b)), (a, y0, zback(a)), (a, y1, zback(a)), (b, y1, zback(b))], DARK)


back_decal(-8.1, 3.7, 0.3, 2.95)
back_decal(5.6, 8.4, 0.5, 2.3)

# The bottom photo is taken a little from the front, which shortens the
# depth: 18.1 cm as measured, 19.0 cm by the specification. Everything is
# stretched front to back to match (KZ).
KZ = 19.0 / (max(v[2] for v in m.verts) - min(v[2] for v in m.verts))
m.verts = [(x, y, round(z * KZ, 4)) for x, y, z in m.verts]
m._vmap = {}

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print('slot centre z %.3f, opening %.2f x %.3f, floor %.2f, cavity bottom %.2f' % (SZ * KZ, 2 * SW, 2 * ST * KZ, YF, Y_CAV))
    print('flap pivots: front (0, %.3f, %.3f) back (0, %.3f, %.3f)' % (YFL - FT / 2, (SZ1 - FI) * KZ, YFL - FT / 2, (SZ0 + FI) * KZ))
