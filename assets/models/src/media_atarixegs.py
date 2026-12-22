# SPDX-License-Identifier: GPL-3.0-or-later
"""Atari XE cartridge in the XEGS style (RX80xx, 1987), 6.9 x 8.1 x 2.1 cm,
standing on its contact end with the label to +Z.

From Commons "Atari Tennis cart RX8042 XEGS style (front).jpg", "(rear).jpg",
"(base).jpg" and "(top right).jpg". Signature features: the pale grey shell
with chamfered sides, a row of finger notches down each side, the nearly
square silver label over the upper three quarters, the open lower end with
the board and its gold contacts showing under the shorter front wall.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, even, front, level, loft  # noqa: E402

SHELL = (222, 219, 198)
SIDE = (198, 195, 173)
NOTCH = (132, 130, 115)
INNER = (90, 89, 82)
BOARD = (41, 113, 74)
GOLD = (222, 186, 82)
LABEL = (173, 174, 181)       # plain label (picture fallback)
LINE = (231, 231, 235)

W, H, T, C = 3.45, 8.1, 1.05, 0.42                       # half width, height, half thickness, the side chamfer
m = Model('atarixegs', 'media', shell=[SHELL, SIDE])
ring = [(-W + C, T), (W - C, T), (W, 0.45), (W, -0.45), (W - C, -T), (-W + C, -T), (-W, -0.45), (-W, 0.45)]     # (x, z) seen from below
lo = [(x, 0.0 if z < 1 else 0.55, z) for x, z in ring]
hi = [(x, H - 0.25, z) for x, z in ring]
cap = [(x * 0.95, H, z * 0.8) for x, z in ring]
col = [SHELL, SIDE, SIDE, SIDE, SHELL, SIDE, SIDE, SIDE]
for i in range(8):
    j = (i + 1) % 8
    m.polygon([lo[i], lo[j], hi[j], hi[i]], col[i], normal=(ring[i][0] + ring[j][0], 0, (ring[i][1] + ring[j][1]) * 2))
    m.polygon([hi[i], hi[j], cap[j], cap[i]], SHELL, normal=(ring[i][0] + ring[j][0], 3, (ring[i][1] + ring[j][1]) * 2))
m.polygon(cap, SHELL, normal=(0, 1, 0))
# the open end: a hollow with the board in it
f, b = front(m, T), back(m, -T)
q = Plane(m, (0, 0.02, 0), (1, 0, 0), (0, 0, 1))
q.poly([(x, z) for x, z in ring], SIDE)
q.rect(-W + 0.5, -T + 0.25, W - 0.5, T - 0.02, INNER, 0.01)
q.rect(-2.05, -0.1, 2.05, 0.1, BOARD, 0.02)
front(m, 0.12).rect(-2.05, 0.1, 2.05, 0.56, GOLD, 0)
front(m, 0.1).rect(-W + 0.5, 0.0, W - 0.5, 0.58, INNER, 0)
f.rect(-W + C, 0.0, -W + 0.62, 0.56, SHELL, 0)
f.rect(W - 0.62, 0.0, W - C, 0.56, SHELL, 0)
# the notches
for s in (-1, 1):
    e = Plane(m, (s * (W - C / 2), 0, (T + 0.45) / 2), (0.6, 0, -s * 0.42) if s > 0 else (0.6, 0, 0.42), (0, 1, 0))
    n = Plane(m, (s * W, 0, 0), (0, 0, -s), (0, 1, 0))
    for i in range(9):
        y = 2.75 + i * 0.5
        e.rect(-0.3, y, 0.3, y + 0.2, NOTCH, 0.02)
        n.rect(-0.45, y, 0.45, y + 0.2, NOTCH, 0.02)
# the label, its lines at the lower edge
x, y0, y1 = 2.93, 2.1, 7.7
f.rect(-x - 0.08, y0 - 0.08, x + 0.08, y1 + 0.08, NOTCH, 0.01)
z = T + 0.03
m.image_polygon([(-x, y0, z), (x, y0, z), (x, y1, z), (-x, y1, z)], ((-x, y0, z), (x, y0, z), (-x, y1, z)), LABEL)
b.rect(-2.7, 2.0, 2.7, 2.5, SIDE)                        # the raised panel with the maker's name
b.rect(-2.9, 2.75, 2.9, 7.5, SIDE)
b.rect(-2.82, 2.83, 2.82, 7.42, SHELL, 0.03)
for a, w in ((-0.5, 0.2), (-0.1, 0.2), (0.3, 0.2)):
    b.rect(a, 5.2, a + w, 6.6, SIDE, 0.045)
even(m, INNER)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
