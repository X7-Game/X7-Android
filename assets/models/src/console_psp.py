# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PlayStation Portable (PSP-1000, piano black), handheld standing upright
on its long bottom edge, screen to +Z.

Real size 17.0 x 7.4 x 2.3 cm. From photos (Wikimedia Commons "Psp-1000.jpg",
the UMD door open, the back):

  * the outline: a long slab, big rounded top corners (r 3), smaller rounded
    bottom corners (r 2.2), flat top and bottom edges
  * front, glossy black; a silver band runs round the lower edges and the
    ends (here the front bevel and the side), and the L / R shoulder buttons
    are silver, flush with the curved top corners
  * the wide screen high in the face (more room under it than over it): a
    dark glass 10 x 5.4 with the LCD inside; D-pad at the left: four separate
    arrow keys with pointed ends in a round dark well, the analog nub under
    it; at the right the four round buttons in a round well; under the
    screen a row of small pills (Home, volume - / +, display, sound, Select,
    Start); small speaker holes by the lower screen corners; power lamp
  * back: the UMD drive. A big door, hinged along its top edge, covers the
    disc bay; it has a round window. The bay is a pocket 6.8 x 6.6 cm in the
    back face, deep enough for the door and the UMD behind it, whose printed
    side faces the back of the console.

The door is the moving part "door" (modelled closed, flush with the back). It
turns about its top edge, backwards and up (see systems/psp.json). Its top
inner edge is chamfered so that it clears the body and the UMD as it opens.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

# greys are picked so that RGB565 keeps them neutral
BODY = (24, 24, 24)          # piano black, front face
BODY_L = (66, 66, 66)        # black bevel on the top edge, the screen glass's edge
SILVER_L = (198, 198, 198)   # silver front bevel (the band)
SILVER = (165, 165, 165)     # silver sides at the shoulders
SIDE = (33, 33, 33)          # sides
BACK = (33, 33, 33)          # back face
BACK_B = (49, 49, 49)        # back bevel
GLASS = (16, 16, 16)         # screen glass, wells, slots
SCREEN = (82, 82, 82)        # LCD, off
KEY = (49, 49, 49)           # arrow keys, buttons, nub
KEY_L = (90, 90, 90)         # their rims
PILL = (165, 165, 165)       # Home, volume, Select, Start
DOOR = (74, 74, 74)          # the UMD door
WINDOW = (41, 41, 41)        # the window in the door
LED = (60, 220, 100)         # power lamp

m = Model('psp', 'console')

X, H = 8.5, 7.4              # half length, height
RT, RB = 3.0, 2.2            # top / bottom corner radius
ZF, ZB = 1.15, -1.15         # front and back faces
BF, BB = 0.45, 0.2           # front and back bevel

# the UMD bay (pocket in the back face)
BX0, BX1 = -4.3, 2.5
BY0, BY1 = 0.4, 7.0
PD = 0.8                     # depth: the floor is at ZB + PD
CX, CY = (BX0 + BX1) / 2, (BY0 + BY1) / 2
DX0, DX1 = BX0 + 0.05, BX1 - 0.05      # the door
DY0, DY1 = BY0 + 0.05, BY1 - 0.05
DT = 0.18                    # door thickness


def corner(cx, cy, r, a0, n):
    return [(cx + r * math.cos(math.radians(a0 + 90.0 * k / (n - 1))),
             cy + r * math.sin(math.radians(a0 + 90.0 * k / (n - 1)))) for k in range(n)]


# counter-clockwise seen from +Z: top right, top left, bottom left, bottom right
OUT = (corner(X - RT, H - RT, RT, 0, 5) + corner(-X + RT, H - RT, RT, 90, 5) +
       corner(-X + RB, RB, RB, 180, 4) + corner(X - RB, RB, RB, 270, 4))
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


def disc(cx, cy, r, n=12, a0=0.0):
    return [(cx + r * math.cos(a0 + 2 * math.pi * i / n), cy + r * math.sin(a0 + 2 * math.pi * i / n))
            for i in range(n)]


