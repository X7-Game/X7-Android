# SPDX-License-Identifier: GPL-3.0-or-later
"""Microsoft Xbox, the original 2001 console (black, green jewel), lying flat, front to +Z.

The case carries no model number other than "Xbox" (none found on the
Commons photos or in the manual), so the unit is the launch console as a
whole: black case, green jewel, four controller ports.

Real size 32.4 x 10.2 x 26.4 cm (W x H x D, published); the model is
32.48 x 9.95 x 26.58. Positions below are in cm from the middle of the plan.

References (Wikimedia Commons; copies in out/reference/xbox/, not in git):
  Xbox-Console-Flat-Top.jpg (the plan, 28.1 px/cm), Xbox-Console-Front.jpg
  (front, 28.9 px/cm), Xbox-Console-Side-L.jpg and Xbox-Console-Side-R.jpg
  (sides: heights, the grille), Xbox-Console-Back-Flat.jpg (back),
  Xbox-Console-FL.jpg and Xbox-Console-FR.jpg (front-left and front-right
  from above: the comparison views), Xbox-Console-Open-Drives.jpg (the DVD
  drive sits behind the left half of the front, so the tray is the left part
  of the band), DVD-ROM_for_Xbox.jpg (the disc). The front, side and back
  photos are taken from a little above, not straight.

What makes it read as the Xbox, ranked:
  1. the silhouette: a big black box, wide and flat (32.4 x 26.4, 7.3 cm at
     the walls), the top swelling to 9.95 round the jewel; the plan's
     corners cut 0.8 cm
  2. the big raised X on the top: four broad arms from the corners to the
     middle, a little domed, standing about 0.6 above what lies between
     them
  3. the round green JEWEL in the middle: 6.8 cm across, glowing green, in a
     dark dish 8.6 cm across
  4. between the arms, sunk 0.6 below them: the two big ribbed vent ramps at
     the sides (fins across, lighter tops, dark gaps) and the two small
     glossy triangular notches at the front and back
  5. the front in relief: the centre column (6.8 cm wide, x -3.4..3.4)
     stands 0.7 cm forward of the port panels either side; its top meets the
     front notch where the X's arms come down over the front edge; the lip
     under the arms (y 6.2-7.3) is flush with the column and overhangs the
     panels
  6. the dark band across the front (y 4.8-6.2, set back with the panels):
     its left 12.9 cm is the disc tray's front (the logo plate, over ports
     1-2, its right end flush with the column)
  7. in the column, the round silver eject button over the small dark grey
     power button
  8. the four controller ports, two on each set-back panel (centred at
     x = +-5.7 and +-9.3, 2.4 x 1.4, dark, flush decals with a light pin bar)
  9. the side grilles: very dark, with two rows of tall slots showing the
     silver shield behind

The disc tray is the moving part "tray" (modelled closed, a slide). It runs
in a dark tunnel behind the band and slides 13.8 cm out to the front; its
well (12.5 cm across) takes the 12 cm DVD label side up. How it moves and
the disc's path are in assets/models/systems/xbox.json. No logos or text.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402

BODY = (60, 60, 64)          # the black plastic, matte
LIP = (52, 52, 56)           # the front's walls (a touch darker than the top)
BAND = (34, 34, 38)          # the band across the front, the tray's front
VENT = (26, 26, 28)          # the sunk vent ramps and notches, the dish
FIN = (74, 74, 80)           # the fins' tops (they catch the light)
STEP = BAND                  # the step walls round the X's arms
NOTCH = (44, 44, 48)         # the notches: glossy, a touch darker than the arms
GRILLE = (14, 14, 16)               # the side grilles: openings, much darker than the shell
SLOT = (124, 126, 132)         # the metal shield seen through the grille
DARK = (14, 14, 16)          # ports, seams, the tray tunnel
PIN = SLOT                   # inside the ports
EJECT = (178, 180, 188)      # the silver eject button
POWER = (92, 92, 98)         # the power button
JEWEL = glow((110, 210, 40))  # the green jewel, lit
JEWEL_SIDE = (60, 130, 30)   # its edge
TRAY = (40, 40, 44)          # the tray's top
WELL = (22, 22, 26)          # the tray's well
SPINDLE = EJECT

W2, D2, C = 16.2, 13.2, 0.8  # half width, half depth, corner cut of the plan
HE = 7.3                     # the top at the walls
HN = 7.0                     # the notches' and the centre column's top at the wall
HV = 8.0                     # the side wall's top under the vent, in the middle
STEP_N, STEP_V = 0.6, 0.6    # how far the notches and vents are sunk at their apex

# the band and the tray (the hole in the front)
YB0, YB1 = 4.8, 6.2          # the band
HX0, HX1 = -12.85, 0.15      # the hole (= the tunnel) across
TX0, TX1 = -12.8, 0.1        # the tray's front piece
TZB = -1.4                   # the back of the tray
ZT = -2.0                    # the back of the tunnel
TCX, TCZ, TR = -6.35, 5.8, 6.25   # the tray's well (closed)
# the front's relief (Xbox-Console-FL, -Front): the centre column stands
# forward of the port panels and the band by REC; the lip above the band
# (under the X's arms) is flush with the column and overhangs the panels
REC = 0.7
ZR = D2 - REC                # the port panels' and the band's plane
TY, TF = 5.9, 5.35           # the tray's top, the well's floor
NT = 16

m = Model('xbox', 'console')


def hp(x, z):
    """The X's top: highest round the jewel, 7.3 at the walls."""
    s = max(abs(x) / W2, abs(z) / D2)
    return 10.1 - 2.8 * s


