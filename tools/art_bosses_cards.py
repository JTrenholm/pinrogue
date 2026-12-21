import os
import sys
import math
from PIL import ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")


def _save(manifest, name, img):
    filename = f"{name}.png"
    img.save(os.path.join(RAW_DIR, filename))
    manifest.append((name, filename, img.width, img.height))


def _draw_gear(draw, cx, cy, r_outer, r_inner, teeth, fill_c, hi_c):
    for i in range(teeth):
        ang = (2.0 * math.pi * i) / teeth
        tx = int(round(cx + math.cos(ang) * r_outer))
        ty = int(round(cy + math.sin(ang) * r_outer))
        draw.rectangle((tx - 1, ty - 1, tx + 1, ty + 1), fill=hi_c)
    draw.ellipse((cx - r_inner, cy - r_inner, cx + r_inner, cy + r_inner), fill=fill_c)
    draw.ellipse((cx - r_inner + 2, cy - r_inner + 2, cx + r_inner - 2, cy + r_inner - 2), fill=PAL["BG_DEEP"])
    draw.ellipse((cx - 2, cy - 2, cx + 2, cy + 2), fill=hi_c)


def gen_boss_clockwork():
    w, h = 76, 56
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)

    _draw_gear(draw, 16, 17, 11, 8, 8, PAL["BRASS_DARK"], PAL["AMBER"])
    _draw_gear(draw, 59, 17, 11, 8, 8, PAL["BRASS_DARK"], PAL["AMBER"])

    draw.polygon([(14, 22), (4, 30), (6, 46), (13, 49), (15, 42), (11, 35), (20, 29)], fill=PAL["STEEL_DARK"])
    draw.line((14, 22, 5, 30), fill=PAL["STEEL_LIGHT"], width=2)
    draw.polygon([(6, 44), (10, 52), (14, 48)], fill=PAL["BRASS_MID"])
    draw.polygon([(15, 43), (18, 50), (21, 44)], fill=PAL["AMBER"])

    draw.polygon([(61, 22), (71, 30), (69, 46), (62, 49), (60, 42), (64, 35), (55, 29)], fill=PAL["STEEL_DARK"])
    draw.line((61, 22, 70, 30), fill=PAL["STEEL_LIGHT"], width=2)
    draw.polygon([(69, 44), (65, 52), (61, 48)], fill=PAL["BRASS_MID"])
    draw.polygon([(60, 43), (57, 50), (54, 44)], fill=PAL["AMBER"])

    draw.polygon([(22, 10), (53, 10), (59, 20), (55, 44), (45, 50), (30, 50), (20, 44), (16, 20)], fill=PAL["STEEL_DARK"])
    draw.polygon([(24, 12), (51, 12), (55, 21), (52, 42), (43, 47), (32, 47), (23, 42), (20, 21)], fill=PAL["BRASS_DARK"])
    draw.rectangle((25, 13, 50, 17), fill=PAL["BRASS_MID"])
    draw.line((25, 13, 50, 13), fill=PAL["GOLD_HI"])

    for vx in (28, 34, 41, 47):
        draw.rectangle((vx, 7, vx + 2, 11), fill=PAL["STEEL_MID"])
        draw.point((vx, 7), fill=PAL["GOLD_HI"])

    draw.rectangle((24, 17, 51, 23), fill=PAL["STEEL_DARK"])
    draw.line((24, 17, 51, 17), fill=PAL["STEEL_LIGHT"])
    draw.rectangle((27, 19, 33, 22), fill=PAL["CYAN_BRIGHT"])
    draw.rectangle((28, 20, 31, 21), fill=PAL["WHITE_HI"])
    draw.rectangle((42, 19, 48, 22), fill=PAL["CYAN_BRIGHT"])
    draw.rectangle((44, 20, 47, 21), fill=PAL["WHITE_HI"])

    cx, cy = 37, 35
    draw.ellipse((cx - 12, cy - 12, cx + 12, cy + 12), fill=PAL["BRASS_MID"])
    draw.ellipse((cx - 11, cy - 11, cx + 11, cy + 11), outline=PAL["GOLD_HI"])
    draw.ellipse((cx - 9, cy - 9, cx + 9, cy + 9), fill=PAL["BG_DEEP"])
    draw.ellipse((cx - 8, cy - 8, cx + 8, cy + 8), fill=PAL["WHITE_HI"])
    draw.ellipse((cx - 7, cy - 7, cx + 7, cy + 7), fill=PAL["BG_SLATE"])
    for i in range(12):
        ang = (2.0 * math.pi * i) / 12.0
        tx = int(round(cx + math.cos(ang) * 6.5))
        ty = int(round(cy + math.sin(ang) * 6.5))
        draw.point((tx, ty), fill=PAL["GOLD_HI"])
    draw.line((cx, cy, cx, cy - 5), fill=PAL["CRIMSON"], width=2)
    draw.line((cx, cy, cx + 4, cy + 2), fill=PAL["AMBER"], width=1)
    draw.ellipse((cx - 1, cy - 1, cx + 1, cy + 1), fill=PAL["WHITE_HI"])

    for rx, ry in ((22, 26), (22, 39), (53, 26), (53, 39)):
        draw.point((rx, ry), fill=PAL["GOLD_HI"])

    draw_outline(img)
    return img


