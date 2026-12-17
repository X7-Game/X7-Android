# SPDX-License-Identifier: GPL-3.0-or-later
"""Atari Jaguar, the 1993 console (model J8001, FCC ID EBAJ8001), black, front to +Z.

Real size 24.1 x 6.35 x 25.4 cm (W x H x D, Atari's published size); the
model is 24.1 x 6.32 x 24.34 (the depth is what the photos' overlays agree
on, see "Known differences" in the hand-in). Positions below are in the
final model's cm, z measured from the back edge.

References (Wikimedia Commons; copies in out/reference/jaguar/, not in git):
  Atari_jaguar4.jpg (top, nearly straight down: the plan), Atari-Jaguar-Back.jpg
  (back, straight: heights), Atari-Jaguar-Bare-HL.jpg and Atari-Jaguar-Bare-LL.jpg
  (front-left high and low: the seat, the pocket, the bezel; the overlays
  were fitted on these), Atari-Jaguar-Bare-LR.jpg, Atari_Jaguar_console.jpg
  (front-right), Atari-Jaguar-Console-Set.jpg. No straight side photo exists
  on Commons.

What makes it read as the Jaguar, ranked:
  1. the silhouette: a low wedge, 6.3 cm high at the back (the block),
     the hood at about 4.9 round the seat, falling to about 3 cm at the
     front; the plan nearly square (24.1 x 24.3), the front corners
     squeezed in
  2. the HOOD: the broad centre of the top, its edges creases that run
     straight back past the pocket and sweep out to the front corners; the
     lower WINGS either side at the back carry the two ribbed FIN STACKS
     (dark gaps, 6.2 cm high at the back edge, running down to the middle)
  3. the RAISED BLOCK across the back between the fin stacks, 13 cm wide
     (its sides the hood's creases): a flat plateau at 6.3 cm, the
     highest part of the top, framing the pocket on all four sides (2.2 cm
     of it behind the pocket, then the back bevel; 0.6 at the ends; a
     0.5 cm border in front at 5.4). Its front border is a crisp 0.3 step
     down to the RAMP, which climbs 0.45 from the seat's back edge (7.3 cm
     from the back) to the step (5.9 from the back); beside the pocket the
     block's corners fall forward along the creases as lit sloping faces
  4. the CARTRIDGE POCKET cut into the block: an open well 11.6 cm across,
     2.9 to 5.3 cm from the back, its floor at 3.0 cm, so 3.3 deep at the
     back and 2.4 at the front lip. Seen from the front and above you look
     INTO it: the back wall's inside a lit dark grey, the end walls lit
     (the near one catches the light), the floor darker, the slot's mouth
     (11.1 x 2.0, down to 1.3 cm, a gold connector in it) darkest. A
     cartridge stands in it with its label and handle above the block
  5. the CD unit's SEAT on the hood in front of the ramp: a flat disc
     11.0 cm across, centre 13.2 from the back, at 4.6 cm, a little darker
     than the shell; round it a narrow step (0.15 wide) only slightly
     darker than the shell, the top round it 0.05 to 0.13 higher behind
     and at the sides and falling away in front. It reads by its flatness
     and edge, not an outline
  6. the front BEZEL: a lens shape 14.4 cm across, 20.2 cm from the back to
     the front edge, standing 0.4 proud of the hood, darker and glossier;
     the orange power button (an oval 1.9 x 1.1, raised 0.25) on its upper
     edge, 20.7 from the back
  7. the two controller ports under the bezel's lower lip (2.1 x 1.0, dark
     flush decals with a light pin bar), centred 2.2 cm either side of the
     middle
  8. the side rails: 0.35 cm strips along the lower sides

No moving parts (the pocket has no flaps); the cartridge drops straight
down into the pocket, label to the front (assets/models/systems/jaguar.json).
No logos or text.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

BODY = (66, 66, 70)          # the black plastic, lit
WING = (58, 58, 62)          # the wings and fin stacks
SIDE = (46, 46, 50)          # the walls
BASE = (36, 36, 40)          # under the nose
DISH = (66, 66, 71)          # the round dish (smooth, a touch darker)
FIN = (24, 24, 26)           # the gaps between the fins
DARK = (10, 10, 12)          # ports, the seam, the slot's mouth
# the pocket, seen into from the front (Bare-HL, Console-Set): its back
# wall's inside a lit dark grey, the side walls darker, the floor darker
# still (it faces the light, so its colour is set lower), the mouth darkest.
# The values are shared with the shell's so the palette stays small.
P_BACK = (40, 40, 44)        # the back wall's inside, facing the viewer
P_SIDE = (66, 66, 70)        # the end walls: the key light misses the one in view (= BODY)
P_FRONT = (36, 36, 40)       # the front wall's inside, rarely seen (= BASE)
POCKET = (24, 24, 26)        # the floor (= FIN)
MOUTH = DARK
GROOVE = (56, 56, 61)        # the seat's edge: a narrow step, barely darker
GOLD = (150, 126, 60)        # the connector in the slot
PIN = (110, 110, 116)        # inside the ports
BUTTON = (228, 84, 40)       # the power button
NOSE = (42, 42, 48)          # the nose's top (glossier, a touch darker than the hood)

m = Model('jaguar', 'console')

ZB, ZF = -11.3, 10.3         # back edge, the front edge where the nose sits
# the cartridge pocket (Atari_jaguar4: the opening 11.6 cm across near the
# back edge; Bare-HL, Console-Set: vertical walls, the plateau behind it a
# little deeper than the opening; its front lip lower than the plateau, so
# from the front you see into it) and the slot's mouth in its floor (before
# the KZ, KY stretch)
SLOT_X, SLOT_Z0, SLOT_Z1 = 5.8, -8.5, -6.2     # the pocket's opening
Y_POCKET = 2.8                                 # its floor
MOUTH_X, MOUTH_Z, MOUTH_T = 5.55, -7.2, 0.97   # the slot's mouth: half width, centre, half thickness
Y_MOUTH = 1.2                                  # the bottom of the slot (the cartridge stands on it)
W2 = 11.7                    # the shell; the side rails stand out 0.35 more (24.1 cm overall)
RAIL = 0.35

# the CD unit's seat: a flat disc 11 cm across, a narrow step round it, the
# top round it a millimetre or two higher at the back and sides and falling
# away in front; it sits below the block (Atari-Jaguar-Back: seen from behind
# it only just shows over the block; Bare-HL: the ramp climbs behind it)
DCZ, DR, DRO, ND = 1.4, 5.5, 5.65, 16
HD = 4.3                    # the disc's height

# the raised block across the back between the fin stacks (Atari-Jaguar-Back:
# 13.2 cm wide, its sides the hood's creases; Bare-HL, Console-Set): a flat
# plateau at 5.85 framing the pocket on all four sides, its front edge a
# crisp step down to the ramp that climbs to it from the seat's back edge
ZBLOCK, ZRAMP = -5.7, -5.66

# rows, back to front: z, the top's height on the middle line, the wing's
# height, the hood's crease (its top edge, the foot on the wing), the plan's
# squeeze at the front corners, and (optional) the crease's height when it
# differs from the middle's (Atari_jaguar4, Back, Bare-HL, Bare-LL,
# Console-Set: the block high at the back, the pocket's front lip, the step
# and the ramp below it, the hood and the seat lower; before the KZ, KY
# stretch)
ROWS = [
    (-11.3, 5.0, 5.7, 6.4, 6.6, 1.0),
    (-10.6, 5.85, 6.05, 6.4, 6.6, 1.0),
    (-8.5, 5.85, 5.45, 6.4, 6.6, 1.0),
    (-6.2, 5.0, 5.05, 6.4, 6.6, 1.0, 5.85),       # the pocket's front lip; the block's sides stay up
    (-5.7, 5.0, 4.96, 6.4, 6.6, 1.0, 5.45),       # the border's front edge, the block's sides falling
    (-5.66, 4.75, 4.95, 6.4, 6.6, 1.0, 5.4),       # the step's foot: the top of the ramp
    (-4.6, 4.5, 4.75, 6.4, 6.6, 1.0, 4.7),
    (-2.5, 4.5, 4.3, 6.5, 7.3, 1.0, 4.6),
    (0.0, 4.5, 3.85, 7.0, 7.9, 1.0, 4.5),
    (2.5, 4.45, 3.55, 7.8, 8.8, 1.0, 4.45),
    (5.0, 4.3, 3.35, 8.8, 9.8, 1.0, 4.3),
    (8.0, 3.6, 3.05, 9.8, 10.7, 0.99),
    (9.2, 3.1, 2.95, 10.0, 10.8, 0.96),
    (10.3, 2.8, 2.7, 10.0, 10.8, 0.86),
]


def row_points(r):
    """The row's vertices from -x to +x: (x, y, z)."""
    z, hc, hw, ei, eo, warp = r[:6]
    crown = 0.0 if z <= 5.0 else 0.45
    edge = r[6] if len(r) > 6 else hc - crown       # the hood's crease (the block's side at the back)
    hw = min(hw, edge - 0.15)
    m1 = max(eo + 0.5, 10.4)
    half = [(0.0, hc), (3.0, hc - crown * (3.0 / ei) ** 2), (SLOT_X, hc - crown * (SLOT_X / ei) ** 2),
            (ei, edge), (eo, hw), (m1, hw - 0.05), (W2, hw - 0.6)]
    pts = [(-x * warp, y, z) for x, y in reversed(half[1:])] + [(x * warp, y, z) for x, y in half]
    return pts


