# SPDX-License-Identifier: GPL-3.0-or-later
"""A 486 PC of about 1993, for Doom and Wolfenstein 3D, low-poly: a mini
tower (18 x 35 x 40 cm), a 14" monitor beside it and the keyboard in front.

Both are game engines, not machines. They ran on PCs like this one, so this
is what they run on here; no one maker's case is copied. What makes it the
PC of those years, and not the `dos` system's IBM PC or ScummVM's
multimedia PC:
  * the beige mini tower: two covered 5.25" bays, the 3.5" floppy drive,
    the panel with the two red speed digits, the turbo and reset buttons,
    the lamps and the key lock, the big power button, the vent slats
  * the 14" monitor on its swivel foot
  * on the screen a view through the player's eyes with a status bar under
    it: `doom` shows stairs, a slanted wall and a lit doorway, `wolf` a maze
    of square walls on one level, which is what tells the two engines apart

The disk goes into the floppy drive label up, the shutter first; then the
eject button comes out and the drive's lamp lights.

This writes consoles/doom and consoles/wolf and their systems/. The
monitor, the keyboard and the screen painter are also used by
console_cavestory.py.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model, glow  # noqa: E402
from x7shapes import back, body, desk_keys, front, loft, ngon, rect, save_system, slope  # noqa: E402

CASE = (222, 215, 198)        # beige
SHADE = (181, 174, 156)       # seams, the monitor's back, grey keys
DARK = (57, 56, 57)           # slots
KEY = (239, 235, 222)
LED = glow((82, 231, 99))
RED = glow((255, 65, 49))


class Screen:
    """Draws on a monitor's glass in parts of its width and height (0..1,
    from the lower left); a higher layer lies over a lower one."""

    def __init__(self, plane, x0, y0, x1, y1):
        self.p, self.x, self.y, self.w, self.h = plane, x0, y0, x1 - x0, y1 - y0

    def rect(self, u0, v0, u1, v1, color, layer=0):
        self.poly(rect(u0, v0, u1, v1), color, layer)

    def poly(self, pts, color, layer=0):
        self.p.poly([(self.x + u * self.w, self.y + v * self.h) for u, v in pts], color, layer * 0.012)

    def disc(self, u, v, r, color, layer=0, seg=8):
        """round on the glass; r in parts of the width"""
        self.poly(ngon(u, v, r, seg, ry=r * self.w / self.h), color, layer)


def frame(cx, x, y0, y1, z, r=1.0):
    return [(cx - x + r, y0, z), (cx + x - r, y0, z), (cx + x, y0 + r, z), (cx + x, y1 - r, z), (cx + x - r, y1, z), (cx - x + r, y1, z),
            (cx - x, y1 - r, z), (cx - x, y0 + r, z)]


def monitor(m, cx, hx, y0, y1, zf, sc, paint, deep=33.0):
    """A CRT monitor on its swivel foot, the frame's middle at cx; sc is the
    opening for the glass (x0, y0, x1, y1), paint(Screen) draws the picture."""
    m.box(cx - 8.0, 0, zf - 20.0, cx + 8.0, 1.2, zf - 2.0, SHADE, faces={'bottom': None})
    m.box(cx - 5.0, 1.2, zf - 16.0, cx + 5.0, y0 + 0.4, zf - 6.0, SHADE, faces={'bottom': None, 'top': None})
    g = front(m, zf)
    a, b, c = frame(cx, hx - 0.6, y0 + 0.6, y1 - 0.6, zf), frame(cx, hx, y0, y1, zf - 0.9), frame(cx, hx, y0, y1, zf - 9.0)
    e = frame(cx, hx - 5.0, y0 + 2.5, y1 - 6.0, zf - deep)
    g.sheet([p[:2] for p in a], [sc], CASE)
    loft(m, a, b, CASE)
    loft(m, b, c, CASE, skip=(0,))
    loft(m, c, e, SHADE, skip=(0,))
    m.polygon(e, SHADE, normal=(0, 0, -1))
    inn, out = rect(sc[0] + 0.7, sc[1] + 0.7, sc[2] - 0.7, sc[3] - 0.7), rect(*sc)
    for i in range(4):
        j = (i + 1) % 4
        m.polygon([(*out[i], zf), (*out[j], zf), (*inn[j], zf - 0.9), (*inn[i], zf - 0.9)], DARK,
                  normal=((0, 1, 1), (-1, 0, 1), (0, -1, 1), (1, 0, 1))[i])
    paint(Screen(front(m, zf - 0.9), inn[0][0], inn[0][1], inn[2][0], inn[2][1]))
    g.stud(cx + hx - 3.6, y0 + 2.6, 0.8, 0.2, KEY, seg=6, inset=0.1)
    g.rect(cx + hx - 6.9, y0 + 2.4, cx + hx - 6.2, y0 + 2.8, LED)


def keyboard(m, dx, k0):
    """The 101 key keyboard, 44.6 x 17 cm: its left end at dx - 23, its back
    edge at z = k0."""
    k1 = k0 + 17.0
    body(m, [(k1, 0), (k1, 1.0), (k1 - 0.4, 1.4), (k0 + 0.5, 3.1), (k0, 2.7), (k0, 0)], dx - 23.0, dx + 21.6, CASE, faces={5: None})
    k = slope(m, 1.4, k1 - 0.4, 3.1, k0 + 0.5)
    u, w, a = 1.9, (1.9, 0), dx - 21.6
    r = (13.6, 11.0, 9.1, 7.2, 5.3, 3.4)                   # (keys nearly two units wide: enough at this size)
    desk_keys(k, [(r[0], a, [(1.5, 1), (4.5, 0), (4.5, 0), (4.5, 0)]), (r[1], a, [w] * 6 + [(3.6, 1)]), (r[2], a, [(1.5, 1)] + [w] * 6 + [(2.1, 1)]),
                  (r[3], a, [(1.75, 1)] + [w] * 5 + [(3.75, 1)]), (r[4], a, [(2.25, 1)] + [w] * 5 + [(3.25, 1)]),
                  (r[5], a, [(1.5, 1), (1.5, 1), (7.5, 0), (1.5, 1), (3, 1)])], u, KEY, SHADE, DARK)
    for a0, a1, b0, b1, nx, ny, c in ((7.6, 13.2, r[2] - 0.87, r[1] + 0.87, 3, 2, SHADE), (7.6, 13.2, r[5] - 0.87, r[5] + 0.87, 3, 1, SHADE),
                                      (9.5, 11.3, r[4] - 0.87, r[4] + 0.87, 1, 1, SHADE), (14.0, 20.8, r[5] - 0.87, r[1] + 0.87, 4, 5, KEY)):
        a0, a1 = a0 + dx, a1 + dx
        k.rect(a0 - 0.12, b0 - 0.13, a1 + 0.12, b1 + 0.13, DARK)
        k.block(a0, b0, a1, b1, 0.7, c, inset=0.2, skip=(2,))
        for i in range(1, nx):
            x = a0 + i * (a1 - a0) / nx
            k.rect(x - 0.11, b0 + 0.2, x + 0.11, b1 - 0.2, DARK, 0.72)
        for i in range(1, ny):
            y = b0 + i * (b1 - b0) / ny
            k.rect(a0 + 0.2, y - 0.11, a1 - 0.2, y + 0.11, DARK, 0.72)


def view(s, bar, box, left, right, gun):
    """What both pictures share: the status bar with its three fields, and
    the weapon in the player's hand."""
    s.rect(0, 0, 1, 0.16, bar, 1)
    s.rect(0.04, 0.04, 0.2, 0.12, left, 2)
    s.rect(0.44, 0.02, 0.56, 0.14, box, 2)
    s.rect(0.8, 0.04, 0.96, 0.12, right, 2)
    s.poly([(0.46, 0.16), (0.54, 0.16), (0.525, 0.35), (0.475, 0.35)], gun, 3)