INN_F = [(x, y + 0.3 if y < 1.0 else y - 0.3 if y > H - 0.6 else y) for x, y in offset(OUT, BF)]   # wider band below, thin above
INN_B = offset(OUT, BB)

# ---- shell: front face, front bevel, sides, back bevel, back face (with the bay)
m.polygon([(x, y, ZF) for x, y in INN_F], BODY, normal=(0, 0, 1))
for i in range(N):
    j = (i + 1) % N
    a, b = OUT[i], OUT[j]
    mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
    top_edge = my > H - 0.5 and abs(mx) < X - RT        # the flat top: black
    shoulder = my > H - RT - 0.2 and abs(mx) > X - RT - 0.2 and not top_edge   # L / R on the top corners
    nx, ny = b[1] - a[1], a[0] - b[0]
    ln = math.hypot(nx, ny)
    nx, ny = nx / ln, ny / ln
    ia, ib = INN_F[i], INN_F[j]
    m.polygon([(a[0], a[1], ZF - BF), (b[0], b[1], ZF - BF), (ib[0], ib[1], ZF), (ia[0], ia[1], ZF)],
              BODY_L if top_edge else SILVER_L, normal=(nx * 0.7, ny * 0.7, 0.7))
    m.polygon([(a[0], a[1], ZB + BB), (b[0], b[1], ZB + BB), (b[0], b[1], ZF - BF), (a[0], a[1], ZF - BF)],
              SILVER if shoulder else SIDE, normal=(nx, ny, 0))
    ia, ib = INN_B[i], INN_B[j]
    m.polygon([(a[0], a[1], ZB + BB), (ia[0], ia[1], ZB), (ib[0], ib[1], ZB), (b[0], b[1], ZB + BB)], BACK_B,
              normal=(nx * 0.7, ny * 0.7, -0.7))
for rect in ((-99, BX0, -99, 99), (BX1, 99, -99, 99), (BX0, BX1, BY1, 99), (BX0, BX1, -99, BY0)):
    piece = clip(INN_B, *rect)
    if len(piece) >= 3:
        m.polygon([(x, y, ZB) for x, y in piece], BACK, normal=(0, 0, -1))

# ---- the bay (faces point into it) and the spindle on its floor
ZFL = ZB + PD
m.polygon([(BX0, BY1, ZB), (BX1, BY1, ZB), (BX1, BY1, ZFL), (BX0, BY1, ZFL)], GLASS, normal=(0, -1, 0))
m.polygon([(BX0, BY0, ZB), (BX1, BY0, ZB), (BX1, BY0, ZFL), (BX0, BY0, ZFL)], GLASS, normal=(0, 1, 0))
m.polygon([(BX0, BY0, ZB), (BX0, BY1, ZB), (BX0, BY1, ZFL), (BX0, BY0, ZFL)], GLASS, normal=(1, 0, 0))
m.polygon([(BX1, BY0, ZB), (BX1, BY1, ZB), (BX1, BY1, ZFL), (BX1, BY0, ZFL)], GLASS, normal=(-1, 0, 0))
m.polygon([(BX0, BY0, ZFL), (BX1, BY0, ZFL), (BX1, BY1, ZFL), (BX0, BY1, ZFL)], BACK_B, normal=(0, 0, -1))
SY = 0.5 + 3.3               # where the UMD's disc centre is when it is seated
m.polygon([(x, y, ZFL - 0.02) for x, y in disc(CX, SY, 0.9, 8)], KEY_L, normal=(0, 0, -1))

