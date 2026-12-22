import os
import sys
import math
from PIL import ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere
from font_gen import GLYPHS

ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")


def _save(manifest, name, img):
    filename = f"{name}.png"
    img.save(os.path.join(RAW_DIR, filename))
    manifest.append((name, filename, img.width, img.height))


def _stamp_scaled_text(img, text, x0, y0, scale, top_c, mid_c, bot_c, shadow_c):
    px = img.load()
    w, h = img.size
    for idx, ch in enumerate(text):
        rows = GLYPHS.get(ch, GLYPHS[' '])
        gx = x0 + idx * 8 * scale
        for r in range(7):
            for c in range(7):
                if rows[r][c] != '#':
                    continue
                col = top_c if r < 2 else (mid_c if r < 5 else bot_c)
                for sy in range(scale):
                    for sx in range(scale):
                        tx = gx + c * scale + sx
                        ty = y0 + r * scale + sy
                        if 0 <= tx + 2 < w and 0 <= ty + 2 < h:
                            px[tx + 2, ty + 2] = shadow_c
                        if 0 <= tx < w and 0 <= ty < h:
                            px[tx, ty] = col


def gen_logo_pinrogue():
    w, h = 216, 44
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)
    draw.rectangle((1, 1, w - 2, h - 2), fill=PAL["STEEL_DARK"], outline=PAL["BRASS_MID"])
    draw.line((2, 2, w - 3, 2), fill=PAL["GOLD_HI"])
    draw.line((2, h - 3, w - 3, h - 3), fill=PAL["BRASS_DARK"])
    draw.rectangle((4, 4, w - 5, h - 5), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    # Subtle inner scanlines
    for y in range(6, h - 6, 3):
        draw.line((5, y, w - 6, y), fill=PAL["BG_SLATE"])
    # Corner rivets
    for rx, ry in ((3, 3), (w - 5, 3), (3, h - 5), (w - 5, h - 5)):
        draw.rectangle((rx, ry, rx + 1, ry + 1), fill=PAL["GOLD_HI"])
    # Bold 3x pixel title: "PIN" in cyan, "ROGUE" in gold/amber
    _stamp_scaled_text(img, "PIN",   12, 10, 3, PAL["WHITE_HI"], PAL["CYAN_HI"], PAL["CYAN_BRIGHT"], PAL["OUTLINE"])
    _stamp_scaled_text(img, "ROGUE", 84, 10, 3, PAL["GOLD_HI"],  PAL["AMBER"],   PAL["BRASS_MID"],   PAL["OUTLINE"])
    draw_outline(img)
    return img


def gen_boss_dummy():
    w, h = 44, 44
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)
    # Coiled base spring
    draw.rectangle((14, 37, 29, 41), fill=PAL["STEEL_MID"])
    draw.line((15, 37, 28, 37), fill=PAL["STEEL_LIGHT"])
    for sy in (31, 34):
        draw.line((17, sy, 26, sy + 1), fill=PAL["BRASS_MID"], width=2)
    # Wooden/brass torso & stubby arms
    draw.rectangle((6, 17, 37, 22), fill=PAL["BRASS_DARK"])
    draw.line((7, 17, 36, 17), fill=PAL["AMBER"])
    draw.rectangle((12, 14, 31, 32), fill=PAL["BRASS_MID"])
    draw.rectangle((13, 15, 30, 31), fill=PAL["BRASS_DARK"])
    # Painted bullseye target on chest
    draw.ellipse((15, 16, 28, 29), fill=PAL["CRIMSON"])
    draw.ellipse((18, 19, 25, 26), fill=PAL["WHITE_HI"])
    draw.ellipse((20, 21, 23, 24), fill=PAL["CRIMSON"])
    # Helmet head with goofy visor eyes
    draw.ellipse((15, 3, 28, 15), fill=PAL["STEEL_MID"])
    draw.ellipse((16, 4, 27, 14), fill=PAL["STEEL_LIGHT"])
    draw.rectangle((17, 8, 26, 11), fill=PAL["BG_DEEP"])
    draw.point((19, 9), fill=PAL["CYAN_HI"])
    draw.point((24, 9), fill=PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_plunger():
    w, h = 14, 48
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)
    # Glowing cyan/gold rubber striker cap
    draw.rectangle((2, 2, 11, 7), fill=PAL["AMBER"])
    draw.line((3, 2, 10, 2), fill=PAL["GOLD_HI"])
    draw.line((3, 7, 10, 7), fill=PAL["BRASS_DARK"])
    # Steel shaft
    draw.rectangle((5, 8, 8, 41), fill=PAL["STEEL_MID"])
    draw.line((5, 8, 5, 41), fill=PAL["STEEL_LIGHT"])
    # Coiled brass tension spring
    for sy in range(12, 39, 4):
        draw.line((2, sy, 11, sy + 1), fill=PAL["BRASS_MID"], width=2)
        draw.point((3, sy), fill=PAL["GOLD_HI"])
    # Bottom pull knob
    draw.rectangle((2, 41, 11, 46), fill=PAL["CRIMSON"])
    draw.line((3, 41, 10, 41), fill=PAL["CRIMSON_HI"])
    draw_outline(img)
    return img


