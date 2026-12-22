# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64 Game Pak (NUS-006), 11.6 x 7.7 x 1.85 cm, standing on its
contact end with the label to +Z.

Measured on straight photos of the front and the back (50 px to the cm) and
on one of a cartridge in the console. Signature features: the arched top,
the front in three parts with the middle one standing proud, the tall label
in a recess that almost fills it, the steps in the lower corners that fit
the console's slot; at the back the big caution sticker, two screws, and
the two notches at the bottom.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import Plane, back, front, loft, rect  # noqa: E402

GREY = (156, 158, 165)
LIGHT = (189, 190, 194)       # bevels, which catch the light
SEAM = (107, 109, 115)
DARK = (57, 56, 61)
STICKER = (74, 77, 90)
GOLD = (222, 178, 72)
PAPER = (206, 210, 214)       # plain label (picture fallback)

m = Model('n64', 'media', shell=[GREY, LIGHT, SEAM])
half = [(5.8, 0.0), (5.8, 6.5), (5.45, 6.75), (3.6, 7.28), (1.85, 7.6), (0.0, 7.72)]
o = half + [(-x, y) for x, y in half[-2::-1]]
T, E = 0.8, 0.16


def inset(p):
    x, y = p
    k = 1 if x > 0 else -1 if x < 0 else 0
    return (x - k * (E if abs(x) > 5 else 0), y - (E if y > 0.1 else 0))


i_ = [inset(p) for p in o]
f, b = front(m, T), back(m, -T - 0.05)
f.poly(i_, GREY)
b.poly([(-x, y) for x, y in i_][::-1], GREY)
loft(m, [(x, y, T) for x, y in i_], [(x, y, T - E) for x, y in o], LIGHT, skip=(len(o) - 1,))
loft(m, [(x, y, T - E) for x, y in o], [(x, y, -T - 0.05 + E) for x, y in o], GREY, skip=(len(o) - 1,))
loft(m, [(x, y, -T - 0.05 + E) for x, y in o], [(x, y, -T - 0.05) for x, y in i_], GREY, skip=(len(o) - 1,))
# the middle of the front, standing proud, the label sunk into it
mid = [(-3.5, 0.0), (3.5, 0.0), (3.5, 7.1), (1.8, 7.42), (0.0, 7.54), (-1.8, 7.42), (-3.5, 7.1)]
P, W, Y0, Y1 = T + 0.13, 2.78, 0.62, 6.98
q = front(m, P)
rec = (-W, Y0, W, Y1)
q.sheet(mid, [rec], GREY)
f.walls(mid, 0, 0.13, LIGHT, skip=(0,))
q.walls(rect(*rec), -0.07, 0, SEAM, inward=True)
q.rect(*rec, SEAM, -0.07)
LW, LY0, LY1 = 2.65, 0.75, 6.85
m.image_xy(-LW, LY0, LW, LY1, P - 0.07, fallback=PAPER, lift=0.02, outline=Model.rounded_rect(-LW, LY0, LW, LY1, 0.35, segments=1))
f.rect(-3.62, 0.0, -3.5, 7.1, SEAM)
f.rect(3.5, 0.0, 3.62, 7.1, SEAM)
for s in (-1, 1):                                        # the steps in the lower corners
    f.poly([(s * 5.64, 0.0), (s * 5.05, 0.0), (s * 5.05, 2.05), (s * 5.2, 2.25), (s * 5.64, 2.4)][::1 if s < 0 else -1], SEAM, 0.02)
u = Plane(m, (0, 0, 0), (1, 0, 0), (0, 0, 1))            # the contact end
u.poly([(-5.8, -T - 0.05 + E), (-5.64, -T - 0.05), (5.64, -T - 0.05), (5.8, -T - 0.05 + E), (5.8, T - E), (5.64, T), (-5.64, T), (-5.8, T - E)], GREY)
u.rect(-3.7, -0.45, 3.7, 0.3, DARK, 0.005)
u.rect(-3.4, -0.12, 3.4, 0.0, GOLD, 0.01)
# the back
b.rect(-3.56, 0.0, -3.44, 7.0, SEAM)
b.rect(3.44, 0.0, 3.56, 7.0, SEAM)
b.poly([(-3.95, 1.55), (-3.75, 1.35), (3.75, 1.35), (3.95, 1.55), (3.95, 4.95), (3.75, 5.15), (-3.75, 5.15), (-3.95, 4.95)], STICKER, 0.03)
for s in (-1, 1):
    b.disc(s * 3.5, 6.55, 0.22, DARK, 0.03, seg=6)
    a, c = sorted((s * 3.75, s * 5.05))
    b.rect(a, 0.0, c, 0.95, DARK, 0.02)
b.rect(-1.4, 6.05, 1.4, 6.6, SEAM)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
