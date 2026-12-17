#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""silhouette - how well a model's outline matches a photo's (an objective
check for the models, beside looking at the renders).

    python3 tools/models/silhouette.py MODEL.obj PHOTO --view front
        --crop x0,y0,x1,y1 [--dark 90 | --light 200] [--out overlay.png]

The photo: a straight view of the real object (front, top or side), the
object darker (--dark L: luminance below L) or lighter (--light L) than its
background; --crop keeps the object's area. Each row of the object's mask
is filled between its first and last pixel (screens and labels inside the
outline do not make holes).

The model: projected orthographically along the view's axis (front: x, y;
top: x, -z; side: z, y), every triangle filled.

Both are scaled to the same width (uniformly: proportions are compared,
not stretched) and centred; the result says the overlap (IoU, 1.0 the same
outline), the height:width of each, and writes an overlay: grey where both
are, red where only the photo is, blue where only the model is.

Needs Pillow.
"""
import argparse
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from x7model import load_model  # noqa: E402

W = 600  # the common width


def photo_mask(path, crop, dark, light):
    im = Image.open(path).convert("L")
    if crop:
        im = im.crop(crop)
    w, h = im.size
    px = im.load()
    m = Image.new("1", (w, h), 0)
    mp = m.load()
    for y in range(h):
        xs = [x for x in range(w)
              if (dark is not None and px[x, y] < dark) or
              (light is not None and px[x, y] > light)]
        if len(xs) >= 3:
            for x in range(xs[0], xs[-1] + 1):
                mp[x, y] = 1
    return m


def model_tris(path, view):
    md = load_model(path)
    v = md["verts"]
    out = []
    for t in md["tris"]:
        pts = []
        for (x, y, z) in (v[t[0]], v[t[1]], v[t[2]]):
            if view == "front":
                pts.append((x, -y))
            elif view == "top":
                pts.append((x, z))
            else:
                pts.append((-z, -y))
        out.append(pts)
    return out


def bbox_mask(m):
    b = m.getbbox()
    return m.crop(b) if b else m


def scale_to(m, w):
    s = w / m.size[0]
    return m.resize((w, max(1, round(m.size[1] * s))), Image.NEAREST)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("obj")
    ap.add_argument("photo")
    ap.add_argument("--view", default="front", choices=["front", "top", "side"])
    ap.add_argument("--crop")
    ap.add_argument("--dark", type=int)
    ap.add_argument("--light", type=int)
    ap.add_argument("--out")
    a = ap.parse_args()
    if a.dark is None and a.light is None:
        a.dark = 90
    crop = tuple(int(v) for v in a.crop.split(",")) if a.crop else None

    pm = scale_to(bbox_mask(photo_mask(a.photo, crop, a.dark, a.light)), W)
    tris = model_tris(a.obj, a.view)
    xs = [p[0] for t in tris for p in t]
    ys = [p[1] for t in tris for p in t]
    x0, y0 = min(xs), min(ys)
    s = (W - 1) / (max(xs) - x0)
    mh = round((max(ys) - y0) * s) + 1
    mm = Image.new("1", (W, mh), 0)
    d = ImageDraw.Draw(mm)
    for t in tris:
        d.polygon([((p[0] - x0) * s, (p[1] - y0) * s) for p in t], fill=1)

    h = max(pm.size[1], mm.size[1])
    both = only_p = only_m = 0
    ov = Image.new("RGB", (W, h), (255, 255, 255))
    op = ov.load()
    po = (h - pm.size[1]) // 2
    mo = (h - mm.size[1]) // 2
    pp, mp = pm.load(), mm.load()
    for y in range(h):
        for x in range(W):
            p = 0 <= y - po < pm.size[1] and pp[x, y - po]
            m = 0 <= y - mo < mm.size[1] and mp[x, y - mo]
            if p and m:
                both += 1
                op[x, y] = (150, 150, 150)
            elif p:
                only_p += 1
                op[x, y] = (220, 40, 40)
            elif m:
                only_m += 1
                op[x, y] = (40, 80, 220)
    iou = both / max(1, both + only_p + only_m)
    # the largest edge error: per column, the top and bottom of each mask,
    # in % of the photo's height (the overlap hides a wrong end shape)
    worst = 0
    for x in range(W):
        cp = [y for y in range(h) if 0 <= y - po < pm.size[1] and pp[x, y - po]]
        cm = [y for y in range(h) if 0 <= y - mo < mm.size[1] and mp[x, y - mo]]
        if cp and cm:
            worst = max(worst, abs(cp[0] - cm[0]), abs(cp[-1] - cm[-1]))
        elif cp or cm:
            worst = max(worst, len(cp or cm))
    edge = 100.0 * worst / max(1, pm.size[1])
    print("%s vs %s (%s): IoU %.3f, largest edge error %.1f%% of the height, "
          "height:width photo %.3f model %.3f, photo only %.1f%%, model only %.1f%%" %
          (os.path.basename(a.obj), os.path.basename(a.photo), a.view, iou, edge,
           pm.size[1] / W, mm.size[1] / W,
           100.0 * only_p / max(1, both + only_p),
           100.0 * only_m / max(1, both + only_m)))
    if a.out:
        ov.save(a.out)


if __name__ == "__main__":
    main()
