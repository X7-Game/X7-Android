# SPDX-License-Identifier: GPL-3.0-or-later
"""Milton Bradley Microvision (1979), low-poly, standing upright, front to +Z.

9.0 x 24.5 x 3.3 cm. Measured on Commons "Milton-Bradley-Microvision-Handheld-
FL.jpg" and, without its cartridge, "-FL-NoCover.jpg" (one camera, 3 pixels
off in 885), at the scale of the cartridge's contacts.
Signature features:
  * without a game it has no front: the circuit board, the silver foil and the
    small square screen lie open, and the silver key pad below them
  * the dark brown cap with the silver lettering, which takes the cartridge's
    tongue, and the dark foot with the round paddle knob
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402
from x7shapes import back, front, left, loft, right, save_system  # noqa: E402

BODY = (57, 48, 41)
PANEL = (49, 40, 41)
EDGE = (82, 73, 66)
BOARD = (140, 166, 123)
TRACE = (181, 199, 156)
FOIL = (189, 190, 189)
SHINE = (231, 231, 231)
LCD = (206, 199, 189)
FILM = (156, 154, 165)
LETTER = (222, 223, 222)
KNOB = (41, 36, 33)
PAPER = (231, 211, 173)

m = Model('mv', 'console')
C = 1.65                                                 # z of the middle
W, H, Y0, Y1 = 4.48, 24.5, 4.25, 22.38
sec = [(-4.0, 0), (4.0, 0), (W, 0.45), (W, 2.52), (4.08, 3.02), (3.25, 3.3), (-3.25, 3.3), (-4.08, 3.02), (-W, 2.52), (-W, 0.45)]


def ring(y, dx=0.0, dz=0.0):
    return [(x * (1 - dx / W), y, (z - C) * (1 - dz / C)) for x, z in sec]


def band(p, q, col, skip=()):
    for i in range(len(p)):
        j = (i + 1) % len(p)
        if i not in skip:
            mid = [(p[i][k] + p[j][k]) / 2 for k in range(3)]
            m.polygon([p[i], p[j], q[j], q[i]], col, normal=(mid[0], (0.5 if q[0][1] > 12 else -0.5) if p[0][0] != q[0][0] else 0, mid[2] * 2.2))


F = 5                                                    # the edge that is the front
band(ring(0.0, 0.35, 0.3), ring(0.42), BODY)
band(ring(0.42), ring(Y0), BODY)
band(ring(Y1), ring(H - 0.6), BODY)
band(ring(H - 0.6), ring(H, 0.62, 0.35), EDGE)
m.polygon(ring(H, 0.62, 0.35), BODY, normal=(0, 1, 0))
# the middle: only the back half of the shell, up to the rims
R = 1.9 - C
tub = [(W, R), (W, 0.45 - C), (4.0, -C), (-4.0, -C), (-W, 0.45 - C), (-W, R)]
for (xa, za), (xb, zb) in zip(tub, tub[1:]):
    m.polygon([(xa, Y0, za), (xb, Y0, zb), (xb, Y1, zb), (xa, Y1, za)], BODY, normal=(xa + xb, 0, min(0, za + zb)))
X, FL = 3.85, 1.2 - C
for s in (-1, 1):
    m.polygon([(s * X, Y0, R), (s * W, Y0, R), (s * W, Y1, R), (s * X, Y1, R)], EDGE, normal=(0, 0, 1))
    m.polygon([(s * X, Y0, R), (s * X, Y1, R), (s * X, Y1, FL), (s * X, Y0, FL)], PANEL, normal=(-s, 0, 0))
step = [(x, z - C) for x, z in sec if z > 2] + [(-W, R), (-X, R), (-X, FL), (X, FL), (X, R), (W, R)]
m.polygon([(x, Y0, z) for x, z in step], BODY, normal=(0, 1, 0))

# ---------------------------------------------------------------- what the cartridge covers
g = front(m, FL)
g.rect(-X, Y0, X, Y1 + 1.6, BOARD, 0)
for x, y0, y1 in ((-3.45, 17.6, 21.9), (3.3, 17.0, 21.4), (2.75, 12.0, 13.6), (3.3, 12.0, 14.2), (-3.0, 12.0, 12.7)):
    g.rect(x - 0.09, y0, x + 0.09, y1, TRACE)
g.rect(-3.45, 17.42, 3.4, 17.6, TRACE)
k = [(-3.1, 5.2), (3.1, 5.2), (3.1, 11.75), (-3.1, 11.75)]  # the key pad
g.raise_(k, 0.98, PANEL, inset=0.12)
kp = front(m, FL + 0.98)
kp.poly([(-2.75, 6.0), (2.75, 6.0), (2.75, 10.85), (-2.75, 10.85)], FILM, 0.02)
g.raise_([(-2.8, 17.95), (2.8, 17.95), (2.8, 22.2), (-2.8, 22.2)], 0.35, FOIL, inset=0.08)
fo = front(m, FL + 0.35)
fo.poly([(-2.6, 20.6), (-0.4, 19.9), (2.6, 20.9), (2.6, 21.6), (-0.4, 20.5), (-2.6, 21.4)], SHINE, 0.02)
fo.poly([(-2.6, 18.3), (1.1, 18.2), (0.4, 18.9), (-2.6, 19.2)], SHINE, 0.02)
g.raise_([(-2.35, 12.35), (2.35, 12.35), (2.35, 17.15), (-2.35, 17.15)], 0.35, TRACE, inset=0.08)
g.raise_([(-1.98, 12.6), (1.98, 12.6), (1.98, 16.75), (-1.98, 16.75)], 0.55, LCD, inset=0.06)
fl = front(m, FL + 0.55)
fl.rect(-1.7, 12.95, 1.7, 16.45, FOIL)
for s in (-1, 1):
    g.stud(s * 3.42, 15.05, 0.32, 0.6, BODY, seg=6)

# ---------------------------------------------------------------- the foot: the knob; the cap: the lettering
p = front(m, 3.3 - C)
r = 0.6
p.poly([(-3.05 + r, 0.62), (3.05 - r, 0.62), (3.05, 0.62 + r), (3.05, 4.1), (-3.05, 4.1), (-3.05, 0.62 + r)], EDGE, 0.015)
r = 0.52
p.poly([(-2.95 + r, 0.72), (2.95 - r, 0.72), (2.95, 0.72 + r), (2.95, 4.1), (-2.95, 4.1), (-2.95, 0.72 + r)], PANEL, 0.03)
kn = [(1.2 * math.cos(math.tau * (i + 0.5) / 10), 2.15 + 1.2 * math.sin(math.tau * (i + 0.5) / 10)) for i in range(10)]
p.walls(kn, 0, 0.5, KNOB)
kr = [(x * 0.8, 2.15 + (y - 2.15) * 0.8) for x, y in kn]
for i in range(10):
    j = (i + 1) % 10
    m.polygon([p.at(*kn[i], 0.5), p.at(*kn[j], 0.5), p.at(*kr[j], 0.5), p.at(*kr[i], 0.5)], EDGE, normal=(0, 0, 1))
    m.polygon([p.at(*kr[i], 0.5), p.at(*kr[j], 0.5), p.at(*kr[j], 0.3), p.at(*kr[i], 0.3)], KNOB, normal=(-kr[i][0] - kr[j][0], 4.3 - kr[i][1] - kr[j][1], 0))
p.poly(kr, KNOB, 0.3)
q = right(m, W)                                          # the switch on the right side
q.block(C - 2.4, 2.4, C - 1.6, 3.1, 0.12, PANEL)


def strokes(x, w, glyph):
    y0, y1, t = 23.0, 23.66, 0.15
    for g_ in glyph:
        a = {'l': (0, y0, t, y1), 'r': (w - t, y0, w, y1), 'c': ((w - t) / 2, y0, (w + t) / 2, y1), 't': (0, y1 - t, w, y1), 'b': (0, y0, w, y0 + t),
             'm': (0, (y0 + y1 - t) / 2, w, (y0 + y1 + t) / 2), 'u': (0, (y0 + y1) / 2, t, y1), 'd': (w - t, y0, w, (y0 + y1) / 2)}[g_]
        p.rect(x + a[0], a[1], x + a[2], a[3], LETTER, 0.03)


x = -2.9
for w, glyph in ((0.72, 'lcrt'), (0.15, 'l'), (0.44, 'ltb'), (0.36, 'lt'), (0.5, 'lrtb'), (0.48, 'lrb'), (0.15, 'l'), (0.46, 'tmbud'), (0.15, 'l'), (0.5, 'lrtb'), (0.48, 'lrt')):
    strokes(x, w, glyph)
    x += w + 0.135

# ---------------------------------------------------------------- the back
b = back(m, -C)
b.rect(-2.7, 4.2, 2.7, 9.6, EDGE)                        # the battery door
b.rect(-2.58, 4.32, 2.58, 9.48, BODY, 0.03)
b.rect(-2.2, 5.6, 2.2, 7.5, PAPER, 0.045)
b.rect(-0.2, 12.2, 2.0, 13.9, PAPER)
b.disc(2.4, 10.9, 0.75, PANEL, seg=8)
for x, y in ((-2.9, 2.1), (2.9, 2.1), (-2.9, 21.6), (2.9, 21.6)):
    b.stud(x, y, 0.55, 0.16, PANEL, seg=6)

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
    # tongue first under the cap, leaning, then the lower end swings in and clicks
    th = math.radians(-14)

    def at(py, pz, a):
        y, z = 18.1, -0.28
        return ((0, py - (y * math.cos(a) - z * math.sin(a)), pz - (y * math.sin(a) + z * math.cos(a))), (math.degrees(a), 0, 0))
    print(save_system('mv', [30, 14], [((0, 7.5, 17), (-24, 0, 0)), at(20.1, 1.3, th), at(21.98, 0.8, th), at(22.35, 0.74, math.radians(-5.5)), at(22.37, 0.7, 0.0)],
                      steps=[{'time': 0.55, 'media': [0, 1]}, {'time': 0.3, 'media': [1, 2]}, {'time': 0.4, 'media': [2, 4]}]))