GRID = [row_points(r) for r in ROWS]
NC = len(GRID[0])
MID = NC // 2


def tri_up(a, b, c, col):
    n1 = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2])
    return m.tri(a, b, c, col) if n1 >= 0 else m.tri(a, c, b, col)


# ------------------------------------------------------------------ the top
top_tris = []
for j in range(len(GRID) - 1):
    for i in range(NC - 1):
        a, b, c, d = GRID[j][i], GRID[j][i + 1], GRID[j + 1][i + 1], GRID[j + 1][i]
        if abs(a[0]) <= SLOT_X + 1e-6 and abs(b[0]) <= SLOT_X + 1e-6 and a[2] == SLOT_Z0:
            continue                               # the pocket
        if MID - 3 <= i < MID + 3 and ZRAMP - 1e-6 <= a[2] < 8.0 - 1e-6:
            continue                               # the disc's surround
        wing = abs(i - MID + 0.5) > 2.5            # outside the hood's crease
        col = WING if wing else BODY
        if i >= MID:
            top_tris += tri_up(a, b, c, col) + tri_up(a, c, d, col)
        else:
            top_tris += tri_up(a, b, d, col) + tri_up(b, c, d, col)

# ------------------------------------------------------------------ the CD seat
# the top round it: from the groove's outer edge out to the grid (the cells
# |x| <= 5.8 between the pocket and z = 7.5), zipped by angle round the disc
ZS_ = [r[0] for r in ROWS]
jA, jB = ZS_.index(ZRAMP), ZS_.index(8.0)
cols = range(MID - 3, MID + 4)
bound = [GRID[jA][i] for i in cols] + [GRID[jB][i] for i in cols]
bound += [GRID[j][MID - 3] for j in range(jA + 1, jB)] + [GRID[j][MID + 3] for j in range(jA + 1, jB)]


