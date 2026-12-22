# SPDX-License-Identifier: GPL-3.0-or-later
"""3.5" floppy disk for the Macintosh: the same disk as the Atari ST's and the
Amiga's (see media_atarist.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from media_atarist import m  # noqa: E402

if __name__ == '__main__':
    m.name = 'macintosh'
    print(m.stats())
    print(m.save())