def tri_up(a, b, c, col):
    n = ((b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]),
         (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]),
         (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]))
    return m.tri(a, b, c, col) if n[1] >= 0 else m.tri(a, c, b, col)


def P(x, z, y=None):
    return (x, hp(x, z) if y is None else y, z)


# ------------------------------------------------------------------ the X
# the plateau's boundary, by angle round the middle (one quadrant, mirrored)
VA = 6.7        # the vent's apex, x
VB = 9.0        # the vent's base on the side wall, +-z
NA = 9.4        # the notch's apex, z
NB = 3.4        # the notch's base on the front wall, +-x
q = [(VA, 0.0), (W2, VB), (W2, D2 - C), (W2 - C, D2), (NB, D2), (0.0, NA)]
bound = []
for sx, sz in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
    pts = [(sx * x, sz * z) for x, z in q]
    if sx * sz < 0:
        pts = pts[::-1]
    bound += pts
bound = sorted({(round(x, 6) + 0.0, round(z, 6) + 0.0) for x, z in bound},
               key=lambda p: math.atan2(p[1], p[0]) % (2 * math.pi))

RR, RJ = 4.3, 3.4           # the dish's rim, the jewel
YD, YJ, YJC = 9.0, 9.7, 9.95   # the dish's floor, the jewel's edge, its crown
ring = [(RR * math.cos(2 * math.pi * i / NT), RR * math.sin(2 * math.pi * i / NT)) for i in range(NT)]


def ang(p):
    return math.atan2(p[1], p[0]) % (2 * math.pi)


# zip the ring to the boundary, by angle
i = j = 0
nb, nr = len(bound), len(ring)
while i < nr or j < nb:
    a_r = ang(ring[(i + 1) % nr]) if i + 1 < nr else 2 * math.pi
    a_b = ang(bound[(j + 1) % nb]) if j + 1 < nb else 2 * math.pi
    r0, b0 = ring[i % nr], bound[j % nb]
    if (a_r <= a_b and i < nr) or j >= nb:
        r1 = ring[(i + 1) % nr]
        tri_up(P(*r0), P(*r1), P(*b0), BODY)
        i += 1
    else:
        b1 = bound[(j + 1) % nb]
        tri_up(P(*r0), P(*b1), P(*b0), BODY)
        j += 1

