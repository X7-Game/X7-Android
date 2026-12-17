# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PlayStation Portable (PSP-1000, piano black), handheld standing upright
on its long bottom edge, screen to +Z.

Real size 17.0 x 7.4 x 2.3 cm. From photos (Wikimedia Commons, "PSP-1000" front
and back, "PSP-1000 UMD door open"):

  * the outline: a long slab with big rounded ends, a flat top and bottom edge
  * front, glossy black: the wide 4.3 inch screen (9.5 x 5.4) in the middle,
    set a little high (more room under it than over it); D-pad on the left
    (four separate arrow keys round a dark plate) with the analog nub under
    it; the four round face buttons in a diamond on the right; under the
    screen a row of small pills (Home, volume - / +, Select, Start); the
    speaker slits in the lower corners
  * L / R shoulder buttons wrapping the top corners
  * back: the UMD drive. A big door, hinged along its top edge, covers the
    disc bay; the door has a round window (the disc shows through it). The
    bay is a pocket 6.7 x 6.5 cm in the back face, deep enough for the door
    and the UMD behind it, whose label faces the back of the console.

The door is the moving part "door" (modelled closed, flush with the back). It
turns about its top edge, backwards and up (see systems/psp.json). Its top
inner edge is chamfered so that it clears the body as it opens.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

BODY = (34, 34, 42)          # piano black, front face
BODY_L = (74, 76, 90)        # front bevel (catches the light)
BODY_B = (52, 54, 64)        # back bevel
SIDE = (22, 22, 28)          # sides
BACK = (40, 40, 52)          # back face
FRAME = (14, 14, 18)         # thin frame round the screen, D-pad plate, bay
SCREEN = (44, 58, 92)        # LCD, off
KEY = (96, 98, 112)          # D-pad keys, face buttons, nub
PILL = (128, 130, 142)       # Home, volume, Select, Start
SHOULDER = (48, 50, 62)      # L / R
DOOR = (76, 78, 96)          # the UMD door
WINDOW = (88, 108, 148)      # the disc window in the door
LED = (60, 220, 100)         # power lamp

m = Model('psp', 'console')

X, H, R = 8.5, 7.4, 2.6      # half length, height, corner radius
ZF, ZB = 1.15, -1.15         # front and back faces
BF, BB = 0.3, 0.2            # front and back bevel

# the UMD bay (pocket in the back face)
BX0, BX1 = -4.3, 2.5
BY0, BY1 = 0.4, 7.0
PD = 0.8                     # depth: the floor is at ZB + PD
CX, CY = (BX0 + BX1) / 2, (BY0 + BY1) / 2
DX0, DX1 = BX0 + 0.05, BX1 - 0.05      # the door
DY0, DY1 = BY0 + 0.05, BY1 - 0.05
DT = 0.18                    # door thickness

OUT = Model.rounded_rect(-X, 0.0, X, H, R, 3)     # counter-clockwise seen from +Z
N = len(OUT)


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


INN_F = offset(OUT, BF)
INN_B = offset(OUT, BB)

# ---- shell: front face, front bevel, sides, back bevel, back face (with the bay)
m.polygon([(x, y, ZF) for x, y in INN_F], BODY, normal=(0, 0, 1))
for i in range(N):
    j = (i + 1) % N
    a, b = OUT[i], OUT[j]
    nx, ny = b[1] - a[1], a[0] - b[0]
    ln = math.hypot(nx, ny)
    nx, ny = nx / ln, ny / ln
    ia, ib = INN_F[i], INN_F[j]
    m.polygon([(a[0], a[1], ZF - BF), (b[0], b[1], ZF - BF), (ib[0], ib[1], ZF), (ia[0], ia[1], ZF)], BODY_L,
              normal=(nx * 0.7, ny * 0.7, 0.7))
    m.polygon([(a[0], a[1], ZB + BB), (b[0], b[1], ZB + BB), (b[0], b[1], ZF - BF), (a[0], a[1], ZF - BF)], SIDE,
              normal=(nx, ny, 0))
    ia, ib = INN_B[i], INN_B[j]
    m.polygon([(a[0], a[1], ZB + BB), (ia[0], ia[1], ZB), (ib[0], ib[1], ZB), (b[0], b[1], ZB + BB)], BODY_B,
              normal=(nx * 0.7, ny * 0.7, -0.7))
for rect in ((-99, BX0, -99, 99), (BX1, 99, -99, 99), (BX0, BX1, BY1, 99), (BX0, BX1, -99, BY0)):
    piece = clip(INN_B, *rect)
    if len(piece) >= 3:
        m.polygon([(x, y, ZB) for x, y in piece], BACK, normal=(0, 0, -1))

# ---- the bay (faces point into it) and the spindle ring on its floor
ZFL = ZB + PD
m.polygon([(BX0, BY1, ZB), (BX1, BY1, ZB), (BX1, BY1, ZFL), (BX0, BY1, ZFL)], FRAME, normal=(0, -1, 0))
m.polygon([(BX0, BY0, ZB), (BX1, BY0, ZB), (BX1, BY0, ZFL), (BX0, BY0, ZFL)], FRAME, normal=(0, 1, 0))
m.polygon([(BX0, BY0, ZB), (BX0, BY1, ZB), (BX0, BY1, ZFL), (BX0, BY0, ZFL)], FRAME, normal=(1, 0, 0))
m.polygon([(BX1, BY0, ZB), (BX1, BY1, ZB), (BX1, BY1, ZFL), (BX1, BY0, ZFL)], FRAME, normal=(-1, 0, 0))
m.polygon([(BX0, BY0, ZFL), (BX1, BY0, ZFL), (BX1, BY1, ZFL), (BX0, BY1, ZFL)], BACK, normal=(0, 0, -1))
SY = BY0 + 0.05 + 1.15       # where the UMD's disc window sits when it is seated
m.polygon([(CX + 0.9 * math.cos(a * math.pi / 4), SY + 0.9 * math.sin(a * math.pi / 4), ZFL - 0.02)
           for a in range(8)], BODY_L, normal=(0, 0, -1))

