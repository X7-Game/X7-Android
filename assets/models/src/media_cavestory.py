# SPDX-License-Identifier: GPL-3.0-or-later
"""A CD-ROM for the Windows PC of console_cavestory.py: the 12 cm disc of
media_gamecube.py with a plain silver data side, standing on its edge with
the printed side to +Z. The printed ring is the game's picture.

This writes media/cavestory, easyrpg, solarus, onscripter and puzzlescript.
"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from media_gamecube import disc  # noqa: E402

if __name__ == '__main__':
    for name in ('cavestory', 'easyrpg', 'solarus', 'onscripter', 'puzzlescript'):
        m = disc(name, 6.0, 1.95, 2.1, 5.85, (206, 206, 214))
        print(m.stats())
        print(m.save())
