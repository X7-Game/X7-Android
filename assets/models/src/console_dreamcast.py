# SPDX-License-Identifier: GPL-3.0-or-later
"""Sega Dreamcast, the white console (HKT-3000 family; the reference unit is
the North American HKT-3020, which has the same shell), low-poly.

Real size 19.0 x 7.55 x 19.5 cm (W x H x D; Sega's published 190 x 75.5 x
195.8 mm).

References (Wikimedia Commons; copies in out/reference/dreamcast/, which
git ignores):
  * Dreamcast_(top_view).jpg: a straight top view, for the plan (42.9 px/cm,
    from the 19.0 cm width): the lid, the creases, the notch, the buttons
  * Sega_Dreamcast_(front).jpg: a low front view: the left-to-right profile,
    the front roll, the port panel
  * Sega-Dreamcast-Console-FL.jpg, -FR.jpg, -BL.jpg, -BR.jpg (Evan Amos): the
    heights, fitted by overlaying the model's outline on each photo (camera
    found by search) and maximising the overlap; the back details
  * Dreamcast-Console-Set.jpg (Evan Amos), Sega_Dreamcast_+_shadow.jpg (a
    second top view)

Recognition list, by how much each adds at a glance:
  1. the silhouette: a near-square (19.0 x 19.5 cm), low (7.55 cm) body;
     the top is a level DECK (the lid's seat plus the trapezoid behind it
     between the creases, y 7.35) from which the shell falls away all round:
     gently at the back corners (walls 7.0 high at the back), steeply to the
     sides and in a broad roll over the front (walls 4.8 high at the front);
     square back corners, front corners rounded 1.25 cm in plan; a plinth
     1.2 cm high set in 0.6 cm
  2. the big round lid, 15.5 cm across (r 7.75, centred mid-depth), proud
     of the deck by 0.17 cm, ringed by a dark gap
  3. the two creases from the lid to the back corners (they meet the back
     edge at |x| = 8.6): the deck's edges
  4. the light-grey port panel, 13.2 x 3.45 cm, low on the front, raised
     0.2 cm, with the four controller ports A-D (3.1 cm apart) each in a
     round-bottomed recess
  5. the notch: a light triangle cut into the lid's front (3 cm wide, from
     z 6.0) and its dark tip on the roll (to z 9.4)
  6. the round POWER (left) and OPEN (right) buttons, 2.1 cm across, on the
     roll's front corners at (+-7.2, 7.6)
  7. the orange mark on the lid where the swirl is (a plain dot: no logo)
  8. the fan's vent slots at the front of the right side; on the back the
     modem's LINE jack, vents, AV OUT, AC IN, SERIAL, the hinge cover's gap

The lid is the moving part "lid" (modelled closed), hinged at its back rim.
Under it a round well (the lid's size) with the spindle: the disc drops in
label side up. The hinge and the path are in assets/models/systems/dreamcast.json.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

BODY = (230, 230, 226)      # off-white shell (top, sides, lid)
PLINTH = (198, 198, 196)    # the recessed plinth under the body
PANEL = (206, 207, 208)     # port panel, buttons
RECESS = (178, 180, 184)    # round-bottomed port recesses, the notch
SEAM = (140, 140, 142)      # creases, the buttons' sides, the notch's tip (translucent grey)
BLACK = (22, 22, 26)        # ports, vents, jacks
PIN = (110, 110, 116)       # contacts inside the ports
ORANGE = (240, 108, 52)     # the orange mark on the lid
WELL = (80, 80, 86)         # the well's wall (the dark gap round the lid)
FLOOR = (44, 44, 50)        # well floor
SPINDLE = (170, 172, 182)   # spindle (metal)
LENS = (70, 110, 220)       # laser lens

# ---------------------------------------------------------------- measurements
HZ = 9.75                   # half depth
WB = 9.5                    # half width at the back
WF = 9.35                   # half width at the front (the top view: 0.15 cm in each side)
RCO = 1.25                  # front corners, rounded in plan
YP = 1.2                    # plinth height
PIN_IN = 0.6                # plinth inset
YWB = 7.0                   # top of the upright walls at the back
YWF = 4.8                   # and at the front (the side edges slope down to the front)
YT = 7.35                   # the deck (level with the lid's seat)
# the fall from the deck's edge (t = 0) to the walls' top (t = 1): (t, the
# fraction of the drop), two facets: the shoulder, then the steeper side
FALL = [(0.0, 0.0), (0.55, 0.3), (1.0, 1.0)]

CX, CZ = 0.0, 0.0           # lid / well centre
RL = 7.75                   # lid radius
GAP = 0.1                   # gap round the lid
RD = RL + GAP + 0.15        # the deck's round part (a thin rim round the gap)
XB = 8.6                    # the creases meet the back edge at |x| = XB
AP = math.radians(216.6)    # and the deck's circle at this angle (and its mirror)
LID0, LID1 = YT - 0.35, YT + 0.17   # lid bottom / top (nearly flush, as on the real one)
YF = 4.3                    # well floor
YSP = 4.9                   # spindle top = disc underside when seated
NL = 20                     # segments of the lid and the well

m = Model('dreamcast', 'console')
TAU = 2 * math.pi


def yw(z):
    """the top of the upright walls at z"""
    return YWB + (YWF - YWB) * (z + HZ) / (2 * HZ)


def fall_y(t, z):
    for (t0, f0), (t1, f1) in zip(FALL, FALL[1:]):
        if t0 <= t <= t1:
            f = f0 + (f1 - f0) * (t - t0) / (t1 - t0)
            return YT - f * (YT - yw(z))
    return yw(z)


def ray_hit(poly, a, far=False):
    """Distance along the ray from the lid centre at angle a to the polygon (nearest or farthest crossing)."""
    dx, dz = math.cos(a), math.sin(a)
    best = None
    for i in range(len(poly)):
        (ax, az), (bx, bz) = poly[i], poly[(i + 1) % len(poly)]
        ex, ez = bx - ax, bz - az
        den = dx * ez - dz * ex
        if abs(den) < 1e-12:
            continue
        t = ((ax - CX) * ez - (az - CZ) * ex) / den
        u = ((ax - CX) * dz - (az - CZ) * dx) / den
        if t > 1e-9 and -1e-9 <= u <= 1 + 1e-9:
            if best is None or (t > best if far else t < best):
                best = t
    return best


def body_outline(inset=0.0, n=8):
    """The plan outline: square back corners, rounded front corners, the front a little narrower."""
    def w(z):
        return WB + (WF - WB) * (z + HZ) / (2 * HZ) - inset
    zf = HZ - inset
    r = RCO - inset * 0.5
    pts = [(w(-HZ), -HZ + inset)]
    for k in range(n + 1):                      # front right corner
        a = math.radians(90 * k / n)
        pts.append((w(zf - r) - r + r * math.cos(a), zf - r + r * math.sin(a)))
    for k in range(n + 1):                      # front left corner
        a = math.radians(90 + 90 * k / n)
        pts.append((-(w(zf - r) - r) + r * math.cos(a), zf - r + r * math.sin(a)))
    pts.append((-w(-HZ), -HZ + inset))
    return pts


OUTER = body_outline()
PC = (RD * math.cos(AP), RD * math.sin(AP))
TRAP = [(-XB, -HZ), (XB, -HZ), (-PC[0], PC[1]), PC]    # the deck behind the lid, between the creases


def r_deck(a):
    t = ray_hit(TRAP, a, far=True)
    return max(RD, t) if t else RD


def r_outer(a):
    return ray_hit(OUTER, a)


def ang(p):
    return math.atan2(p[1] - CZ, p[0] - CX) % TAU


# the shell's angles: the lid's, the deck's and the outline's corners, two more in each rounded corner
LID_ANG = [TAU * i / NL for i in range(NL)]
extra = [ang(PC), ang((-PC[0], PC[1])), ang((XB, -HZ)), ang((-XB, -HZ)), ang(OUTER[0]), ang(OUTER[-1])]
for deg in (43, 50):
    extra += [math.radians(deg), math.radians(180 - deg)]
BODY_ANG = sorted(set(round(a, 6) for a in LID_ANG + extra))


def ring(t):
    """The contour at t (0 = the deck's edge, 1 = the walls' top), (x, y, z) per angle."""
    out = []
    for a in BODY_ANG:
        r = r_deck(a) + t * (r_outer(a) - r_deck(a))
        z = CZ + r * math.sin(a)
        out.append((CX + r * math.cos(a), fall_y(t, z), z))
    return out


def tri_out(a, b, c, col, hint):
    """One triangle, wound to face along hint."""
    n = ((b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]),
         (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]),
         (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]))
    if n[0] * hint[0] + n[1] * hint[1] + n[2] * hint[2] < 0:
        b, c = c, b
    m.tri(a, b, c, col)


def on_back(p):
    return abs(p[2] + HZ) < 1e-6


def band(lo, hi, col):
    """The shell between two rings, facing out and up. Each quad is split on
    purpose along the diagonal that keeps the surface convex; quads lying in
    the back's plane are left to the back face."""
    n = len(lo)
    for i in range(n):
        j = (i + 1) % n
        a, b, c, d = lo[i], lo[j], hi[j], hi[i]
        if all(on_back(p) for p in (a, b, c, d)):
            continue
        hint = ((a[0] + b[0] + c[0] + d[0]) / 4 - CX, 0.6, (a[2] + b[2] + c[2] + d[2]) / 4 - CZ)

        def out_(p, q):
            return sum(((p[k] + q[k]) / 2) * hint[k] for k in range(3))
        if out_(a, c) >= out_(b, d):
            tri_out(a, b, c, col, hint)
            tri_out(a, c, d, col, hint)
        else:
            tri_out(a, b, d, col, hint)
            tri_out(b, c, d, col, hint)


