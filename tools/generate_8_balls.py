import os
import sys
from PIL import Image, ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, new_canvas, draw_outline, draw_sphere

ROOT = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT, "assets", "raw")
T3S_PATH = os.path.join(ROOT, "gfx", "content.t3s")
PREVIEW_PATH = os.path.join(ROOT, "assets", "preview_new_balls.png")


def _px(img, x, y, col):
    if 0 <= x < img.width and 0 <= y < img.height:
        img.putpixel((x, y), col)


def _base_ball(ramp, glint=None):
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.4, ramp)
    if glint is not None:
        _px(img, 4, 4, glint)
        _px(img, 5, 4, glint)
        _px(img, 4, 5, glint)
    return img


def gen_ball_ricochet():
    ramp = (
        (14, 68, 66, 255),
        (24, 134, 122, 255),
        (46, 206, 182, 255),
        (158, 248, 232, 255),
        PAL["WHITE_HI"],
    )
    img = _base_ball(ramp, PAL["WHITE_HI"])
    d = ImageDraw.Draw(img)
    d.line([(3, 9), (6, 6), (8, 8), (10, 4)], fill=PAL["WHITE_HI"], width=1)
    _px(img, 9, 4, PAL["GOLD_HI"])
    _px(img, 10, 5, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ball_merchant():
    ramp = (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"])
    img = _base_ball(ramp, PAL["WHITE_HI"])
    for dx, dy in ((0, -2), (-1, -1), (0, -1), (1, -1), (-2, 0), (-1, 0), (1, 0), (2, 0), (-1, 1), (0, 1), (1, 1), (0, 2)):
        _px(img, 7 + dx, 7 + dy, PAL["CYAN_MID"] if (dx + dy) > 0 else PAL["CYAN_BRIGHT"])
    _px(img, 7, 7, PAL["WHITE_HI"])
    _px(img, 6, 6, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ball_alchemist():
    ramp = (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"])
    img = _base_ball(ramp, PAL["WHITE_HI"])
    for x, y, c in (
        (4, 9, PAL["CYAN_MID"]), (5, 8, PAL["CYAN_BRIGHT"]), (6, 7, PAL["CYAN_HI"]),
        (7, 7, PAL["CYAN_BRIGHT"]), (8, 6, PAL["CYAN_HI"]), (9, 5, PAL["WHITE_HI"]),
        (6, 10, PAL["GOLD_HI"]), (9, 9, PAL["CYAN_BRIGHT"]),
    ):
        _px(img, x, y, c)
    draw_outline(img)
    return img


def gen_ball_architect():
    ramp = (
        (18, 44, 86, 255),
        (34, 86, 152, 255),
        (68, 146, 218, 255),
        (164, 218, 255, 255),
        PAL["WHITE_HI"],
    )
    img = _base_ball(ramp, PAL["WHITE_HI"])
    for x in (4, 5, 6, 7, 8, 9):
        _px(img, x, 7, PAL["GOLD_HI"] if x in (5, 8) else PAL["AMBER"])
    for y in (4, 5, 6, 8, 9):
        _px(img, 7, y, PAL["GOLD_HI"] if y in (5, 8) else PAL["AMBER"])
    _px(img, 7, 7, PAL["WHITE_HI"])
    _px(img, 5, 5, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ball_juggernaut():
    ramp = (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["AMBER"], PAL["WHITE_HI"])
    img = _base_ball(ramp, PAL["GOLD_HI"])
    for x in range(2, 12):
        _px(img, x, 6, PAL["STEEL_LIGHT"])
        _px(img, x, 7, PAL["STEEL_DARK"])
    for rx in (4, 7, 10):
        _px(img, rx, 6, PAL["WHITE_HI"])
        _px(img, rx, 7, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ball_phantom():
    ramp = (PAL["BG_SLATE"], PAL["STEEL_MID"], PAL["CYAN_MID"], PAL["CYAN_HI"], PAL["WHITE_HI"])
    img = _base_ball(ramp, PAL["WHITE_HI"])
    for x, y in ((5, 6), (8, 6)):
        _px(img, x, y, PAL["BG_DEEP"])
        _px(img, x, y + 1, PAL["CYAN_BRIGHT"])
    for x in (4, 6, 8, 10):
        _px(img, x, 10, PAL["VIOLET_HI"])
    for x in (5, 7, 9):
        _px(img, x, 9, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ball_voidwalker():
    ramp = (PAL["BG_DEEP"], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"])
    img = _base_ball(ramp, PAL["VIOLET_HI"])
    for x in range(4, 10):
        _px(img, x, 6, PAL["CYAN_MID"])
        _px(img, x, 7, PAL["CYAN_BRIGHT"])
    for x in (5, 6, 7, 8):
        _px(img, x, 6, PAL["CYAN_HI"])
    _px(img, 6, 6, PAL["WHITE_HI"])
    _px(img, 7, 6, PAL["WHITE_HI"])
    _px(img, 6, 7, PAL["BG_DEEP"])
    _px(img, 7, 7, PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_ball_overdrive():
    ramp = (
        (110, 24, 14, 255),
        (196, 56, 22, 255),
        (246, 126, 32, 255),
        PAL["GOLD_HI"],
        PAL["WHITE_HI"],
    )
    img = _base_ball(ramp, PAL["WHITE_HI"])
    for x, y in ((7, 3), (6, 4), (5, 5), (6, 6), (7, 6), (8, 6), (7, 7), (6, 8), (5, 9), (6, 10)):
        _px(img, x, y, PAL["GOLD_HI"])
    for x, y in ((7, 4), (6, 5), (7, 6), (6, 7), (6, 9)):
        _px(img, x, y, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ball_rainbow():
    bayer2 = ((0, 2), (3, 1))
    bands = [
        PAL["CRIMSON_HI"],
        PAL["AMBER"],
        PAL["GOLD_HI"],
        PAL["CYAN_BRIGHT"],
        PAL["VIOLET_BRIGHT"],
    ]
    dark_bands = [
        PAL["CRIMSON_DARK"],
        PAL["BRASS_DARK"],
        PAL["BRASS_MID"],
        PAL["CYAN_MID"],
        PAL["VIOLET_DARK"],
    ]
    img = new_canvas(14, 14)
    cx, cy, r = 6.5, 6.5, 5.4
    for y in range(14):
        for x in range(14):
            dx, dy = x - cx, y - cy
            d2 = dx * dx + dy * dy
            if d2 <= r * r:
                t = (x + y - 2.0) / 11.0
                idx_f = t * len(bands)
                bi = int(idx_f) % len(bands)
                frac = idx_f - int(idx_f)
                thresh = (bayer2[y & 1][x & 1] + 0.5) / 4.0
                if frac > 0.72 and thresh < 0.75:
                    bi = (bi + 1) % len(bands)
                shade = (dx + dy) / (2.0 * r)
                if shade > 0.42 and (shade > 0.62 or thresh > 0.45):
                    col = dark_bands[bi]
                else:
                    col = bands[bi]
                _px(img, x, y, col)
    _px(img, 4, 4, PAL["WHITE_HI"])
    _px(img, 5, 4, PAL["WHITE_HI"])
    _px(img, 4, 5, PAL["WHITE_HI"])
    _px(img, 9, 9, PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_ball_cluster():
    ramp = (
        PAL["BG_DEEP"],
        PAL["STEEL_DARK"],
        PAL["VIOLET_DARK"],
        PAL["VIOLET_MID"],
        PAL["STEEL_LIGHT"],
    )
    img = _base_ball(ramp, PAL["WHITE_HI"])
    pips = [
        (7, 3, PAL["GOLD_HI"], PAL["WHITE_HI"]),
        (10, 6, PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]),
        (9, 10, PAL["GOLD_HI"], PAL["AMBER"]),
        (4, 10, PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]),
        (3, 6, PAL["VIOLET_HI"], PAL["WHITE_HI"]),
    ]
    for px, py, outer, inner in pips:
        _px(img, px, py, inner)
        if px + 1 < 12 and py < 12:
            _px(img, px + 1, py, outer)
    _px(img, 6, 6, PAL["CYAN_HI"])
    _px(img, 7, 6, PAL["WHITE_HI"])
    _px(img, 6, 7, PAL["VIOLET_BRIGHT"])
    _px(img, 7, 7, PAL["CYAN_BRIGHT"])
    draw_outline(img)
    return img


NEW_BALLS = [
    ("ball_ricochet.png",   gen_ball_ricochet),
    ("ball_merchant.png",   gen_ball_merchant),
    ("ball_alchemist.png",  gen_ball_alchemist),
    ("ball_architect.png",  gen_ball_architect),
    ("ball_juggernaut.png", gen_ball_juggernaut),
    ("ball_phantom.png",    gen_ball_phantom),
    ("ball_voidwalker.png", gen_ball_voidwalker),
    ("ball_overdrive.png",  gen_ball_overdrive),
    ("ball_rainbow.png",    gen_ball_rainbow),
    ("ball_cluster.png",    gen_ball_cluster),
]


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    imgs = []
    for fname, fn in NEW_BALLS:
        im = fn()
        im.save(os.path.join(RAW_DIR, fname))
        imgs.append((fname.replace("ball_", "").replace(".png", "").upper(), im))

    lines = [l.rstrip("\r\n") for l in open(T3S_PATH, "r", encoding="ascii").readlines() if l.strip()]
    existing = set(lines[1:])
    added = 0
    for fname, _ in NEW_BALLS:
        rel = f"../assets/raw/{fname}"
        if rel not in existing:
            lines.append(rel)
            added += 1
    if added > 0:
        with open(T3S_PATH, "w", encoding="ascii", newline="\n") as f:
            f.write("\n".join(lines) + "\n")

    print(f"Generated {len(NEW_BALLS)} upgraded V3 ball PNGs (added {added} to content.t3s).")


if __name__ == "__main__":
    main()
