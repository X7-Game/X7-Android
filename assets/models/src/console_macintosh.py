# SPDX-License-Identifier: GPL-3.0-or-later
"""Apple Macintosh (1984, the 128K and 512K case), low-poly, front to +Z.

24.6 x 34.5 x 27.7 cm, as published. Measured on five Commons photos fitted
together: "Macintosh personal computer, LACMA, October 2026.jpg" (front),
"Macplus-snF6355LDM0001A.jpg" (right), "Macintosh Plus, Museum of Industry,
Ghent.jpg" (from above; an early case), "Mac512k-rear.jpg" and
"Mac512k-side.jpg". Signature features:
  * the upright beige box with its broad bevel round the front, and the small
    screen set deep into the upper half
  * the chin, set back 4 cm so the keyboard fits under the front
  * the disk slot at the lower right, wider where the fingers push the disk in
  * the back that leans in at the top, and the carrying handle cut into it
The screen shows the desktop. The 3.5" floppy goes in shutter first.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import back, front, left, level, loft, rect, right, save_system, skin  # noqa: E402

BEIGE = (214, 207, 173)
SHADE = (173, 162, 123)       # the insides of recesses
LINE = (99, 93, 66)           # seams, vents
DARK = (33, 28, 24)
TUBE = (49, 52, 49)           # the screen's dark edge
LABEL = (198, 199, 189)
PLATE = (107, 105, 107)
DESK, WHITE, INK = glow((115, 125, 140)), glow((206, 211, 214)), glow((16, 20, 24))
GREEN, YELLOW, RED, BLUE = (82, 170, 66), (247, 178, 33), (222, 56, 49), (66, 77, 173)

F, B = 13.85, -13.85
W, H = 12.3, 34.5
SEAM, CHIN, YB = F - 2.2, F - 4.0, 4.75
m = Model('macintosh', 'console')


def badge(p, x0, y0, x1, y1, h=0.03):
    """the coloured maker's badge: four stripes"""
    n = (y1 - y0) / 4
    for k, c in enumerate((BLUE, RED, YELLOW, GREEN)):
        p.rect(x0, y0 + k * n, x1, y0 + (k + 1) * n, c, h)


# ---------------------------------------------------------------- the front
o = [(-11.8, YB), (11.8, YB), (W, 5.3), (W, 34.0), (11.7, H), (-11.7, H), (-W, 34.0), (-W, 5.3)]
i_ = [(-11.6, 6.19), (11.6, 6.19), (11.78, 6.4), (11.78, 32.7), (11.5, 32.95), (-11.5, 32.95), (-11.78, 32.7), (-11.78, 6.4)]
loft(m, [(x, y, F - 0.7) for x, y in o], [(x, y, F) for x, y in i_], BEIGE)
loft(m, [(x, y, SEAM) for x, y in o], [(x, y, F - 0.7) for x, y in o], BEIGE, skip=(0,))
f = front(m, F)
so = rect(-10.12, 15.55, 10.12, 31.35)                   # the screen's opening
do = [(-0.66, 10.35), (6.0, 10.35), (6.0, 9.57), (10.0, 9.57), (10.0, 11.94), (6.0, 11.94), (6.0, 11.4), (-0.66, 11.4)]
f.sheet(i_, [so, do], BEIGE)
# the screen: sloping sides, the dark edge of the tube, the desktop
si = [(-8.7, 16.12), (0, 15.9), (8.7, 16.12), (9.45, 16.9), (9.6, 23.3), (9.45, 29.8), (8.7, 30.5), (0, 30.75), (-8.7, 30.5), (-9.45, 29.8), (-9.6, 23.3), (-9.45, 16.9)]
Z = -1.3
for a, b, up in (((0, 1), (11, 0, 1, 2, 3), (0, 1, 0.3)), ((1, 2), (3, 4, 5), (-1, 0, 0.3)), ((2, 3), (5, 6, 7, 8, 9), (0, -1, 0.3)), ((3, 0), (9, 10, 11), (1, 0, 0.3))):
    skin(m, [f.at(*so[k], 0) for k in a], [f.at(*si[k], Z) for k in b], BEIGE, up)
f.poly(si, TUBE, Z)
s = front(m, F + Z + 0.02)
s.rect(-8.6, 17.4, 8.6, 29.3, DESK)
s.rect(-8.6, 28.55, 8.6, 29.3, WHITE, 0.02)
x = -8.1
for w in (0.6, 1.3, 1.3, 1.9):                           # the menus
    s.rect(x, 28.72, x + w, 29.14, INK, 0.04)
    x += w + 0.7
