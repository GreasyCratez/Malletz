"""Malletz artwork that is not part of the rendered panel, drawn from code (Pillow + NumPy): the head of the mallet that
marks where the finger last struck, and the Sounds mode tile's background, cut from our own render of the bars.
The panel itself is tools/panel_paint.py + tools/render_plates.py.
"""
import math
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import panel
import panel_geom as G

HERE = Path(__file__).resolve().parent


@lru_cache(None)
def font(size, kind="semi"):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def mallet(z=44, r=14.5, s=6):
    """a ball wound with cream yarn, lit from the upper left, and its soft shadow; no stick, the hand is yours"""
    c = z * s / 2.0
    im = Image.new("RGBA", (z * s, z * s))
    ImageDraw.Draw(im).ellipse([c - r * s + 3 * s, c - r * s + 5 * s, c + r * s + 3 * s, c + r * s + 5 * s], fill=(10, 5, 3, 170))
    im = im.filter(ImageFilter.GaussianBlur(2.4 * s))
    yy, xx = (np.mgrid[0:z * s, 0:z * s] + .5 - c) / (r * s)
    rr = xx * xx + yy * yy
    zz = np.sqrt(np.clip(1 - rr, 0, 1))
    light = np.clip(-.48 * xx - .56 * yy + .68 * zz, 0, 1)
    # yarn: great circles round three axes
    wool = np.zeros_like(xx)
    for a, b, f in ((.5, .2, 15), (-.7, .5, 13), (.1, -.9, 17)):
        n = np.array([math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b)])
        wool = np.maximum(wool, .5 + .5 * np.cos(f * 2 * np.arcsin(np.clip(xx * n[0] + yy * n[1] + zz * n[2], -1, 1))))
    shade = (.34 + .74 * light) * (.80 + .20 * wool)
    rgb = np.clip(np.array((238, 214, 172), np.float32)[None, None] * shade[..., None], 0, 255)
    alpha = np.clip((1 - np.sqrt(rr)) * r * s + .5, 0, 1) * 255
    ball = Image.fromarray(np.dstack([rgb, alpha]).astype("u1"), "RGBA")
    im.alpha_composite(ball)
    return im.resize((z, z), Image.LANCZOS)


def tile_art(w=1080, h=440):
    """Background for the Sounds mode tile: the rosewood bars and brass tubes, a chord of them struck."""
    im = Image.open(HERE / "chassis" / G.plate("PLAY")).convert("RGB")
    sheet = Image.open(HERE / "chassis/bars_wood.png").convert("RGB")
    c, bars = G.CUT, G.bars()
    cw, ch = sheet.width // len(bars), sheet.height // panel.LEVELS
    for k, lv in ((2, 3), (5, 2), (8, 3)):
        x0, y0, x1, y1 = bars[k]
        im.paste(sheet.crop((k * cw, lv * ch, k * cw + x1 - x0 + 2 * c, lv * ch + y1 - y0 + 2 * c)), (x0 - c, y0 - c))
    width = 640
    x, y = 62, 566 - int(width * h / w)
    return im.crop((x, y, x + width, 566)).resize((w, h), Image.LANCZOS)
