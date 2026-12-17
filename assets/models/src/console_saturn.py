# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Saturn, the black Western model 1 (MK-80000, the North American
model 1 with oval buttons), low-poly.

Real size 26.0 x 8.3 x 23.0 cm (W x H x D; Sega's published 260 x 83 x
230 mm).

References (Wikimedia Commons; copies in out/reference/saturn/, which git
ignores):
  * Sega-Saturn-Console-NA-Mk-I-FL.jpg, Sega-Saturn-Console-Set-Mk1.jpg
    (Evan Amos): the black model 1 itself, front three-quarter; its colours
    and buttons
  * Saturn_sega.jpg: the black model 1 from the front, above
  * Sega-Saturn-JP-Console-Mk1-01.jpg, -02, -03, -04, -05.jpg (Evan Amos):
    the grey Japanese model 1 (HST-3210, on its label), the same shell, for the top, the
    back, the sides and the underside (no black one is photographed there)
  The heights and proportions were checked by overlaying the model's
  outline on five of these photos (camera found by search; IoU 0.95-0.96).
  Commons has no straight front, top or side view of either colour.

Recognition list, by how much each adds at a glance:
  1. the silhouette: a wide, square, low box (26 x 23 x 8.3 cm): a tall
     lower body (to y 5.0) on a plinth set in 0.5 cm, and over it a thin
     upper slab overhanging 0.3 cm at the front; a flat top (y 8.0) whose
     front slopes down (from z 7.6, 25 degrees) to a short upright face
  2. the big colour fields, all black: the matt shell (a lifted black, 57),
     the glossy band on the front slope a step darker (32), the glossy lid a
     step lighter (65); every opening much darker (8 to 16)
  3. the lid: a rounded square 15.8 x 13.6 cm (a squircle, its front more
     rounded), proud of the top by 0.35 cm, with the slanting crease
     across it (thin at the left, widest towards the right)
  4. the cartridge slot behind the lid: a raised block 13 x 2.9 cm with the
     10.6 cm slot
  5. on the band: the oval POWER (left, x -8.4) and RESET (right, x 8.4)
     buttons, 2.3 x 1.2 cm, and the long OPEN button (3.8 x 1 cm) in the
     middle
  6. the lower front: the two controller ports (2.8 cm, metal frames) in a
     recessed middle 11.6 cm wide, between the two "fenders" that lean back
  7. the seams between the middle and the side panels (|x| 10.3), down the
     slope and across the sides' rear blocks; vent slots on both sides;
     the AC, AV and serial sockets, vents and the sticker on the back

The lid is the moving part "lid" (modelled closed): it rests on a ledge
round a real round well 12.6 cm across (the disc has 0.3 cm clearance);
the disc drops in label side up onto the spindle. The hinge and the path
are in assets/models/systems/saturn.json.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

BODY = (57, 57, 57)         # matt black shell, lifted so it shades (a grey whose RGB565 channels agree: no tint when shaded)
LID = (66, 65, 66)          # the lid, glossy: a step lighter
BAND = (33, 32, 33)         # glossy black band on the front slope
PLINTH = (41, 40, 41)       # plinth, well floor
SEAM = (16, 16, 16)         # seams, crease, the gap round the lid (openings: much darker)
BUTTON = (90, 89, 90)       # the three buttons
BLACK = (8, 8, 8)           # slots, ports, vents
SLOT = (49, 48, 49)         # the cartridge slot's block
PORTF = (132, 130, 132)     # the ports' metal frames, the back's sticker
WELL = (82, 81, 82)         # ledge and well wall
SPINDLE = (170, 172, 182)   # spindle (metal)
LENS = (70, 110, 220)       # laser lens

