# SPDX-License-Identifier: GPL-3.0-or-later
"""5.25" floppy disk for the BBC Micro: the same disk as the PC's and the
PC-88's (see media_dos.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from media_dos import m  # noqa: E402

if __name__ == '__main__':
    m.name = 'bbcmicro'
    print(m.stats())
    print(m.save())