def doom(s):
    ceil, floor, step, wall, deep, lit, bar = (glow(c) for c in ((41, 36, 33), (82, 73, 57), (123, 109, 82), (140, 85, 49), (90, 56, 33),
                                                                 (255, 186, 66), (99, 97, 99)))
    s.rect(0, 0.56, 1, 1, ceil)
    s.rect(0, 0.16, 1, 0.56, floor)
    s.poly([(0, 0.16), (0.3, 0.44), (0.3, 0.76), (0, 1)], wall, 1)
    s.poly([(1, 0.16), (0.8, 0.36), (0.8, 0.84), (1, 1)], deep, 1)
    s.poly([(0.8, 0.36), (0.64, 0.46), (0.64, 0.74), (0.8, 0.84)], wall, 1)      # the slanted wall
    s.rect(0.3, 0.46, 0.64, 0.74, deep, 1)
    s.rect(0.42, 0.46, 0.53, 0.66, lit, 2)                                       # the lit doorway
    s.poly([(0.129, 0.28), (0.88, 0.28), (0.85, 0.31), (0.161, 0.31)], step, 1)   # two steps up
    s.poly([(0.225, 0.37), (0.784, 0.37), (0.744, 0.395), (0.252, 0.395)], step, 1)
    view(s, bar, ceil, RED, lit, ceil)