# the dish and the jewel
for k in range(NT):
    a0, a1 = 2 * math.pi * k / NT, 2 * math.pi * (k + 1) / NT
    o0, o1 = ring[k], ring[(k + 1) % NT]
    i0 = (RJ * math.cos(a0), RJ * math.sin(a0))
    i1 = (RJ * math.cos(a1), RJ * math.sin(a1))
    tri_up(P(*o0), P(*o1), (i1[0], YD, i1[1]), VENT)
    tri_up(P(*o0), (i1[0], YD, i1[1]), (i0[0], YD, i0[1]), VENT)
    m.polygon([(i0[0], YD, i0[1]), (i1[0], YD, i1[1]), (i1[0], YJ, i1[1]), (i0[0], YJ, i0[1])], JEWEL_SIDE,
              normal=(math.cos((a0 + a1) / 2), 0, math.sin((a0 + a1) / 2)))
    tri_up((i0[0], YJ, i0[1]), (i1[0], YJ, i1[1]), (0.0, YJC, 0.0), JEWEL)

# the sunk notches (front, back) and vents (sides), and the steps down to them
for sz in (1, -1):
    apex_hi = P(0.0, sz * NA)
    apex = (0.0, apex_hi[1] - STEP_N, sz * NA)
    bl, br = (-NB, HN, sz * D2), (NB, HN, sz * D2)
    tri_up(bl, br, apex, NOTCH)
    for sx in (1, -1):
        top = (sx * NB, HE, sz * D2)
        low = (sx * NB, HN, sz * D2)
        m.polygon([top, apex_hi, apex, low], STEP, normal=(-sx * (D2 - NA), 0, sz * NB))


def vent_plane(sx, sz):
    """Height of the vent face (the half towards sz) at (x, z)."""
    A = (sx * VA, hp(VA, 0) - STEP_V, 0.0)
    B = (sx * W2, HE, sz * VB)
    M = (sx * W2, HV, 0.0)
    # y = A.y + (x - A.x) * gx + z * gz
    gx = (M[1] - A[1]) / (M[0] - A[0])
    gz = (B[1] - M[1]) / B[2]
    return lambda x, z: A[1] + (x - A[0]) * gx + z * gz


NF = 6
for sx in (1, -1):
    A = (sx * VA, hp(VA, 0) - STEP_V, 0.0)
    A_hi = P(sx * VA, 0.0)
    M = (sx * W2, HV, 0.0)
    for sz in (1, -1):
        B = (sx * W2, HE, sz * VB)
        tri_up(A, B, M, VENT)
        m.polygon([A_hi, B, A], STEP, normal=(sx * VB, 0, -sz * (W2 - VA)))
        h = vent_plane(sx, sz)
        for k in range(NF):
            zc = sz * (0.9 + 1.32 * k)
            z0, z1 = zc - 0.24, zc + 0.24
            pts = []
            for z in (z0, z1):
                xe = VA + (W2 - VA) * abs(z) / VB + 0.2
                pts.append((sx * xe, z))
            q4 = [(pts[0][0], z0), (sx * (W2 - 0.08), z0), (sx * (W2 - 0.08), z1), (pts[1][0], z1)]
            tri_up(*[(x, h(x, z) + 0.03, z) for x, z in q4[:3]], FIN)
            tri_up(*[(x, h(x, z) + 0.03, z) for x, z in (q4[0], q4[2], q4[3])], FIN)

# ------------------------------------------------------------------ the walls
X0 = W2 - C
# front: the port panels and the band, set back; the centre column; the lip
XR = W2 - (ZR - (D2 - C))   # where the set-back plane meets the cut corner
for sx in (1, -1):
    q = [(sx * NB, 0, ZR), (sx * XR, 0, ZR), (sx * XR, YB0, ZR), (sx * NB, YB0, ZR)]
    m.polygon(q, LIP, normal=(0, 0, 1))                                     # port panel
