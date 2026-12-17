# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PlayStation Portable (PSP-1000, piano black), handheld standing upright
on its long bottom edge, screen to +Z. Real size 17.0 x 7.4 x 2.3 cm.

Measured on straight photos (the owner's: the PSP-1000 front and back, and a
PSP-3000 front), on a pixel grid, 435 px = 17.0 cm. The front is three kinds
of part, not one outline:

  * the SPINE, the full 7.4 cm tall, 11.7 cm wide: the screen, the top
    grille, the row of buttons along the bottom edge
  * two GRIPS, 6.1 cm tall (0.63 to 6.76 cm up), each ending in one wide
    round arc, stepping down from the spine at the four corners
  * in the steps: the silver L and R caps on the top corners (solid, set back
    from the face: they are the shoulder buttons); at the bottom left a thin
    silver lanyard loop, the strap's hole the gap between loop and body; at
    the bottom right nothing - the body just steps up
  * the face: the screen (LCD 9.8 x 5.6 cm, 1.17 cm up) in a black glass;
    the D-pad, four keys pointing to their centre in a ring, 1.9 cm in from
    the left end; the nub right under it; the four round face buttons 1 cm
    from their centre, in a ring, at the right; the power lamp by the right
    end; Home, volume - / +, display, sound, Select, Start along the bottom
  * the sides: a silver band round the lower half
  * the back: the UMD door, CENTRED, the full height, with the round silver
    ring of its window; the grips flat either side (the battery cover on the
    right)

The door is the moving part "door" (modelled closed, flush with the back). It
turns about its top edge, backwards and up (see systems/psp.json). Its top
inner edge is chamfered so that it clears the body and the UMD as it opens.
No logos or printed symbols.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

# greys are picked so that RGB565 keeps them neutral
BODY = (24, 24, 24)          # piano black: the face
BODY_L = (66, 66, 66)        # the rings, the top grille
SILVER_L = (198, 198, 198)   # the caps' and the loop's fronts, the band
SILVER = (165, 165, 165)     # their sides
SIDE = (33, 33, 33)          # the sides
BACK = (49, 49, 49)          # the back (lighter than the face in the photos)
BACK_B = (49, 49, 49)        # the back's roll
GLASS = (16, 16, 16)         # the screen's glass, the bay
SCREEN = (82, 82, 82)        # the LCD, off
KEY = (66, 66, 66)           # the keys and buttons: dark grey, lighter than the face
WELL = (33, 33, 33)          # the faint round wells of the D-pad and the face buttons
PILL = (123, 125, 123)       # the bottom row
DOOR = (57, 57, 57)          # the UMD door
WINDOW = (33, 33, 33)        # its window
LED = (60, 220, 100)         # the power lamp

m = Model('psp', 'console')

H = 7.4
ZF, ZB = 1.15, -1.15         # the front and the back

# ---- the measured outline, right half (the left mirrors it), (x, y) cm.
# The spine meets each grip in a SQUARE step (a vertical wall and the grip's
# flat edge), at the top and at the bottom; not a diagonal.
SPX = 5.72                   # the spine's half width at the steps
GRIP = [(6.82, 0.63), (7.70, 1.18), (8.30, 2.20), (8.50, 3.70), (8.32, 5.30),
        (7.80, 6.35), (7.21, 6.76)]
# each step a short, steep, rounded diagonal (the owner's photos): off the
# spine's edge, down the slant, rounding onto the grip's flat edge
STEP_BOT = [(SPX - 0.10, 0.00), (SPX + 0.06, 0.10), (SPX + 0.16, 0.40), (SPX + 0.36, 0.60)]
STEP_TOP = [(SPX + 0.36, 6.79), (SPX + 0.16, 6.99), (SPX + 0.06, 7.30), (SPX - 0.10, 7.40)]
RIGHT = STEP_BOT + GRIP + STEP_TOP
OUTLINE = RIGHT + [(-x, y) for x, y in reversed(RIGHT)]      # counter-clockwise
# the cap (L / R) fills the top step: its outer edge the measured arc, its
# inner edges against the spine and the grip's top (hidden behind the face)
# (the outer edge on the measured outline: the grip's arc carried on up to the top edge, flush)
CAP = [(SPX - 0.06, 7.40), (6.58, 7.33), (7.03, 7.02), (7.45, 6.70), (7.78, 6.33),
       (SPX - 0.06, 6.62)]# the lanyard loop (bottom left only): along the bottom, round the corner