def height(x, z):
    """The shell's height at (x, z) (on the deck or the fall)."""
    a = math.atan2(z - CZ, x - CX) % TAU
    r = math.hypot(x - CX, z - CZ)
    rd, ro = r_deck(a), r_outer(a)
    return fall_y(min(1.0, max(0.0, (r - rd) / (ro - rd))), z)


def normal_at(x, z, e=0.15):
    hx = (height(x + e, z) - height(x - e, z)) / (2 * e)
    hz = (height(x, z + e) - height(x, z - e)) / (2 * e)
    ln = math.sqrt(hx * hx + hz * hz + 1)
    return (-hx / ln, 1 / ln, -hz / ln)


# ---------------------------------------------------------------- the shell
RINGS = [ring(t) for t, _ in FALL]
for hi, lo in zip(RINGS, RINGS[1:]):
    band(lo, hi, BODY)
wall_top = RINGS[-1]
band([(x, YP, z) for x, _, z in wall_top], wall_top, BODY)        # upright walls (each quad flat)
m.polygon([(x, y, -HZ) for x, y in [(-WB, YP), (WB, YP), (WB, YWB), (XB, YWB), (XB, YT), (-XB, YT),
                                     (-XB, YWB), (-WB, YWB)]], BODY, normal=(0, 0, -1))
