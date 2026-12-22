import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
GFX_DIR = os.path.join(ROOT_DIR, "gfx")


def _apply_frame(img, div_hi, arch_col=None):
    w, h = img.size
    d = ImageDraw.Draw(img)
    if arch_col is not None:
        d.arc((10, 8, 232, 186), start=180, end=360, fill=PAL["BG_EDGE"], width=3)
        d.arc((12, 10, 230, 184), start=180, end=360, fill=arch_col, width=1)
    d.rectangle((237, 48, 255, h - 1), fill=PAL["BG_DEEP"])
    for sy in range(304, 372, 6):
        d.line((240, sy, 252, sy), fill=PAL["STEEL_DARK"], width=1)
    d.rectangle((232, 52, 236, h - 1), fill=PAL["STEEL_DARK"])
    d.line((232, 52, 232, h - 1), fill=div_hi)
    d.line((236, 52, 236, h - 1), fill=PAL["OUTLINE"])

    ao = new_canvas(w, h)
    ad = ImageDraw.Draw(ao)
    ad.rectangle((0, 0, 6, h - 1), fill=(7, 9, 15, 140))
    ad.rectangle((7, 0, 11, h - 1), fill=(7, 9, 15, 65))
    ad.rectangle((254, 0, w - 1, h - 1), fill=(7, 9, 15, 130))
    ad.rectangle((0, 0, w - 1, 8), fill=(7, 9, 15, 120))
    ad.rectangle((227, 52, 231, h - 1), fill=(7, 9, 15, 75))
    ad.rectangle((0, 348, 231, 365), fill=(7, 9, 15, 75))
    ad.rectangle((0, 366, 231, h - 1), fill=(7, 9, 15, 155))
    return Image.alpha_composite(img, ao)


def gen_bg_reactor():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 32):
        for x in range(0, 232, 32):
            x1 = min(230, x + 29)
            y1 = min(h - 1, y + 29)
            d.rectangle((x + 2, y + 2, x1, y1), fill=PAL["BG_SLATE"])
            d.line((x + 4, y + 4, min(228, x + 27), y + 4), fill=PAL["BG_TILE"])
    for gx in (58, 178):
        d.line((gx, 64, gx, 332), fill=PAL["CYAN_DARK"], width=2)
    d.ellipse((86, 182, 150, 246), outline=PAL["CYAN_DARK"], width=2)
    return _apply_frame(img, PAL["CYAN_BRIGHT"], PAL["CYAN_DARK"])


def gen_bg_vault():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 36):
        for x in range(0, 232, 36):
            x1 = min(230, x + 33)
            y1 = min(h - 1, y + 33)
            d.rectangle((x + 2, y + 2, x1, y1), fill=PAL["BG_SLATE"], outline=PAL["BG_DEEP"])
            d.line((x + 5, y + 4, min(226, x + 30), y + 4), fill=PAL["BRASS_DARK"])
    d.rectangle((72, 168, 164, 260), outline=PAL["BRASS_DARK"], width=1)
    d.ellipse((88, 184, 148, 244), outline=PAL["BRASS_DARK"], width=1)
    return _apply_frame(img, PAL["GOLD_HI"], PAL["BRASS_DARK"])


def gen_bg_warren():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    px = img.load()
    for y in range(h):
        for x in range(232):
            v = math.sin(x * 0.06) * math.cos(y * 0.055) + math.sin((x + y) * 0.035)
            if v > 0.55 and bayer2(x, y) < 2:
                px[x, y] = PAL["BG_SLATE"]
            elif v < -0.92 and bayer2(x, y) == 0:
                px[x, y] = (46, 16, 26, 255)
    d.ellipse((80, 176, 156, 252), outline=(66, 20, 34, 255), width=1)
    return _apply_frame(img, PAL["CRIMSON"], PAL["CRIMSON_DARK"])


def gen_bg_frost():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 36):
        for x in range(0, 232, 36):
            fill = PAL["BG_SLATE"] if ((x // 36 + y // 36) & 1) == 0 else (16, 22, 34, 255)
            d.polygon([(x, y), (min(231, x + 35), y), (min(231, x + 35), min(h - 1, y + 35))], fill=fill)
    d.polygon([(118, 174), (154, 214), (118, 254), (82, 214)], outline=PAL["CYAN_DARK"])
    return _apply_frame(img, PAL["CYAN_HI"], PAL["CYAN_DARK"])


def gen_bg_furnace():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 22):
        for x in range(0, 232, 30):
            off = 15 if ((y // 22) & 1) else 0
            x0, x1 = max(2, x - off), min(230, x - off + 27)
            y1 = min(h - 1, y + 19)
            if x0 < x1:
                d.rectangle((x0, y + 1, x1, y1), fill=PAL["BG_SLATE"])
                if y > 275 and ((x // 30 + y // 22) & 3) == 0:
                    d.line((x0 + 2, y1, x1 - 2, y1), fill=PAL["CRIMSON_DARK"])
    d.ellipse((82, 178, 154, 250), outline=PAL["CRIMSON_DARK"], width=1)
    return _apply_frame(img, PAL["AMBER"], PAL["BRASS_DARK"])


def generate_biomes2():
    os.makedirs(RAW_DIR, exist_ok=True)
    os.makedirs(GFX_DIR, exist_ok=True)
    bgs = (
        ("bg_reactor", gen_bg_reactor()),
        ("bg_vault", gen_bg_vault()),
        ("bg_warren", gen_bg_warren()),
        ("bg_frost", gen_bg_frost()),
        ("bg_furnace", gen_bg_furnace()),
    )
    for name, img in bgs:
        img.save(os.path.join(RAW_DIR, f"{name}.png"))
    with open(os.path.join(GFX_DIR, "biomes2.t3s"), "w", encoding="ascii", newline="\n") as f:
        f.write("--atlas -f rgba8888 -z auto\n")
        for name, _ in bgs:
            f.write(f"../assets/raw/{name}.png\n")
    print(f"Generated {len(bgs)} wave-2 biome floors + gfx/biomes2.t3s.")