# and up into the grip; the hole is the square step behind it
LOOP = [(-5.60, 0.00), (-6.80, 0.00), (-7.20, 0.22), (-7.48, 0.62), (-7.62, 1.18)]   # its end inside the grip's edge
# the UMD bay: a pocket in the back face, centred, under the door
BX0, BX1 = -3.6, 3.6
BY0, BY1 = 0.4, 7.0
PD = 0.8                     # its depth: the floor at ZB + PD
CX, CY = 0.0, 3.9
DX0, DX1 = BX0 + 0.05, BX1 - 0.05      # the door
DY0, DY1 = BY0 + 0.05, BY1 - 0.05
DT = 0.18                    # its thickness


def hull(pts):
    """The convex hull, counter-clockwise (Andrew's monotone chain)."""
    pts = sorted(set(pts))

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lo, up = [], []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 1e-9:
            lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(up) >= 2 and cross(up[-2], up[-1], p) <= 1e-9:
            up.pop()
        up.append(p)
    return lo[:-1] + up[:-1]


def mirror(pts):
    return [(-x, y) for x, y in pts]


def offset(pts, d):
    """Move every vertex of a convex CCW polygon inwards by d."""
    out = []
    n = len(pts)
    for i in range(n):
        p0, p1, p2 = pts[i - 1], pts[i], pts[(i + 1) % n]
        e1 = (p1[0] - p0[0], p1[1] - p0[1])
        e2 = (p2[0] - p1[0], p2[1] - p1[1])
        n1 = (e1[1] / math.hypot(*e1), -e1[0] / math.hypot(*e1))
        n2 = (e2[1] / math.hypot(*e2), -e2[0] / math.hypot(*e2))
        b = (n1[0] + n2[0], n1[1] + n2[1])
        bl = math.hypot(*b)
        b = (b[0] / bl, b[1] / bl)
        k = -d / max(0.3, b[0] * n1[0] + b[1] * n1[1])
        out.append((p1[0] + b[0] * k, p1[1] + b[1] * k))
    return out


def clip(poly, x0, x1, y0, y1):
    """A convex polygon cut to a rectangle (Sutherland-Hodgman)."""
    def cut(pts, inside, cross):
        res = []
        for i in range(len(pts)):
            a, b = pts[i - 1], pts[i]
            ia, ib = inside(a), inside(b)
            if ia != ib:
                res.append(cross(a, b))
            if ib:
                res.append(b)
        return res

    def at_x(xv):
        return lambda a, b: (xv, a[1] + (b[1] - a[1]) * (xv - a[0]) / (b[0] - a[0]))

    def at_y(yv):
        return lambda a, b: (a[0] + (b[0] - a[0]) * (yv - a[1]) / (b[1] - a[1]), yv)
    p = list(poly)
    for ins, cr in ((lambda q: q[0] >= x0, at_x(x0)), (lambda q: q[0] <= x1, at_x(x1)),
                    (lambda q: q[1] >= y0, at_y(y0)), (lambda q: q[1] <= y1, at_y(y1))):
        if p:
            p = cut(p, ins, cr)
    return p


def disc(cx, cy, r, n=12, a0=0.0):
    return [(cx + r * math.cos(a0 + 2 * math.pi * i / n), cy + r * math.sin(a0 + 2 * math.pi * i / n))
            for i in range(n)]


CEN = (0.0, H / 2, 0.0)


def quad(pts, col, cen=CEN, outward=False):
    """A quad, its normal from its own winding (outward=True: as wound;
    else turned away from cen)."""
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = pts[0], pts[1], pts[2]
    u = (bx - ax, by - ay, bz - az)
    v = (cx - ax, cy - ay, cz - az)
    nrm = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    mc = [sum(p[k] for p in pts) / len(pts) - cen[k] for k in range(3)]
    if outward:                        # these quads are wound front to back: the cross product points in
        nrm = tuple(-c for c in nrm)
    elif sum(nrm[k] * mc[k] for k in range(3)) < 0:
        nrm = tuple(-c for c in nrm)
    m.polygon(pts, col, normal=nrm)


def ring(cx, cy, r0, r1, n, col):
    """A thin ring on the face (an annulus of quads)."""
    a, b = disc(cx, cy, r1, n), disc(cx, cy, r0, n)
    z = ZF + 0.015
    for i in range(n):
        j = (i + 1) % n
        m.polygon([(a[i][0], a[i][1], z), (a[j][0], a[j][1], z), (b[j][0], b[j][1], z),
                   (b[i][0], b[i][1], z)], col, normal=(0, 0, 1))