# the plinth, set in under the walls
pl = body_outline(PIN_IN, 2)
for i in range(len(pl) - 1):
    (xa, za), (xb, zb) = pl[i], pl[i + 1]
    m.polygon([(xa, 0.0, za), (xb, 0.0, zb), (xb, YP, zb), (xa, YP, za)], PLINTH, normal=(xa + xb, 0, za + zb))
m.polygon([(x, y, pl[0][1]) for x, y in ((WB - PIN_IN, 0.0), (-WB + PIN_IN, 0.0), (-WB + PIN_IN, YP),
                                         (WB - PIN_IN, YP))], PLINTH, normal=(0, 0, -1))

# ---------------------------------------------------------------- the deck round the lid's opening
cut = [(CX + (RL + GAP) * math.cos(a), CZ + (RL + GAP) * math.sin(a)) for a in LID_ANG]
lid = [(CX + RL * math.cos(a), CZ + RL * math.sin(a)) for a in LID_ANG]
deck = {round(a, 6): (x, z) for a, (x, _, z) in zip(BODY_ANG, RINGS[0])}
for i in range(NL):
    a0, a1 = round(LID_ANG[i], 6), round(LID_ANG[(i + 1) % NL], 6)
    mid = [deck[a] for a in BODY_ANG if a0 <= a <= a1] if a1 else \
        [deck[a] for a in BODY_ANG if a >= a0] + [deck[0.0]]
    m.polygon([(x, YT, z) for x, z in [cut[i]] + mid + [cut[(i + 1) % NL]]], BODY, normal=(0, 1, 0))