# ---- the door (moving part), closed: flush with the back, top inner edge chamfered
with m.part('door'):
    prof = [(ZB, DY0), (ZB + DT, DY0), (ZB + DT, DY1 - 0.7), (ZB, DY1)]       # (z, y)
    m.extrude_yz(prof, DX0, DX1, DOOR, side=DOOR)
    zz = ZB - 0.02
    m.polygon([(x, y, zz) for x, y in disc(CX, CY, 2.15)], GLASS, normal=(0, 0, -1))
    m.polygon([(x, y, zz - 0.02) for x, y in disc(CX, CY, 1.8)], WINDOW, normal=(0, 0, -1))
    m.polygon([(DX1 - 1.5, DY1 - 0.55, zz), (DX1 - 0.4, DY1 - 0.55, zz), (DX1 - 0.4, DY1 - 0.3, zz),
               (DX1 - 1.5, DY1 - 0.3, zz)], GLASS, normal=(0, 0, -1))          # the latch

# ---- back: the battery cover seam on the right
m.polygon([(3.2, 0.9, ZB - 0.02), (7.7, 0.9, ZB - 0.02), (7.7, 6.5, ZB - 0.02), (3.2, 6.5, ZB - 0.02)],
          BACK_B, normal=(0, 0, -1))
m.polygon([(3.35, 1.05, ZB - 0.04), (7.55, 1.05, ZB - 0.04), (7.55, 6.35, ZB - 0.04), (3.35, 6.35, ZB - 0.04)],
          BACK, normal=(0, 0, -1))

# ---- front: the screen glass and the LCD
m.decal_xy(Model.rounded_rect(-4.95, 1.55, 4.95, 6.95, 0.3, 1), ZF, GLASS, lift=0.02)
m.decal_xy([(-4.65, 1.8), (4.65, 1.8), (4.65, 6.7), (-4.65, 6.7)], ZF, SCREEN, lift=0.04)

# ---- D-pad: a round well and four separate arrow keys (pointed ends)
DPX, DPY = -6.7, 5.0
m.decal_xy(disc(DPX, DPY, 1.55, 12), ZF, GLASS, lift=0.02)
for k in range(4):
    c, s = math.cos(k * math.pi / 2), math.sin(k * math.pi / 2)
    key = [(-0.4, 0.25), (0.4, 0.25), (0.4, 0.9), (0.0, 1.35), (-0.4, 0.9)]
    m.extrude_xy([(DPX + x * c - y * s, DPY + x * s + y * c) for x, y in key], ZF, ZF + 0.12, KEY, back=False,
                 side=False)

# ---- analog nub
NX, NY = -6.7, 2.4
m.decal_xy(disc(NX, NY, 0.85, 8), ZF, GLASS, lift=0.02)
m.cylinder_z(NX, NY, 0.65, ZF, ZF + 0.2, KEY, segments=8, back=False, side=KEY_L)

# ---- face buttons: four round buttons in a round well
FX, FY = 6.7, 4.3
m.decal_xy(disc(FX, FY, 1.6, 12), ZF, GLASS, lift=0.02)
for dx, dy in ((0, 0.88), (0.88, 0), (0, -0.88), (-0.88, 0)):
    m.cylinder_z(FX + dx, FY + dy, 0.42, ZF, ZF + 0.1, KEY, segments=8, back=False, side=KEY_L)

# ---- the row under the screen: Home, volume - / +, display, sound, Select, Start
for x, w in ((-5.9, 0.9), (-4.3, 0.5), (-3.5, 0.5), (0.3, 0.45), (1.2, 0.45), (2.8, 1.1), (4.2, 1.1)):
    m.decal_xy([(x - w / 2, 0.95), (x + w / 2, 0.95), (x + w / 2, 1.27), (x - w / 2, 1.27)], ZF, PILL, lift=0.03)

# ---- speaker holes by the lower screen corners, the power lamp
for sx in (-1, 1):
    m.decal_xy([(sx * 5.3 - 0.18, 1.68), (sx * 5.3 + 0.18, 1.68), (sx * 5.3 + 0.18, 1.84), (sx * 5.3 - 0.18, 1.84)],
               ZF, GLASS, lift=0.03)
m.decal_xy([(7.15, 1.75), (7.35, 1.75), (7.35, 1.95), (7.15, 1.95)], ZF, LED, lift=0.03)

if __name__ == '__main__':
    m.save()
    print(m.stats())
