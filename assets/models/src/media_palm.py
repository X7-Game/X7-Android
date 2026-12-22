# SPDX-License-Identifier: GPL-3.0-or-later
"""SD memory card, 2.4 x 3.2 x 0.21 cm (the SD Association's outline),
standing on its grip end with the label to +Z and the contacts end up, the
way the printing on a card reads.

Signature features: the corner cut off beside the contacts, the label over
most of the front, the nine gold contacts between ribs across the back, the
little write protect slider on the left edge.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front  # noqa: E402

BODY = (33, 44, 82)
RIB = (24, 32, 57)
LABEL = (222, 219, 206)
GOLD = (214, 178, 82)
GREY = (198, 198, 198)

m = Model('palm', 'media', shell=[BODY])
W, H, T, CUT = 1.2, 3.2, 0.105, 0.4
out = [(-W, 0), (W, 0), (W, H - CUT), (W - CUT, H), (-W, H)]
f = front(m, T)
f.poly(out, BODY, 0)
f.walls(out, -2 * T, 0, RIB, skip=(0,))
b = back(m, -T)
b.poly([(-x, y) for x, y in out], BODY, 0)
m.image_xy(-1.03, 0.22, 1.03, 2.6, T, fallback=LABEL, lift=0.006)
b.rect(-W + 0.08, 2.3, W - 0.42, H - 0.08, RIB, 0.004)     # the contacts' bay
for i in range(8):
    a = W - 0.6 - i * 0.25
    b.rect(a - 0.085, 2.42, a + 0.085, H - 0.14, GOLD, 0.008)
m.box(-W - 0.05, 1.9, -0.07, -W, 2.28, 0.07, GREY, faces={'right': None})  # the write protect slider

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