# the well under the lid: its wall straight up to the deck (the dark gap round the closed lid)
for i in range(NL):
    j = (i + 1) % NL
    (xa, za), (xb, zb) = cut[i], cut[j]
    m.polygon([(xa, YF, za), (xb, YF, zb), (xb, YT, zb), (xa, YT, za)], WELL,
              normal=(-(xa + xb) / 2 + CX, 0, -(za + zb) / 2 + CZ))
m.polygon([(x, YF, z) for x, z in cut], FLOOR, normal=(0, 1, 0))
m.cylinder(CX, CZ, 1.5, YF, YSP, SPINDLE, segments=8, bottom=False)
m.cylinder(CX, CZ, 0.6, YSP, YSP + 0.3, SPINDLE, segments=6, bottom=False, side=SEAM)
m.decal_xz([(CX - 0.8, CZ + 2.0), (CX + 0.8, CZ + 2.0), (CX + 0.8, CZ + 5.4), (CX - 0.8, CZ + 5.4)], YF, BLACK, lift=0.02)
m.decal_xz([(CX - 0.4, CZ + 2.9), (CX + 0.4, CZ + 2.9), (CX + 0.4, CZ + 3.7), (CX - 0.4, CZ + 3.7)], YF, LENS, lift=0.04)

# ---------------------------------------------------------------- the lid (moving part)
NZ0, NZ1, NAPEX, NHW = 6.0, RL - 0.06, 9.4, 1.5      # the notch: top edge, the lid's edge, tip, half width


def notch_hw(z):
    return NHW * (NAPEX - z) / (NAPEX - NZ0)


with m.part('lid'):
    m.prism(lid, LID0, LID1, BODY)
    m.decal_xz([(0.55 * math.cos(TAU * k / 6), CZ - 3.0 + 0.55 * math.sin(TAU * k / 6)) for k in range(6)],
               LID1, ORANGE, lift=0.02)
    hw = notch_hw(NZ1)
    m.decal_xz([(-NHW, NZ0), (NHW, NZ0), (hw, NZ1), (-hw, NZ1)], LID1, RECESS, lift=0.02)

# ---------------------------------------------------------------- the notch's tip on the roll, the creases
zt = [RL + GAP + 0.02, CZ + r_deck(math.pi / 2) + FALL[1][0] * (r_outer(math.pi / 2) - r_deck(math.pi / 2)), NAPEX]
for za, zb in zip(zt, zt[1:]):
    pts = [(-notch_hw(za), za), (notch_hw(za), za), (notch_hw(zb), zb), (-notch_hw(zb), zb)]
    if notch_hw(zb) < 1e-6:
        pts = pts[:3]
    n = normal_at(0, (za + zb) / 2)
    m.polygon([(x + n[0] * 0.05, height(x, z) + n[1] * 0.05, z + n[2] * 0.05) for x, z in pts], SEAM, normal=n)
for sx in (-1, 1):                     # the deck's edges from the lid to the back corners, just inside the deck
    p0, p1 = (sx * abs(PC[0]), PC[1]), (sx * XB, -HZ)
    dx, dz = p1[0] - p0[0], p1[1] - p0[1]
    ln = math.hypot(dx, dz)
    nx, nz = -dz / ln * 0.14, dx / ln * 0.14
    if nx * -sx < 0:
        nx, nz = -nx, -nz
    m.decal_xz([p0, p1, (p1[0] + nx, p1[1] + nz), (p0[0] + nx, p0[1] + nz)], YT, SEAM, lift=0.02)


