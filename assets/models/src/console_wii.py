# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo Wii, the original console (RVL-001, white), lying flat, low-poly.

References (Wikimedia Commons; copies in out/reference/wii/, not in the
repo): PIC 0319 Nintendo Wii.jpg (a near-straight front, measured),
Wii-console.jpg and Wii-Console-Back.jpg (Evan Amos, standing, angled),
Wii with blue light.JPG (the slot light on), Nintendo Wii Video Game Console
Pal.JPG, Wii-Console-SD-Card.jpg (the SD flap open). Commons has no straight
top or side photo (every one stands it on its stand, which hides the big
side's lower edge).

Real size: Nintendo gives 15.7 x 4.4 x 21.5 cm (standing: 4.4 wide, 15.7
high, 21.5 deep); lying flat the model is 15.7 x 4.4 x 21.5 cm (W x H x D).

Scale: the front photo, 48.4 px/cm across (15.7 cm = 760 px) and 50 px/cm
up (4.4 cm = 220 px; the face is 220 px high at one end, 215 at the other,
so it is near straight). The buttons' and flap's places are the mean of it
and Wii-console.jpg (they differ by up to 0.4 cm).

Lying flat, not standing on the stand: the frontend's key light comes from
the upper left front (tools/models/render.py, r3d.c), and the Home page
looks from the front right (yaw 35), so a standing Wii shows its big white
side unlit, mid grey. Lying flat the big side is the top, the face the light
falls on, and the Wii reads white. Lying flat is the standing box turned a
quarter to the left: its top end, with POWER, goes to the left.

Recognition list, ranked (lying flat: x right, y up, z front; cm):
  1. A plain white slab, 15.7 wide x 4.4 high x 21.5 deep, deeper than it
     is wide, its edges sharp. White (238, 239, 242), the front a touch
     greyer (228, 230, 234).
  2. The disc slot across the front, 12.8 long (x -6.2..6.6), 0.45 high
     (y 3.05..3.5), above the middle: a real opening 13 cm deep, in a dark
     surround 0.2 wide. Recessed.
  3. The blue slot light, a thin line along both long edges of the slot
     (on: (60, 150, 255)). Flush.
  4. POWER and RESET at the left end, under the slot: two upright buttons
     0.5 and 0.45 wide x 1.35 high (x -6.15..-5.65 and -4.7..-4.25,
     y 0.4..1.75). Raised 0.15.
  5. The SD card flap under the slot, 6.1 x 1.6 (x -2.85..3.25,
     y 0.45..2.05), a grey seam round it. Flush.
  6. EJECT at the right end, 0.55 x 1.3 (x 5.85..6.4, y 0.75..2.05).
     Raised 0.15.
  7. A thin seam framing the top, 0.45 in from its edges. Flush.
  8. The two GameCube flaps on the left end, 8.4 and 8.0 long, 3.0 high.
     Flush.
  9. At the back: the vent (a 4 x 4 grid, x -1.75..2.05, y 0.5..3.2) and
     the ports. Flush (decals).
All of them show from the Home camera (35, 22) except the left end's flaps
and the back (seen in the carousel's spin).

The model is built standing (the coordinates of the photos) and turned flat
at the end. The disc slot is a real opening: a thin tunnel 0.45 cm high
runs 13.15 cm into the body, so the 12 cm disc, lying label side up (as in
a flat Wii), slides all the way in. Nothing moves: the slot has no flap (the
flap on the front covers the SD card slot). The path is in
assets/models/systems/wii.json.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

WHITE = (238, 239, 242)     # the shell (sampled: 236 on the lit side)
FRONT = (228, 230, 234)     # the front panel (sampled: 232, a touch greyer)
SEAM = (196, 198, 206)      # seams, flap outlines
BUTTON = (212, 214, 220)    # power / reset / eject
BEZEL = (70, 72, 82)        # the slot's dark surround
SLOT = (30, 32, 38)         # inside the slot
BLUE = (60, 150, 255)       # the slot light
DARK = (88, 90, 98)         # vents, ports (back)

# standing: x across the narrow front, y up, the box from Y0 to Y1
HX, HZ = 2.2, 10.75         # half width, half depth
Y0, Y1 = 0.0, 15.7          # its bottom and top end
YC = (Y0 + Y1) / 2
SX0, SX1 = 0.85, 1.3        # the slot's sides (x; flat: its bottom and top)
SY0, SY1 = 1.25, 14.05      # its ends (12.8 cm)
ZT = -2.4                   # the back of the slot's tunnel

m = Model('wii', 'console')


def lay_flat(p):
    """Standing -> lying flat: the top end to the left (-X), the right side
    (+X) up, on y = 0."""
    return (-(p[1] - YC), p[0] + HX, p[2])


def front(x0, y0, x1, y1, col, lift=0.02):
    m.decal_xy([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], HZ, col, lift=lift)


# ---------------------------------------------------------------- the body
# (the left side, which becomes the underside, is left out)
m.box(-HX, Y0, -HZ, HX, Y1, HZ, WHITE, faces={'left': None, 'front': None})
# the front, round the slot's opening
for x0, y0, x1, y1 in ((-HX, Y0, SX0, Y1), (SX1, Y0, HX, Y1), (SX0, Y0, SX1, SY0), (SX0, SY1, SX1, Y1)):
    m.polygon([(x0, y0, HZ), (x1, y0, HZ), (x1, y1, HZ), (x0, y1, HZ)], FRONT, normal=(0, 0, 1))
# the slot's tunnel, facing in
m.polygon([(SX0, SY0, ZT), (SX0, SY0, HZ), (SX0, SY1, HZ), (SX0, SY1, ZT)], SLOT, normal=(1, 0, 0))
m.polygon([(SX1, SY0, ZT), (SX1, SY0, HZ), (SX1, SY1, HZ), (SX1, SY1, ZT)], SLOT, normal=(-1, 0, 0))
m.polygon([(SX0, SY0, ZT), (SX1, SY0, ZT), (SX1, SY0, HZ), (SX0, SY0, HZ)], SLOT, normal=(0, 1, 0))
m.polygon([(SX0, SY1, ZT), (SX1, SY1, ZT), (SX1, SY1, HZ), (SX0, SY1, HZ)], SLOT, normal=(0, -1, 0))
m.polygon([(SX0, SY0, ZT), (SX1, SY0, ZT), (SX1, SY1, ZT), (SX0, SY1, ZT)], SLOT, normal=(0, 0, 1))

# ---------------------------------------------------------------- the front's details
front(SX0 - 0.2, SY0 - 0.2, SX0, SY1 + 0.2, BEZEL)               # the slot's surround
front(SX1, SY0 - 0.2, SX1 + 0.2, SY1 + 0.2, BEZEL)
front(SX0, SY0 - 0.2, SX1, SY0, BEZEL)
front(SX0, SY1, SX1, SY1 + 0.2, BEZEL)
front(SX0 - 0.08, SY0, SX0, SY1, BLUE, lift=0.04)                 # the blue slot light
front(SX1, SY0, SX1 + 0.08, SY1, BLUE, lift=0.04)
for y0, y1 in ((13.5, 14.0), (12.1, 12.55)):                      # POWER, RESET
    m.box(-1.8, y0, HZ, -0.45, y1, HZ + 0.15, BUTTON, faces={'left': None, 'back': None})
m.box(-1.45, 1.45, HZ, -0.15, 2.0, HZ + 0.15, BUTTON, faces={'left': None, 'back': None})    # EJECT
front(-1.75, 4.6, -0.15, 10.7, SEAM)                             # the SD card flap
front(-1.65, 4.7, -0.25, 10.6, FRONT, lift=0.04)

# ---------------------------------------------------------------- the seam framing the right side (flat: the top)
X = HX + 0.02
for z0, y0, z1, y1 in ((-10.3, 15.15, 10.2, 15.27), (-10.3, 0.43, 10.2, 0.55),
                       (-10.3, 0.43, -10.18, 15.27), (10.08, 0.43, 10.2, 15.27)):
    m.polygon([(X, y0, z0), (X, y0, z1), (X, y1, z1), (X, y1, z0)], SEAM, normal=(1, 0, 0))
# the two GameCube flaps on the top end (flat: the left end)
for z0, z1 in ((1.2, 9.6), (-7.6, 0.4)):
    m.decal_xz([(-1.5, z0), (1.5, z0), (1.5, z1), (-1.5, z1)], Y1, SEAM)
    m.decal_xz([(-1.4, z0 + 0.1), (1.4, z0 + 0.1), (1.4, z1 - 0.1), (-1.4, z1 - 0.1)], Y1, WHITE, lift=0.04)

# ---------------------------------------------------------------- the back: vents, ports
for x0, y0, x1, y1 in ((-1.7, 5.8, 1.0, 9.6), (-1.0, 12.2, 1.0, 13.6), (-0.3, 2.0, 1.0, 4.6)):
    m.polygon([(x1, y0, -HZ - 0.02), (x0, y0, -HZ - 0.02), (x0, y1, -HZ - 0.02), (x1, y1, -HZ - 0.02)],
              DARK, normal=(0, 0, -1))
for k in range(1, 4):                                             # the vent's grid
    x, y = -1.7 + 2.7 * k / 4, 5.8 + 3.8 * k / 4
    m.polygon([(x + 0.1, 5.8, -HZ - 0.04), (x - 0.1, 5.8, -HZ - 0.04), (x - 0.1, 9.6, -HZ - 0.04),
               (x + 0.1, 9.6, -HZ - 0.04)], WHITE, normal=(0, 0, -1))
    m.polygon([(1.0, y - 0.1, -HZ - 0.06), (-1.7, y - 0.1, -HZ - 0.06), (-1.7, y + 0.1, -HZ - 0.06),
               (1.0, y + 0.1, -HZ - 0.06)], WHITE, normal=(0, 0, -1))

# ---------------------------------------------------------------- lay it flat
m.transform(range(len(m.tris)), lay_flat)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