def ang(p):
    return math.atan2(p[2] - DCZ, p[0]) % (2 * math.pi)


bound = sorted(bound, key=ang)


def surround(a):
    """The top's height at the groove's outer edge: a millimetre or two above
    the disc at the back and sides (the ramp starts there), below it in front,
    where the top falls away."""
    s = math.sin(a)
    return HD + 0.12 + 0.07 * min(0.0, s) - 0.55 * max(0.0, min(1.0, (s - 0.3) / 0.7))


outer = [(DRO * math.cos(2 * math.pi * k / ND), surround(2 * math.pi * k / ND), DCZ + DRO * math.sin(2 * math.pi * k / ND))
         for k in range(ND)]
i = j = 0
nb = len(bound)
while i < ND or j < nb:
    a_r = 2 * math.pi * (i + 1) / ND if i + 1 < ND else 2 * math.pi
    a_b = ang(bound[j + 1]) if j + 1 < nb else 2 * math.pi
    r0, b0 = outer[i % ND], bound[j % nb]
    if (a_r <= a_b and i < ND) or j >= nb:
        top_tris += tri_up(r0, outer[(i + 1) % ND], b0, BODY)
        i += 1
    else:
        top_tris += tri_up(r0, bound[(j + 1) % nb], b0, BODY)
        j += 1