# ---------------------------------------------------------------- POWER and OPEN on the roll's front corners
def button(x, z, r):
    """A round button standing on the shell at (x, z), square to its surface."""
    n = normal_at(x, z)
    y = height(x, z)
    ids = m.cylinder(0, 0, r, -0.35, 0.12, PANEL, segments=10, bottom=False, side=SEAM)
    ax, az = n[2], -n[0]                  # turn (0, 1, 0) onto n about (ax, 0, az)
    s = math.hypot(ax, az)
    c = n[1]
    if s > 1e-9:
        ax, az = ax / s, az / s

    def rot(p):
        dot = ax * p[0] + az * p[2]
        cr = (-az * p[1], az * p[0] - ax * p[2], ax * p[1])
        return tuple(p[k] * c + cr[k] * s + (ax, 0.0, az)[k] * dot * (1 - c) for k in range(3))
    m.transform(ids, lambda p: (lambda q: (q[0] + x, q[1] + y, q[2] + z))(rot(p)))


for x in (-7.2, 7.2):
    button(x, 7.6, 1.05)

# ---------------------------------------------------------------- front: port panel and the four ports
m.box(-6.6, 0.45, HZ - 0.3, 6.6, 3.9, HZ + 0.2, PANEL, faces={'bottom': None, 'back': None})
ZP = HZ + 0.2
for cx in (-4.65, -1.55, 1.55, 4.65):
    u = Model.rounded_rect(cx - 1.15, 0.75, cx + 1.15, 3.25, 1.0, segments=2)[6:12]   # round bottom, square top
    m.decal_xy([(cx - 1.15, 3.25)] + u + [(cx + 1.15, 3.25)], ZP, RECESS, lift=0.02)
    m.decal_xy([(cx - 0.62, 1.7), (cx + 0.62, 1.7), (cx + 0.62, 2.5), (cx - 0.62, 2.5)], ZP, BLACK, lift=0.04)
    m.decal_xy([(cx - 0.36, 1.98), (cx + 0.36, 1.98), (cx + 0.36, 2.22), (cx - 0.36, 2.22)], ZP, PIN, lift=0.06)


# ---------------------------------------------------------------- right side: the fan's vent slots
def side_x(z):
    return WB + (WF - WB) * (z + HZ) / (2 * HZ) + 0.02


for k in range(6):
    z0 = 3.9 + k * 0.62
    m.polygon([(side_x(z0 + 0.3), 1.8, z0 + 0.3), (side_x(z0), 1.8, z0), (side_x(z0), 3.8, z0),
               (side_x(z0 + 0.3), 3.8, z0 + 0.3)], BLACK, normal=(1, 0, 0))

# ---------------------------------------------------------------- back
ZK = -HZ - 0.02


def back_rect(x0, y0, x1, y1, col, z=ZK):
    m.polygon([(x1, y0, z), (x0, y0, z), (x0, y1, z), (x1, y1, z)], col, normal=(0, 0, -1))


FX = 6.3
back_rect(-FX, 5.75, FX, 5.95, BLACK)                    # the gap under the hinge's cover
back_rect(-FX, 5.95, -FX + 0.08, YT, SEAM)               # the cover's sides
back_rect(FX - 0.08, 5.95, FX, YT, SEAM)
back_rect(5.6, 1.3, 5.7, 4.4, SEAM)                      # the modem's seam
back_rect(7.5, 1.5, 8.6, 2.5, BLACK)                     # LINE jack (modem)
for k in range(6):                                       # vents
    x0 = 0.6 + k * 0.75
    back_rect(x0, 1.4, x0 + 0.35, 2.4, BLACK)
back_rect(-4.0, 1.5, -1.4, 2.3, BLACK)                   # AV OUT
back_rect(-7.7, 3.3, -5.1, 4.4, PANEL)                   # AC IN, its light surround
back_rect(-7.3, 3.5, -5.5, 4.2, BLACK, z=ZK - 0.02)
back_rect(-7.1, 1.6, -5.7, 2.3, BLACK)                   # SERIAL

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
