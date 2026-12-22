# SPDX-License-Identifier: GPL-3.0-or-later
"""NEC PC-9801VM (1985), low-poly: the computer (39.8 x 33.5 x 15 cm) with
its keyboard (46 x 18 x 3.5 cm) in front of it.

The front is measured on Commons "NEC PC-9801VM Front.jpg", fitted with the
real sizes; the flap under it, which is missing there, comes from "NEC
PC-9801VX21 and PC-9801VX41"; the keyboard from "Nec pc9801-keyboard
browncable.jpg" (keys 1.905 cm apart). What makes it a PC-98:
  * two half-height 5.25" drives, one above the other, at the right of the
    front, each with a lever that turns
  * the brown band with its slanted step and the fine ribs under it
  * the cream case with a rounded front edge, its lowest part set back
  * the wide keyboard: pale keys, brown-grey ones round them, a big return key

The game goes into drive 1, the upper one, label up, the read slot first;
then the lever turns down to lock it. The back is only sketched: no photo.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, body, desk_keys, drive525, front, loft, rect, save_system, slope  # noqa: E402

CASE = (222, 215, 198)
LINE = (156, 148, 129)        # seams, grooves
BAND = (107, 93, 90)          # the brown band
DRIVE = (231, 219, 189)       # the drives' fronts
SHADE = (189, 175, 140)       # their finger recesses
LEVER = (247, 239, 214)
SLIT = (24, 24, 24)
INK = (66, 60, 57)
KEY = (231, 223, 198)
DARK = (132, 121, 115)        # the brown-grey keys
GAP = (74, 66, 57)
RED = (198, 44, 36)

m = Model('pc98', 'console')
X, ZF, ZB, H, YB, Y0 = 19.9, 6.5, -27.0, 14.95, 0.8, 3.65    # YB: it stands on feet; Y0: the bezel's lower edge
RX, RY, RZ = 1.2, 1.4, 0.7                                # the bezel's slanted rim
CX, W2 = 10.9, 7.35
DRIVES = ((9.1, 13.35, 11.47), (4.25, 8.5, 6.54))         # bottom, top and slot of each

# ---------------------------------------------------------------- the case
f = front(m, ZF)
f.sheet(rect(-X + RX, Y0 + 0.1, X - RX, H - RY), [(CX - W2, a, CX + W2, b) for a, b, _ in DRIVES], CASE)
ring = lambda x0, y0, x1, y1, z: [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]  # noqa: E731
loft(m, ring(-X + RX, Y0 + 0.1, X - RX, H - RY, ZF), ring(-X, Y0 - 0.1, X, H, ZF - RZ), CASE, skip=(0,))
m.box(-X, YB, ZB, X, H, ZF - RZ, CASE, faces={'bottom': None, 'front': None})
g = front(m, ZF - 1.0)                                    # the lowest part, set back
g.rect(-X, YB, X, Y0 + 0.1, CASE, 0)
for s in (-1, 1):                                         # feet
    front(m, ZF - 2.0).rect(s * 16.5 - 1.2, 0, s * 16.5 + 1.2, YB, SLIT, 0)

# ---------------------------------------------------------------- the front: band, ribs, name
f.poly([(-17.7, 8.3), (3.5, 8.3), (3.5, 8.85), (-9.75, 8.85), (-11.2, 10.25), (-17.7, 10.25)], BAND, 0.02)
f.rect(-15.3, 9.15, -14.6, 9.4, RED, 0.04)
for i in range(6):
    f.rect(-17.7, 4.35 + i * 0.68, 3.5, 4.65 + i * 0.68, LINE)
f.rect(-17.25, 11.55, -15.45, 12.1, INK)                  # the name, as plain bars
f.rect(-15.25, 10.75, -15.1, 12.45, INK)
f.rect(-14.9, 11.3, -10.9, 12.35, INK)
f.rect(-14.9, 10.78, -11.4, 11.04, LINE)
for i in range(3):
    f.rect(-10.6, 11.2 + i * 0.53, -8.05, 11.55 + i * 0.53, INK)

# ---------------------------------------------------------------- the drives
for i, (y0, y1, sy) in enumerate(DRIVES):
    z = ZF - 0.12
    f.walls(rect(CX - W2, y0, CX + W2, y1), -0.12, 0, INK, inward=True, skip=(2,))
    d = drive525(m, z, CX, y0, y1, sy, DRIVE, SLIT, width=2 * W2)
    d.rect(CX - 1.4, sy + 0.25, CX + 5.85, y1 - 0.35, SHADE)
    d.rect(CX - 1.4, y0 + 0.45, CX + 5.85, sy - 0.25, SHADE)
    if i == 0:
        d.rect(CX - 4.9, sy + 0.9, CX - 4.3, sy + 1.2, RED)
    a = (CX + 2.5, sy + 0.3, CX + 6.15, sy + 1.6)
    if i == 0:
        with m.part('lever'):
            front(m, z).block(*a, 1.0, LEVER, base=0.16, inset=0.15)
    else:
        front(m, z).block(*a, 1.0, LEVER, base=0.16, inset=0.15)

# ---------------------------------------------------------------- under the bezel: switches, flap, keyboard socket, power
g.rect(-17.85, 2.15, -16.1, 3.2, SLIT)
g.rect(-15.35, 2.2, -14.3, 3.15, SLIT)
g.rect(-13.75, YB, -13.6, Y0, LINE)
g.disc(12.3, 2.2, 0.65, SLIT, seg=8)
g.rect(15.2, 1.55, 17.5, 3.35, LINE)
g.block(15.32, 1.67, 17.38, 3.23, 0.15, DRIVE, base=0.02)

# ---------------------------------------------------------------- the back: slots, fan, connectors
b = back(m, ZB)
for i in range(4):
    b.rect(-18.0, 5.6 + i * 2.1, 0.5, 7.4 + i * 2.1, LINE)
b.disc(11.5, 9.5, 3.6, GAP, seg=8)
b.disc(11.5, 9.5, 1.1, CASE, 0.04, seg=6)
for a0, a1 in ((-17.0, -12.5), (-11.5, -6.5), (-5.5, -1.0), (8.0, 10.5), (12.0, 14.5)):
    b.rect(a0, 2.2, a1, 3.6, SLIT)

# ---------------------------------------------------------------- the keyboard
KX, K0, K1 = 23.0, 9.0, 27.0
prof = [(K1, 0), (K1, 1.0), (K1 - 0.5, 1.5), (K0 + 0.4, 3.4), (K0, 3.1), (K0, 0)]
body(m, prof, -KX, KX, CASE, faces={5: None})
k = slope(m, 1.5, K1 - 0.5, 3.4, K0 + 0.4)
U = 1.905
L, D = (1, 0), (1, 1)
desk_keys(k, [(12.75, -20.8, [(1.2, 1)] * 2), (12.75, -15.5, [(1.23, 1)] * 5), (12.75, -3.5, [(1.23, 1)] * 5),
              (10.2, -20.8, [D] + [L] * 13 + [(1.25, 1)]),
              (8.3, -20.8, [(1.6, 1)] + [L] * 12 + [(1.65, 1)]),
              (6.4, -20.8, [D, D] + [L] * 12 + [(1.25, 1)]),
              (4.5, -20.8, [(2.4, 1)] + [L] * 11 + [(1.85, 1)]),
              (2.6, -17.0, [D, D, (7.9, 0), (1.4, 1)]),
              (12.75, 9.1, [D, D]), (10.2, 9.1, [D, D]), (6.7, 9.1, [(2, 1)]), (4.85, 9.1, [D, D]), (3.0, 9.1, [(2, 1)]),
              (10.2, 14.0, [D] * 4)] + [(4.5 + 1.9 * i, 14.0, [L, L, L, D]) for i in (-1, 0, 1, 2)], U, KEY, DARK, GAP)
k.rect(15.6, 15.2, 20.0, 15.7, INK)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    sy = DRIVES[0][2]
    print(save_system('pc98', [26, 24], [((CX, sy, ZF + 3.0), (-90, 180, 0)), ((CX, sy, ZF - 13.85), (-90, 180, 0))],
                      parts={'lever': {'hinge': {'pivot': [CX + 3.1, sy + 0.95, ZF], 'axis': [0, 0, 1], 'angle': -90}}},
                      steps=[{'time': 0.9, 'media': [0, 1]}, {'time': 0.3, 'open': ['lever']}]))