# the groove (a thin step) and the flat disc
inner = [(DR * math.cos(2 * math.pi * k / ND), HD, DCZ + DR * math.sin(2 * math.pi * k / ND)) for k in range(ND)]
for k in range(ND):
    k1 = (k + 1) % ND
    top_tris += tri_up(inner[k], outer[k], outer[k1], GROOVE) + tri_up(inner[k], outer[k1], inner[k1], GROOVE)
m.polygon(inner, DISH, normal=(0, 1, 0))


# ------------------------------------------------------------------ the walls
def wall(tops, normal, col):
    """A vertical wall under a run of top points (in one vertical plane)."""
    a, b = tops[0], tops[-1]
    m.polygon([(a[0], 0.0, a[2])] + list(tops) + [(b[0], 0.0, b[2])], col, normal=normal)


wall(GRID[0], (0, 0, -1), SIDE)
wall(GRID[-1], (0, 0, 1), SIDE)
straight = [r for r in GRID if abs(abs(r[-1][0]) - W2) < 1e-6]
for sx, k in ((1, -1), (-1, 0)):
    wall([r[k] for r in straight], (sx, 0, 0), SIDE)
    for j in range(len(straight) - 1, len(GRID) - 1):         # the rounded front corners
        p, q = GRID[j][k], GRID[j + 1][k]
        wall([p, q], (sx * (q[2] - p[2]), 0, -sx * (q[0] - p[0])) if sx > 0 else
             (-(q[2] - p[2]), 0, (q[0] - p[0])), SIDE)

# the shell's seam round the sides and back (Bare-LL), just off the walls
YS0, YS1 = 2.0, 2.15
zs = straight[-1][0][2]
for sx in (1, -1):
    x = sx * (W2 + 0.02)
    m.polygon([(x, YS0, ZB), (x, YS0, zs), (x, YS1, zs), (x, YS1, ZB)], DARK, normal=(sx, 0, 0))
m.polygon([(W2, YS0, ZB - 0.02), (-W2, YS0, ZB - 0.02), (-W2, YS1, ZB - 0.02), (W2, YS1, ZB - 0.02)],
          DARK, normal=(0, 0, -1))
# the long rails low on the sides, from the back to past the middle (Bare-HL, Bare-LL)
for sx in (1, -1):
    x0, x1 = (W2, W2 + RAIL) if sx > 0 else (-W2 - RAIL, -W2)
    m.box(x0, 0.45, ZB, x1, 1.85, 3.5, SIDE,
          faces={'bottom': None, ('left' if sx > 0 else 'right'): None, 'top': WING})


# ------------------------------------------------------------------ surface heights
def surface_y(x, z):
    best = None
    for t in top_tris:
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