def gen_boss_sentinel():
    w, h = 68, 52
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)

    draw.polygon([(22, 16), (4, 8), (2, 22), (10, 38), (20, 32)], fill=PAL["STEEL_DARK"])
    draw.line((5, 10, 21, 17), fill=PAL["STEEL_LIGHT"], width=2)
    draw.line((5, 16, 17, 22), fill=PAL["CYAN_BRIGHT"], width=2)
    draw.line((6, 24, 17, 28), fill=PAL["VIOLET_BRIGHT"], width=2)
    draw.point((5, 16), fill=PAL["WHITE_HI"])
    draw.point((6, 24), fill=PAL["CYAN_HI"])

    draw.polygon([(45, 16), (63, 8), (65, 22), (57, 38), (47, 32)], fill=PAL["STEEL_DARK"])
    draw.line((62, 10, 46, 17), fill=PAL["STEEL_LIGHT"], width=2)
    draw.line((62, 16, 50, 22), fill=PAL["CYAN_BRIGHT"], width=2)
    draw.line((61, 24, 50, 28), fill=PAL["VIOLET_BRIGHT"], width=2)
    draw.point((62, 16), fill=PAL["WHITE_HI"])
    draw.point((61, 24), fill=PAL["CYAN_HI"])

    draw.polygon([(33, 3), (48, 15), (46, 37), (33, 48), (21, 37), (19, 15)], fill=PAL["STEEL_MID"])
    draw.polygon([(33, 6), (45, 16), (43, 35), (33, 44), (24, 35), (22, 16)], fill=PAL["BG_DEEP"])
    draw.line((33, 4, 20, 15), fill=PAL["CYAN_HI"], width=1)
    draw.line((33, 4, 47, 15), fill=PAL["CYAN_HI"], width=1)

    draw_sphere(img, 33.5, 26.5, 9.5, (
        PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"]
    ))
    draw.polygon([(33, 10), (38, 13), (33, 16), (28, 13)], fill=PAL["CYAN_HI"])
    draw.point((33, 13), fill=PAL["WHITE_HI"])

    draw.polygon([(30, 43), (37, 43), (33, 49)], fill=PAL["CYAN_BRIGHT"])
    draw.point((33, 46), fill=PAL["WHITE_HI"])

    draw_outline(img)
    return img


def gen_boss_barrier():
    w, h = 52, 12
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)

    draw.rectangle((7, 2, 44, 9), fill=PAL["CYAN_DARK"])
    draw.rectangle((7, 3, 44, 8), fill=PAL["CYAN_BRIGHT"])
    draw.line((8, 5, 43, 5), fill=PAL["CYAN_HI"], width=2)
    pts = [(9, 6), (14, 3), (19, 7), (25, 4), (31, 7), (37, 3), (42, 6)]
    draw.line(pts, fill=PAL["WHITE_HI"], width=1)

    for x0 in (1, 44):
        draw.rectangle((x0, 1, x0 + 6, 10), fill=PAL["STEEL_MID"])
        draw.line((x0, 1, x0 + 6, 1), fill=PAL["STEEL_LIGHT"])
        draw.rectangle((x0 + 2, 3, x0 + 4, 8), fill=PAL["BRASS_MID"])
        draw.point((x0 + 3, 4), fill=PAL["GOLD_HI"])

    draw_outline(img)
    return img


