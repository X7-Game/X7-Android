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
KEY = (41, 41, 41)           # arrow keys, buttons: glossy black, a shade off the face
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


# Measured on a straight photo of a PSP-1000 (the owner's), on a 20 px grid
# (742 px = 17.04 cm), the right half (the left mirrors it), (x, y) cm:
#
# The whole outline, trims included, runs (5.60, 7.40) (6.58, 7.33) (7.03, 7.00)
# (7.90, 6.31) (8.36, 5.32) (8.52, 4.16) and the same down to (5.60, 0).
# The black face is NOT that outline: it is the tall screen block plus a
# lower grip lobe at each end, stepping in at the four corners; over the
# steps arch the silver trims (L and R on top, the chrome pieces below).
LOBE_R = [(6.10, 6.78), (7.44, 6.78), (7.90, 6.31), (8.36, 5.32), (8.52, 4.16),
          (8.36, 2.47), (7.90, 1.09), (7.44, 0.69), (6.25, 0.69)]
X = 8.52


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


# the body is the black face's shape (the block and the lobes; the hull's
# straight line across each step); the trims are bars standing off it
OUT = hull([(sx * x, y) for x, y in LOBE_R + [(5.6, 0.0), (5.6, H)] for sx in (-1, 1)])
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


# ---- shell: a loft. The outline repeated at several depths, inset where
# the edge curves away (z, inset): a short chamfer off the flat front, the
# chrome rim at the widest point, the sides, the back's roll. Silver where
# the trims are (the four corners outside the black face: L and R on top,
# the chrome pieces below), the rim black along the flat top, as on the
# real one.
PROF = [(ZF, 0.10), (ZF - 0.25, 0.0), (0.45, 0.0), (-0.70, 0.0), (ZB, 0.30)]
RINGS = [(z, offset(OUT, d) if d else list(OUT)) for z, d in PROF]
BAND_COL = [BODY, SILVER_L, SIDE, BACK_B]
CEN = (0.0, H / 2, 0.0)


def quad(pts, col):
    """A quad, its normal from its own winding, turned outwards."""
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = pts[0], pts[1], pts[2]
    u = (bx - ax, by - ay, bz - az)
    v = (cx - ax, cy - ay, cz - az)
    nrm = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    mc = [sum(p[k] for p in pts) / 4 - CEN[k] for k in range(3)]
    if sum(nrm[k] * mc[k] for k in range(3)) < 0:
        nrm = tuple(-c for c in nrm)
    m.polygon(pts, col, normal=nrm)


for k in range(len(RINGS) - 1):
    (za, ra), (zb, rb) = RINGS[k], RINGS[k + 1]
    for i in range(N):
        j = (i + 1) % N
        mx, my = (OUT[i][0] + OUT[j][0]) / 2, (OUT[i][1] + OUT[j][1]) / 2
        col = BAND_COL[k]
        if col is SILVER_L and my > H - 0.3:
            col = BODY                     # the flat top: black
        quad([(ra[i][0], ra[i][1], za), (ra[j][0], ra[j][1], za),
              (rb[j][0], rb[j][1], zb), (rb[i][0], rb[i][1], zb)], col)

# ---- the front: the black face, flat
m.polygon([(x, y, ZF) for x, y in RINGS[0][1]], BODY, normal=(0, 0, 1))

# ---- the trims: a thin silver bar arching over each corner's step, off the
# body, so the background shows between bar and body (L and R on top, the
# chrome pieces below). Seen from the front its face, from the side its
# outer face; it runs from the front's chamfer to near the back.
TRIM_TOP = [(5.50, 7.42), (6.55, 7.38), (7.05, 7.05), (7.60, 6.52)]
TRIM_BOT = [(5.50, 0.00), (6.95, 0.03), (7.35, 0.40), (7.80, 0.90)]
TW = 0.15                            # the bar's width, seen from the front
TZ0, TZ1 = -0.75, ZF - 0.12


