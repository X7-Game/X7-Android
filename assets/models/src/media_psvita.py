# SPDX-License-Identifier: GPL-3.0-or-later
"""PlayStation Vita game card, 2.2 x 3.1 x 0.21 cm, standing on its contact
end with the label to +Z.

After the drawing Commons "Playstation vita card illustration.svg".
Signature features: a small black card whose top edge bows outward and whose
lower corners are cut, the tall label with the same bowed top, two finger
grips high on the sides, the arrow under the label; at the back the contacts.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front  # noqa: E402

SHELL = (66, 65, 66)          # the black card, lifted so that it shades
RIM = (90, 89, 90)            # its sides
DEEP = (24, 24, 24)
GOLD = (206, 154, 57)
WHITE = (231, 231, 231)       # plain label (picture fallback)

W, H, T = 1.1, 3.1, 0.105
m = Model('psvita', 'media', shell=[SHELL, RIM])
o = [(-W + 0.2, 0.0), (W - 0.2, 0.0), (W, 0.2), (W, 2.26), (W - 0.06, 2.3), (W - 0.06, 2.62), (W, 2.66), (W, H - 0.2), (0.6, H - 0.06), (0.0, H),
     (-0.6, H - 0.06), (-W, H - 0.2), (-W, 2.66), (-W + 0.06, 2.62), (-W + 0.06, 2.3), (-W, 2.26), (-W, 0.2)]
f, b = front(m, T), back(m, -T)
f.sheet(o, [], SHELL)
b.sheet([(-x, y) for x, y in o], [], SHELL)
for i in range(len(o)):
    (x0, y0), (x1, y1) = o[i], o[(i + 1) % len(o)]
    m.polygon([(x0, y0, -T), (x1, y1, -T), (x1, y1, T), (x0, y0, T)], RIM, normal=(y1 - y0, x0 - x1, 0))
L, Y0, Y1 = 0.85, 0.42, H - 0.3
lab = [(-L, Y0), (L, Y0), (L, Y1 - 0.14), (0.45, Y1 - 0.03), (0, Y1), (-0.45, Y1 - 0.03), (-L, Y1 - 0.14)]
f.rect(-L - 0.05, Y0 - 0.05, L + 0.05, Y1 - 0.13, DEEP, 0.005)
m.image_polygon([(x, y, T + 0.015) for x, y in lab], ((-L, Y0, T + 0.015), (L, Y0, T + 0.015), (-L, Y1, T + 0.015)), WHITE, normal=(0, 0, 1))
f.poly([(0.0, 0.1), (0.24, 0.27), (-0.24, 0.27)], RIM, 0.01)
b.rect(-0.92, 0.06, 0.92, 0.92, DEEP, 0.01)              # the contacts
for i in range(9):
    b.rect(-0.87 + i * 0.196, 0.12, -0.87 + i * 0.196 + 0.14, 0.86, GOLD, 0.02)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
