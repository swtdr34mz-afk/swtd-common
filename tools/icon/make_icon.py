#!/usr/bin/env python3
"""The app icon of a plugin (Mac standalone, Windows exe): the SWTD logo in the plugin's own colour, its name below.
   make_icon.py "<NAME>" <#rrggbb> <out.png>          (1024 x 1024 PNG; CMake: ICON_BIG res/icon.png)
   make_icon.py --colour <panel.png>                 prints the panel's light colour (its brightest strong hue)"""
import sys, colorsys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))

def panel_colour(path):
    im = Image.open(path).convert("RGB")
    im.thumbnail((400, 400))
    best = {}
    for r, g, b in list(im.convert("RGB").getdata()):
        h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
        if s > 0.55 and v > 0.65:                       # what glows: strong and bright
            k = int(h * 36)
            best.setdefault(k, []).append((r, g, b))
    if not best: return "#00f6ff"
    k = max(best, key=lambda k: len(best[k]))
    px = best[k]
    r, g, b = (sum(c[i] for c in px) // len(px) for i in range(3))
    return fit("#%02x%02x%02x" % (r, g, b))

def fit(hexc):
    """bright enough to read on black (no dark blue), never grey"""
    r, g, b = (int(hexc[i:i + 2], 16) / 255 for i in (1, 3, 5))
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    h2, l, s2 = colorsys.rgb_to_hls(r, g, b)
    s = max(s, 0.6); v = max(v, 0.85)
    r, g, b = colorsys.hsv_to_rgb(h, s, v)
    # blues and violets look dark at the same value: lift them
    if 0.58 < h < 0.78:
        r, g, b = (min(1, c + 0.18) for c in (r, g, b))
    return "#%02x%02x%02x" % (int(r * 255), int(g * 255), int(b * 255))

def font(size):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
              "C:/Windows/Fonts/arialbd.ttf"):
        if os.path.exists(p): return ImageFont.truetype(p, size)
    return ImageFont.load_default()

def make(name, hexc, out):
    S = 1024
    col = tuple(int(hexc[i:i + 2], 16) for i in (1, 3, 5))
    bg = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    m = Image.new("L", (S, S), 0)
    ImageDraw.Draw(m).rounded_rectangle((40, 40, S - 40, S - 40), radius=200, fill=255)
    base = Image.new("RGBA", (S, S), (10, 12, 14, 255))
    # the logo: its brightness as the mask of the plugin's colour, a soft glow under it
    logo = Image.open(os.path.join(HERE, "logo.jpg")).convert("L").resize((620, 620), Image.LANCZOS)
    logo = logo.point(lambda v: 0 if v < 40 else min(255, int((v - 40) * 1.4)))
    tint = Image.new("RGBA", logo.size, col + (255,)); tint.putalpha(logo)
    glow = Image.new("RGBA", logo.size, col + (255,)); glow.putalpha(logo.filter(ImageFilter.GaussianBlur(28)).point(lambda v: v // 2))
    x, y = (S - 620) // 2, 60
    base.alpha_composite(glow, (x, y)); base.alpha_composite(tint, (x, y))
    d = ImageDraw.Draw(base)
    size = 150
    while size > 40:
        f = font(size)
        w = d.textlength(name, font=f)
        if w <= S - 170: break
        size -= 4
    w = d.textlength(name, font=f)
    ty = 760 - size // 2
    d.text(((S - w) / 2, ty), name, font=f, fill=col + (255,))
    d.rounded_rectangle((40, 40, S - 40, S - 40), radius=200, outline=col + (140,), width=6)
    bg.paste(base, (0, 0), m)
    bg.save(out)

if __name__ == "__main__":
    if sys.argv[1] == "--colour": print(panel_colour(sys.argv[2]))
    else: make(sys.argv[1], fit(sys.argv[2]), sys.argv[3])
