# SPDX-License-Identifier: GPL-3.0-or-later
"""microSD card for the Uzebox: the same card as the ports folder's (see
media_ports.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from media_ports import m  # noqa: E402

if __name__ == '__main__':
    m.name = 'uzebox'
    print(m.stats())
    print(m.save())
