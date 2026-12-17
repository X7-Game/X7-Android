# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64 Game Pak (cartridge), low-poly.

Standing upright: label facing +Z, connector edge at y = 0. About 11.6 cm
wide, 7.5 cm tall, 1.9 cm thick. Signature features (from photos): the grey
shell with its rounded top corners and the ribbed grip band along the top
edge; the label in a shallow recess on the front; the shoulders stepping in
to the narrower, thinner connector part at the bottom (the bit that goes
into the console); the back with its own grip ribs and a sticker.

The label is the picture area (the game's picture is drawn there).

Insertion (top slot of the console, straight down, label to +Z): the
connector part and the lower 2.8 cm of the wide body go in, the rest
(with the label) stays out, as on the real console.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model

SHELL = (138, 138, 144)       # the grey plastic
SHELL_LT = (160, 160, 166)    # rim of the label recess, top edge
RECESS = (108, 108, 114)      # label recess, grip grooves
GROOVE = (82, 82, 90)         # back ribs, grooves
CONN = (116, 116, 122)        # the narrow connector part (a little darker)
DARK = (30, 30, 34)           # notches
STICKER = (200, 198, 188)     # the back sticker
LABEL = (150, 150, 156)       # picture fallback

W2 = 5.8          # half width
H = 7.5           # height
ZF, ZB = 0.95, -0.95
YS = 1.9          # the shoulders: the connector part is below this
CW2 = 4.4         # half width of the connector part
CZ = 0.62         # half thickness of the connector part
R = 0.8           # top corner radius

m = Model('n64', 'media', shell=[SHELL, SHELL_LT, RECESS, GROOVE, CONN])

# ---- the wide body: front silhouette with rounded top corners, chamfered shoulders
SH = 0.5          # shoulder chamfer
outline = [(-W2 + SH, YS), (W2 - SH, YS), (W2, YS + SH)]
for k in range(3):                       # top right corner
    a = math.radians(90 * k / 2)
    outline.append((W2 - R + R * math.cos(a), H - R + R * math.sin(a)))
for k in range(3):                       # top left corner
    a = math.radians(90 + 90 * k / 2)
    outline.append((-W2 + R + R * math.cos(a), H - R + R * math.sin(a)))
outline.append((-W2, YS + SH))
m.extrude_xy(outline, ZB, ZF, SHELL, side=SHELL)

# ---- the connector part (bottom faces left out)
m.box(-CW2, 0.0, -CZ, CW2, YS, CZ, CONN, faces={'bottom': None, 'top': None})
# the wide body's underside, visible either side of the connector (faces down: left out)

# ---- label recess and the label (picture area)
m.decal_xy([(-4.85, 2.2), (4.85, 2.2), (4.85, 6.25), (-4.85, 6.25)], ZF, SHELL_LT, lift=0.015)   # raised frame
m.decal_xy([(-4.55, 2.3), (4.55, 2.3), (4.55, 6.15), (-4.55, 6.15)], ZF, RECESS, lift=0.02)
m.image_xy(-3.85, 2.55, 3.85, 6.0, ZF, fallback=LABEL, lift=0.04)

# ---- grip band along the top: grooves across the front
for k in range(3):
    y = 6.5 + 0.28 * k
    m.decal_xy([(-3.9, y), (3.9, y), (3.9, y + 0.12), (-3.9, y + 0.12)], ZF, RECESS, lift=0.02)

# ---- the shoulders: two small notches either side of the connector, front and back
for sx in (-1, 1):
    x0, x1 = sorted((sx * 4.55, sx * 5.15))
    m.decal_xy([(x0, YS + 0.12), (x1, YS + 0.12), (x1, YS + 0.45), (x0, YS + 0.45)], ZF, DARK, lift=0.02)

# ---- back: grip ribs along the top, a sticker lower down
ZBK = ZB - 0.02


def back_strip(x0, x1, y0, y1, col):
    m.polygon([(x0, y0, ZBK), (x1, y0, ZBK), (x1, y1, ZBK), (x0, y1, ZBK)], col, normal=(0, 0, -1))


back_strip(-4.2, 4.2, 2.6, 5.4, STICKER)
for k in range(4):
    y = 5.9 + 0.38 * k
    back_strip(-4.5, 4.5, y, y + 0.15, GROOVE)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
