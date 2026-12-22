# SPDX-License-Identifier: GPL-3.0-or-later
"""Compact cassette for the Enterprise: the same cassette as the ZX
Spectrum's (see media_zxspectrum.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from media_zxspectrum import m  # noqa: E402

if __name__ == '__main__':
    m.name = 'enterprise'
    print(m.stats())
    print(m.save())
