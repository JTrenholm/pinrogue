import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
GFX_DIR = os.path.join(ROOT_DIR, "gfx")


def _apply_frame(img, div_hi):
    w, h = img.size
    d = ImageDraw.Draw(img)
    d.rectangle((237, 48, 255, h - 1), fill=PAL["BG_DEEP"])
    for sy in range(304, 372, 6):
        d.line((240, sy, 252, sy), fill=PAL["STEEL_DARK"], width=1)
    d.rectangle((232, 52, 236, h - 1), fill=PAL["STEEL_DARK"])
    d.line((232, 52, 232, h - 1), fill=div_hi)
    d.line((236, 52, 236, h - 1), fill=PAL["OUTLINE"])

    ao = new_canvas(w, h)
    ad = ImageDraw.Draw(ao)
    ad.rectangle((0, 0, 5, h - 1), fill=(7, 9, 15, 125))
    ad.rectangle((6, 0, 9, h - 1), fill=(7, 9, 15, 55))
    ad.rectangle((254, 0, w - 1, h - 1), fill=(7, 9, 15, 125))
    ad.rectangle((0, 0, w - 1, 7), fill=(7, 9, 15, 105))
    ad.rectangle((0, 352, 231, 366), fill=(7, 9, 15, 60))
    ad.rectangle((0, 367, 231, h - 1), fill=(7, 9, 15, 135))
    return Image.alpha_composite(img, ao)


def gen_bg_reactor():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 20):
        for x in range(0, 232, 20):
            d.rectangle((x + 1, y + 1, min(231, x + 18), min(h - 1, y + 18)), fill=PAL["BG_SLATE"])
            if ((x // 20 + y // 20) & 3) == 0:
                d.rectangle((x + 5, y + 5, min(229, x + 14), min(h - 1, y + 14)), fill=PAL["CYAN_DARK"])
    for r, col in ((64, PAL["CYAN_DARK"]), (44, PAL["BG_EDGE"]), (22, PAL["CYAN_MID"])):
        d.ellipse((119 - r, 186 - r, 119 + r, 186 + r), outline=col, width=2)
    for px in (44, 194):
        d.rectangle((px - 5, 56, px + 5, 310), fill=PAL["BG_DEEP"], outline=PAL["CYAN_DARK"])
        for py in range(68, 304, 18):
            d.line((px - 3, py, px + 3, py), fill=PAL["CYAN_MID"], width=1)
    return _apply_frame(img, PAL["CYAN_BRIGHT"])


def gen_bg_vault():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 32):
        for x in range(0, 232, 32):
            d.rectangle((x + 2, y + 2, min(230, x + 29), min(h - 1, y + 29)), fill=PAL["BG_SLATE"], outline=PAL["STEEL_DARK"])
            d.line((x + 4, y + 4, min(228, x + 27), y + 4), fill=PAL["BRASS_DARK"])
    pts = [(119, 98), (176, 155), (176, 225), (119, 282), (62, 225), (62, 155)]
    d.polygon(pts, fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"])
    d.ellipse((89, 160, 149, 220), outline=PAL["BRASS_DARK"], width=3)
    for i in range(6):
        a = i * math.pi / 3.0
        d.line((119, 190, int(119 + math.cos(a) * 28), int(190 + math.sin(a) * 28)), fill=PAL["BRASS_MID"], width=2)
    d.ellipse((111, 182, 127, 198), fill=PAL["BRASS_DARK"], outline=PAL["GOLD_HI"])
    return _apply_frame(img, PAL["GOLD_HI"])


def gen_bg_warren():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    px = img.load()
    for y in range(h):
        for x in range(232):
            v = math.sin(x * 0.09) * math.cos(y * 0.08) + math.sin((x + y) * 0.05)
            if v > 0.45 and bayer2(x, y) < 2:
                px[x, y] = PAL["BG_SLATE"]
            elif v < -0.75 and bayer2(x, y) == 0:
                px[x, y] = PAL["CRIMSON_DARK"]
    for cx, cy, r in ((62, 134, 24), (174, 156, 28), (110, 232, 32), (168, 258, 18)):
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=PAL["BG_DEEP"], outline=PAL["CRIMSON_DARK"], width=2)
        d.ellipse((cx - r // 2, cy - r // 2, cx + r // 2, cy + r // 2), outline=PAL["VIOLET_DARK"])
    for rx in (40, 119, 198):
        d.line((rx, 64, rx + (14 if rx < 119 else -14), 296), fill=PAL["CRIMSON_DARK"], width=2)
    return _apply_frame(img, PAL["CRIMSON"])


def gen_bg_frost():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 26):
        for x in range(0, 232, 26):
            fill = PAL["BG_TILE"] if ((x // 26 + y // 26) & 1) == 0 else PAL["BG_SLATE"]
            d.polygon([(x, y), (min(231, x + 25), y), (min(231, x + 25), min(h - 1, y + 25))], fill=fill)
    for i in range(6):
        a = i * math.pi / 3.0
        ex, ey = int(119 + math.cos(a) * 86), int(176 + math.sin(a) * 86)
        d.line((119, 176, ex, ey), fill=PAL["CYAN_DARK"], width=2)
        mx, my = int(119 + math.cos(a) * 52), int(176 + math.sin(a) * 52)
        d.ellipse((mx - 4, my - 4, mx + 4, my + 4), outline=PAL["STEEL_MID"])
    d.polygon([(119, 112), (164, 176), (119, 240), (74, 176)], outline=PAL["CYAN_MID"])
    d.polygon([(119, 134), (148, 176), (119, 218), (90, 176)], outline=PAL["STEEL_LIGHT"])
    return _apply_frame(img, PAL["CYAN_HI"])


def gen_bg_furnace():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 18):
        for x in range(0, 232, 24):
            off = 12 if ((y // 18) & 1) else 0
            x0, x1 = max(0, x - off), min(231, x - off + 21)
            d.rectangle((x0, y, x1, min(h - 1, y + 15)), fill=PAL["STEEL_DARK"])
            if y > 260 and ((x + y) & 15) == 0:
                d.line((x0, y + 15, x1, y + 15), fill=PAL["CRIMSON_DARK"])
    for lx in (56, 182):
        d.rectangle((lx - 10, 74, lx + 10, 294), fill=PAL["BG_DEEP"], outline=PAL["CRIMSON_DARK"])
        for ly in range(84, 288, 14):
            d.line((lx - 7, ly, lx + 7, ly), fill=PAL["BRASS_DARK"], width=2)
    d.polygon([(86, 152), (152, 152), (140, 206), (98, 206)], fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"])
    d.line((96, 178, 142, 178), fill=PAL["CRIMSON_DARK"], width=3)
    return _apply_frame(img, PAL["AMBER"])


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