def gen_minion_gear():
    img = new_canvas(18, 18)
    draw = ImageDraw.Draw(img)
    _draw_gear(draw, 8, 8, 7, 5, 8, PAL["STEEL_MID"], PAL["BRASS_MID"])
    draw.ellipse((5, 5, 11, 11), fill=PAL["CRIMSON_DARK"])
    draw.ellipse((6, 6, 10, 10), fill=PAL["CRIMSON"])
    draw.point((7, 7), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def _make_card_base(border_hi, border_mid, border_dark, bg_glow):
    w, h = 88, 112
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)

    draw.rectangle((1, 1, w - 2, h - 2), fill=border_mid)
    draw.line((1, 1, w - 2, 1), fill=border_hi)
    draw.line((1, 1, 1, h - 2), fill=border_hi)
    draw.line((1, h - 2, w - 2, h - 2), fill=border_dark)
    draw.line((w - 2, 1, w - 2, h - 2), fill=border_dark)
    draw.rectangle((4, 4, w - 5, h - 5), fill=PAL["BG_SLATE"], outline=PAL["OUTLINE"])

    for cx, cy in ((3, 3), (w - 5, 3), (3, h - 5), (w - 5, h - 5)):
        draw.rectangle((cx, cy, cx + 1, cy + 1), fill=border_hi)

    draw.rectangle((6, 6, 81, 59), fill=PAL["OUTLINE"])
    draw.rectangle((7, 7, 80, 58), fill=PAL["BG_DEEP"])
    px = img.load()
    for y in range(7, 59):
        for x in range(7, 81):
            d = math.hypot((x - 43.5) / 36.0, (y - 32.5) / 25.0)
            if d < 0.72 and (bayer2(x, y) == 0 or d < 0.42):
                px[x, y] = bg_glow

    draw.line((6, 62, 81, 62), fill=border_mid)
    draw.rectangle((6, 65, 81, 105), fill=PAL["BG_DEEP"], outline=border_dark)
    return img, draw


def gen_card_volt():
    img, draw = _make_card_base(PAL["CYAN_HI"], PAL["CYAN_BRIGHT"], PAL["CYAN_DARK"], PAL["CYAN_DARK"])
    bolts = [
        [(44, 32), (30, 22), (22, 26), (12, 14)],
        [(44, 32), (58, 22), (66, 26), (76, 14)],
        [(44, 32), (28, 42), (18, 39), (11, 50)],
        [(44, 32), (60, 42), (68, 38), (76, 51)],
        [(44, 32), (41, 18), (46, 10)],
    ]
    for pts in bolts:
        draw.line(pts, fill=PAL["CYAN_BRIGHT"], width=3)
        draw.line(pts, fill=PAL["WHITE_HI"], width=1)
    draw_sphere(img, 43.5, 32.5, 11.5, (
        PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]
    ))
    draw_outline(img)
    return img


def gen_card_split():
    img, draw = _make_card_base(PAL["VIOLET_HI"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_DARK"], PAL["VIOLET_DARK"])
    for tx, ty in ((20, 22), (66, 20), (62, 46)):
        draw.line((32, 36, tx, ty), fill=PAL["VIOLET_MID"], width=4)
        draw.line((32, 36, tx, ty), fill=PAL["VIOLET_HI"], width=1)
    draw.polygon([(32, 27), (35, 33), (41, 36), (35, 39), (32, 45), (29, 39), (23, 36), (29, 33)], fill=PAL["WHITE_HI"])
    ramp = (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"])
    draw_sphere(img, 20.5, 21.5, 7.5, ramp)
    draw_sphere(img, 65.5, 19.5, 8.5, ramp)
    draw_sphere(img, 61.5, 45.5, 7.5, ramp)
    draw_outline(img)
    return img


def gen_card_magnet():
    img, draw = _make_card_base(PAL["GOLD_HI"], PAL["AMBER"], PAL["BRASS_DARK"], PAL["BRASS_DARK"])
    draw.arc((40, 14, 72, 46), start=220, end=140, fill=PAL["GOLD_HI"], width=2)
    draw.arc((46, 20, 68, 42), start=220, end=140, fill=PAL["AMBER"], width=1)

    draw.arc((14, 15, 48, 49), start=90, end=270, fill=PAL["CRIMSON"], width=9)
    draw.arc((15, 16, 47, 48), start=110, end=250, fill=PAL["CRIMSON_HI"], width=2)
    draw.rectangle((31, 15, 45, 24), fill=PAL["CRIMSON"])
    draw.rectangle((31, 40, 45, 49), fill=PAL["CRIMSON"])
    draw.rectangle((40, 15, 49, 24), fill=PAL["STEEL_LIGHT"])
    draw.line((40, 15, 49, 15), fill=PAL["WHITE_HI"])
    draw.rectangle((40, 40, 49, 49), fill=PAL["STEEL_LIGHT"])
    draw.line((40, 40, 49, 40), fill=PAL["WHITE_HI"])

    draw_sphere(img, 66.5, 32.0, 8.0, (
        PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], PAL["WHITE_HI"]
    ))
    draw_outline(img)
    return img


def generate(manifest):
    os.makedirs(RAW_DIR, exist_ok=True)
    _save(manifest, "boss_clockwork", gen_boss_clockwork())
    _save(manifest, "boss_sentinel",  gen_boss_sentinel())
    _save(manifest, "boss_barrier",   gen_boss_barrier())
    _save(manifest, "minion_gear",    gen_minion_gear())
    _save(manifest, "card_volt",      gen_card_volt())
    _save(manifest, "card_split",     gen_card_split())
    _save(manifest, "card_magnet",    gen_card_magnet())