# ---- the door (moving part), closed: flush with the back, top inner edge chamfered
with m.part('door'):
    prof = [(ZB, DY0), (ZB + DT, DY0), (ZB + DT, DY1 - 0.2), (ZB, DY1)]       # (z, y)
    m.extrude_yz(prof, DX0, DX1, DOOR, side=DOOR)
    zz = ZB - 0.02
    ring = [(CX + 2.15 * math.cos(a * math.pi / 6), CY + 2.15 * math.sin(a * math.pi / 6), zz) for a in range(12)]
    disc = [(CX + 1.8 * math.cos(a * math.pi / 6), CY + 1.8 * math.sin(a * math.pi / 6), zz - 0.02) for a in range(12)]
    m.polygon(ring, FRAME, normal=(0, 0, -1))
    m.polygon(disc, WINDOW, normal=(0, 0, -1))
    m.polygon([(DX1 - 1.5, DY1 - 0.55, zz), (DX1 - 0.4, DY1 - 0.55, zz), (DX1 - 0.4, DY1 - 0.3, zz),
               (DX1 - 1.5, DY1 - 0.3, zz)], FRAME, normal=(0, 0, -1))          # the latch

# ---- back: the battery cover seam on the right
m.polygon([(3.2, 0.9, ZB - 0.02), (7.7, 0.9, ZB - 0.02), (7.7, 6.5, ZB - 0.02), (3.2, 6.5, ZB - 0.02)],
          BODY_B, normal=(0, 0, -1))
m.polygon([(3.35, 1.05, ZB - 0.04), (7.55, 1.05, ZB - 0.04), (7.55, 6.35, ZB - 0.04), (3.35, 6.35, ZB - 0.04)],
          BACK, normal=(0, 0, -1))

# ---- front: screen
SYC = 3.95
m.decal_xy(Model.rounded_rect(-5.05, SYC - 2.85, 5.05, SYC + 2.85, 0.3, 1), ZF, FRAME, lift=0.02)
m.decal_xy([(-4.75, SYC - 2.7), (4.75, SYC - 2.7), (4.75, SYC + 2.7), (-4.75, SYC + 2.7)], ZF, SCREEN, lift=0.04)

# ---- D-pad: a dark plate and four separate arrow keys
DPX, DPY = -6.55, 5.0
m.decal_xy([(DPX + 1.45 * math.cos(a * math.pi / 5), DPY + 1.45 * math.sin(a * math.pi / 5)) for a in range(10)],
           ZF, FRAME, lift=0.02)
for k in range(4):
    c, s = math.cos(k * math.pi / 2), math.sin(k * math.pi / 2)
    key = [(-0.38, 0.28), (0.38, 0.28), (0.46, 1.3), (-0.46, 1.3)]
    m.extrude_xy([(DPX + x * c - y * s, DPY + x * s + y * c) for x, y in key], ZF, ZF + 0.12, KEY, back=False,
                 side=BODY_L)

# ---- analog nub
NX, NY = -6.55, 2.15
m.decal_xy([(NX + 0.85 * math.cos(a * math.pi / 4), NY + 0.85 * math.sin(a * math.pi / 4)) for a in range(8)],
           ZF, FRAME, lift=0.02)
m.cylinder_z(NX, NY, 0.5, ZF, ZF + 0.2, KEY, segments=8, back=False, side=BODY_L)

# ---- face buttons: four round dots in a diamond
FX, FY = 6.55, 5.0
for dx, dy in ((0, 0.9), (0.9, 0), (0, -0.9), (-0.9, 0)):
    m.cylinder_z(FX + dx, FY + dy, 0.44, ZF, ZF + 0.1, KEY, segments=8, back=False, side=BODY_L)

# ---- the row under the screen: Home, volume - / +, Select, Start
for x, w in ((-4.2, 0.55), (-2.4, 0.7), (-1.4, 0.7), (1.6, 0.9), (3.0, 0.9)):
    m.decal_xy(Model.rounded_rect(x - w / 2, 0.52, x + w / 2, 0.8, 0.1, 1), ZF, PILL, lift=0.03)
m.decal_xy([(-5.55, 0.56), (-5.35, 0.66), (-5.55, 0.76), (-5.75, 0.66)], ZF, LED, lift=0.03)

# ---- speaker slits in the lower corners
for sx in (-1, 1):
    for k in range(3):
        x = sx * (6.0 + 0.35 * k)
        m.decal_xy([(x - 0.07, 0.55), (x + 0.07, 0.55), (x + 0.07, 1.3), (x - 0.07, 1.3)], ZF, FRAME, lift=0.02)

# ---- L / R shoulder buttons wrapping the top corners
for sx in (-1, 1):
    x0, x1 = sorted((sx * 3.3, sx * 7.45))
    m.box(x0, 6.9, -0.9, x1, 7.62, 0.9, SHOULDER, faces={'bottom': None})

if __name__ == '__main__':
    m.save()
    print(m.stats())