s.rect(-7.0, 18.9, 4.0, 27.0, INK, 0.02)                 # a window
s.rect(-6.8, 19.1, 3.8, 25.5, WHITE, 0.04)
s.rect(-6.8, 25.7, 3.8, 26.8, WHITE, 0.04)
for x0, x1 in ((-6.5, -3.6), (-3.0, 0.0), (0.6, 3.5)):
    s.rect(x0, 26.0, x1, 26.5, INK, 0.05)
for x, y in ((-6.1, 22.6), (-2.6, 22.6), (0.9, 22.6), (-6.1, 19.8)):       # folders
    s.poly([(x, y), (x + 2.3, y), (x + 2.3, y + 1.6), (x + 1.1, y + 1.6), (x + 0.9, y + 1.95), (x, y + 1.95)], INK, 0.05)
    s.rect(x + 0.25, y + 0.25, x + 2.05, y + 1.35, WHITE, 0.06)
s.rect(5.6, 25.6, 7.8, 27.7, INK, 0.02)                  # the disk
s.rect(6.1, 26.8, 7.2, 27.7, WHITE, 0.04)
s.rect(5.95, 25.6, 7.45, 26.4, WHITE, 0.04)
s.poly([(5.95, 18.0), (7.35, 18.0), (7.6, 19.9), (5.7, 19.9)], INK, 0.02)            # the trash
s.rect(5.55, 20.1, 7.75, 20.45, INK, 0.02)
# the drive: a bevelled recess, and the slot behind it
di = [(0.17, 10.6), (6.72, 10.6), (6.72, 10.17), (9.4, 10.17), (9.4, 11.67), (6.72, 11.67), (6.72, 11.12), (0.17, 11.12)]
for k in range(8):
    j = (k + 1) % 8
    e = (do[j][0] - do[k][0], do[j][1] - do[k][1])
    m.polygon([f.at(*do[k], 0), f.at(*do[j], 0), f.at(*di[j], -0.6), f.at(*di[k], -0.6)], SHADE if e[0] < 0 else BEIGE, normal=(-e[1], e[0], 0.5 * (abs(e[0]) + abs(e[1]))))
f.walls(di, -10.8, -0.6, DARK, inward=True)
f.poly(di, DARK, -10.8)
f.rect(9.7, 10.12, 9.88, 10.3, DARK)
badge(f, -10.0, 7.85, -8.65, 9.4)

# ---------------------------------------------------------------- the case
RT, RB, RS = -10.65, 29.9, F - 15.5                      # where the back leans: its top edge, its foot; where the handle ends
for p, s_ in ((right(m, W), -1), (left(m, -W), 1)):
    pts = [(SEAM, YB), (SEAM, 34.0), (RT - 0.35, 34.0), (B, RB), (B, 0), (CHIN, 0), (CHIN, YB)]
    pts = [(z * s_, y) for z, y in pts]
    p.poly(pts if s_ < 0 else pts[::-1], BEIGE)

    def line(z0, y0, z1, y1, color=LINE):
        p.rect(min(z0 * s_, z1 * s_), y0, max(z0 * s_, z1 * s_), y1, color)
    line(SEAM - 0.17, 6.7, SEAM, 34.0)                    # the seam, with its step
    line(F - 5.6, 6.53, SEAM, 6.7)
    line(F - 5.77, 0, F - 5.6, 6.7)
    for k in range(4):                                   # the vents (five on the real one)
        line(F - 7.1, 1.2 + k * 0.6, -12.75, 1.45 + k * 0.6)