def gen_hole_multiball():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"])
    draw.arc((1, 1, 20, 20), 195, 345, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((2, 2, 19, 19), fill=PAL["VIOLET_DARK"])
    draw.arc((2, 2, 19, 19), 185, 355, fill=PAL["VIOLET_BRIGHT"], width=2)
    draw.ellipse((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    draw.ellipse((5, 6, 16, 17), fill=PAL["OUTLINE"])
    for ox, oy in ((10.5, 7.5), (7.5, 12.5), (13.5, 12.5)):
        draw_sphere(img, ox, oy, 2.0, (PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_hole_secret():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.polygon([(4, 1), (17, 1), (20, 4), (20, 17), (17, 20), (4, 20), (1, 17), (1, 4)], fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    draw.line((4, 2, 17, 2), fill=PAL["GOLD_HI"])
    draw.rectangle((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    draw.rectangle((5, 6, 16, 16), fill=PAL["OUTLINE"])
    draw.ellipse((8, 6, 13, 11), fill=PAL["VIOLET_BRIGHT"])
    draw.polygon([(10, 10), (13, 15), (8, 15)], fill=PAL["VIOLET_MID"])
    draw.line((10, 8, 10, 14), fill=PAL["VIOLET_HI"])
    draw.point((10, 8), fill=PAL["WHITE_HI"])
    for rx, ry in ((3, 3), (18, 3), (3, 18), (18, 18)):
        draw.point((rx, ry), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_hole_overcharge():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"])
    draw.arc((1, 1, 20, 20), 195, 345, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((2, 2, 19, 19), fill=PAL["CYAN_DARK"])
    draw.arc((2, 2, 19, 19), 185, 355, fill=PAL["CYAN_BRIGHT"], width=2)
    draw.ellipse((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    draw.ellipse((5, 6, 16, 17), fill=PAL["OUTLINE"])
    draw.arc((5, 5, 16, 16), 20, 160, fill=PAL["CYAN_DARK"], width=1)
    draw.polygon([(12, 5), (7, 11), (10, 11), (9, 16), (14, 10), (11, 10)], fill=PAL["AMBER"])
    draw.line([(11, 6), (8, 11), (11, 11), (10, 15)], fill=PAL["GOLD_HI"], width=1)
    draw.point((10, 8), fill=PAL["WHITE_HI"])
    draw.point((11, 10), fill=PAL["WHITE_HI"])
    draw.point((6, 9), fill=PAL["CYAN_HI"])
    draw.point((15, 12), fill=PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_hole_bounty():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"])
    draw.arc((1, 1, 20, 20), 195, 345, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((2, 2, 19, 19), fill=PAL["CRIMSON_DARK"])
    draw.arc((2, 2, 19, 19), 185, 355, fill=PAL["AMBER"], width=2)
    draw.ellipse((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    draw.ellipse((5, 6, 16, 17), fill=PAL["OUTLINE"])
    draw.arc((5, 5, 16, 16), 20, 160, fill=PAL["CRIMSON_DARK"], width=1)
    draw.ellipse((7, 7, 14, 14), fill=PAL["BRASS_MID"], outline=PAL["AMBER"])
    draw.ellipse((8, 8, 13, 13), fill=PAL["AMBER"])
    draw.line((10, 9, 10, 12), fill=PAL["GOLD_HI"], width=2)
    draw.line((10, 4, 11, 7), fill=PAL["CRIMSON_HI"], width=1)
    draw.line((10, 14, 11, 17), fill=PAL["CRIMSON_HI"], width=1)
    draw.line((4, 10, 7, 10), fill=PAL["CRIMSON_HI"], width=1)
    draw.line((14, 10, 17, 10), fill=PAL["CRIMSON_HI"], width=1)
    draw.point((9, 9), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_hole_warp():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"])
    draw.arc((1, 1, 20, 20), 195, 345, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((2, 2, 19, 19), fill=PAL["VIOLET_DARK"])
    draw.arc((2, 2, 19, 19), 185, 355, fill=PAL["CYAN_BRIGHT"], width=2)
    draw.ellipse((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    px = img.load()
    cx, cy = 10.5, 10.5
    for y in range(5, 17):
        for x in range(5, 17):
            dx, dy = x - cx, y - cy
            d = math.hypot(dx, dy)
            if d > 5.8:
                continue
            ang = math.atan2(dy, dx)
            swirl = math.sin(ang * 2.0 + d * 1.15)
            if d < 1.5:
                px[x, y] = PAL["WHITE_HI"]
            elif d < 3.0:
                px[x, y] = PAL["CYAN_HI"] if swirl > 0.0 else PAL["VIOLET_HI"]
            else:
                px[x, y] = PAL["CYAN_BRIGHT"] if swirl > 0.25 else (PAL["VIOLET_BRIGHT"] if swirl > -0.35 else PAL["VIOLET_DARK"])
    draw_outline(img)
    return img


def gen_spinner_gate():
    img = new_canvas(26, 12)
    draw = ImageDraw.Draw(img)
    draw.rectangle((1, 2, 4, 9), fill=PAL["BRASS_MID"])
    draw.rectangle((21, 2, 24, 9), fill=PAL["BRASS_MID"])
    draw.line((4, 5, 21, 5), fill=PAL["STEEL_LIGHT"], width=2)
    draw.rectangle((7, 2, 18, 9), fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    draw.line((8, 4, 17, 4), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ramp_arrow():
    img = new_canvas(16, 16)
    draw = ImageDraw.Draw(img)
    draw.polygon([(7, 2), (14, 9), (11, 9), (11, 14), (4, 14), (4, 9), (1, 9)], fill=PAL["CYAN_BRIGHT"])
    draw.polygon([(7, 4), (11, 8), (9, 8), (9, 12), (6, 12), (6, 8), (4, 8)], fill=PAL["CYAN_HI"])
    draw.line((7, 4, 7, 11), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_hazard_orb():
    img = new_canvas(12, 12)
    draw = ImageDraw.Draw(img)
    for px, py in ((5, 1), (6, 1), (5, 10), (6, 10), (1, 5), (1, 6), (10, 5), (10, 6)):
        draw.point((px, py), fill=PAL["CRIMSON"])
    draw_sphere(img, 5.5, 5.5, 4.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw.point((4, 4), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_helper_turret():
    img = new_canvas(20, 20)
    draw = ImageDraw.Draw(img)
    draw.ellipse((2, 4, 17, 18), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    draw.arc((2, 4, 17, 18), 195, 345, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((4, 6, 15, 16), fill=PAL["STEEL_MID"], outline=PAL["BG_DEEP"])
    draw.rectangle((8, 1, 11, 8), fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    draw.line((9, 1, 9, 7), fill=PAL["GOLD_HI"])
    draw.line((8, 1, 11, 1), fill=PAL["WHITE_HI"])
    draw_sphere(img, 9.5, 11.0, 3.2, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    for rx, ry in ((4, 10), (15, 10), (6, 15), (13, 15)):
        draw.point((rx, ry), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_helper_drone():
    img = new_canvas(18, 18)
    draw = ImageDraw.Draw(img)
    draw.line((2, 8, 15, 8), fill=PAL["STEEL_LIGHT"], width=2)
    draw.rectangle((1, 5, 3, 11), fill=PAL["CYAN_BRIGHT"])
    draw.rectangle((14, 5, 16, 11), fill=PAL["CYAN_BRIGHT"])
    draw_sphere(img, 8.5, 8.5, 5.0, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    draw.ellipse((7, 7, 10, 10), fill=PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ball_cosmetic(ramp):
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, ramp)
    img.putpixel((3, 3), PAL["WHITE_HI"])
    img.putpixel((4, 3), PAL["WHITE_HI"])
    img.putpixel((3, 4), PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_heart(full):
    img = new_canvas(14, 14)
    draw = ImageDraw.Draw(img)
    main = PAL["CRIMSON"] if full else PAL["STEEL_DARK"]
    hi = PAL["CRIMSON_HI"] if full else PAL["STEEL_MID"]
    draw.ellipse((2, 2, 6, 6), fill=main)
    draw.ellipse((7, 2, 11, 6), fill=main)
    draw.polygon([(2, 5), (11, 5), (7, 11), (6, 11)], fill=main)
    draw.point((3, 3), fill=hi)
    draw.point((4, 3), fill=PAL["WHITE_HI"] if full else hi)
    draw_outline(img)
    return img


def gen_icon_xp():
    img = new_canvas(14, 14)
    draw = ImageDraw.Draw(img)
    draw.polygon([(6, 1), (11, 6), (6, 12), (2, 6)], fill=PAL["CYAN_BRIGHT"])
    draw.polygon([(6, 2), (9, 6), (6, 10), (4, 6)], fill=PAL["CYAN_HI"])
    draw.line((6, 2, 5, 6), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_icon_coin():
    img = new_canvas(14, 14)
    draw = ImageDraw.Draw(img)
    draw.ellipse((2, 1, 11, 12), fill=PAL["BRASS_MID"])
    draw.ellipse((3, 2, 10, 11), fill=PAL["AMBER"])
    draw.line((6, 3, 6, 10), fill=PAL["GOLD_HI"], width=2)
    draw.point((5, 3), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_icon_legendary():
    img = new_canvas(16, 16)
    draw = ImageDraw.Draw(img)
    draw.polygon([(7, 1), (14, 5), (14, 11), (7, 14), (1, 11), (1, 5)], fill=PAL["BRASS_MID"])
    draw.polygon([(7, 2), (13, 5), (13, 10), (7, 13), (2, 10), (2, 5)], fill=PAL["AMBER"])
    draw.polygon([(7, 4), (10, 7), (7, 11), (4, 7)], fill=PAL["VIOLET_BRIGHT"])
    draw.point((7, 6), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_icon_cosmic():
    img = new_canvas(16, 16)
    draw = ImageDraw.Draw(img)
    pts = [(7, 1), (9, 5), (14, 7), (9, 9), (7, 14), (5, 9), (1, 7), (5, 5)]
    draw.polygon(pts, fill=PAL["VIOLET_BRIGHT"])
    draw.polygon([(7, 3), (8, 6), (11, 7), (8, 8), (7, 11), (6, 8), (3, 7), (6, 6)], fill=PAL["CYAN_HI"])
    draw.rectangle((7, 7, 8, 8), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_icon_save():
    img = new_canvas(16, 16)
    draw = ImageDraw.Draw(img)
    draw.polygon([(2, 2), (11, 2), (13, 4), (13, 13), (2, 13)], fill=PAL["STEEL_MID"])
    draw.rectangle((4, 2, 10, 6), fill=PAL["STEEL_LIGHT"])
    draw.rectangle((4, 8, 11, 12), fill=PAL["CYAN_BRIGHT"])
    draw.line((5, 10, 10, 10), fill=PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_icon_settings():
    img = new_canvas(16, 16)
    draw = ImageDraw.Draw(img)
    for i in range(8):
        ang = i * (math.pi / 4.0)
        tx = int(round(7.5 + math.cos(ang) * 5.8))
        ty = int(round(7.5 + math.sin(ang) * 5.8))
        draw.rectangle((tx - 1, ty - 1, tx + 1, ty + 1), fill=PAL["STEEL_LIGHT"])
    draw.ellipse((3, 3, 12, 12), fill=PAL["STEEL_MID"])
    draw.ellipse((5, 5, 10, 10), fill=PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_roulette_pointer():
    img = new_canvas(16, 16)
    draw = ImageDraw.Draw(img)
    draw.polygon([(2, 2), (13, 2), (7, 14)], fill=PAL["AMBER"])
    draw.polygon([(4, 3), (11, 3), (7, 11)], fill=PAL["GOLD_HI"])
    draw.line((7, 4, 7, 9), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_badge(kind):
    img = new_canvas(14, 14)
    draw = ImageDraw.Draw(img)
    rim = {
        "volt": PAL["CYAN_BRIGHT"],
        "swarm": PAL["VIOLET_BRIGHT"],
        "kinetic": PAL["STEEL_LIGHT"],
        "greed": PAL["AMBER"],
        "cursed": PAL["CRIMSON"],
    }[kind]
    draw.rectangle((1, 1, 12, 12), fill=PAL["BG_DEEP"], outline=rim)
    if kind == "volt":
        draw.line([(8, 2), (5, 7), (8, 7), (5, 11)], fill=PAL["CYAN_HI"], width=2)
    elif kind == "swarm":
        for ox, oy in ((6, 4), (4, 9), (9, 9)):
            draw.rectangle((ox, oy, ox + 1, oy + 1), fill=PAL["VIOLET_HI"])
    elif kind == "kinetic":
        draw.line([(3, 9), (6, 4), (10, 9)], fill=PAL["GOLD_HI"], width=2)
    elif kind == "greed":
        draw.polygon([(6, 3), (10, 7), (6, 10), (3, 7)], fill=PAL["GOLD_HI"])
    elif kind == "cursed":
        draw.ellipse((3, 3, 10, 9), fill=PAL["WHITE_HI"])
        draw.rectangle((5, 9, 8, 11), fill=PAL["WHITE_HI"])
        draw.point((5, 6), fill=PAL["CRIMSON"])
        draw.point((8, 6), fill=PAL["CRIMSON"])
    draw_outline(img)
    return img


def gen_item_icon(kind, cursed=False):
    img = new_canvas(18, 18)
    draw = ImageDraw.Draw(img)
    border = PAL["CRIMSON"] if cursed else PAL["STEEL_MID"]
    hi = PAL["CRIMSON_HI"] if cursed else PAL["STEEL_LIGHT"]
    draw.rectangle((1, 1, 16, 16), fill=PAL["BG_DEEP"], outline=border)
    draw.point((2, 2), fill=hi)
    draw.point((15, 2), fill=hi)

    if kind == "lead_core":
        draw_sphere(img, 8.5, 8.5, 4.5, (PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"]))
        for sx, sy in ((8, 3), (8, 14), (3, 8), (14, 8)):
            draw.point((sx, sy), fill=PAL["CRIMSON_HI"])
    elif kind == "glass_flipper":
        draw.polygon([(3, 12), (14, 5), (15, 8), (5, 14)], fill=PAL["CYAN_HI"])
        draw.line((8, 8, 10, 11), fill=PAL["CRIMSON"])
    elif kind == "debt_ledger":
        draw.rectangle((4, 3, 13, 14), fill=PAL["CRIMSON_DARK"], outline=PAL["CRIMSON"])
        draw.line((6, 3, 6, 14), fill=PAL["GOLD_HI"])
        draw.rectangle((9, 7, 13, 10), fill=PAL["AMBER"])
    elif kind == "phoenix_core":
        draw.polygon([(8, 2), (13, 9), (11, 14), (6, 14), (4, 9)], fill=PAL["CRIMSON"])
        draw.polygon([(8, 5), (11, 10), (8, 13), (6, 10)], fill=PAL["AMBER"])
        draw.point((8, 10), fill=PAL["GOLD_HI"])
    elif kind == "capacitor":
        draw.rectangle((4, 5, 7, 14), fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
        draw.rectangle((10, 5, 13, 14), fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
        draw.line((5, 3, 12, 3), fill=PAL["WHITE_HI"])
    elif kind == "overclock":
        draw.ellipse((4, 4, 13, 13), outline=PAL["AMBER"], width=2)
        draw.line([(10, 3), (7, 9), (10, 9), (7, 14)], fill=PAL["CYAN_HI"], width=2)
    elif kind == "magnet_coil":
        draw.arc((4, 4, 13, 13), start=180, end=360, fill=PAL["CRIMSON"], width=3)
        draw.rectangle((4, 9, 6, 13), fill=PAL["STEEL_LIGHT"])
        draw.rectangle((11, 9, 13, 13), fill=PAL["STEEL_LIGHT"])
    elif kind == "coin_mint":
        draw.ellipse((4, 4, 13, 13), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
        draw.line((8, 6, 8, 11), fill=PAL["WHITE_HI"], width=2)
    elif kind == "twin_prism":
        draw.polygon([(6, 3), (10, 9), (6, 14), (3, 9)], fill=PAL["VIOLET_BRIGHT"])
        draw.polygon([(11, 4), (14, 9), (11, 14), (9, 9)], fill=PAL["VIOLET_HI"])
    elif kind == "heavy_spring":
        draw.rectangle((4, 3, 13, 5), fill=PAL["STEEL_LIGHT"])
        for sy in (7, 10, 13):
            draw.line((5, sy, 12, sy), fill=PAL["AMBER"], width=2)
    elif kind == "shield_cell":
        draw.polygon([(8, 3), (13, 6), (13, 11), (8, 14), (4, 11), (4, 6)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
        draw.point((8, 8), fill=PAL["WHITE_HI"])
    elif kind == "lucky_chip":
        draw.ellipse((3, 3, 14, 14), fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
        draw.ellipse((6, 6, 11, 11), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def generate(manifest):
    os.makedirs(RAW_DIR, exist_ok=True)
    _save(manifest, "logo_pinrogue",    gen_logo_pinrogue())
    _save(manifest, "boss_dummy",       gen_boss_dummy())
    _save(manifest, "plunger",          gen_plunger())
    _save(manifest, "hole_multiball",   gen_hole_multiball())
    _save(manifest, "hole_secret",      gen_hole_secret())
    _save(manifest, "spinner_gate",     gen_spinner_gate())
    _save(manifest, "ramp_arrow",       gen_ramp_arrow())
    _save(manifest, "hazard_orb",       gen_hazard_orb())
    _save(manifest, "helper_turret",    gen_helper_turret())
    _save(manifest, "helper_drone",     gen_helper_drone())
    _save(manifest, "ball_gold",        gen_ball_cosmetic((PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"])))
    _save(manifest, "ball_cosmic",      gen_ball_cosmetic((PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"])))
    _save(manifest, "heart_full",       gen_heart(True))
    _save(manifest, "heart_empty",      gen_heart(False))
    _save(manifest, "icon_xp",          gen_icon_xp())
    _save(manifest, "icon_coin",        gen_icon_coin())
    _save(manifest, "icon_legendary",   gen_icon_legendary())
    _save(manifest, "icon_cosmic",      gen_icon_cosmic())
    _save(manifest, "icon_save",        gen_icon_save())
    _save(manifest, "icon_settings",    gen_icon_settings())
    _save(manifest, "roulette_pointer", gen_roulette_pointer())
    _save(manifest, "hole_overcharge",  gen_hole_overcharge())
    _save(manifest, "hole_bounty",      gen_hole_bounty())
    _save(manifest, "hole_warp",        gen_hole_warp())

    pass
