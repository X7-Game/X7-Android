# SPDX-License-Identifier: GPL-3.0-or-later
"""Sony PlayStation 2 "slim" (SCPH-7xxxx, black), lying flat, front to +Z.

Real size about 23.0 x 2.8 x 15.2 cm (W x H x D). Laid out after the Commons
photos PS2-Slim-Console-Set.jpg, Sony-PlayStation-2-70001-Console-FL.jpg and
the stand-position photos of an open slim (PS2 Tray.jpg, PS2 Thin.jpg). What
makes it read as the slim PS2:
  * a very thin, flat, matte-black slab, three layers high: the top plates
    over the full footprint, under them a slightly set-back middle step with
    the memory card slits, under that the base with the ports
  * the top is smooth: a fixed left plate (about 8 cm), a glossy dark
    slanted band across the whole depth, and on the right the big flat disc
    lid (about 13.5 cm), hinged at its back edge and lifted at the front
  * front, left to right: two memory card slits (middle step) over the two
    controller ports, the two USB ports, the vent grille, the power switch;
    the blue OPEN light under the lid's left corner, the power and reset
    lights at the right end
  * under the lid the dark tray with a round well, the spindle and the
    laser window

The lid is the moving part "lid" (modelled closed, a solid slab). The well is
12.8 cm across (the 12 cm DVD has 0.4 cm clearance all round); the disc drops
in label side up onto the spindle. The hinge and the path are in
assets/models/systems/ps2.json.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

PLATE = (68, 68, 80)        # top plates (left plate and lid): matte black
BAND = (36, 38, 46)         # the glossy band between them
SIDE = (36, 36, 44)         # top-tier walls, lid underside
BASEW = (30, 30, 38)        # base walls
STEP = (56, 56, 68)         # the middle step (catches the light)
TRAY = (44, 44, 54)         # tray top under the lid
WELL = (22, 22, 28)         # disc well wall and floor
SPINDLE = (150, 154, 170)   # spindle (metal)
LENS = (70, 110, 220)       # laser lens
BLACK = (8, 8, 10)          # ports, slits, vents
PIN = (96, 98, 112)         # contacts inside the ports
LED = (60, 150, 255)        # blue lights
GREEN = (50, 220, 110)      # power light

HX, HZ = 11.5, 7.6          # half width, half depth (the top tier)
YT = 2.8                    # top
YL = 1.8                    # underside of the top tier, top of the base
YM = 1.45                   # the middle step's underside
CC = 0.0                    # corner cut of the plan: square, as the slim's corners (the owner's call)

# band and lid on the plan (x at the back, x at the front): the band slants a little
PB0, PB1 = (-3.9, -4.7), (-2.5, -2.5)   # left edge of the band, left edge of the lid (straight, so the lid swings clear)

# disc lid and well
CX, CZ = 4.6, -0.2          # well centre
RW = 6.4                    # well (hole) radius; disc radius 6.0
YF = 0.5                    # well floor
YSP = 1.0                   # spindle top = disc underside when seated
N = 20                      # circle segments

m = Model('ps2', 'console')


def dedup(pts):
    """The points without repeats (a corner cut of 0 leaves each corner twice)."""
    out = []
    for p in pts:
        if not out or (abs(p[0] - out[-1][0]) > 1e-9 or abs(p[1] - out[-1][1]) > 1e-9):
            out.append(p)
    if len(out) > 1 and abs(out[0][0] - out[-1][0]) < 1e-9 and abs(out[0][1] - out[-1][1]) < 1e-9:
        out.pop()
    return out


def outline(hx, hz, c):
    """The plan as a chamfered rectangle (corners cut by c)."""
    return dedup([(-hx + c, -hz), (hx - c, -hz), (hx, -hz + c), (hx, hz - c),
            (hx - c, hz), (-hx + c, hz), (-hx, hz - c), (-hx, -hz + c)])


def circ(r, n=N, cx=CX, cz=CZ):
    return [(cx + r * math.cos(2 * math.pi * i / n), cz + r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def walls(pts, y0, y1, col):
    n = len(pts)
    for i in range(n):
        (xa, za), (xb, zb) = pts[i], pts[(i + 1) % n]
        m.polygon([(xa, y0, za), (xb, y0, zb), (xb, y1, zb), (xa, y1, za)], col,
                  normal=((xa + xb) / 2, 0, (za + zb) / 2))


# ---------------------------------------------------------------- base: two steps
LOW = outline(HX - 0.45, HZ - 0.45, CC)          # the base
MID = outline(HX - 0.3, HZ - 0.3, CC)            # the middle step
walls(LOW, 0.0, YM, BASEW)
n = len(LOW)
for i in range(n):                               # the ledge between them
    j = (i + 1) % n
    m.polygon([(LOW[i][0], YM, LOW[i][1]), (LOW[j][0], YM, LOW[j][1]),
               (MID[j][0], YM, MID[j][1]), (MID[i][0], YM, MID[i][1])], STEP, normal=(0, 1, 0))
walls(MID, YM, YL, STEP)

# the tray top, with the round hole of the well: two halves split at z = CZ
IX = HX - 0.3
hole = circ(RW)                       # vertex 0 at +x, 5 at +z (front), 10 at -x, 15 at -z (back)
back_hole = [hole[k % N] for k in range(N, N // 2 - 1, -1)]        # +x .. back .. -x
front_hole = [hole[k] for k in range(N // 2, -1, -1)]               # -x .. front .. +x
m.polygon([(-IX, YL, CZ)] + [(x, YL, z) for x, z in MID[7:8] + MID[0:3]] + [(IX, YL, CZ)] +
          [(x, YL, z) for x, z in back_hole], TRAY, normal=(0, 1, 0))
m.polygon([(IX, YL, CZ)] + [(x, YL, z) for x, z in MID[3:7]] + [(-IX, YL, CZ)] +
          [(x, YL, z) for x, z in front_hole], TRAY, normal=(0, 1, 0))

# the well: wall (facing inward) and floor
for i in range(N):
    (xa, za), (xb, zb) = hole[i], hole[(i + 1) % N]
    mx, mz = (xa + xb) / 2 - CX, (za + zb) / 2 - CZ
    m.polygon([(xa, YF, za), (xb, YF, zb), (xb, YL, zb), (xa, YL, za)], WELL, normal=(-mx, 0, -mz))
m.polygon([(x, YF, z) for x, z in hole], WELL, normal=(0, 1, 0))

# spindle (platter + centring nub through the disc hole) and laser window
m.cylinder(CX, CZ, 1.6, YF, YSP, SPINDLE, segments=10, bottom=False)
m.cylinder(CX, CZ, 0.6, YSP, YSP + 0.25, SPINDLE, segments=8, bottom=False, side=BAND)
m.decal_xz([(CX - 0.7, CZ + 2.2), (CX + 0.7, CZ + 2.2), (CX + 0.7, CZ + 5.2), (CX - 0.7, CZ + 5.2)],
           YF, BLACK, lift=0.02)
m.decal_xz(circ(0.45, 6, CX, CZ + 3.4), YF, LENS, lift=0.04)

# ---------------------------------------------------------------- top tier: left plate and band
CL = HX - CC
m.prism(dedup([(-HX + CC, -HZ), (PB0[0], -HZ), (PB0[1], HZ), (-HX + CC, HZ), (-HX, HZ - CC), (-HX, -HZ + CC)]),
        YL, YT, PLATE, top=PLATE, bottom=False, side=SIDE)
m.prism([(PB0[0], -HZ), (PB1[0], -HZ), (PB1[1], HZ), (PB0[1], HZ)], YL, YT, BAND, top=BAND, bottom=False, side=SIDE)

# ---------------------------------------------------------------- disc lid (moving part)
with m.part('lid'):
    m.prism(dedup([(PB1[0], -HZ), (HX - CC, -HZ), (HX, -HZ + CC), (HX, HZ - CC), (HX - CC, HZ), (PB1[1], HZ)]),
            YL, YT, PLATE, top=PLATE, bottom=SIDE, side=SIDE)

# ---------------------------------------------------------------- front: ports, slits, lights
ZB = HZ - 0.45 + 0.02          # the base's front face
ZM = HZ - 0.3 + 0.02           # the middle step's front face
for cx in (-8.6, -4.0):        # controller ports (base) under the memory card slits (middle step)
    m.decal_xy([(cx - 1.6, 0.35), (cx + 1.6, 0.35), (cx + 1.6, 1.1), (cx + 1.25, 1.25),
                (cx - 1.25, 1.25), (cx - 1.6, 1.1)], ZB, BLACK, lift=0.0)
    m.decal_xy([(cx - 1.2, 0.6), (cx + 1.2, 0.6), (cx + 1.2, 0.85), (cx - 1.2, 0.85)], ZB, PIN, lift=0.02)
    m.decal_xy([(cx - 1.5, 1.52), (cx + 1.5, 1.52), (cx + 1.5, 1.72), (cx - 1.5, 1.72)], ZM, BLACK, lift=0.0)
for cx in (0.1, 2.7):          # USB ports
    m.decal_xy([(cx - 0.8, 0.45), (cx + 0.8, 0.45), (cx + 0.8, 1.1), (cx - 0.8, 1.1)], ZB, BLACK, lift=0.0)
    m.decal_xy([(cx - 0.55, 0.62), (cx + 0.55, 0.62), (cx + 0.55, 0.78), (cx - 0.55, 0.78)], ZB, PIN, lift=0.02)
for k in range(5):             # vent grille
    y0 = 0.3 + k * 0.2
    m.decal_xy([(4.4, y0), (8.2, y0), (8.2, y0 + 0.12), (4.4, y0 + 0.12)], ZB, BLACK, lift=0.0)
m.decal_xy([(9.3, 0.35), (10.4, 0.35), (10.4, 1.15), (9.3, 1.15)], ZB, BLACK, lift=0.0)   # power switch
m.decal_xy([(-1.5, 1.52), (-0.9, 1.52), (-0.9, 1.72), (-1.5, 1.72)], ZM, LED, lift=0.0)   # OPEN light
m.decal_xy([(8.4, 1.52), (9.0, 1.52), (9.0, 1.72), (8.4, 1.72)], ZM, GREEN, lift=0.0)     # power light
m.decal_xy([(9.8, 1.52), (10.3, 1.52), (10.3, 1.72), (9.8, 1.72)], ZM, PIN, lift=0.0)     # reset

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
