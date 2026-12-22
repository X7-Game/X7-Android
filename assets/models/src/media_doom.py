# SPDX-License-Identifier: GPL-3.0-or-later
"""3.5" high density floppy disk of a PC, 9.0 x 9.4 x 0.33 cm, standing
upright with the metal shutter at the top and the label to +Z.

The same disk as media_atarist.py's, in the dark grey of a PC's 1.44 MB
disk and with its second hole, the one that marks high density. Signature
features: the shell with one cut corner, the metal shutter with its window,
the label over the lower part, a hole in each lower corner, and the metal
hub on the back.

The disk goes in shutter first with the label up. The same disk goes into
both PCs: this writes media/doom and media/wolf.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front  # noqa: E402

BLUE = (66, 65, 70)           # the shell
LINE = (41, 40, 44)           # recess lines
EDGE = (57, 56, 61)
METAL = (189, 190, 198)       # shutter, hub
SHINE = (140, 142, 156)       # its folded edge
HOLE = (24, 24, 32)
PAPER = (231, 227, 214)       # plain label (picture fallback)

W, H, T = 4.5, 9.4, 0.165
m = Model('doom', 'media', shell=[BLUE, EDGE, LINE])
m.extrude_xy([(-W, 0.15), (-W + 0.15, 0), (W - 0.15, 0), (W, 0.15), (W, H - 0.75), (W - 0.75, H), (-W + 0.15, H),
              (-W, H - 0.15)], -T, T, BLUE, side=EDGE)
f, b = front(m, T), back(m, -T)
for p, s in ((f, 1), (b, -1)):
    # the shutter and its window (the disk shows through), the track it slides in
    a0, a1 = sorted((s * -2.3, s * 2.45))
    p.rect(a0, H - 3.05, a1, H, METAL, 0.03)
    w0, w1 = sorted((s * 0.55, s * 1.75))
    p.rect(w0, H - 2.8, w1, H - 0.3, BLUE if s > 0 else HOLE, 0.05)
    t0, t1 = sorted((s * 2.45, s * 4.0))
    p.rect(t0, H - 3.05, t1, H - 2.97, LINE)
m.polygon([(-2.3, H + 0.02, T + 0.03), (2.45, H + 0.02, T + 0.03), (2.45, H + 0.02, -T - 0.03), (-2.3, H + 0.02, -T - 0.03)],
          SHINE, normal=(0, 1, 0))
m.image_xy(-3.55, 0.3, 3.55, 5.5, T, fallback=PAPER, outline=Model.rounded_rect(-3.55, 0.3, 3.55, 5.5, 0.18, segments=1))
f.rect(-4.25, 0.35, -3.8, 0.8, HOLE)
f.rect(3.8, 0.35, 4.25, 0.8, HOLE)             # the high density hole
b.rect(-4.25, 0.35, -3.8, 0.8, HOLE)
b.rect(3.8, 0.35, 4.25, 0.8, HOLE)
b.disc(0, 4.75, 1.45, LINE, 0.02, seg=12)
b.disc(0, 4.75, 1.25, METAL, 0.03, seg=12)
b.rect(-0.2, 4.55, 0.2, 4.95, HOLE, 0.05)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    m.name = 'wolf'               # the same disk for Wolfenstein 3D
    print(m.save())
