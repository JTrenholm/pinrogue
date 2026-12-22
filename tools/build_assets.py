import os
import sys
import math
from PIL import Image, ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere, recolor

ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
GFX_DIR = os.path.join(ROOT_DIR, "gfx")
DATA_DIR = os.path.join(ROOT_DIR, "src", "data")

CYAN_TO_AMBER = {
    PAL["CYAN_DARK"]:   PAL["BRASS_DARK"],
    PAL["CYAN_MID"]:    PAL["BRASS_MID"],
    PAL["CYAN_BRIGHT"]: PAL["AMBER"],
    PAL["CYAN_HI"]:     PAL["GOLD_HI"],
}


def save_sprite(manifest, name, img):
    filename = f"{name}.png"
    img.save(os.path.join(RAW_DIR, filename))
    manifest.append((name, filename, img.width, img.height))


def pascal_case(name):
    return "".join(part.capitalize() for part in name.split("_"))


def gen_bg_crypt():
    w, h = 260, 380
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)
    draw.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])

    tw, th = 26, 20
    for row in range(h // th + 1):
        y0 = row * th
        offset = (tw // 2) if (row & 1) else 0
        for col in range(-1, 232 // tw + 2):
            x0 = col * tw - offset
            x1 = min(230, x0 + tw - 2)
            y1 = min(h - 1, y0 + th - 2)
            cx0 = max(2, x0)
            cy0 = max(2, y0)
            if cx0 <= x1 and cy0 <= y1:
                weathered = ((col * 73 ^ row * 37) & 5) == 0
                fill_c = PAL["BG_DEEP"] if weathered else PAL["BG_SLATE"]
                draw.rectangle((cx0, cy0, x1, y1), fill=fill_c)
                if not weathered and cy0 == y0:
                    draw.line((cx0, cy0, x1, cy0), fill=PAL["BG_TILE"])

    draw.arc((10, 8, 232, 186), start=180, end=360, fill=PAL["BG_EDGE"], width=3)
    draw.arc((12, 10, 230, 184), start=180, end=360, fill=PAL["BRASS_DARK"], width=1)
    draw.ellipse((78, 174, 158, 254), outline=PAL["BG_TILE"], width=1)
    draw.line((118, 260, 118, 336), fill=PAL["BG_TILE"], width=1)

    draw.rectangle((237, 48, 255, h - 1), fill=PAL["BG_DEEP"])
    for sy in range(304, 372, 6):
        draw.line((240, sy, 252, sy), fill=PAL["STEEL_DARK"], width=1)
    draw.rectangle((232, 52, 236, h - 1), fill=PAL["STEEL_DARK"])
    draw.line((232, 52, 232, h - 1), fill=PAL["STEEL_LIGHT"])
    draw.line((236, 52, 236, h - 1), fill=PAL["OUTLINE"])

    ao = new_canvas(w, h)
    ad = ImageDraw.Draw(ao)
    ad.rectangle((0, 0, 6, h - 1), fill=(7, 9, 15, 140))
    ad.rectangle((7, 0, 11, h - 1), fill=(7, 9, 15, 65))
    ad.rectangle((254, 0, w - 1, h - 1), fill=(7, 9, 15, 130))
    ad.rectangle((0, 0, w - 1, 8), fill=(7, 9, 15, 120))
    ad.rectangle((227, 52, 231, h - 1), fill=(7, 9, 15, 75))
    ad.rectangle((237, 52, 239, h - 1), fill=(7, 9, 15, 75))
    ad.rectangle((0, 348, 231, 365), fill=(7, 9, 15, 75))
    ad.rectangle((0, 366, 231, h - 1), fill=(7, 9, 15, 155))
    return Image.alpha_composite(img, ao)


def gen_bezel_left():
    w, h = 60, 240
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)
    draw.rectangle((0, 0, w - 1, h - 1), fill=PAL["STEEL_DARK"])
    for y in range(0, h, 4):
        draw.line((0, y, w - 1, y), fill=PAL["BG_SLATE"])

    for y0, y1 in ((10, 64), (74, 132), (142, 228)):
        draw.rectangle((6, y0, 51, y1), fill=PAL["BG_DEEP"])
        draw.line((6, y0, 51, y0), fill=PAL["OUTLINE"])
        draw.line((6, y0, 6, y1), fill=PAL["OUTLINE"])
        draw.line((6, y1, 51, y1), fill=PAL["STEEL_MID"])
        draw.line((51, y0, 51, y1), fill=PAL["STEEL_MID"])

    draw.line((55, 0, 55, h - 1), fill=PAL["BRASS_DARK"])
    draw.line((56, 0, 56, h - 1), fill=PAL["BRASS_MID"])
    draw.line((57, 0, 57, h - 1), fill=PAL["BRASS_MID"])
    for y in range(12, h - 12, 28):
        draw.line((56, y, 56, y + 6), fill=PAL["GOLD_HI"])
    draw.line((58, 0, 58, h - 1), fill=PAL["STEEL_LIGHT"])
    draw.line((59, 0, 59, h - 1), fill=PAL["OUTLINE"])
    draw.line((0, 0, 0, h - 1), fill=PAL["OUTLINE"])
    draw.line((0, 0, w - 1, 0), fill=PAL["STEEL_MID"])
    draw.line((0, h - 1, w - 1, h - 1), fill=PAL["OUTLINE"])

    for rx, ry in ((2, 3), (2, 234), (52, 3), (52, 234)):
        draw.rectangle((rx, ry, rx + 2, ry + 2), fill=PAL["STEEL_LIGHT"])
        draw.point((rx + 2, ry + 2), fill=PAL["OUTLINE"])
    return img


def gen_flipper_l():
    img = new_canvas(48, 14)
    draw = ImageDraw.Draw(img)
    pts = [(7, 1), (44, 4), (46, 7), (44, 10), (7, 13), (2, 10), (1, 7), (2, 4)]
    draw.polygon(pts, fill=PAL["STEEL_MID"])
    draw.line((7, 1, 44, 4), fill=PAL["STEEL_LIGHT"])
    draw.line((7, 12, 44, 9), fill=PAL["STEEL_DARK"])
    draw.line((12, 5, 41, 6), fill=PAL["CYAN_BRIGHT"], width=2)
    draw.line((12, 8, 41, 7), fill=PAL["CYAN_MID"], width=1)
    draw.line((13, 5, 39, 6), fill=PAL["CYAN_HI"], width=1)
    draw.ellipse((3, 3, 11, 11), fill=PAL["STEEL_DARK"])
    draw.ellipse((5, 5, 9, 9), fill=PAL["CYAN_HI"])
    draw.point((7, 7), fill=PAL["STEEL_DARK"])
    draw_outline(img)
    return img


def gen_bumper(is_amber, lit):
    img = new_canvas(26, 26)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 24, 24), fill=PAL["STEEL_DARK"])
    draw.ellipse((2, 2, 23, 23), fill=PAL["BRASS_MID"] if is_amber else PAL["STEEL_MID"])
    draw.ellipse((4, 4, 21, 21), fill=PAL["BG_DEEP"])
    for i in range(8):
        ang = i * (math.pi / 4.0)
        rx = int(round(12.5 + math.cos(ang) * 9.5))
        ry = int(round(12.5 + math.sin(ang) * 9.5))
        draw.point((rx, ry), fill=PAL["GOLD_HI"] if (lit or is_amber) else PAL["STEEL_LIGHT"])

    if is_amber:
        ramp = (
            (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"])
            if lit else
            (PAL["OUTLINE"], PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"])
        )
    else:
        ramp = (
            (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"])
            if lit else
            (PAL["OUTLINE"], PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"])
        )
    draw_sphere(img, 12.5, 12.5, 7.2, ramp)
    if lit:
        draw.line((10, 12, 15, 12), fill=PAL["WHITE_HI"])
        draw.line((12, 10, 12, 15), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_slingshot_l():
    img = new_canvas(28, 44)
    draw = ImageDraw.Draw(img)
    pts = [(3, 3), (3, 36), (24, 40)]
    draw.polygon(pts, fill=PAL["STEEL_DARK"])
    draw.line((4, 5, 4, 35), fill=PAL["STEEL_MID"], width=2)
    draw.line((5, 35, 22, 39), fill=PAL["STEEL_MID"], width=2)
    draw.line((5, 4, 24, 38), fill=PAL["CYAN_BRIGHT"], width=3)
    draw.line((5, 4, 23, 37), fill=PAL["CYAN_HI"], width=1)
    for bx, by in ((6, 10), (6, 33), (18, 36)):
        draw.rectangle((bx, by, bx + 1, by + 1), fill=PAL["STEEL_LIGHT"])
    draw_outline(img)
    return img


def gen_ball(size, ramp, glint_color):
    img = new_canvas(size, size)
    c = (size - 1) / 2.0
    r = c - 1.0
    draw_sphere(img, c, c, r, ramp)
    gx = 3 if size >= 12 else 2
    img.putpixel((gx, gx), glint_color)
    if size >= 12:
        img.putpixel((gx + 1, gx), glint_color)
        img.putpixel((gx, gx + 1), glint_color)
    draw_outline(img)
    return img


def gen_shadow_circle():
    img = new_canvas(18, 18)
    px = img.load()
    for y in range(18):
        for x in range(18):
            dx = (x - 8.5) / 7.5
            dy = (y - 8.5) / 5.5
            d2 = dx * dx + dy * dy
            if d2 <= 0.55:
                px[x, y] = PAL["SHADOW"]
            elif d2 <= 1.0 and (bayer2(x, y) & 1) == 0:
                px[x, y] = (0, 0, 0, 72)
    return img


def gen_led(fill_c, hi_c):
    img = new_canvas(10, 10)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 8, 8), fill=PAL["BG_DEEP"])
    draw.ellipse((2, 2, 7, 7), fill=fill_c)
    if hi_c is not None:
        draw.point((3, 3), fill=hi_c)
        draw.point((4, 4), fill=hi_c)
    draw_outline(img)
    return img


def gen_socket_empty():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"])
    draw.ellipse((3, 3, 18, 18), fill=PAL["BG_DEEP"])
    draw.line((10, 5, 11, 16), fill=PAL["STEEL_MID"])
    draw.line((5, 10, 16, 11), fill=PAL["STEEL_MID"])
    draw.ellipse((8, 8, 13, 13), fill=PAL["BG_SLATE"])
    for bx, by in ((4, 4), (16, 4), (4, 16), (16, 16)):
        draw.rectangle((bx, by, bx + 1, by + 1), fill=PAL["BRASS_MID"])
    draw_outline(img)
    return img


def gen_piece_tesla():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    draw.arc((1, 1, 20, 20), 190, 340, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((3, 3, 18, 18), fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"])
    draw.ellipse((5, 5, 16, 16), outline=PAL["CYAN_MID"], width=1)
    draw_sphere(img, 10.5, 10.5, 3.8, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw.line((10, 3, 9, 6), fill=PAL["WHITE_HI"])
    draw.line((12, 15, 11, 18), fill=PAL["CYAN_HI"])
    for rx, ry in ((4, 4), (17, 4), (4, 17), (17, 17)):
        draw.point((rx, ry), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_booster():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.polygon([(4, 1), (17, 1), (20, 4), (20, 17), (17, 20), (4, 20), (1, 17), (1, 4)], fill=PAL["STEEL_MID"], outline=PAL["BRASS_MID"])
    draw.line((4, 2, 17, 2), fill=PAL["GOLD_HI"])
    draw.rectangle((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["STEEL_DARK"])
    for cy, main_c, hi_c in ((7, PAL["AMBER"], PAL["WHITE_HI"]), (12, PAL["BRASS_MID"], PAL["GOLD_HI"]), (16, PAL["BRASS_DARK"], PAL["AMBER"])):
        draw.line((5, cy + 2, 10, cy - 2), fill=main_c, width=2)
        draw.line((16, cy + 2, 11, cy - 2), fill=main_c, width=2)
        draw.line((6, cy + 1, 10, cy - 2), fill=hi_c, width=1)
        draw.line((15, cy + 1, 11, cy - 2), fill=hi_c, width=1)
    for rx, ry in ((3, 3), (18, 3), (3, 18), (18, 18)):
        draw.point((rx, ry), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_spinner():
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((2, 2, 19, 19), fill=PAL["BG_DEEP"], outline=PAL["STEEL_MID"])
    draw.rectangle((2, 4, 5, 17), fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    draw.line((3, 5, 3, 16), fill=PAL["GOLD_HI"])
    draw.rectangle((16, 4, 19, 17), fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    draw.line((17, 5, 17, 16), fill=PAL["GOLD_HI"])
    draw.line((5, 10, 16, 10), fill=PAL["STEEL_LIGHT"], width=2)
    draw.line((5, 11, 16, 11), fill=PAL["STEEL_DARK"], width=1)
    draw.polygon([(11, 2), (16, 10), (11, 19), (6, 10)], fill=PAL["VIOLET_MID"], outline=PAL["VIOLET_DARK"])
    draw.polygon([(11, 3), (11, 18), (7, 10)], fill=PAL["VIOLET_BRIGHT"])
    draw.line((11, 4, 11, 17), fill=PAL["VIOLET_HI"], width=1)
    draw.point((10, 7), fill=PAL["WHITE_HI"])
    draw.point((11, 8), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_portal_void():
    size = 36
    img = new_canvas(size, size)
    px = img.load()
    c = (size - 1) / 2.0
    max_r = 16.5
    ramp = (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"])
    for y in range(size):
        for x in range(size):
            dx = x - c
            dy = y - c
            d = math.hypot(dx, dy)
            if d > max_r:
                continue
            ang = math.atan2(dy, dx)
            swirl = math.sin(ang * 3.0 + d * 0.65)
            if d < 2.6:
                px[x, y] = PAL["WHITE_HI"]
            elif d < 5.0:
                px[x, y] = PAL["WHITE_HI"] if swirl > 0.35 else PAL["VIOLET_HI"]
            elif d > 14.5:
                px[x, y] = PAL["VIOLET_DARK"] if swirl > 0.1 else PAL["OUTLINE"]
            else:
                v = (1.0 - d / max_r) * 0.60 + (swirl * 0.5 + 0.5) * 0.45
                v = max(0.0, min(0.999, v))
                idx = int(v * (len(ramp) - 1))
                frac = v * (len(ramp) - 1) - idx
                if idx < len(ramp) - 1 and frac > (bayer2(x, y) + 0.5) / 4.0:
                    idx += 1
                px[x, y] = ramp[idx]
    return img


def gen_hole(rim_dark, rim_bright, glyph_kind):
    img = new_canvas(22, 22)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"])
    draw.arc((1, 1, 20, 20), 195, 345, fill=PAL["STEEL_LIGHT"], width=1)
    draw.ellipse((2, 2, 19, 19), fill=rim_dark)
    draw.arc((2, 2, 19, 19), 185, 355, fill=rim_bright, width=2)
    draw.ellipse((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["OUTLINE"])
    draw.ellipse((5, 6, 16, 17), fill=PAL["OUTLINE"])
    draw.arc((5, 5, 16, 16), 20, 160, fill=rim_dark, width=1)

    if glyph_kind == "shop":
        draw.polygon([(11, 6), (15, 11), (11, 16), (7, 11)], fill=PAL["AMBER"])
        draw.polygon([(11, 7), (13, 11), (11, 14), (9, 11)], fill=PAL["GOLD_HI"])
        draw.point((10, 9), fill=PAL["WHITE_HI"])
    elif glyph_kind == "battle":
        draw.line((7, 7, 14, 14), fill=PAL["CRIMSON"], width=2)
        draw.line((14, 7, 7, 14), fill=PAL["CRIMSON"], width=2)
        draw.line((8, 7, 13, 12), fill=PAL["CRIMSON_HI"], width=1)
        draw.line((13, 7, 8, 12), fill=PAL["CRIMSON_HI"], width=1)
        draw.point((10, 10), fill=PAL["WHITE_HI"])
    elif glyph_kind == "dive":
        draw.polygon([(10, 15), (15, 10), (12, 10), (12, 6), (9, 6), (9, 10), (6, 10)], fill=PAL["CYAN_BRIGHT"])
        draw.line((10, 7, 10, 13), fill=PAL["CYAN_HI"], width=1)
        draw.point((10, 14), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_panel(hi, mid, dark, inner_fill):
    img = new_canvas(24, 24)
    draw = ImageDraw.Draw(img)
    draw.rectangle((0, 0, 23, 23), fill=PAL["OUTLINE"])
    draw.rectangle((1, 1, 22, 22), fill=mid)
    draw.line((1, 1, 21, 1), fill=hi)
    draw.line((1, 1, 1, 21), fill=hi)
    draw.line((1, 22, 22, 22), fill=dark)
    draw.line((22, 1, 22, 22), fill=dark)
    draw.rectangle((4, 4, 19, 19), fill=PAL["OUTLINE"])
    draw.rectangle((5, 5, 18, 18), fill=inner_fill)
    for rx, ry in ((2, 2), (21, 2), (2, 21), (21, 21)):
        draw.point((rx, ry), fill=hi)
    return img


def gen_spark():
    img = new_canvas(8, 8)
    px = img.load()
    for i in range(8):
        px[3, i] = PAL["WHITE_HI"]
        px[4, i] = PAL["WHITE_HI"]
        px[i, 3] = PAL["WHITE_HI"]
        px[i, 4] = PAL["WHITE_HI"]
    soft = (242, 246, 255, 165)
    for dx, dy in ((2, 2), (5, 2), (2, 5), (5, 5)):
        px[dx, dy] = soft
    return img


def gen_ring_shockwave():
    img = new_canvas(32, 32)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 30, 30), outline=PAL["WHITE_HI"], width=2)
    return img


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    os.makedirs(GFX_DIR, exist_ok=True)
    os.makedirs(DATA_DIR, exist_ok=True)

    manifest = []
    save_sprite(manifest, "bg_crypt", gen_bg_crypt())

    bezel_l = gen_bezel_left()
    save_sprite(manifest, "bezel_left", bezel_l)
    save_sprite(manifest, "bezel_right", bezel_l.transpose(Image.Transpose.FLIP_LEFT_RIGHT))

    flip_l = gen_flipper_l()
    save_sprite(manifest, "flipper_l", flip_l)
    save_sprite(manifest, "flipper_r", recolor(flip_l.transpose(Image.Transpose.FLIP_LEFT_RIGHT), CYAN_TO_AMBER))

    save_sprite(manifest, "bumper_cyan_off", gen_bumper(False, False))
    save_sprite(manifest, "bumper_cyan_on", gen_bumper(False, True))
    save_sprite(manifest, "bumper_amber_off", gen_bumper(True, False))
    save_sprite(manifest, "bumper_amber_on", gen_bumper(True, True))

    sling_l = gen_slingshot_l()
    save_sprite(manifest, "slingshot_l", sling_l)
    save_sprite(manifest, "slingshot_r", recolor(sling_l.transpose(Image.Transpose.FLIP_LEFT_RIGHT), CYAN_TO_AMBER))

    save_sprite(manifest, "ball_silver", gen_ball(14, (PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], PAL["WHITE_HI"]), PAL["WHITE_HI"]))
    save_sprite(manifest, "ball_volt",   gen_ball(14, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]), PAL["WHITE_HI"]))
    save_sprite(manifest, "ball_iron",   gen_ball(14, (PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"]), PAL["STEEL_LIGHT"]))
    save_sprite(manifest, "ball_mini",   gen_ball(10, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["WHITE_HI"]), PAL["WHITE_HI"]))

    save_sprite(manifest, "shadow_circle", gen_shadow_circle())

    save_sprite(manifest, "led_off",    gen_led(PAL["BG_TILE"], None))
    save_sprite(manifest, "led_cyan",   gen_led(PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]))
    save_sprite(manifest, "led_amber",  gen_led(PAL["AMBER"], PAL["GOLD_HI"]))
    save_sprite(manifest, "led_violet", gen_led(PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"]))

    save_sprite(manifest, "socket_empty",  gen_socket_empty())
    save_sprite(manifest, "piece_tesla",   gen_piece_tesla())
    save_sprite(manifest, "piece_booster", gen_piece_booster())
    save_sprite(manifest, "piece_spinner", gen_piece_spinner())

    save_sprite(manifest, "portal_void", gen_portal_void())
    save_sprite(manifest, "hole_shop",   gen_hole(PAL["BRASS_DARK"], PAL["AMBER"], "shop"))
    save_sprite(manifest, "hole_battle", gen_hole(PAL["CRIMSON_DARK"], PAL["CRIMSON"], "battle"))
    save_sprite(manifest, "hole_dive",   gen_hole(PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], "dive"))

    save_sprite(manifest, "panel_9slice",      gen_panel(PAL["STEEL_LIGHT"], PAL["STEEL_MID"], PAL["STEEL_DARK"], PAL["BG_SLATE"]))
    save_sprite(manifest, "panel_gold_9slice", gen_panel(PAL["GOLD_HI"], PAL["BRASS_MID"], PAL["BRASS_DARK"], PAL["BG_DEEP"]))

    save_sprite(manifest, "spark",          gen_spark())
    save_sprite(manifest, "ring_shockwave", gen_ring_shockwave())

    if os.path.exists(os.path.join(TOOLS_DIR, "art_bosses_cards.py")):
        import art_bosses_cards
        if hasattr(art_bosses_cards, "generate"):
            art_bosses_cards.generate(manifest)
    if os.path.exists(os.path.join(TOOLS_DIR, "art_ui_icons.py")):
        import art_ui_icons
        if hasattr(art_ui_icons, "generate"):
            art_ui_icons.generate(manifest)
    if os.path.exists(os.path.join(TOOLS_DIR, "art_extras.py")):
        import art_extras
        if hasattr(art_extras, "generate"):
            art_extras.generate(manifest)
    if os.path.exists(os.path.join(TOOLS_DIR, "art_biomes_expansion.py")):
        import art_biomes_expansion
        if hasattr(art_biomes_expansion, "generate"):
            art_biomes_expansion.generate(manifest)
    if os.path.exists(os.path.join(TOOLS_DIR, "art_biomes_wave2.py")):
        import art_biomes_wave2
        if hasattr(art_biomes_wave2, "generate_biomes2"):
            art_biomes_wave2.generate_biomes2()
    if os.path.exists(os.path.join(TOOLS_DIR, "art_content_master.py")):
        import art_content_master
        if hasattr(art_content_master, "generate_content_atlas"):
            art_content_master.generate_content_atlas(make_previews=False)
    if os.path.exists(os.path.join(TOOLS_DIR, "art_cosmetics.py")):
        import art_cosmetics
        if hasattr(art_cosmetics, "generate_cosmetics"):
            art_cosmetics.generate_cosmetics(ROOT_DIR)



    if os.path.exists(os.path.join(TOOLS_DIR, "font_gen.py")):
        import font_gen
        if hasattr(font_gen, "generate"):
            font_gen.generate()

    with open(os.path.join(GFX_DIR, "sprites.t3s"), "w", encoding="ascii", newline="\n") as f:
        f.write("--atlas -f rgba8888 -z auto\n")
        for _, filename, _, _ in manifest:
            f.write(f"../assets/raw/{filename}\n")

    with open(os.path.join(DATA_DIR, "assets_dims.h"), "w", encoding="ascii", newline="\n") as f:
        f.write("#pragma once\n\n")
        f.write("namespace asset_dims {\n")
        f.write("    constexpr int kCardW = 88;\n")
        f.write("    constexpr int kCardH = 112;\n")
        for name, _, w, h in manifest:
            pname = pascal_case(name)
            f.write(f"    constexpr int k{pname}W = {w};\n")
            f.write(f"    constexpr int k{pname}H = {h};\n")
        f.write("}\n")

    print(f"Generated {len(manifest)} sprites.")


if __name__ == "__main__":
    main()






