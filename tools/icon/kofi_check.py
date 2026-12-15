#!/usr/bin/env python3
"""kofi_check.py panel.png out_crop.png  ->  'ok' / 'TOUCHES' : the Ko-fi button (amber ring) has a free border of
0.4 x its diameter: no edges of text, lines or parts there (the ? button beside it does not count)."""
import sys, numpy as np
from PIL import Image, ImageDraw, ImageFilter
im = Image.open(sys.argv[1]).convert("RGB"); a = np.asarray(im).astype(int)
def box(mask):
    ys, xs = np.nonzero(mask)
    if len(xs) < 20: return None
    # the biggest blob near the median (a ring is one blob)
    cx, cy = np.median(xs), np.median(ys)
    k = (abs(xs - cx) < 60) & (abs(ys - cy) < 60)
    return xs[k].min(), ys[k].min(), xs[k].max(), ys[k].max()
r, g, b = a[..., 0], a[..., 1], a[..., 2]
amber = (r > 200) & (g > 140) & (g < 210) & (b < 90)
k = box(amber)
if k is None: print("NOT FOUND"); sys.exit(2)
x0, y0, x1, y1 = k; d = max(x1 - x0, y1 - y0); m = int(round(0.4 * d))
cyan = (r < 90) & (g > 180) & (b > 190)
q = None
cy_m = cyan.copy(); cy_m[:, :] = False
X0, Y0, X1, Y1 = max(0, x0 - m - d * 2), max(0, y0 - m), min(a.shape[1], x1 + m + d * 2), min(a.shape[0], y1 + m)
cy_m[Y0:Y1, X0:X1] = cyan[Y0:Y1, X0:X1]
qb = box(cy_m)
gray = np.asarray(im.convert("L").filter(ImageFilter.FIND_EDGES)).astype(int)
reg = np.zeros(gray.shape, bool); reg[max(0, y0 - m):y1 + m + 1, max(0, x0 - m):x1 + m + 1] = True
reg[y0 - 1:y1 + 2, x0 - 1:x1 + 2] = False
if qb: reg[qb[1] - 2:qb[3] + 3, qb[0] - 2:qb[2] + 3] = False
bad = (gray > 60) & reg
n = int(bad.sum())
print(("ok" if n < 6 else "TOUCHES") + f" (diameter {d}px, border {m}px, edge pixels {n})")
c = im.crop((max(0, x0 - 6 * d), max(0, y0 - 2 * d), min(im.width, x1 + 6 * d), min(im.height, y1 + 2 * d)))
c = c.resize((c.width * 3, c.height * 3), Image.LANCZOS)
ox, oy = max(0, x0 - 6 * d), max(0, y0 - 2 * d)
dr = ImageDraw.Draw(c)
dr.rectangle(((x0 - m - ox) * 3, (y0 - m - oy) * 3, (x1 + m - ox) * 3, (y1 + m - oy) * 3), outline=(255, 0, 255) if n >= 6 else (0, 255, 0), width=2)
c.save(sys.argv[2])