t = level(m, H)
t.sheet([(-11.7, -SEAM), (11.7, -SEAM), (11.7, -RT), (5.5, -RT), (5.9, -RS), (-5.9, -RS), (-5.5, -RT), (-11.7, -RT)], [], BEIGE)
t.rect(-11.7, -SEAM, 11.7, 0.17 - SEAM, LINE)
for s_ in (-1, 1):
    m.polygon([(s_ * 11.7, H, SEAM), (s_ * W, 34.0, SEAM), (s_ * W, 34.0, RT - 0.35), (s_ * 11.7, H, RT)], BEIGE, normal=(s_, 1.2, 0))
    for k in range(9):                                   # the slats
        z = -SEAM + 1.7 + k * 2.12
        t.rect(min(s_ * 6.55, s_ * 11.4), z, max(s_ * 6.55, s_ * 11.4), z + 0.95, SHADE)
    # the back's leaning part
    q = [(s_ * 11.7, H, RT), (s_ * W, 34.0, RT - 0.35), (s_ * W, RB, B), (s_ * 4.7, RB, B), (s_ * 5.5, H, RT)]
    m.polygon(q, BEIGE, normal=(0, 0.7, -1))
    for k in range(4):
        y = 30.95 + k * 0.62

        def at(x, y):
            u = (y - RB) / (H - RB)
            return (s_ * x, y + 0.012, B + (RT - B) * u - 0.017)
        m.polygon([at(6.4, y), at(10.9, y), at(10.9, y + 0.3), at(6.4, y + 0.3)], LINE, normal=(0, 0.7, -1))
    # the handle's sides
    a, b_, c, d = (s_ * 5.9, H, RS), (s_ * 5.5, H, RT), (s_ * 4.7, RB, B), (s_ * 5.1, 28.6, RS)
    m.polygon([a, b_, c], SHADE, normal=(-s_, 0.2, 0))
    m.polygon([a, c, d], SHADE, normal=(-s_, 0.2, 0))
back(m, RS).poly([(-5.1, 28.6), (5.1, 28.6), (5.6, 32.3), (-5.6, 32.3)], DARK, 0)
back(m, RS).poly([(-5.6, 32.3), (5.6, 32.3), (5.9, H), (-5.9, H)], SHADE, 0)
m.polygon([(-5.1, 28.6, RS), (5.1, 28.6, RS), (4.7, RB, B), (-4.7, RB, B)], SHADE, normal=(0, 1, 0))

# ---------------------------------------------------------------- the chin
c = front(m, CHIN)
c.rect(-W, 0, W, YB + 0.6, BEIGE, 0)
c.rect(8.1, 1.1, 10.0, 2.9, SHADE)
c.rect(8.8, 1.45, 9.8, 2.75, DARK, 0.04)

# ---------------------------------------------------------------- the back (a = -x)
b = back(m, B)
b.rect(-W, 0, W, RB, BEIGE, 0)
b.rect(-11.1, 26.8, -9.5, 28.5, PLATE)
badge(b, -10.75, 27.05, -9.85, 28.25, 0.04)
b.rect(-9.3, 26.8, -3.8, 28.5, PLATE)
b.rect(-9.0, 27.35, -4.1, 27.95, LABEL, 0.04)
b.rect(-0.95, 9.0, 8.55, 20.2, LABEL)
for x0, x1, y0, y1 in ((1.2, 5.0, 18.6, 19.6), (1.2, 7.9, 14.2, 17.2), (1.2, 7.4, 11.4, 13.2), (1.2, 7.4, 9.6, 10.6)):
    b.rect(x0, y0, x1, y1, PLATE, 0.04)
b.rect(8.95, 8.8, 11.9, 28.7, SHADE)                     # the power column: battery door, switch, inlet
b.rect(9.0, 20.5, 11.85, 28.2, BEIGE, 0.04)
b.rect(9.5, 15.7, 11.1, 19.1, PLATE, 0.04)
b.raise_(rect(9.8, 16.0, 10.8, 18.8), 0.25, LABEL)
b.rect(9.1, 9.9, 11.7, 13.4, DARK, 0.04)
b.rect(-11.8, 8.8, -11.2, 12.8, DARK)
b.rect(-W + 0.35, 1.1, W - 0.35, 4.0, SHADE)             # the connectors' strip
for x0, x1 in ((-9.8, -6.3), (-5.8, -0.7), (0, 3.5), (4.1, 7.6)):
    b.rect(x0, 1.75, x1, 3.2, LABEL, 0.04)
    b.rect(x0 + 0.75, 2.0, x1 - 0.75, 2.95, DARK, 0.06)
b.disc(8.7, 2.5, 0.42, DARK, 0.04, seg=6)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    X, Y = 4.77, 10.86
    print(save_system('macintosh', [24, 14], [((X, Y + 5, F + 17), (-38, 0, 0)), ((X, Y, F + 10.6), (-90, 0, 0)), ((X, Y, F - 1.0), (-90, 0, 0))],
                      steps=[{'time': 0.55, 'media': [0, 1]}, {'time': 0.6, 'media': [1, 2]}]))