def wolf(s):
    ceil, floor, wall, deep, bar, gold = (glow(c) for c in ((57, 56, 57), (115, 113, 115), (66, 105, 189), (41, 65, 132), (33, 48, 148),
                                                            (255, 215, 66)))
    s.rect(0, 0.58, 1, 1, ceil)
    s.rect(0, 0.16, 1, 0.58, floor)
    s.poly([(0, 0.16), (0.36, 0.44), (0.36, 0.72), (0, 1)], wall, 1)
    s.rect(0.36, 0.44, 0.82, 0.72, deep, 1)                                      # the wall ahead, and the one across the side passage
    s.poly([(1, 0.16), (0.82, 0.3), (0.82, 0.86), (1, 1)], wall, 1)
    s.rect(0.45, 0.44, 0.56, 0.66, ceil, 2)                                      # a doorway
    s.rect(0.6, 0.3, 0.66, 0.36, gold, 2)                                        # something to pick up
    view(s, bar, floor, wall, gold, ceil)


def build(name, paint):
    m = Model(name, 'console')
    TC, ZF, ZB, TH, SY = 18.0, 10.2, -30.0, 35.0, 23.1     # the tower's middle, front, back, height; the slot's height
    f = front(m, ZF)
    o = [(TC - 8.6, 0.5), (TC + 8.6, 0.5), (TC + 8.6, TH - 0.4), (TC - 8.6, TH - 0.4)]
    hole = (TC - 4.65, SY - 0.28, TC + 4.65, SY + 0.28)
    knob = (TC + 2.9, 21.85, TC + 4.5, 22.5)               # the eject button, in an opening of its own
    f.sheet(o, [hole, (knob[0] - 0.04, knob[1] - 0.04, knob[2] + 0.04, knob[3] + 0.04)], CASE)
    f.well(*hole, depth=10.6, color=DARK)
    loft(m, [(x, y, ZF) for x, y in o], [(TC - 9, 0, ZF - 0.8), (TC + 9, 0, ZF - 0.8), (TC + 9, TH, ZF - 0.8), (TC - 9, TH, ZF - 0.8)], CASE, skip=(0,))
    m.box(TC - 9, 0, ZB, TC + 9, TH, ZF - 0.8, CASE, faces={'bottom': None, 'front': None})
    f.rect(TC - 7.6, 24.95, TC + 7.6, 34.0, SHADE)         # two covered 5.25" bays
    f.rect(TC - 7.45, 29.6, TC + 7.45, 33.85, CASE, 0.03)
    f.rect(TC - 7.45, 25.1, TC + 7.45, 29.45, CASE, 0.03)
    for a0, b0, a1, b1 in ((TC - 5.3, 21.5, TC + 5.3, 21.62), (TC - 5.3, 24.5, TC + 5.3, 24.62), (TC - 5.3, 21.5, TC - 5.18, 24.62),
                           (TC + 5.18, 21.5, TC + 5.3, 24.62)):
        f.rect(a0, b0, a1, b1, SHADE)                      # the floppy drive
    f.rect(TC - 4.4, 21.95, TC - 3.7, 22.3, DARK)
    with m.part('light'):
        f.rect(TC - 4.4, 21.95, TC - 3.7, 22.3, LED, -0.1)
    with m.part('eject'):
        f.block(*knob, 0.1, KEY, base=-0.4)
    f.rect(TC - 5.3, 18.5, TC + 5.3, 21.1, SHADE)          # a covered 3.5" bay
    f.rect(TC - 5.15, 18.65, TC + 5.15, 20.95, CASE, 0.03)
    f.rect(TC - 7.2, 12.6, TC + 7.2, 16.6, SHADE)          # the panel: speed digits, buttons, lamps, key lock
    f.rect(TC - 6.6, 13.3, TC - 2.4, 15.9, DARK, 0.03)
    for d in (TC - 6.0, TC - 4.2):
        for y in (13.7, 14.5, 15.3):
            f.rect(d, y, d + 1.2, y + 0.2, RED, 0.05)
        f.rect(d + 1.0, 13.7, d + 1.2, 15.5, RED, 0.05)
    f.block(TC - 1.6, 13.4, TC - 0.4, 14.2, 0.15, KEY, base=0.03)
    f.block(TC + 0.1, 13.4, TC + 1.3, 14.2, 0.15, KEY, base=0.03)
    f.rect(TC - 1.5, 15.2, TC - 0.9, 15.6, LED, 0.03)
    f.rect(TC - 0.3, 15.2, TC + 0.3, 15.6, LED, 0.03)
    f.rect(TC + 0.9, 15.2, TC + 1.5, 15.6, RED, 0.03)
    f.disc(TC + 4.9, 14.6, 1.05, CASE, 0.03, seg=8)
    f.disc(TC + 4.9, 14.6, 0.55, DARK, 0.05, seg=6)
    f.rect(TC + 3.0, 8.0, TC + 6.6, 10.6, SHADE)           # the power button, the vents
    f.block(TC + 3.3, 8.3, TC + 6.3, 10.3, 0.35, KEY, inset=0.1)
    for y in (2.4, 3.6, 4.8):
        f.rect(TC - 6.5, y, TC + 6.5, y + 0.4, DARK)
    b = back(m, ZB)                                        # the back: fan, power socket, card slots
    b.disc(-(TC - 3.5), 28.5, 3.6, DARK, seg=10)
    b.rect(-(TC + 7.5), 26.5, -(TC + 4.0), 29.5, DARK)
    for i in range(4):
        x = TC - 6.5 + i * 2.2
        b.rect(-(x + 0.8), 3.0, -x, 14.0, SHADE)
    cx = -10.0
    monitor(m, cx, 17.5, 4.0, 32.0, 8.0, (cx - 13.2, 9.4, cx + 13.2, 29.2), paint)
    keyboard(m, -4.5, 13.0)
    print(m.stats())
    print(m.save())
    rot = (-90, 0, 0)
    print(save_system(name, [22, 20], [((TC, SY, ZF + 24.0), rot), ((TC, SY, ZF - 0.5), rot)],
                      parts={'eject': {'slide': [0, 0, 0.35]}, 'light': {'slide': [0, 0, 0.14]}},
                      steps=[{'time': 0.9, 'media': [0, 1]}, {'time': 0.2, 'open': ['eject', 'light']}]))


if __name__ == '__main__':
    build('doom', doom)
    build('wolf', wolf)
