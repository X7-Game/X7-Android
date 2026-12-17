# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo DS (the original "phat" model, platinum silver), opened.

Real size 14.9 x 3.3 x 8.5 cm closed. Shown opened like a laptop: the
bottom half lies flat on y = 0 (front +Z), the top half is raised behind it
at 115 degrees to the bottom one, joined by the hinge barrel. From photos
(Wikimedia Commons, "Nintendo DS" and "Nintendo DS open"):

  * bottom half: rounded plan, a bevelled top edge, the dark touch-screen
    bezel in the middle with the screen (6.1 x 4.6), the D-pad on the left,
    the A / B / X / Y diamond on the right, Start and Select stacked below
    it, the round power button below the D-pad, the microphone under the
    screen; the GBA slot (Slot-2) is a dark recess in the front edge
  * top half: the same plan, a dark bezel with the upper screen and a
    speaker grille either side
  * hinge: a barrel across the middle of the back edge
  * game card slot (Slot-1): in the back edge of the bottom half, right of
    the hinge; a pocket, 3.5 wide and 0.56 high, running 3.2 cm forwards.
    The card goes in flat, label up, contacts first.
"""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

BODY = (200, 204, 210)       # platinum silver, top faces
BODY_L = (224, 228, 234)     # bevelled edge
SIDE = (162, 166, 176)       # sides, back
HINGE = (178, 182, 190)
BEZEL = (30, 32, 40)         # glossy black screen surround
SCREEN = (50, 66, 100)       # screens, off
KEY = (112, 116, 128)        # D-pad, Start / Select, power
BTN = (150, 154, 166)        # A B X Y
DARK = (20, 20, 26)          # slots, grille, microphone

m = Model('nds', 'console')

X = 7.45                     # half width
ZB, ZF = -2.2, 6.3           # back and front of the bottom half
YL, YT = 1.35, 1.6           # top of the sides, top face of the half
BEV = 0.2
OPEN = 115.0                 # angle between the halves
HZ, HY = ZB, YT              # the line the top half turns about

# card slot (Slot-1) in the back wall of the bottom half
SX0, SX1 = 3.25, 6.75        # x range
SY0, SY1 = 0.42, 0.98        # y range
SZ1 = 1.0                    # end wall


def plan(sh, z_hi, z_lo, r_hi, r_lo):
    """Rounded plan (x, z), CCW in the xz plane, 3 points a corner, moved in by sh."""
    cs = [(X - r_hi, z_hi - r_hi, r_hi, 0), (-X + r_hi, z_hi - r_hi, r_hi, 90),
          (-X + r_lo, z_lo + r_lo, r_lo, 180), (X - r_lo, z_lo + r_lo, r_lo, 270)]
    pts = []
    for cx, cz, r, a0 in cs:
        for k in range(3):
            a = math.radians(a0 + 45 * k)
            pts.append((cx + (r - sh) * math.cos(a), cz + (r - sh) * math.sin(a)))
    return pts


def half(z_hi, z_lo, r_hi, r_lo, y_lo, back_face, slot):
    """One shell half: sides, bevel, top face (and the underside if back_face)."""
    ids = []
    out = plan(0, z_hi, z_lo, r_hi, r_lo)
    inn = plan(BEV, z_hi, z_lo, r_hi, r_lo)
    n = len(out)
    for i in range(n):
        j = (i + 1) % n
        (xa, za), (xb, zb) = out[i], out[j]
        dx, dz = xb - xa, zb - za
        ln = math.hypot(dx, dz)
        nx, nz = dz / ln, -dx / ln
        if slot and i == 8:         # the back wall, with the card slot cut out
            nrm = (0, 0, -1)
            for (x0, y0, x1, y1) in ((xa, y_lo, xb, SY0), (xa, SY1, xb, YL),
                                     (xa, SY0, SX0, SY1), (SX1, SY0, xb, SY1)):
                ids += m.polygon([(x0, y0, za), (x1, y0, za), (x1, y1, za), (x0, y1, za)], SIDE, normal=nrm)
        else:
            ids += m.polygon([(xa, y_lo, za), (xb, y_lo, zb), (xb, YL, zb), (xa, YL, za)], SIDE, normal=(nx, 0, nz))
        ia, ib = inn[i], inn[j]
        ids += m.polygon([(xa, YL, za), (xb, YL, zb), (ib[0], YT, ib[1]), (ia[0], YT, ia[1])], BODY_L,
                         normal=(nx * 0.25, 0.2, nz * 0.25))
    ids += m.polygon([(x, YT, z) for x, z in inn], BODY, normal=(0, 1, 0))
    if back_face:
        ids += m.polygon([(x, y_lo, z) for x, z in out], SIDE, normal=(0, -1, 0))
    return ids


def rrect(x0, z0, x1, z1, r):
    """Rounded rectangle outline (x, z), one segment a corner."""
    return [(x1 - r, z0), (x1, z0 + r), (x1, z1 - r), (x1 - r, z1),
            (x0 + r, z1), (x0, z1 - r), (x0, z0 + r), (x0 + r, z0)]


def screen_face(zc, z_dir):
    """Bezel, screen: centred on z = zc; returns the triangle ids."""
    ids = m.polygon([(x, YT + 0.02, z) for x, z in rrect(-3.65, zc - 2.85, 3.65, zc + 2.85, 0.45)], BEZEL,
                    normal=(0, 1, 0))
    ids += m.polygon([(x, YT + 0.04, z) for x, z in rrect(-3.05, zc - 2.3, 3.05, zc + 2.3, 0.05)], SCREEN,
                     normal=(0, 1, 0))
    return ids


# ---- bottom half: shell with the card pocket
half(ZF, ZB, 1.4, 0.5, 0.0, False, True)

# the pocket (faces point into it)
m.polygon([(SX0, SY0, ZB), (SX1, SY0, ZB), (SX1, SY0, SZ1), (SX0, SY0, SZ1)], DARK, normal=(0, 1, 0))      # floor
m.polygon([(SX0, SY1, ZB), (SX1, SY1, ZB), (SX1, SY1, SZ1), (SX0, SY1, SZ1)], DARK, normal=(0, -1, 0))     # ceiling
m.polygon([(SX0, SY0, ZB), (SX0, SY1, ZB), (SX0, SY1, SZ1), (SX0, SY0, SZ1)], DARK, normal=(1, 0, 0))
m.polygon([(SX1, SY0, ZB), (SX1, SY1, ZB), (SX1, SY1, SZ1), (SX1, SY0, SZ1)], DARK, normal=(-1, 0, 0))
m.polygon([(SX0, SY0, SZ1), (SX1, SY0, SZ1), (SX1, SY1, SZ1), (SX0, SY1, SZ1)], DARK, normal=(0, 0, -1))   # end wall

# GBA slot (Slot-2): a dark recess in the front edge
m.polygon([(-2.1, 0.4, ZF + 0.02), (2.1, 0.4, ZF + 0.02), (2.1, 0.95, ZF + 0.02), (-2.1, 0.95, ZF + 0.02)],
          DARK, normal=(0, 0, 1))

# touch screen
screen_face(2.15, 1)
m.polygon([(-0.18, YT + 0.03, 5.62), (0, YT + 0.03, 5.5), (0.18, YT + 0.03, 5.62), (0, YT + 0.03, 5.74)],
          DARK, normal=(0, 1, 0))                                      # microphone

# D-pad
A, W = 0.95, 0.33
cross = [(W, -A), (W, -W), (A, -W), (A, W), (W, W), (W, A), (-W, A), (-W, W), (-A, W), (-A, -W), (-W, -W), (-W, -A)]
m.prism([(-5.55 + x, 1.4 + z) for x, z in cross], YT, YT + 0.14, KEY, bottom=False)

# A B X Y
for dx, dz in ((0.85, 0), (0, 0.85), (0, -0.85), (-0.85, 0)):
    m.cylinder(5.55 + dx, 1.4 + dz, 0.36, YT, YT + 0.12, BTN, segments=6, bottom=False)

# Start, Select, power
for z in (3.4, 4.05):
    m.box(4.95, YT, z - 0.14, 6.15, YT + 0.1, z + 0.14, KEY, faces={'bottom': None})
m.cylinder(-5.55, 3.9, 0.36, YT, YT + 0.12, KEY, segments=6, bottom=False)

# ---- hinge barrel
m.cylinder_x(-2.7, 1.2, 0.85, -3.0, 3.0, HINGE, segments=8)

# ---- top half: built flat behind the hinge, then turned up
ZT = ZB - 8.5
top = half(ZB, ZT, 0.5, 1.4, 0.6, True, False)
zc = (ZB + ZT) / 2
top += screen_face(zc, -1)
for sx in (-1, 1):                  # speaker grilles
    for k in range(4):
        z = zc - 0.57 + 0.38 * k
        top += m.polygon([(sx * 5.55 - 0.45, YT + 0.02, z - 0.06), (sx * 5.55 + 0.45, YT + 0.02, z - 0.06),
                          (sx * 5.55 + 0.45, YT + 0.02, z + 0.06), (sx * 5.55 - 0.45, YT + 0.02, z + 0.06)],
                         DARK, normal=(0, 1, 0))
m.transform(top, Model.rot_x(180 - OPEN, HY, HZ))

if __name__ == '__main__':
    m.save()
    print(m.stats())
