# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo DS game card, standing upright, label to +Z, the contacts' end
down. Real size 3.3 x 3.5 x 0.38 cm.

Measured on photos (Wikimedia Commons), on a pixel grid:

  * the BACK, "Nintendo-ds-cartridge.jpg" (straight on, 812 px = 3.3 cm):
    a plain dark grey card, nearly square; on its back the contacts'
    window, open at the bottom edge, 2.7 cm wide and 1.08 cm high, with 17
    gold contacts between ribs; seen from the front, a shallow notch in the
    LEFT edge 1.31 to 1.67 cm up (0.06 deep, a recess in the back behind
    it), the edge stepping in 0.07 below 0.6 cm, the bottom left corner
    round (r 0.2), a small cut corner at the top left
  * the FRONT, "Nintendo game cartridges, cards (...).jpg" (70 px = 3.5
    cm): a large white label filling most of the front, 0.26 cm in from
    either side, 0.19 from the top, 0.29 from the bottom, its corners
    rounded, a thin dark line round it. No bump on the top edge.

The label is the picture area. The card goes into the DS's Slot-1 label
down, contacts first (see systems/nds.json).
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

GREY = (72, 72, 76)          # the shell
GREY_D = (44, 44, 48)        # the line round the label, the contacts' window
LABEL = (238, 238, 236)      # the label paper (picture fallback)
GOLD = (214, 170, 72)        # the contacts

W2, H = 1.65, 3.5
T2 = 0.19                    # half the thickness

m = Model('nds', 'media', shell=[GREY, GREY_D])

# ---- the outline seen from the front (x, y), measured on the back photo
# (back photo, 3x grid, 246 px/cm across and 249 up, mirrored to the front)
OUTLINE = [(-1.38, 0.0), (W2, 0.0), (W2, 3.46), (1.61, H), (-1.56, H), (-W2, 3.41),
           (-W2, 1.67), (-1.59, 1.66), (-1.59, 1.32), (-W2, 1.31), (-W2, 0.71), (-1.58, 0.60),
           (-1.58, 0.20), (-1.52, 0.06)]
m.extrude_xy(OUTLINE, -T2, T2, GREY)

# ---- the label: a thin dark line round it, the picture area
LX0, LY0, LX1, LY1 = -1.39, 0.29, 1.39, 3.31
m.decal_xy(Model.rounded_rect(LX0 - 0.04, LY0 - 0.04, LX1 + 0.04, LY1 + 0.04, 0.17, segments=2), T2, GREY_D,
           lift=0.012)
m.image_xy(LX0, LY0, LX1, LY1, T2, fallback=LABEL, lift=0.025,
           outline=Model.rounded_rect(LX0, LY0, LX1, LY1, 0.14, segments=2))

# ---- the back: the contacts' window at the bottom, 17 gold contacts in it
ZB = -T2


def back(pts, col, lift):
    m.polygon([(x, y, ZB - lift) for x, y in pts], col, normal=(0, 0, -1))


back([(-1.30, 0.0), (1.38, 0.0), (1.38, 1.08), (-1.30, 1.08)], GREY_D, 0.012)
back([(-1.59, 1.32), (-1.49, 1.32), (-1.49, 1.66), (-1.59, 1.66)], GREY_D, 0.012)    # the recess behind the notch
for i in range(17):
    x = -1.16 + 2.48 * i / 16
    back([(x - 0.04, 0.10), (x + 0.04, 0.10), (x + 0.04, 0.93), (x - 0.04, 0.93)], GOLD, 0.024)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