xl = -XR
m.polygon([(xl, YB0, ZR), (HX0, YB0, ZR), (HX0, YB1, ZR), (xl, YB1, ZR)], BAND, normal=(0, 0, 1))   # left of the tray
m.polygon([(NB, YB0, ZR), (XR, YB0, ZR), (XR, YB1, ZR), (NB, YB1, ZR)], BAND, normal=(0, 0, 1))     # right band
# the column: its front (the tray's end passes through its band), and its sides
m.quad((-NB, 0, D2), (NB, 0, D2), (NB, YB0, D2), (-NB, YB0, D2), LIP)
m.quad((HX1, YB0, D2), (NB, YB0, D2), (NB, YB1, D2), (HX1, YB1, D2), BAND)
m.quad((-NB, YB1, D2), (NB, YB1, D2), (NB, HN, D2), (-NB, HN, D2), LIP)
m.polygon([(NB, 0, D2), (NB, 0, ZR), (NB, YB1, ZR), (NB, YB1, D2)], STEP, normal=(1, 0, 0))
m.polygon([(-NB, 0, ZR), (-NB, 0, D2), (-NB, YB0, D2), (-NB, YB0, ZR)], STEP, normal=(-1, 0, 0))
# the lip over the panels, flush with the column, and its underside
for sx in (1, -1):
    q = [(sx * NB, YB1, D2), (sx * X0, YB1, D2), (sx * X0, HE, D2), (sx * NB, HE, D2)]
    m.polygon(q, LIP, normal=(0, 0, 1))
# back
m.polygon([(X0, 0, -D2), (-X0, 0, -D2), (-X0, HE, -D2), (-NB, HE, -D2), (-NB, HN, -D2), (NB, HN, -D2),
           (NB, HE, -D2), (X0, HE, -D2)], LIP, normal=(0, 0, -1))
# sides: the top rises under the vent
for sx in (1, -1):
    x = sx * W2
    m.polygon([(x, 0, D2 - C), (x, 0, -D2 + C), (x, HE, -D2 + C), (x, HE, -VB), (x, HV, 0.0), (x, HE, VB),
               (x, HE, D2 - C)], LIP, normal=(sx, 0, 0))
    # the grille, with the shield showing through in two rows
    xs = x + sx * 0.02
    m.polygon([(xs, 0.7, 8.6), (xs, 0.7, -8.6), (xs, 6.9, -8.0), (xs, 6.9, 8.0)], GRILLE, normal=(sx, 0, 0))
    xs = x + sx * 0.04
    for y0, y1 in ((1.4, 3.3), (4.0, 5.9)):
        for k in range(11):           # Side-L: two rows of tall slots, the shield silver behind
            zc = -7.5 + 1.5 * k
            m.polygon([(xs, y0, zc + 0.4), (xs, y0, zc - 0.4), (xs, y1, zc - 0.4), (xs, y1, zc + 0.4)], SLOT,
                      normal=(sx, 0, 0))
# the cut corners
for sx in (1, -1):
    for sz in (1, -1):
        a, b = (sx * W2, sz * (D2 - C)), (sx * (W2 - C), sz * D2)
        if sz > 0:            # at the front: the panels' plane below the lip, the whole cut above
            r = (sx * XR, ZR)
            m.polygon([(a[0], 0, a[1]), (r[0], 0, r[1]), (r[0], YB1, r[1]), (a[0], YB1, a[1])], LIP,
                      normal=(sx, 0, sz))
            m.polygon([(a[0], YB1, a[1]), (b[0], YB1, b[1]), (b[0], HE, b[1]), (a[0], HE, a[1])], LIP,
                      normal=(sx, 0, sz))
            continue
        m.polygon([(a[0], 0, a[1]), (b[0], 0, b[1]), (b[0], HE, b[1]), (a[0], HE, a[1])], LIP,
                  normal=(sx, 0, sz))

# the tray's tunnel, behind the hole (inside faces, dark)
m.polygon([(HX0, YB0, ZR), (-NB, YB0, ZR), (-NB, YB0, D2), (HX1, YB0, D2), (HX1, YB0, ZT), (HX0, YB0, ZT)],
          DARK, normal=(0, 1, 0))                                                   # floor, up
m.polygon([(HX0, YB1, ZR), (-NB, YB1, ZR), (-NB, YB1, D2), (HX1, YB1, D2), (HX1, YB1, ZT), (HX0, YB1, ZT)],
          DARK, normal=(0, -1, 0))                                                  # ceiling, down