# ------------------------------------------------------------------ the fins
# dark gaps across each fin stack, from its inner edge to the outer edge
for sx in (-1, 1):
    for k in range(7):
        zc = -10.9 + 0.95 * k
        z0, z1 = zc - 0.2, zc + 0.2
        xs = (6.75, 10.4, W2 - 0.05)
        for xa, xb in zip(xs[:-1], xs[1:]):
            q = [(sx * xa, z0), (sx * xb, z0), (sx * xb, z1), (sx * xa, z1)]
            q3 = [(x, surface_y(x, z) + 0.03, z) for x, z in q]
            tri_up(q3[0], q3[1], q3[2], FIN)
            tri_up(q3[0], q3[2], q3[3], FIN)

# ------------------------------------------------------------------ the pocket
# an open well with vertical dark walls, its rim the top round it (higher at
# the back, the raised back edge), its floor round the slot's mouth
P = [(-SLOT_X, SLOT_Z1), (SLOT_X, SLOT_Z1), (SLOT_X, SLOT_Z0), (-SLOT_X, SLOT_Z0)]


def rim_y(z):
    return ROWS[ZS_.index(z)][1]


for k, col in enumerate((P_FRONT, P_SIDE, P_BACK, P_SIDE)):    # walls, facing into the well
    (xa, za), (xb, zb) = P[k], P[(k + 1) % 4]
    cx, cz = (xa + xb) / 2, (za + zb) / 2 - (SLOT_Z0 + SLOT_Z1) / 2
    m.polygon([(xa, Y_POCKET, za), (xb, Y_POCKET, zb), (xb, rim_y(zb), zb), (xa, rim_y(za), za)],
              col, normal=(-cx, 0, -cz))
MZ0, MZ1 = MOUTH_Z - MOUTH_T, MOUTH_Z + MOUTH_T
for x0, z0, x1, z1 in ((-SLOT_X, SLOT_Z0, SLOT_X, MZ0), (-SLOT_X, MZ1, SLOT_X, SLOT_Z1),
                       (-SLOT_X, MZ0, -MOUTH_X, MZ1), (MOUTH_X, MZ0, SLOT_X, MZ1)):
    m.polygon([(x0, Y_POCKET, z0), (x1, Y_POCKET, z0), (x1, Y_POCKET, z1), (x0, Y_POCKET, z1)], POCKET,
              normal=(0, 1, 0))
M = [(-MOUTH_X, MZ1), (MOUTH_X, MZ1), (MOUTH_X, MZ0), (-MOUTH_X, MZ0)]
for k in range(4):                    # the slot's mouth, down to the connector
    (xa, za), (xb, zb) = M[k], M[(k + 1) % 4]
    cx, cz = (xa + xb) / 2, (za + zb) / 2 - MOUTH_Z
    m.polygon([(xa, Y_MOUTH, za), (xb, Y_MOUTH, zb), (xb, Y_POCKET, zb), (xa, Y_POCKET, za)], MOUTH,
              normal=(-cx, 0, -cz))
m.polygon([(x, Y_MOUTH, z) for x, z in M], MOUTH, normal=(0, 1, 0))
m.decal_xz([(-4.6, MOUTH_Z - 0.3), (4.6, MOUTH_Z - 0.3), (4.6, MOUTH_Z + 0.3), (-4.6, MOUTH_Z + 0.3)], Y_MOUTH, GOLD,
           lift=0.02)

# ------------------------------------------------------------------ the nose
# a lens across the front middle (Atari_jaguar4: 14.4 cm across, its back
# edge arching up to the power button 2.9 cm behind the front edge, its
# front 1.8 cm out), standing 0.4 proud of the hood
NX, NBK, NFR = 7.2, 2.2, 1.8
NSTEP, NY0, NYF = 0.4, 1.7, 2.2
NK = 7
xs = [-NX + 2 * NX * k / NK for k in range(NK + 1)]
YN0, NSL, NCR = 3.9, 0.425, 0.3   # its top: height at the button, slope down to the front, crown


def nose_y(x, z):
    return YN0 - NSL * (z - (ZF - NBK)) - NCR * (x / NX) ** 2


