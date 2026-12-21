import os
import sys
import math
from PIL import Image, ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")


def gen_led_crimson():
    img = new_canvas(10, 10)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 8, 8), fill=PAL["BG_DEEP"])
    draw.ellipse((2, 2, 7, 7), fill=PAL["CRIMSON"])
    draw.point((3, 3), fill=PAL["CRIMSON_HI"])
    draw.point((4, 4), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_icon_3ds():
    w, h = 48, 48
    img = new_canvas(w, h)
    draw = ImageDraw.Draw(img)

    # Solid beveled brass & dark-slate 48x48 Homebrew Launcher icon
    draw.rectangle((0, 0, 47, 47), fill=PAL["OUTLINE"])
    draw.rectangle((1, 1, 46, 46), fill=PAL["BRASS_MID"])
    draw.line((1, 1, 45, 1), fill=PAL["GOLD_HI"])
    draw.line((1, 1, 1, 45), fill=PAL["GOLD_HI"])
    draw.line((1, 46, 46, 46), fill=PAL["BRASS_DARK"])
    draw.line((46, 1, 46, 46), fill=PAL["BRASS_DARK"])
    draw.rectangle((3, 3, 44, 44), fill=PAL["OUTLINE"])
    draw.rectangle((4, 4, 43, 43), fill=PAL["BG_DEEP"])

    # Corner rivets
    for rx, ry in ((2, 2), (45, 2), (2, 45), (45, 45)):
        draw.point((rx, ry), fill=PAL["GOLD_HI"])

    # Subtle radial dithered violet/cyan arcane backdrop
    px = img.load()
    for y in range(4, 44):
        for x in range(4, 44):
            d = math.hypot((x - 23.5) / 20.0, (y - 21.0) / 20.0)
            if d < 0.55 and bayer2(x, y) <= 1:
                px[x, y] = PAL["VIOLET_DARK"]
            elif d < 0.85 and bayer2(x, y) == 0:
                px[x, y] = PAL["BG_SLATE"]

    # Upper mini bumpers (cyan left, amber right)
    draw.ellipse((8, 8, 16, 16), fill=PAL["CYAN_DARK"], outline=PAL["OUTLINE"])
    draw.ellipse((9, 9, 15, 15), fill=PAL["CYAN_BRIGHT"])
    draw.point((11, 11), fill=PAL["WHITE_HI"])

    draw.ellipse((31, 8, 39, 16), fill=PAL["BRASS_DARK"], outline=PAL["OUTLINE"])
    draw.ellipse((32, 9, 38, 15), fill=PAL["AMBER"])
    draw.point((34, 11), fill=PAL["GOLD_HI"])

    # Glowing motion streak behind the hero pinball
    draw.polygon([(21, 19), (28, 24), (17, 35), (14, 32)], fill=PAL["VIOLET_BRIGHT"])
    draw.line((23, 21, 15, 33), fill=PAL["CYAN_HI"], width=2)

    # Miniature cyan (left) & amber (right) flippers at bottom
    draw.polygon([(6, 33), (20, 38), (19, 41), (6, 38)], fill=PAL["CYAN_BRIGHT"], outline=PAL["OUTLINE"])
    draw.line((7, 34, 19, 38), fill=PAL["CYAN_HI"])
    draw.polygon([(41, 33), (27, 38), (28, 41), (41, 38)], fill=PAL["AMBER"], outline=PAL["OUTLINE"])
    draw.line((40, 34, 28, 38), fill=PAL["GOLD_HI"])

    # Hero metallic pinball with crisp dark outline
    ball = new_canvas(w, h)
    draw_sphere(ball, 24.5, 20.5, 7.2, (
        PAL["STEEL_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]
    ))
    ball.putpixel((21, 16), PAL["WHITE_HI"])
    ball.putpixel((22, 16), PAL["WHITE_HI"])
    ball.putpixel((21, 17), PAL["WHITE_HI"])
    draw_outline(ball)
    img = Image.alpha_composite(img, ball)

    # Tiny accent sparks
    for sx, sy, col in ((34, 24, PAL["CYAN_HI"]), (13, 24, PAL["GOLD_HI"]), (24, 9, PAL["WHITE_HI"])):
        img.putpixel((sx, sy), col)

    return img.convert("RGB")


def generate(manifest):
    os.makedirs(RAW_DIR, exist_ok=True)
    led = gen_led_crimson()
    led.save(os.path.join(RAW_DIR, "led_crimson.png"))
    manifest.append(("led_crimson", "led_crimson.png", led.width, led.height))

    # Saved at repo root for devkitPro's 3ds_rules (.smdh Homebrew Launcher icon)
    gen_icon_3ds().save(os.path.join(ROOT_DIR, "icon.png"))