HX, HZ = 13.0, 11.5         # half width, half depth
YP = 0.5                    # plinth height
YL = 5.0                    # the seam: the upper slab overhangs the lower body
YT = 8.0                    # flat top
ZU = 11.5                   # upright front of the upper slab
ZL = 11.2                   # top of the lower body's front (under the overhang)
ZL0 = 10.7                  # its foot (the fenders lean back)
YU = 6.2                    # where the slope starts at the front
ZS = 7.6                    # where the slope meets the top
XC = 5.8                    # the recessed middle of the lower front: |x| < XC
ZC = 10.0                   # its face
YC = 3.3                    # its top

# lid and well
CX, CZ = 0.0, -0.4          # lid / well centre
LA, LBF, LBB = 7.9, 7.0, 6.6  # lid half width, front and back half depth
NF, NB = 2.6, 4.0           # squircle exponents, front and back half
GAP = 0.1
RW = 6.3                    # well radius (disc 6.0)
LID0, LID1 = 7.85, 8.35     # lid bottom (the ledge) / top
YF = 4.2                    # well floor
YSP = 4.8                   # spindle top = disc underside when seated

m = Model('saturn', 'console')


def strip(za, ya, zb, yb, x0, x1, col):
    """One edge of a side profile (z, y), extruded across x0..x1 (profile counter-clockwise)."""
    m.polygon([(x0, ya, za), (x1, ya, za), (x1, yb, zb), (x0, yb, zb)], col, normal=(0, -(zb - za), yb - ya))


def lid_r(a, grow=0.0):
    c, s = math.cos(a), math.sin(a)
    b, n = (LBF, NF) if s > 0 else (LBB, NB)
    return (abs(c / (LA + grow)) ** n + abs(s / (b + grow)) ** n) ** (-1.0 / n)


N = 24
ANG = [2 * math.pi * i / N for i in range(N)]
lid = [(CX + lid_r(a) * math.cos(a), CZ + lid_r(a) * math.sin(a)) for a in ANG]
cut = [(CX + lid_r(a, GAP) * math.cos(a), CZ + lid_r(a, GAP) * math.sin(a)) for a in ANG]
well = [(CX + RW * math.cos(a), CZ + RW * math.sin(a)) for a in ANG]

# ---------------------------------------------------------------- body shell
m.box(-HX + 0.5, 0.0, -HZ + 0.5, HX - 0.5, YP, ZC - 0.4, PLINTH, faces={'top': None, 'bottom': None})
SIDE = [(-HZ, YP), (ZL0, YP), (ZL, YL), (ZU, YL), (ZU, YU), (ZS, YT), (-HZ, YT)]
for x, nx in ((HX, 1), (-HX, -1)):
    m.polygon([(x, y, z) for z, y in SIDE], BODY, normal=(nx, 0, 0))
# shared edges: the slab's upright front, the slope, the back (its underside
# over the lower body faces down and is left out)
strip(ZU, YL, ZU, YU, -HX, HX, BODY)
strip(ZU, YU, ZS, YT, -HX, HX, BODY)
strip(-HZ, YT, -HZ, YP, -HX, HX, BODY)
# the lower front: the fenders, and the recessed middle with the ports
ZM = ZL0 + (ZL - ZL0) * (YC - YP) / (YL - YP)   # the fenders' face at y = YC
for x0, x1 in ((-HX, -XC), (XC, HX)):
    strip(ZL0, YP, ZL, YL, x0, x1, BODY)
strip(ZM, YC, ZL, YL, -XC, XC, BODY)
strip(ZC, YP, ZC, YC, -XC, XC, PLINTH)
for x, nx in ((-XC, 1), (XC, -1)):
    m.polygon([(x, y, z) for z, y in [(ZC, YP), (ZL0, YP), (ZM, YC), (ZC, YC)]], BODY, normal=(nx, 0, 0))

# flat top with the lid's opening: one sector per edge of the opening
X0, X1, Z0, Z1 = -HX, HX, -HZ, ZS


