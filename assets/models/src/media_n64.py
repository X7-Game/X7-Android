# SPDX-License-Identifier: GPL-3.0-or-later
"""Nintendo 64 Game Pak (cartridge), low-poly.

Standing upright: label facing +Z, connector edge at y = 0. About 11.6 cm
wide, 7.5 cm tall, 1.9 cm thick. From photos (Wikimedia Commons,
File:N64-Game-Cartridge.jpg): light grey plastic; the top edge a broad arch
across the whole width; the shoulders angled in to a slightly narrower lower
part; a big, nearly square label recess filling most of the front; a small
dimple above it; the dark connector opening along the bottom edge (the gold
contacts show in it). The back is plain with a shallow sticker recess.

The label is the picture area (the game's picture is drawn there).

Insertion (top slot of the console, straight down, label to +Z): the
narrower lower part and the wide shoulders go in; the arched top with the
label stays out, as on the real console.
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model

SHELL = (168, 168, 170)       # the light grey plastic
FRAME = (184, 184, 186)       # a touch lighter: the label's raised frame
RECESS = (146, 146, 150)      # label recess
DIMPLE = (120, 120, 124)      # the dimple, the back sticker's recess
DARK = (30, 30, 34)           # connector opening
CONTACT = (190, 154, 66)      # gold contacts
LABEL = (160, 160, 164)       # picture fallback

W2 = 5.8          # half width
H = 7.5           # height
ZF, ZB = 0.95, -0.95

m = Model('n64', 'media', shell=[SHELL, FRAME, RECESS])

# ---- front silhouette: the arched top, the angled shoulders, the narrower lower part
half = [(4.9, 0.0), (4.9, 2.2), (W2, 3.3), (W2, 5.7), (5.5, 6.55), (4.6, 7.05), (3.0, 7.37), (1.5, 7.48), (0.0, H)]   # right side, up to the top centre
full = half + [(-x, y) for x, y in reversed(half[:-1])]
m.extrude_xy(full, ZB, ZF, SHELL, side=SHELL)

# ---- the label: a raised frame, the recess, and the picture area (nearly square)
m.decal_xy([(-3.95, 1.2), (3.95, 1.2), (3.95, 6.5), (-3.95, 6.5)], ZF, FRAME, lift=0.015)
m.decal_xy([(-3.7, 1.4), (3.7, 1.4), (3.7, 6.3), (-3.7, 6.3)], ZF, RECESS, lift=0.025)
m.image_xy(-3.4, 1.65, 3.4, 6.05, ZF, fallback=LABEL, lift=0.04)

# ---- the dimple above the label
m.decal_xy([(-0.2, 6.78), (0.2, 6.78), (0.2, 7.0), (-0.2, 7.0)], ZF, DIMPLE, lift=0.02)

# ---- the connector opening along the bottom edge, with the gold contacts
m.decal_xy([(-4.3, 0.0), (4.3, 0.0), (4.3, 0.7), (-4.3, 0.7)], ZF, DARK, lift=0.02)
m.decal_xy([(-3.9, 0.12), (3.9, 0.12), (3.9, 0.5), (-3.9, 0.5)], ZF, CONTACT, lift=0.03)

# ---- back: plain, with a shallow sticker recess
ZBK = ZB - 0.02
m.polygon([(-3.6, 1.6, ZBK), (3.6, 1.6, ZBK), (3.6, 6.2, ZBK), (-3.6, 6.2, ZBK)], DIMPLE, normal=(0, 0, -1))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
