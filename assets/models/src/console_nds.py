# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo DS, the original model (NTR-001, platinum silver), opened.
Real size 14.87 x 8.47 x 2.89 cm closed (Nintendo's spec sheet).

The bottom half lies flat on y = 0, front to +Z, centred on the origin; the
top half stands up behind it, turned 125 degrees about the hinge.

Measured on photos (Wikimedia Commons), each on a pixel grid:

  * PLAN, "DS Front Closed Comparison.jpg" (the DS closed, from straight
    above; 626 px = 14.87 cm): the outline a rectangle, the hinge-end
    corners r 0.5, the far corners r 0.65 (the bottom half's front corners
    r 0.8, "Nintendo DS (aberta).jpg"); the hinge in a notch of the top half,
    about 7 cm wide and 1.0 cm deep
  * BOTTOM HALF FACE, "Nintendo DS.jpg" (open, from nearly above; the
    keystone corrected: 43.2 px/cm at the back, 45.9 at the front, the
    face centred at x = 481 px): three raised plates on the face, the
    D-pad plate, the touch-screen plate (its edges bevelled) and the
    button plate, from 3.55 cm behind the centre to 2.4 cm in front, with
    a groove between them; in front of them the front band with the
    microphone and the two lamps
  * TOP HALF FACE, the same photo and "Nintendo DS (aberta).jpg" (the top
    half nearly face-on, 54.1 px/cm): the black screen surround 7.56 cm
    wide, 1.25 to 7.55 cm from the hinge end; the speakers DOT grids, 4
    rows of 6 either side, beside the lower part of the screen; four
    small rubber bumpers by the corners of the surround
  * THICKNESS, "Nintendo DS (parte traseira).jpg" (closed, from the back)
    and "Nintendo DS (aberta).jpg": the bottom half 1.72 cm, its lower
    0.62 cm the black bottom shell; the top half 1.07 cm; the halves 0.1
    apart when closed (the bumpers)
  * BACK EDGE, "Nintendo DS (parte traseira).jpg" and Nintendo's manual
    (from the front: L, the power socket, Slot-1, the strap hook, the
    stylus, R): Slot-1 (the game card slot) is in the black band of the
    back edge, centred 0.1 cm right of the middle; L and R round the back
    corners

Slot-1 is a pocket 3.6 wide and 0.5 high running 3.35 cm forwards; the card
goes in flat, label DOWN (the manual), contacts first, and 0.3 cm of it
stays out. Slot-2 (GBA) is a dark slot in the black band of the front edge.
No logos or printed text.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

SILVER = (206, 210, 214)     # the plates, the top half's face
SILVER_D = (172, 176, 184)   # the bottom half's face round the plates
SIDE = (148, 152, 160)       # the sides
ROLL = (190, 194, 200)       # the rolled top edges
LR = (116, 120, 128)         # L and R
BLACK = (40, 40, 44)         # the bottom shell, slots, speaker dots
BEZEL = (24, 24, 24)         # the screen surrounds
LCD = (66, 70, 74)           # the screens, off
KEY = (32, 32, 36)           # D-pad, ABXY
PILL = (90, 94, 100)         # power, Start, Select
HINGE = (186, 190, 198)
LED = (60, 210, 90)

m = Model('nds', 'console')

# ---- the measured plan (cm), "DS Front Closed Comparison.jpg"
X0, X1 = -7.435, 7.435
ZB, ZF = -4.235, 4.235
RB, RF = 0.55, 0.80          # the bottom half's back corners (cut) and front ones (round)
RTF = 0.65                   # the top half's far corners (its hinge-end ones cut by 0.4)
HL = 1.72                    # the bottom half's height
BAND = 0.62                  # its black bottom shell
YI, YO = HL + 0.10, 2.89     # the top half, closed: its face and its back
YP, ZP = (YI + YO) / 2, ZB + 0.535   # the hinge axis
OPEN = float(os.environ.get('NDS_OPEN', 125.0))   # the opening angle (env: for matching a photo)
NOTCH_X, NOTCH_D = 3.5, 1.1  # the hinge notch in the top half

# Slot-1 in the back edge
SX0, SX1 = -1.70, 1.90
SY0, SY1 = 0.10, 0.60
SZ1 = ZB + 3.35


def offset(pts, d):
    """Every vertex moved inwards by d (CCW polygon; concave corners too)."""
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


def edge_normal(a, b):
    """The outward normal (x, z) of edge a -> b of a CCW (x, z) polygon."""
    dx, dz = b[0] - a[0], b[1] - a[1]
    ln = math.hypot(dx, dz)
    return dz / ln, -dx / ln


def quad(pts, col, out):
    """A quad facing the side `out` (x, y, z) points to."""
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = pts[0], pts[1], pts[2]
    u = (bx - ax, by - ay, bz - az)
    v = (cx - ax, cy - ay, cz - az)
    nrm = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    if sum(nrm[k] * out[k] for k in range(3)) < 0:
        nrm = tuple(-c for c in nrm)
    return m.polygon(pts, col, normal=nrm)


def loft(outline, rings, colour, skip=None):
    """The outline lofted through rings [(y, inset)], bottom to top; band k
    of edge i coloured colour(k, i, edge midpoint); skip(k, i) leaves a
    quad out (it is built by hand)."""
    rs = [(y if callable(y) else (lambda x, y=y: y), offset(outline, d) if d else list(outline)) for y, d in rings]
    n = len(outline)
    ids = []
    for k in range(len(rs) - 1):
        (ya, ra), (yb, rb) = rs[k], rs[k + 1]
        for i in range(n):
            j = (i + 1) % n
            if skip and skip(k, i):
                continue
            nx, nz = edge_normal(outline[i], outline[j])
            mid = ((outline[i][0] + outline[j][0]) / 2, (outline[i][1] + outline[j][1]) / 2)
            ids += quad([(ra[i][0], ya(ra[i][0]), ra[i][1]), (ra[j][0], ya(ra[j][0]), ra[j][1]),
                         (rb[j][0], yb(rb[j][0]), rb[j][1]), (rb[i][0], yb(rb[i][0]), rb[i][1])],
                        colour(k, i, mid), (nx, 0, nz))
    return ids, rs


def plate(outline, inset, y0, y1, top, side):
    """A raised plate on the face: outline (x, z) CCW, its top inset (a bevel)."""
    up = offset(outline, inset) if inset else outline
    ids = []
    n = len(outline)
    for i in range(n):
        j = (i + 1) % n
        nx, nz = edge_normal(outline[i], outline[j])
        ids += quad([(outline[i][0], y0, outline[i][1]), (outline[j][0], y0, outline[j][1]),
                     (up[j][0], y1, up[j][1]), (up[i][0], y1, up[i][1])], side, (nx, 0, nz))
    ids += m.polygon([(x, y1, z) for x, z in up], top, normal=(0, 1, 0))
    return ids


def face_xz(pts, y, col, lift=0.012):
    return m.polygon([(x, y + lift, z) for x, z in pts], col, normal=(0, 1, 0))


# ======================================================== the bottom half
# the back corners, where L and R are, cut straight (they hide behind the
# top half); the front ones round
_f = [(X1 - RF + RF * math.cos(math.radians(a)), ZF - RF + RF * math.sin(math.radians(a))) for a in (0, 45, 90)]
LOW = ([(X1 - RB, ZB), (X1, ZB + RB)] + _f + [(-x, z) for x, z in reversed(_f)] + [(X0, ZB + RB), (X0 + RB, ZB)])
BACK_EDGE = 9                # the edge (x0 + rb, ZB) -> (x1 - rb, ZB)


def low_colour(k, i, mid):
    if k == 0:
        return BLACK
    if k == 1:
        # L and R: the back corners, the upper band of the side
        return LR if i in (0, 8) else SIDE
    return ROLL


# the top edge rolls off broadly all round (the front lip in "Nintendo DS
# (aberta).jpg" curves down over the upper third of the front)
low_ids, low_rings = loft(LOW, [(0.0, 0.0), (BAND, 0.0), (HL - 0.54, 0.0), (HL, 0.45)], low_colour,
                          skip=lambda k, i: k == 0 and i == BACK_EDGE)
m.polygon([(x, HL, z) for x, z in low_rings[-1][1]], SILVER_D, normal=(0, 1, 0))

# the back edge's black band, with Slot-1 cut out
bx0, bx1 = X0 + RB, X1 - RB
for x0, y0, x1, y1 in ((bx0, 0.0, SX0, BAND), (SX1, 0.0, bx1, BAND), (SX0, 0.0, SX1, SY0), (SX0, SY1, SX1, BAND)):
    m.polygon([(x0, y0, ZB), (x1, y0, ZB), (x1, y1, ZB), (x0, y1, ZB)], BLACK, normal=(0, 0, -1))
# the pocket (its faces point into it)
m.polygon([(SX0, SY0, ZB), (SX1, SY0, ZB), (SX1, SY0, SZ1), (SX0, SY0, SZ1)], BEZEL, normal=(0, 1, 0))
m.polygon([(SX0, SY1, ZB), (SX1, SY1, ZB), (SX1, SY1, SZ1), (SX0, SY1, SZ1)], BEZEL, normal=(0, -1, 0))
m.polygon([(SX0, SY0, ZB), (SX0, SY1, ZB), (SX0, SY1, SZ1), (SX0, SY0, SZ1)], BEZEL, normal=(1, 0, 0))
m.polygon([(SX1, SY0, ZB), (SX1, SY1, ZB), (SX1, SY1, SZ1), (SX1, SY0, SZ1)], BEZEL, normal=(-1, 0, 0))
m.polygon([(SX0, SY0, SZ1), (SX1, SY0, SZ1), (SX1, SY1, SZ1), (SX0, SY1, SZ1)], BEZEL, normal=(0, 0, -1))

# Slot-2 (GBA) in the front edge's black band ("Nintendo DS (aberta).jpg")
m.decal_xy([(-3.05, 0.10), (3.05, 0.10), (3.05, 0.48), (-3.05, 0.48)], ZF, BEZEL, lift=0.01)

# ---- the three raised plates ("Nintendo DS.jpg", corrected for keystone)
PZ0, PZ1 = -3.55, 2.42
PY = HL + 0.08
C = 0.3                      # the plates' outer corners follow the body's
PX = 6.95                    # their outer edges, at the roll
plate([(-4.10, PZ0), (-4.10, PZ1), (-PX + C, PZ1), (-PX, PZ1 - C), (-PX, PZ0 + C), (-PX + C, PZ0)],
      0.0, HL, PY, SILVER, SIDE)                                                    # the D-pad plate
plate([(4.10, PZ0), (PX - C, PZ0), (PX, PZ0 + C), (PX, PZ1 - C), (PX - C, PZ1), (4.10, PZ1)],
      0.0, HL, PY, SILVER, SIDE)                                                    # the button plate
plate([(-3.95, PZ0), (3.95, PZ0), (3.95, PZ1), (-3.95, PZ1)], 0.16, HL, PY, SILVER, ROLL)   # the screen plate

# the touch screen: the dark window, the LCD
face_xz([(-3.42, -3.43), (3.42, -3.43), (3.42, 1.35), (-3.42, 1.35)], PY, BEZEL, 0.008)
face_xz([(-3.12, -3.28), (3.12, -3.28), (3.12, 1.20), (-3.12, 1.20)], PY, LCD, 0.016)

# ---- the D-pad: a cross 2.2 cm across, arms 0.78 wide, centred (-5.84, -0.84)
DX, DZ = -5.84, -0.84
A, W = 1.10, 0.39
cross = [(W, -A), (W, -W), (A, -W), (A, W), (W, W), (W, A), (-W, A), (-W, W), (-A, W), (-A, -W), (-W, -W), (-W, -A)]
m.prism([(DX + x, DZ - z) for x, z in cross], PY, PY + 0.16, KEY, bottom=False)
# the power button above it
face_xz([(-6.22, -3.10), (-5.22, -3.10), (-5.22, -2.73), (-6.22, -2.73)], PY, PILL)

# ---- A B X Y round (5.96, -0.86), 0.85 / 0.81 from it, r 0.38
FX, FZ = 5.96, -0.86
for dx, dz in ((0, -0.81), (0.85, 0), (0, 0.81), (-0.85, 0)):
    m.cylinder(FX + dx, FZ + dz, 0.38, PY, PY + 0.13, KEY, segments=5, bottom=False)
# Select, Start
for x0, x1 in ((4.78, 5.71), (5.94, 6.94)):
    face_xz([(x0, -3.15), (x1, -3.15), (x1, -2.80), (x0, -2.80)], PY, PILL)

# ---- the front band: the microphone, the two lamps
face_xz([(-3.39, 3.13), (-3.27, 3.13), (-3.27, 3.50), (-3.39, 3.50)], HL, BLACK)
face_xz([(2.92, 3.13), (3.04, 3.13), (3.04, 3.50), (2.92, 3.50)], HL, LED)          # power (the charge lamp, off, not drawn)

# ======================================================== the hinge
# the barrel along the axis, in the top half's notch; the bottom half's two
# knuckles at its ends, each on a post from the face; the top half's raised
# block on it, right of the middle ("DS Front Closed Comparison.jpg")
m.cylinder_x(ZP, YP, 0.46, -3.45, 3.45, HINGE, segments=6)
for x0, x1 in ((-3.45, -3.0), (2.55, 3.45)):
    m.box(x0, HL - 0.15, ZP - 0.36, x1, YP, ZP + 0.36, SIDE, faces={'bottom': None, 'top': None})
m.cylinder_x(ZP, YP, 0.53, -0.10, 2.55, SILVER_D, segments=6)

# ======================================================== the top half
# built closed (its face down on the bottom half), then turned up
# The plan: the hinge-end corners small (chamfered), the far ones r 0.65,
# the notch; split at x = +-4.8 for the lid's back: a flat middle, the outer
# thirds sloping down 0.22 to the edges ("Nintendo DS (pechada).jpg", the
# closed DS from the front in "Nintendo ds.jpg")
LIDX = 4.8
CT = 0.4
_a = [(X1 - RTF + RTF * math.cos(math.radians(a)), ZF - RTF + RTF * math.sin(math.radians(a))) for a in (0, 45, 90)]
TOP = ([(X1 - CT, ZB), (X1, ZB + CT)] + _a + [(LIDX, ZF), (-LIDX, ZF)] + [(-x, z) for x, z in reversed(_a)] +
       [(X0, ZB + CT), (X0 + CT, ZB), (-LIDX, ZB), (-NOTCH_X, ZB), (-NOTCH_X, ZB + NOTCH_D), (NOTCH_X, ZB + NOTCH_D),
        (NOTCH_X, ZB), (LIDX, ZB)])
XE = X1 - 0.22


def lid_y(x):
    return YO - 0.22 * min(1.0, max(0.0, (abs(x) - LIDX) / (XE - LIDX)))


t0 = len(m.tris)
top_ids, top_rings = loft(TOP, [(YI, 0.22), (YP, 0.0), (lid_y, 0.22)], lambda k, i, mid: (SIDE, ROLL)[k])
m.polygon([(x, YI, z) for x, z in top_rings[0][1]], SILVER, normal=(0, -1, 0))      # the face
lid = top_rings[-1][1]
for idx in ((17, 0, 1, 2, 3, 4, 5), (5, 6, 12, 13, 14, 15, 16, 17), (6, 7, 8, 9, 10, 11, 12)):   # the lid's back
    pts = [(lid[i][0], lid_y(lid[i][0]), lid[i][1]) for i in idx]
    quad(pts, SILVER_D if len(idx) == 8 else ROLL, (0, 1, 0))


def face_down(pts, col, lift=0.012):
    """A flat area on the top half's face (closed: facing down), v measured
    from the hinge end."""
    return m.polygon([(x, YI - lift, ZB + v) for x, v in pts], col, normal=(0, -1, 0))


face_down([(-3.78, 1.25), (3.78, 1.25), (3.78, 7.55), (-3.78, 7.55)], BEZEL, 0.01)
face_down([(-3.45, 1.55), (3.45, 1.55), (3.45, 7.25), (-3.45, 7.25)], LCD, 0.02)
# the rubber bumpers by the surround's corners
for bx, bv in ((-4.75, 7.95), (4.75, 7.95), (-4.8, 1.06), (4.8, 1.06)):
    face_down([(bx - 0.16, bv - 0.16), (bx + 0.16, bv - 0.16), (bx + 0.16, bv + 0.16), (bx - 0.16, bv + 0.16)],
              SIDE, 0.015)
# the speakers: dot grids, 4 rows of 6, either side of the screen
for sx in (-1, 1):
    for row in range(4):
        v = 1.75 + 0.5 * row
        for col in range(6):
            x = sx * (4.25 + 0.424 * col)
            face_down([(x - 0.08, v - 0.07), (x + 0.08, v - 0.07), (x, v + 0.09)], BLACK, 0.015)
m.transform(list(range(t0, len(m.tris))), Model.rot_x(-OPEN, YP, ZP))

if __name__ == '__main__':
    m.save()
    print(m.stats())
