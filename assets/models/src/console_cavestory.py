# SPDX-License-Identifier: GPL-3.0-or-later
"""A Windows PC of about 1999, low-poly, for five game engines: a mid tower
(20 x 43 x 44 cm), a 17" monitor beside it, keyboard and mouse.

Cave Story, EasyRPG, Solarus, ONScripter and PuzzleScript are programs, not
machines. Their games are at home on a Windows PC like this one, so this is
what they run on here; no one maker's case is copied. What makes it the PC
of those years, and not the 486 of console_doom.py:
  * the taller beige tower with the CD-ROM drive on top and its tray, the
    floppy drive under two covered bays, the lower half of the front
    standing out with a big round power button in it
  * the 17" monitor, and a mouse beside the keyboard
  * on the screen, what each engine plays, as a plain picture of its kind:
      cavestory     a cave seen from the side: ledges, a hanging rock, a
                    small figure, a life bar
      easyrpg       a village from above, with a message window under it
      solarus       a dungeon room from above: pillars, a chest, doorways,
                    a figure with a sword
      onscripter    a visual novel: a figure before an evening town, the
                    text window under it
      puzzlescript  a small board of walls, crates and the places they
                    belong

The tray comes out, the disc is laid on it label up, and the tray takes it
in.

This writes the five consoles/ and their systems/.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from x7model import Model, glow  # noqa: E402
from x7shapes import back, front, level, loft, ngon, rect, save_system  # noqa: E402
from console_doom import CASE, DARK, KEY, LED, SHADE, keyboard, monitor  # noqa: E402

WHITE = glow((239, 239, 231))
GOLD = glow((255, 215, 66))
RED = glow((231, 56, 49))
BLUE = glow((66, 105, 189))


def cavestory(s):
    night, rock, top = glow((16, 20, 49)), glow((90, 77, 82)), glow((148, 130, 123))
    s.rect(0, 0, 1, 1, night)
    for u0, v0, u1, v1 in ((0, 0, 0.38, 0.34), (0.38, 0, 1, 0.2), (0.52, 0.5, 0.82, 0.57), (0.86, 0.2, 1, 0.74)):
        s.rect(u0, v0, u1, v1, rock, 1)
        s.rect(u0, v1 - 0.035, u1, v1, top, 2)
    s.poly([(0.14, 1), (0.3, 1), (0.22, 0.76)], rock, 1)   # a hanging rock
    s.poly([(0.56, 1), (0.66, 1), (0.61, 0.86)], rock, 1)
    s.rect(0.2, 0.34, 0.26, 0.43, BLUE, 3)                 # the figure
    s.rect(0.195, 0.43, 0.265, 0.51, WHITE, 3)
    s.poly([(0.66, 0.6), (0.69, 0.65), (0.66, 0.7), (0.63, 0.65)], GOLD, 3)
    s.rect(0.04, 0.9, 0.24, 0.94, RED, 3)                  # the life bar
    s.rect(0.24, 0.9, 0.32, 0.94, top, 3)


def easyrpg(s):
    grass, path, tree, wall, box = glow((82, 158, 74)), glow((222, 190, 123)), glow((33, 105, 49)), glow((239, 223, 189)), glow((33, 48, 148))
    s.rect(0, 0, 1, 1, grass)
    s.rect(0.45, 0.3, 0.55, 1, path, 1)
    s.rect(0.08, 0.5, 0.92, 0.6, path, 1)
    s.rect(0.12, 0.66, 0.34, 0.8, wall, 1)                 # a house
    s.poly([(0.09, 0.8), (0.37, 0.8), (0.23, 0.95)], RED, 1)
    s.rect(0.2, 0.66, 0.26, 0.74, tree, 2)
    for u, v in ((0.7, 0.78), (0.84, 0.72), (0.77, 0.9), (0.14, 0.4)):
        s.disc(u, v, 0.055, tree, 1, seg=6)
    s.rect(0.47, 0.52, 0.53, 0.59, RED, 2)                 # the hero
    s.rect(0.475, 0.59, 0.525, 0.655, wall, 2)
    s.rect(0.04, 0.04, 0.96, 0.3, WHITE, 2)                # the message window
    s.rect(0.055, 0.058, 0.945, 0.282, box, 3)
    for v, u in ((0.21, 0.72), (0.15, 0.84), (0.09, 0.5)):
        s.rect(0.1, v, u, v + 0.028, WHITE, 4)


def solarus(s):
    wall, floor, block, door = glow((74, 81, 115)), glow((206, 178, 123)), glow((140, 105, 66)), glow((16, 16, 33))
    s.rect(0, 0, 1, 1, wall)
    s.rect(0.1, 0.12, 0.9, 0.86, floor, 1)
    s.rect(0.44, 0.86, 0.56, 1, door, 1)
    s.rect(0.9, 0.42, 1, 0.56, door, 1)
    for u in (0.2, 0.72):
        for v in (0.2, 0.64):
            s.rect(u, v, u + 0.08, v + 0.12, block, 2)     # four pillars
    s.rect(0.455, 0.66, 0.545, 0.76, block, 2)             # the chest
    s.rect(0.455, 0.7, 0.545, 0.72, GOLD, 3)
    s.rect(0.47, 0.34, 0.53, 0.43, BLUE, 2)                # the figure, a sword in its hand
    s.rect(0.475, 0.43, 0.525, 0.5, WHITE, 2)
    s.rect(0.53, 0.38, 0.62, 0.4, WHITE, 2)
    for i in range(3):
        s.rect(0.03 + i * 0.05, 0.9, 0.065 + i * 0.05, 0.95, RED, 2)


def onscripter(s):
    sky, town, hair, skin, box = glow((247, 170, 132)), glow((99, 77, 123)), glow((66, 44, 74)), glow((247, 215, 189)), glow((24, 28, 66))
    s.rect(0, 0, 1, 1, sky)
    s.disc(0.8, 0.8, 0.07, GOLD, 1, seg=8)
    for u0, u1, v in ((0, 0.2, 0.62), (0.2, 0.34, 0.5), (0.66, 0.82, 0.48), (0.82, 1, 0.58)):
        s.rect(u0, 0.3, u1, v, town, 1)
    s.poly([(0.34, 0.3), (0.66, 0.3), (0.61, 0.5), (0.39, 0.5)], BLUE, 2)      # the figure
    s.rect(0.44, 0.5, 0.56, 0.7, skin, 2)
    s.rect(0.42, 0.66, 0.58, 0.78, hair, 3)
    s.rect(0.42, 0.48, 0.455, 0.67, hair, 3)
    s.rect(0.545, 0.48, 0.58, 0.67, hair, 3)
    s.rect(0.04, 0.03, 0.96, 0.3, box, 3)                  # the text window
    for v, u in ((0.21, 0.78), (0.15, 0.88), (0.09, 0.52)):
        s.rect(0.09, v, u, v + 0.028, WHITE, 4)
    s.poly([(0.89, 0.1), (0.93, 0.1), (0.91, 0.06)], GOLD, 4)


def puzzlescript(s):
    night, floor, wall, crate = glow((16, 16, 24)), glow((66, 81, 99)), glow((148, 109, 66)), glow((247, 154, 49))
    c, r, u0, v0 = 0.1, 0.4 / 3, 0.1, 0.1                   # a board of 8 x 6 squares
    cell = lambda i, j, d=0.0: (u0 + i * c + d * c, v0 + j * r + d * r, u0 + (i + 1) * c - d * c, v0 + (j + 1) * r - d * r)   # noqa: E731
    s.rect(0, 0, 1, 1, night)
    s.rect(u0, v0, u0 + 8 * c, v0 + 6 * r, wall, 1)
    s.rect(u0 + c, v0 + r, u0 + 7 * c, v0 + 5 * r, floor, 2)
    s.rect(u0 + 4 * c, v0 + 3 * r, u0 + 6 * c, v0 + 4 * r, wall, 3)
    for i, j in ((3, 4), (2, 1)):
        s.rect(*cell(i, j, 0.3), LED, 3)                   # where the crates belong
    for i, j in ((2, 3), (5, 2)):
        s.rect(*cell(i, j, 0.12), crate, 3)
    a = cell(3, 2, 0.2)
    s.rect(a[0], a[1], a[2], (a[1] + a[3]) / 2, BLUE, 3)   # the player
    s.rect(a[0], (a[1] + a[3]) / 2, a[2], a[3], WHITE, 3)


def build(name, paint):
    m = Model(name, 'console')
    TC, ZF, ZB, TH, CY = 21.0, 11.0, -33.0, 43.0, 39.2     # the tower's middle, front, back, height; the tray's height
    TW, TT = 6.55, 0.85                                    # the tray's opening: half width, half height
    f = front(m, ZF)
    o = [(TC - 9.6, 0.5), (TC + 9.6, 0.5), (TC + 9.6, TH - 0.4), (TC - 9.6, TH - 0.4)]
    hole = (TC - TW, CY - TT, TC + TW, CY + TT)
    f.sheet(o, [hole], CASE)
    f.well(*hole, depth=15.0, color=DARK)
    loft(m, [(x, y, ZF) for x, y in o], [(TC - 10, 0, ZF - 0.8), (TC + 10, 0, ZF - 0.8), (TC + 10, TH, ZF - 0.8), (TC - 10, TH, ZF - 0.8)], CASE, skip=(0,))
    m.box(TC - 10, 0, ZB, TC + 10, TH, ZF - 0.8, CASE, faces={'bottom': None, 'front': None})
    for a0, b0, a1, b1 in ((TC - 7.4, 36.75, TC + 7.4, 36.87), (TC - 7.4, 40.9, TC + 7.4, 41.02), (TC - 7.4, 36.75, TC - 7.28, 41.02),
                           (TC + 7.28, 36.75, TC + 7.4, 41.02)):
        f.rect(a0, b0, a1, b1, SHADE)                      # the CD-ROM drive
    f.block(TC + 4.4, 37.2, TC + 6.0, 37.8, 0.12, SHADE)
    f.rect(TC - 0.3, 37.35, TC + 0.4, 37.65, LED)
    f.disc(TC - 5.9, 37.5, 0.3, DARK, seg=6)
    with m.part('tray'):
        f.block(TC - TW + 0.08, CY - TT + 0.08, TC + TW - 0.08, CY + TT - 0.08, 0.25, CASE, inset=0.08)
        ty = CY - 0.35
        t = level(m, ty)
        r = ngon(TC, -(ZF - 7.0), 6.33, 12)
        t.sheet(rect(TC - 6.35, -ZF, TC + 6.35, -(ZF - 14.0)), [r], SHADE)
        t.poly(r, CASE, -0.12)
        t.disc(TC, -(ZF - 7.0), 1.6, DARK, -0.1, seg=8)
        for sg in (-1, 1):
            x = TC + sg * 6.35
            m.polygon([(x, ty - 0.35, ZF), (x, ty - 0.35, ZF - 14.0), (x, ty, ZF - 14.0), (x, ty, ZF)], SHADE, normal=(sg, 0, 0))
    f.rect(TC - 7.6, 27.7, TC + 7.6, 36.5, SHADE)          # two covered bays
    f.rect(TC - 7.45, 32.2, TC + 7.45, 36.35, CASE, 0.03)
    f.rect(TC - 7.45, 27.85, TC + 7.45, 32.05, CASE, 0.03)
    f.rect(TC - 5.3, 24.3, TC + 5.3, 27.1, SHADE)          # the floppy drive
    f.rect(TC - 5.15, 24.45, TC + 5.15, 26.95, CASE, 0.03)
    f.rect(TC - 4.6, 25.9, TC + 4.6, 26.25, DARK, 0.04)
    f.block(TC + 2.9, 24.75, TC + 4.4, 25.35, 0.12, KEY, base=0.03)
    f.block(TC - 9.0, 1.2, TC + 9.0, 22.6, 1.3, CASE, inset=0.9)     # the lower half stands out
    p = front(m, ZF + 1.3)
    p.disc(TC, 18.2, 2.0, SHADE, seg=8)
    p.stud(TC, 18.2, 1.5, 0.25, KEY, seg=8, inset=0.15, base=0.02)
    p.rect(TC - 5.2, 18.0, TC - 4.5, 18.4, LED)
    p.rect(TC + 4.5, 18.0, TC + 5.2, 18.4, DARK)
    for y in (4.0, 5.6, 7.2):
        p.rect(TC - 5.5, y, TC + 5.5, y + 0.5, DARK)
    b = back(m, ZB)                                        # the back: fan, power socket, card slots
    b.disc(-(TC - 4.0), 36.0, 3.8, DARK, seg=10)
    b.rect(-(TC + 8.0), 34.0, -(TC + 4.5), 37.0, DARK)
    for i in range(4):
        x = TC - 7.0 + i * 2.3
        b.rect(-(x + 0.8), 4.0, -x, 15.0, SHADE)
    cx = -12.0
    monitor(m, cx, 20.5, 4.5, 39.0, 9.0, (cx - 16.2, 10.4, cx + 16.2, 34.8), paint, deep=40.0)
    keyboard(m, -9.0, 14.0)
    ms = level(m, 0.0)                                     # the mouse
    q = ngon(18.5, -23.0, 3.3, 6, ry=5.0)
    ms.raise_(q, 1.4, CASE, top=False)
    ms.raise_(q, 1.4, CASE, base=1.4, inset=1.1)
    level(m, 2.8).rect(18.4, -20.4, 18.6, -18.9, DARK)
    print(m.stats())
    print(m.save())
    out, zc, rot = 13.6, ZF - 7.0, (-90, 0, 0)
    print(save_system(name, [22, 20], [((TC, ty + 13.0, zc + out + 6.0), rot), ((TC, ty - 0.03, zc + out + 6.0), rot), ((TC, ty - 0.03, zc + 6.0), rot)],
                      parts={'tray': {'slide': [0, 0, out]}},
                      steps=[{'time': 0.5, 'open': ['tray']}, {'time': 0.6, 'media': [0, 1]}, {'time': 0.5, 'close': ['tray'], 'media': [1, 2]}]))


if __name__ == '__main__':
    for name, paint in (('cavestory', cavestory), ('easyrpg', easyrpg), ('solarus', solarus), ('onscripter', onscripter),
                        ('puzzlescript', puzzlescript)):
        build(name, paint)