# ---- the body: the outline lofted along the side profile measured on the
# edge-on photos: the glossy black front lip rolling off the face, a silver
# band round the whole edge through the middle third (darker along the top,
# where the port plate is), the black back bulging out and rolling in.
OUT = OUTLINE
N = len(OUT)
PROF = [(ZF, 0.12), (0.62, 0.0), (-0.05, 0.0), (ZB, 0.25)]   # the back's inset stays under the steps' depth
RINGS = [(z, offset(OUT, d) if d else list(OUT)) for z, d in PROF]
for k in range(len(RINGS) - 1):
    (za, ra), (zb, rb) = RINGS[k], RINGS[k + 1]
    for i in range(N):
        j = (i + 1) % N
        my = (OUT[i][1] + OUT[j][1]) / 2
        col = (BODY, SILVER if my > H - 0.05 else SILVER_L, BACK_B)[k]
        quad([(ra[i][0], ra[i][1], za), (ra[j][0], ra[j][1], za),
              (rb[j][0], rb[j][1], zb), (rb[i][0], rb[i][1], zb)], col, outward=True)
m.polygon([(x, y, ZF) for x, y in RINGS[0][1]], BODY, normal=(0, 0, 1))
for rect in ((-99, BX0, -99, 99), (BX1, 99, -99, 99), (BX0, BX1, BY1, 99), (BX0, BX1, -99, BY0)):
    piece = clip(RINGS[-1][1], *rect)
    if len(piece) >= 3:
        m.polygon([(x, y, ZB) for x, y in piece], BACK, normal=(0, 0, -1))

# ---- the L and R caps: solid silver blocks filling the top steps, set back
# from the face (they are the shoulder buttons)
CZ0, CZ1 = ZB + 0.3, ZF - 0.3
for sx in (1, -1):
    pts = [(sx * x, y) for x, y in CAP]
    if sx > 0:
        pts.reverse()                  # CAP runs clockwise on the right
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        quad([(a[0], a[1], CZ1), (b[0], b[1], CZ1), (b[0], b[1], CZ0), (a[0], a[1], CZ0)], SILVER, outward=True)
    m.polygon([(x, y, CZ1) for x, y in pts], SILVER_L, normal=(0, 0, 1))
    m.polygon([(x, y, CZ0) for x, y in pts], SILVER, normal=(0, 0, -1))
# ---- the lanyard loop: a thin silver bar off the bottom left corner; the
# gap between it and the body is the strap's hole
LW = 0.18
inner = []
for i, (x, y) in enumerate(LOOP):
    a, b = LOOP[max(0, i - 1)], LOOP[min(len(LOOP) - 1, i + 1)]
    tx, ty = b[0] - a[0], b[1] - a[1]
    ln = math.hypot(tx, ty)
    nx, ny = -ty / ln, tx / ln
    if nx * (0 - x) + ny * (H / 2 - y) < 0:
        nx, ny = -nx, -ny
    inner.append((x + nx * LW, y + ny * LW))
LZ0, LZ1 = -0.55, ZF - 0.22
for i in range(len(LOOP) - 1):
    o0, o1, i0, i1 = LOOP[i], LOOP[i + 1], inner[i], inner[i + 1]
    quad([(o0[0], o0[1], LZ1), (o1[0], o1[1], LZ1), (i1[0], i1[1], LZ1), (i0[0], i0[1], LZ1)], SILVER_L)
    quad([(o0[0], o0[1], LZ0), (o1[0], o1[1], LZ0), (o1[0], o1[1], LZ1), (o0[0], o0[1], LZ1)], SILVER)
    quad([(i0[0], i0[1], LZ0), (i1[0], i1[1], LZ0), (i1[0], i1[1], LZ1), (i0[0], i0[1], LZ1)], SILVER,
         cen=(-30.0, -30.0, 0.0))       # its inner face, toward the body
    quad([(o0[0], o0[1], LZ0), (o1[0], o1[1], LZ0), (i1[0], i1[1], LZ0), (i0[0], i0[1], LZ0)], SILVER,
         cen=(0.0, H / 2, 30.0))        # its back