def hit(px, pz):
    dx, dz = px - CX, pz - CZ
    ts = []
    if dx > 1e-9:
        ts.append((X1 - CX) / dx)
    if dx < -1e-9:
        ts.append((X0 - CX) / dx)
    if dz > 1e-9:
        ts.append((Z1 - CZ) / dz)
    if dz < -1e-9:
        ts.append((Z0 - CZ) / dz)
    t = min(ts)
    return (CX + dx * t, CZ + dz * t)


def ang(p):
    return math.atan2(p[1] - CZ, p[0] - CX) % (2 * math.pi)


corners = [(X1, Z1), (X0, Z1), (X0, Z0), (X1, Z0)]
for i in range(N):
    a, b = cut[i], cut[(i + 1) % N]
    a0, a1 = ang(a), ang(b)
    if a1 < a0:
        a1 += 2 * math.pi
    cs = []
    for c in corners:
        ac = ang(c)
        if ac < a0:
            ac += 2 * math.pi
        if a0 < ac < a1:
            cs.append((ac, c))
    poly = [a, hit(*a)] + [c for _, c in sorted(cs)] + [hit(*b), b]
    m.polygon([(x, YT, z) for x, z in poly], BODY, normal=(0, 1, 0))

# the opening: its wall (the seam), the ledge the lid rests on, the well
for i in range(N):
    j = (i + 1) % N
    (xa, za), (xb, zb) = cut[i], cut[j]
    mx, mz = (xa + xb) / 2 - CX, (za + zb) / 2 - CZ
    m.polygon([(xa, LID0, za), (xb, LID0, zb), (xb, YT, zb), (xa, YT, za)], SEAM, normal=(-mx, 0, -mz))
    m.polygon([(well[i][0], LID0, well[i][1]), (xa, LID0, za), (xb, LID0, zb), (well[j][0], LID0, well[j][1])],
              WELL, normal=(0, 1, 0))
    (xa, za), (xb, zb) = well[i], well[j]
    mx, mz = (xa + xb) / 2 - CX, (za + zb) / 2 - CZ
    m.polygon([(xa, YF, za), (xb, YF, zb), (xb, LID0, zb), (xa, LID0, za)], WELL, normal=(-mx, 0, -mz))
m.polygon([(x, YF, z) for x, z in well], PLINTH, normal=(0, 1, 0))

# spindle and laser window
m.cylinder(CX, CZ, 1.5, YF, YSP, SPINDLE, segments=10, bottom=False)
m.cylinder(CX, CZ, 0.6, YSP, YSP + 0.3, SPINDLE, segments=8, bottom=False, side=SEAM)
m.decal_xz([(CX - 0.8, CZ + 2.0), (CX + 0.8, CZ + 2.0), (CX + 0.8, CZ + 5.4), (CX - 0.8, CZ + 5.4)], YF, BLACK, lift=0.02)
m.decal_xz([(CX + 0.5 * math.cos(2 * math.pi * k / 8), CZ + 3.3 + 0.5 * math.sin(2 * math.pi * k / 8)) for k in range(8)],
           YF, LENS, lift=0.04)

# ---------------------------------------------------------------- the lid (moving part)
with m.part('lid'):
    m.prism(lid, LID0, LID1, LID)
    # the slanting crease across it, thin at the left, widest towards the right
    m.decal_xz([(CX - 6.6, CZ - 1.7), (CX + 2.6, CZ - 1.25), (CX + 5.3, CZ - 0.85),
                (CX + 4.7, CZ - 0.3), (CX + 2.2, CZ - 0.75)], LID1, SEAM, lift=0.02)

# ---------------------------------------------------------------- the front slope: band and buttons
SN = (0, ZU - ZS, YT - YU)                     # its outward normal (up and front)
SL = math.sqrt(SN[1] ** 2 + SN[2] ** 2)
TILT = math.degrees(math.atan2(YT - YU, ZU - ZS))


def on_slope(x, z, lift=0.02):
    y = YU + (ZU - z) * (YT - YU) / (ZU - ZS)
    return (x, y + lift * SN[1] / SL, z + lift * SN[2] / SL)