def trim(path, sx, up):
    pts = [(sx * x, y) for x, y in path]
    inner = []
    for i, (x, y) in enumerate(pts):
        a, b = pts[max(0, i - 1)], pts[min(len(pts) - 1, i + 1)]
        tx, ty = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(tx, ty)
        nx, ny = -ty / ln, tx / ln             # a normal; turned to the body
        if (nx * (0 - x) + ny * (H / 2 - y)) < 0:
            nx, ny = -nx, -ny
        inner.append((x + nx * TW, y + ny * TW))
    for i in range(len(pts) - 1):
        o0, o1, i0, i1 = pts[i], pts[i + 1], inner[i], inner[i + 1]
        quad([(o0[0], o0[1], TZ1), (o1[0], o1[1], TZ1), (i1[0], i1[1], TZ1), (i0[0], i0[1], TZ1)], SILVER_L)
        quad([(o0[0], o0[1], TZ0), (o1[0], o1[1], TZ0), (o1[0], o1[1], TZ1), (o0[0], o0[1], TZ1)], SILVER)


for sx in (1, -1):
    trim(TRIM_TOP, sx, True)
    trim(TRIM_BOT, sx, False)
INN_B = RINGS[-1][1]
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

# ---- front, all measured on the photo (cm from the middle, up from the
# bottom): the lit screen 9.7 x 5.4 cm, 1.2 cm up, a thin glass border
m.decal_xy(Model.rounded_rect(-5.05, 1.02, 5.05, 6.84, 0.2, 1), ZF, GLASS, lift=0.02)
m.decal_xy([(-4.85, 1.2), (4.85, 1.2), (4.85, 6.66), (-4.85, 6.66)], ZF, SCREEN, lift=0.04)

# ---- D-pad: four separate arrow keys round a centre 1.8 cm in from the
# end
DPX, DPY = -6.71, 4.09
for k in range(4):
    c, s = math.cos(k * math.pi / 2), math.sin(k * math.pi / 2)
    # a block whose pointed end faces the cross's centre, as on the real one
    key = [(0.0, 0.3), (0.36, 0.6), (0.36, 1.2), (-0.36, 1.2), (-0.36, 0.6)]
    m.extrude_xy([(DPX + x * c - y * s, DPY + x * s + y * c) for x, y in key], ZF, ZF + 0.12, KEY, back=False,
                 side=False)

# ---- analog nub: under the D-pad's right half
NX, NY = -6.41, 1.78
m.decal_xy(disc(NX, NY, 0.62, 8), ZF, GLASS, lift=0.02)
m.cylinder_z(NX, NY, 0.5, ZF, ZF + 0.12, BODY_L, segments=8, back=False, side=GLASS)

# ---- face buttons: four round buttons 1 cm from their centre, in a faint

FX, FY = 6.71, 4.12
for dx, dy in ((0, 1.0), (1.03, 0), (0, -1.0), (-1.03, 0)):
    m.cylinder_z(FX + dx, FY + dy, 0.42, ZF, ZF + 0.1, KEY, segments=10, back=False, side=False)

# ---- the row along the bottom edge: Home, volume - / +, display, sound,
# Select, Start
for x, w in ((-4.93, 0.6), (-3.79, 0.42), (-2.55, 0.42), (1.75, 0.4), (2.53, 0.4), (3.88, 0.8), (4.87, 0.75)):
    m.decal_xy([(x - w / 2, 0.42), (x + w / 2, 0.42), (x + w / 2, 0.62), (x - w / 2, 0.62)], ZF, PILL, lift=0.03)

# ---- the power lamp, near the right end
m.decal_xy([(7.85, 2.22), (8.05, 2.22), (8.05, 2.42), (7.85, 2.42)], ZF, LED, lift=0.03)
if __name__ == '__main__':
    m.save()
    print(m.stats())
