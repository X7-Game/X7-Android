# SPDX-License-Identifier: GPL-3.0-or-later
"""Atari Jaguar game cartridge (the standard black shell, 1993-), low-poly.

Real size 10.8 x 8.84 x 1.95 cm (W x H with the handle x thickness at most;
measured outside size from AtariAge forum thread 347627, as no spec sheet
gives it). The model is 10.8 x 8.8 x 1.85.

References: Wikimedia Commons Atari-Jaguar-CD-Memory-Track-Cart.jpg (the
same shell in grey; copy in out/reference/jaguar/cart.jpg), and the
cartridge seated in the console in Atari-Jaguar-Console-Set.jpg.

Standing upright: label facing +Z, connector edge at y = 0.

What makes it read as a Jaguar cartridge, ranked:
  1. the silhouette: a flat black slab 10.8 wide and 7.5 tall, with the
     HANDLE along its top: a round bar 1.45 cm thick across nearly the whole
     width (10.5), its ends rounded, set towards the back so a strip of the
     slab's top shows in front of it (top at 8.8)
  2. the wide LABEL on the front: the picture area, 10.0 x 5.4 cm (aspect
     1.85), its top 0.5 under the slab's top, lifted off the face
  3. the ribbed grip band under the label: dark grooves across, the part
     that goes into the console
  4. the back: plain, a shallow recess, slightly lighter than the grooves

Insertion (the console's pocket at the back, straight down, label to +Z):
the lower part goes in; the label's top and the handle stand above the
shell, as on the real console (assets/models/systems/jaguar.json).
"""
import math
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'models'))
from x7model import Model  # noqa: E402

SHELL = (52, 52, 56)          # the black plastic
HANDLE = (62, 62, 66)         # the handle (it catches the light)
RIB = (30, 30, 33)            # the grip band's grooves
BACKREC = (42, 42, 46)        # the back's recess
DARK = (18, 18, 20)           # the connector edge
LABEL = (150, 40, 40)         # picture fallback: a red label

W2 = 5.4                      # half width (10.8)
H = 7.5                       # the slab
ZF, ZB = 0.85, -0.85          # 1.7 thick
HR = 0.725                    # handle radius (1.45 thick)
HY, HZ = H + 0.6, -0.25       # handle axis: top at 8.825
HL = 5.25                     # handle half length

m = Model('jaguar', 'media', shell=[SHELL, HANDLE])

# ---- the slab
m.box(-W2, 0.0, ZB, W2, H, ZF, SHELL)

# ---- the handle: a 10-sided bar along x with bevelled ends
N = 10
ring = [(HZ + HR * math.cos(2 * math.pi * k / N), HY + HR * math.sin(2 * math.pi * k / N)) for k in range(N)]
# the part of the bar inside the slab is never seen: keep the bar whole, its
# lower faces sink into the slab's top
m.extrude_yz(ring, -HL + 0.35, HL - 0.35, HANDLE, right=False, left=False)
for sx in (-1, 1):            # the ends: a short taper to a smaller ring
    x0, x1 = sx * (HL - 0.35), sx * HL
    small = [(HZ + 0.6 * HR * math.cos(2 * math.pi * k / N), HY + 0.6 * HR * math.sin(2 * math.pi * k / N))
             for k in range(N)]
    for k in range(N):
        (za, ya), (zb, yb) = ring[k], ring[(k + 1) % N]
        (sa, ta), (sb, tb) = small[k], small[(k + 1) % N]
        q = [(x0, ya, za), (x0, yb, zb), (x1, tb, sb), (x1, ta, sa)]
        m.polygon(q if sx > 0 else q[::-1], HANDLE)
    m.polygon([(x1, t, s) for s, t in (small if sx < 0 else small[::-1])], HANDLE, normal=(sx, 0, 0))

# ---- the label: the game's picture
m.image_xy(-5.0, 1.6, 5.0, 7.0, ZF, fallback=LABEL, lift=0.03)

# ---- the grip band under the label: grooves across the front
for k in range(4):
    y = 0.45 + 0.3 * k
    m.decal_xy([(-5.2, y), (5.2, y), (5.2, y + 0.12), (-5.2, y + 0.12)], ZF, RIB)
m.decal_xy([(-5.2, 0.0), (5.2, 0.0), (5.2, 0.2), (-5.2, 0.2)], ZF, DARK)

# ---- the back's recess
m.polygon([(-4.6, 1.4, ZB - 0.02), (4.6, 1.4, ZB - 0.02), (4.6, 6.6, ZB - 0.02), (-4.6, 6.6, ZB - 0.02)], BACKREC,
          normal=(0, 0, -1))

if __name__ == '__main__':
    print(m.stats())
    print(m.save())