m.polygon([on_slope(x, z) for x, z in ((-10.2, ZU - 0.05), (10.2, ZU - 0.05), (10.2, ZS + 0.25), (-10.2, ZS + 0.25))],
          BAND, normal=SN)
for x in (-10.3, 10.3):                        # seams: middle / side panels, over the top and down the slope
    m.polygon([on_slope(x - 0.06, z, 0.03) for z in (ZU, ZS)] + [on_slope(x + 0.06, z, 0.03) for z in (ZS, ZU)],
              SEAM, normal=SN)
    m.decal_xz([(x - 0.06, ZS), (x + 0.06, ZS), (x + 0.06, -HZ), (x - 0.06, -HZ)], YT, SEAM)
for sx in (-1, 1):                             # the side panels' cross seams
    m.decal_xz([(sx * 10.36, -1.6), (sx * HX, -1.6), (sx * HX, -1.45), (sx * 10.36, -1.45)], YT, SEAM)


def button(outline, x, z):
    """A flat button (outline in x, z about its centre) standing on the slope at (x, z)."""
    ids = m.prism(outline, -0.15, 0.25, BUTTON, bottom=False, side=SEAM)
    rot = Model.rot_x(TILT)
    _, y, _ = on_slope(x, z, 0)
    m.transform(ids, lambda p: (lambda q: (q[0] + x, q[1] + y, q[2] + z))(rot(p)))


oval = [(1.15 * math.cos(2 * math.pi * k / 10), 0.62 * math.sin(2 * math.pi * k / 10)) for k in range(10)]
button(oval, -8.4, 9.9)                        # POWER
button(oval, 8.4, 9.9)                         # RESET
button(Model.rounded_rect(-1.9, -0.5, 1.9, 0.5, 0.45, segments=1), 0.0, 10.5)    # OPEN

# ---------------------------------------------------------------- cartridge slot behind the lid
m.box(-6.5, YT, -10.9, 6.5, 8.4, -8.0, SLOT, faces={'bottom': None})
m.decal_xz([(-5.3, -9.75), (5.3, -9.75), (5.3, -9.25), (-5.3, -9.25)], 8.4, BLACK)

# ---------------------------------------------------------------- lower front: the two controller ports
for cx in (-2.9, 2.9):
    m.decal_xy([(cx - 1.4, 1.35), (cx + 1.4, 1.35), (cx + 1.4, 2.35), (cx - 1.4, 2.35)], ZC, PORTF, lift=0.02)
    m.decal_xy([(cx - 1.15, 1.55), (cx + 1.15, 1.55), (cx + 1.15, 2.15), (cx - 1.15, 2.15)], ZC, BLACK, lift=0.04)

# ---------------------------------------------------------------- vent slots on both sides
for x, nx in ((HX + 0.02, 1), (-HX - 0.02, -1)):
    for k in range(8):
        z0 = -9.6 + k * 1.45
        q = [(x, 4.3, z0), (x, 4.3, z0 + 0.5), (x, 7.0, z0 + 0.5), (x, 7.0, z0)]
        m.polygon(q, BLACK, normal=(nx, 0, 0))

# ---------------------------------------------------------------- back
ZK = -HZ - 0.02


def back_rect(x0, y0, x1, y1, col, z=ZK):
    m.polygon([(x1, y0, z), (x0, y0, z), (x0, y1, z), (x1, y1, z)], col, normal=(0, 0, -1))


back_rect(-6.0, 1.0, 4.0, 3.0, PORTF)            # the sticker (no text)
back_rect(-11.2, 3.4, -9.2, 4.6, BLACK)          # AC in
back_rect(-10.6, 1.2, -9.6, 2.2, BLACK)          # AV out (round DIN)
back_rect(-8.4, 1.3, -6.9, 2.1, BLACK)           # RF / serial
for k in range(6):                               # vents
    x0 = -3.0 + k * 1.2
    back_rect(x0, 3.7, x0 + 0.5, 5.4, BLACK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
