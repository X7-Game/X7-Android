# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo DS game card, standing upright, label to +Z.

Real size 3.3 x 3.5 x 0.38 cm. From photos: a dark grey card with a cut
top corner and a small notch in the top edge, the label on the upper part
of the front face (the picture area), and the row of gold contacts along
the bottom edge, which is the end that goes into the slot.

Insertion: the card goes into Slot-1 in the back edge of the DS's bottom
half lying flat, label up, bottom edge first (turn it by -90 degrees
about X); about 0.45 cm of its top end stays out.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

GREY = (78, 80, 90)          # shell
GREY_L = (112, 114, 126)     # the frame round the label
GREY_D = (44, 46, 54)        # the notch, the back panel
LABEL = (226, 222, 206)      # plain label paper (picture fallback)
GOLD = (214, 172, 64)        # contacts

W2, H = 1.65, 3.5            # half width, height
T2 = 0.19                    # half thickness

m = Model('nds', 'media', shell=[GREY, GREY_L, GREY_D])

# ---- the card: front outline with the cut corner and the notch in the top edge
outline = [(-W2, 0), (W2, 0), (W2, 3.05), (1.2, H), (0.95, H), (0.95, H - 0.2), (0.4, H - 0.2), (0.4, H),
           (-1.35, H), (-W2, 3.2)]
m.extrude_xy(outline, -T2, T2, GREY)

# ---- the label: a frame, and the picture area on it
m.decal_xy([(-1.5, 0.75), (1.5, 0.75), (1.5, 3.15), (-1.5, 3.15)], T2, GREY_L, lift=0.015)
m.image_xy(-1.4, 0.85, 1.4, 3.1, T2, fallback=LABEL, lift=0.03)

# ---- the back: a shallow panel
m.polygon([(-1.4, 0.9, -T2 - 0.015), (-1.4, 3.0, -T2 - 0.015), (1.4, 3.0, -T2 - 0.015), (1.4, 0.9, -T2 - 0.015)],
          GREY_D, normal=(0, 0, -1))

# ---- the contacts: a row of gold pads on the bottom edge
for i in range(9):
    x = -1.3 + 0.325 * i
    m.polygon([(x - 0.11, -0.02, -0.12), (x + 0.11, -0.02, -0.12), (x + 0.11, -0.02, 0.12), (x - 0.11, -0.02, 0.12)],
              GOLD, normal=(0, -1, 0))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