m.polygon([(HX0, YB0, ZT), (HX0, YB0, ZR), (HX0, YB1, ZR), (HX0, YB1, ZT)], DARK, normal=(1, 0, 0))   # left wall
m.polygon([(HX1, YB0, D2), (HX1, YB0, ZT), (HX1, YB1, ZT), (HX1, YB1, D2)], DARK, normal=(-1, 0, 0))  # right wall
m.quad((HX0, YB0, ZT), (HX1, YB0, ZT), (HX1, YB1, ZT), (HX0, YB1, ZT), DARK)          # back, +z

# ------------------------------------------------------------------ the front's details
ZD = D2
for cx in (-9.3, -5.7, 5.7, 9.3):     # controller ports, on the set-back panels
    m.decal_xy(Model.rounded_rect(cx - 1.2, 0.8, cx + 1.2, 2.2, 0.45, 2), ZR, DARK)
    m.decal_xy([(cx - 0.75, 1.35), (cx + 0.75, 1.35), (cx + 0.75, 1.65), (cx - 0.75, 1.65)], ZR, PIN, lift=0.04)
m.cylinder_z(0.0, 3.1, 0.62, ZD, ZD + 0.18, EJECT, segments=10, back=False)        # eject
m.cylinder_z(0.0, 1.2, 0.42, ZD, ZD + 0.12, POWER, segments=8, back=False)         # power

# ------------------------------------------------------------------ the tray (moving part)
ZTF = ZR - 0.6                # the back of the tray's front piece
with m.part('tray'):
    # its front steps with the front: the logo plate in the band's plane, its
    # right end flush with the column
    m.prism([(TX0, ZTF), (TX1, ZTF), (TX1, D2), (-NB, D2), (-NB, ZR), (TX0, ZR)],
            YB0 + 0.05, YB1 - 0.05, BAND, top=TRAY, bottom=False)
    hole = [(TCX + TR * math.cos(2 * math.pi * k / NT), TCZ + TR * math.sin(2 * math.pi * k / NT)) for k in range(NT)]
    back_hole = [hole[k % NT] for k in range(NT, NT // 2 - 1, -1)]
    front_hole = [hole[k] for k in range(NT // 2, -1, -1)]
    PX0, PX1 = TX0 + 0.05, TX1 - 0.05
    m.polygon([(PX0, TY, TCZ), (PX0, TY, TZB), (PX1, TY, TZB), (PX1, TY, TCZ)] +
              [(x, TY, z) for x, z in back_hole], TRAY, normal=(0, 1, 0))
    m.polygon([(PX1, TY, TCZ), (PX1, TY, ZTF), (PX0, TY, ZTF), (PX0, TY, TCZ)] +
              [(x, TY, z) for x, z in front_hole], TRAY, normal=(0, 1, 0))
    YP0 = YB0 + 0.2
    m.quad((PX0, YP0, TZB), (PX0, YP0, ZTF), (PX0, TY, ZTF), (PX0, TY, TZB), TRAY)        # left side
    m.quad((PX1, YP0, ZTF), (PX1, YP0, TZB), (PX1, TY, TZB), (PX1, TY, ZTF), TRAY)        # right side
    m.quad((PX1, YP0, TZB), (PX0, YP0, TZB), (PX0, TY, TZB), (PX1, TY, TZB), TRAY)        # back
    for k in range(NT):       # the well: wall facing in, floor
        (xa, za), (xb, zb) = hole[k], hole[(k + 1) % NT]
        mx, mz = (xa + xb) / 2 - TCX, (za + zb) / 2 - TCZ
        m.polygon([(xa, TF, za), (xb, TF, zb), (xb, TY, zb), (xa, TY, za)], WELL, normal=(-mx, 0, -mz))
    m.polygon([(x, TF, z) for x, z in hole], WELL, normal=(0, 1, 0))
    m.cylinder(TCX, TCZ, 0.6, TF, TF + 0.25, SPINDLE, segments=8, bottom=False)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
