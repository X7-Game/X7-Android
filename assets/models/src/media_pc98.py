# SPDX-License-Identifier: GPL-3.0-or-later
"""5.25" 2HD floppy disk as the PC-9801's and the X68000's games came on,
13.3 x 13.3 x 0.16 cm, standing upright with the label at the top, to +Z.

The jacket is the PC's disk (media_dos.py); the label is measured on
LaunchBox's straight scans of Final Fight and Ajax for the X68000 and of
Dungeon Master for the PC-9801. Signature features: the thin black jacket,
the brown disk showing round the hole in the middle (these disks have no
light hub ring), the long oval at the bottom where the drive reads the disk,
the write notch in the right edge, and the publisher's label right across
the top, 12.3 x 3.9 cm.

It goes into a drive label up, the oval first. This writes media/pc98 and
media/x68000.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, ngon  # noqa: E402

JACKET = (49, 48, 53)
EDGE = (82, 81, 87)           # the folded edges, lighter than the faces so the thin disk reads
FOLD = (66, 65, 70)           # the welded flaps on the back
DISK = (99, 77, 66)           # the magnetic disk in the oval
HOLE = (20, 20, 24)
PAPER = (239, 235, 222)       # plain label (picture fallback)

W, T, R = 6.65, 0.08, 1.43
C = 6.65                      # the hub's height

m = Model('pc98', 'media', shell=[JACKET, EDGE, FOLD])
out = [(-W, 0), (W, 0), (W, 9.5), (W - 0.55, 9.5), (W - 0.55, 10.2), (W, 10.2), (W, 2 * W), (-W, 2 * W)]
hub = ngon(0, C, R, 12)
for p, s in ((front(m, T), 1), (back(m, -T), -1)):
    o = [(s * x, y) for x, y in out]
    p.sheet(o if s > 0 else o[::-1], [hub], JACKET)
    p.sheet(ngon(0, C, 1.9, 12), [hub], DISK, 0.02)
    p.poly([(-0.65, 0.95), (-0.35, 0.5), (0.35, 0.5), (0.65, 0.95), (0.65, 3.6), (0.35, 4.05), (-0.35, 4.05), (-0.65, 3.6)], DISK, 0.02)
    p.disc(s * 2.45, C - 0.6, 0.3, HOLE, seg=6)
f = front(m, T)
f.walls(hub, -2 * T, 0, EDGE, inward=True)
n = len(out)
for i in range(n):
    (x0, y0), (x1, y1) = out[i], out[(i + 1) % n]
    m.polygon([(x0, y0, -T), (x1, y1, -T), (x1, y1, T), (x0, y0, T)], EDGE, normal=(y1 - y0, x0 - x1, 0))
m.image_xy(-6.35, 9.05, 5.95, 12.95, T, fallback=PAPER)
b = back(m, -T)                                          # the flaps folded over on the back
b.poly([(-W, 0), (-W + 1.1, 0.8), (-W + 1.1, 12.5), (-W, 13.3)][::-1], FOLD, 0.02)
b.poly([(W, 0), (W - 1.1, 0.8), (W - 1.1, 9.0), (W, 9.4)], FOLD, 0.02)
b.poly([(-W + 0.3, 0), (W - 0.3, 0), (W - 1.3, 0.35), (-W + 1.3, 0.35)], FOLD, 0.03)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    m.name = 'x68000'             # the same disk for the X68000
    print(m.save())