# ---- the bay (faces point into it) and the spindle on its floor
ZFL = ZB + PD
m.polygon([(BX0, BY1, ZB), (BX1, BY1, ZB), (BX1, BY1, ZFL), (BX0, BY1, ZFL)], GLASS, normal=(0, -1, 0))
m.polygon([(BX0, BY0, ZB), (BX1, BY0, ZB), (BX1, BY0, ZFL), (BX0, BY0, ZFL)], GLASS, normal=(0, 1, 0))
m.polygon([(BX0, BY0, ZB), (BX0, BY1, ZB), (BX0, BY1, ZFL), (BX0, BY0, ZFL)], GLASS, normal=(1, 0, 0))
m.polygon([(BX1, BY0, ZB), (BX1, BY1, ZB), (BX1, BY1, ZFL), (BX1, BY0, ZFL)], GLASS, normal=(-1, 0, 0))
m.polygon([(BX0, BY0, ZFL), (BX1, BY0, ZFL), (BX1, BY1, ZFL), (BX0, BY1, ZFL)], BACK_B, normal=(0, 0, -1))
SY = 0.5 + 3.3               # where the UMD's disc centre is when it is seated
m.polygon([(x, y, ZFL - 0.02) for x, y in disc(CX, SY, 0.9, 6)], PILL, normal=(0, 0, -1))

# ---- the door (moving part), closed: flush with the back, its top inner
# edge chamfered; the window's silver ring
with m.part('door'):
    prof = [(ZB, DY0), (ZB + DT, DY0), (ZB + DT, DY1 - 0.7), (ZB, DY1)]       # (z, y)
    m.extrude_yz(prof, DX0, DX1, DOOR, side=DOOR)
    zz = ZB - 0.02
    m.polygon([(x, y, zz) for x, y in disc(CX, CY, 2.6, 10)], SILVER_L, normal=(0, 0, -1))
    m.polygon([(x, y, zz - 0.02) for x, y in disc(CX, CY, 1.9, 10)], WINDOW, normal=(0, 0, -1))

# ---- the face: the screen's glass and the LCD; the grille along the top
m.decal_xy([(-5.2, 0.98), (5.2, 0.98), (5.2, 7.0), (-5.2, 7.0)], ZF, GLASS, lift=0.01)
m.decal_xy([(-4.89, 1.17), (4.89, 1.17), (4.89, 6.76), (-4.89, 6.76)], ZF, SCREEN, lift=0.03)
m.decal_xy([(-5.3, 7.12), (4.9, 7.12), (4.9, 7.24), (-5.3, 7.24)], ZF, BODY_L, lift=0.01)

# ---- the D-pad: four keys pointing to their centre, in a thin ring
DPX, DPY = -6.63, 4.03
m.decal_xy(disc(DPX, DPY, 1.42, 8, math.pi / 8), ZF, WELL, lift=0.01)
for k in range(4):
    c, s = math.cos(k * math.pi / 2), math.sin(k * math.pi / 2)
    key = [(0.0, 0.39), (0.45, 0.70), (0.42, 1.25), (-0.42, 1.25), (-0.45, 0.70)]
    m.extrude_xy([(DPX + x * c - y * s, DPY + x * s + y * c) for x, y in key], ZF, ZF + 0.12, KEY,
                 back=False, side=False)

# ---- the nub, right under the D-pad
NX, NY = -6.51, 1.76
m.decal_xy(disc(NX, NY, 0.62, 10), ZF, GLASS, lift=0.02)
m.cylinder_z(NX, NY, 0.52, ZF, ZF + 0.14, KEY, segments=10, back=False, side=False)

# ---- the face buttons, 1 cm from their centre, in a thin ring
FX, FY = 6.67, 4.07
m.decal_xy(disc(FX, FY, 1.52, 8, math.pi / 8), ZF, WELL, lift=0.01)
for dx, dy in ((0, 1.02), (0.98, 0), (0, -1.02), (-0.98, 0)):
    m.cylinder_z(FX + dx, FY + dy, 0.43, ZF, ZF + 0.1, KEY, segments=7, back=False, side=False)

# ---- the row along the bottom edge: Home, volume - / +, display, sound,
# Select, Start
for x, w in ((-4.83, 0.7), (-3.62, 0.42), (-2.48, 0.42), (2.01, 0.38), (2.64, 0.38), (3.70, 0.85),
             (4.87, 0.85)):
    m.decal_xy([(x - w / 2, 0.32), (x + w / 2, 0.32), (x + w / 2, 0.58), (x - w / 2, 0.58)], ZF, PILL, lift=0.03)

# ---- the power lamp by the right end
m.decal_xy([(7.92, 2.13), (8.06, 2.13), (8.06, 2.27), (7.92, 2.27)], ZF, LED, lift=0.03)

if __name__ == '__main__':
    m.save()
    print(m.stats())