back = [(x, nose_y(x, ZF - NBK * (1 - (x / NX) ** 2)), ZF - NBK * (1 - (x / NX) ** 2)) for x in xs]
root = [(x, nose_y(x, ZF), ZF) for x in xs]
front = [(x, nose_y(x, ZF + NFR * (1 - (x / NX) ** 2)), ZF + NFR * (1 - (x / NX) ** 2)) for x in xs]
for k in (0, NK):               # the tips: all three lines meet
    root[k] = front[k] = back[k]
for k in range(NK):
    for r0, r1 in ((back, root), (root, front)):
        a, b, c, d = r0[k], r0[k + 1], r1[k + 1], r1[k]
        tri_up(a, b, c, NOSE)
        tri_up(a, c, d, NOSE)
    # the step up from the hood along the back edge
    p, q = back[k], back[k + 1]
    n = (q[2] - p[2], 0, -(q[0] - p[0]))
    if n[2] > 0:
        n = (-n[0], 0, -n[2])
    m.polygon([(p[0], surface_y(p[0], p[2]) - 0.1, p[2]), (q[0], surface_y(q[0], q[2]) - 0.1, q[2]), q, p], DARK,
              normal=n)
    # the front wall down to the underside
    p, q = front[k], front[k + 1]
    n = (q[2] - p[2], 0, -(q[0] - p[0]))
    if n[2] < 0:
        n = (-n[0], 0, -n[2])
    m.polygon([(p[0], NY0, p[2]), (q[0], NY0, q[2]), q, p], SIDE, normal=n)
# under it: the ports' block, a flat front between the ports
ZP = ZF + 1.5
low = [(-6.4, ZF), (-5.5, ZF + 0.9), (-3.6, ZP), (3.6, ZP), (5.5, ZF + 0.9), (6.4, ZF)]
m.prism(low, 0.0, NY0, BASE, bottom=False)
for cx in (-2.2, 2.2):               # the two controller ports
    m.decal_xy(Model.rounded_rect(cx - 1.05, 0.45, cx + 1.05, 1.4, 0.2, 1), ZP, DARK)
    m.decal_xy([(cx - 0.75, 0.75), (cx + 0.75, 0.75), (cx + 0.75, 1.05), (cx - 0.75, 1.05)], ZP, PIN, lift=0.04)

# the power button on the nose's back edge
bz = ZF - NBK + 0.5
by = nose_y(0.0, bz)
oval = [(0.95 * math.cos(2 * math.pi * k / 8), bz + 0.55 * math.sin(2 * math.pi * k / 8)) for k in range(8)]
m.prism(oval, by - 0.3, by + 0.25, BUTTON, bottom=False)

# ------------------------------------------------------------------ the back
m.polygon([(-3.9, 0.15, ZB - 0.04), (3.9, 0.15, ZB - 0.04), (3.9, 1.6, ZB - 0.04), (-3.9, 1.6, ZB - 0.04)], DARK,
          normal=(0, 0, -1))      # the expansion connector
for cx, r in ((-9.4, 0.55), (9.4, 0.5)):   # the power socket, the RF socket
    pts = [(cx + r * math.cos(2 * math.pi * k / 6), 1.3 + r * math.sin(2 * math.pi * k / 6), ZB - 0.04) for k in range(6)]
    m.polygon(pts, DARK, normal=(0, 0, -1))

# Atari_jaguar4 is taken from above the front, which shortens the depth; the
# overlays on Bare-HL and Bare-LL ask for more depth and height than it gives:
# stretch to KZ, KY (the published size is 24.1 x 6.35 x 25.4 cm)
KZ, KY = float(os.environ.get('JAG_KZ', '1.04')), float(os.environ.get('JAG_KY', '1.08'))
m.verts = [(x, round(y * KY, 4), round(z * KZ, 4)) for x, y, z in m.verts]
m._vmap = {}

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    print('slot: centre z %.3f, bottom y %.3f' % (MOUTH_Z * KZ, Y_MOUTH * KY))
