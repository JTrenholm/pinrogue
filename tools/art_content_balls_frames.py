import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
ASSETS_DIR = os.path.join(ROOT_DIR, "assets")


def _in_ball(x, y, c=6.5, r=5.5):
    return (x - c) ** 2 + (y - c) ** 2 <= r * r


# --- 6 NORMAL-TRACK STARTER BALLS (14x14) ---

def gen_ball_obsidian():
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["OUTLINE"], PAL["BG_DEEP"], PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"]))
    px = img.load()
    # Glowing jagged magma-violet fissure across volcanic shell
    for x, y, col in (
        (4, 3, PAL["VIOLET_MID"]), (5, 4, PAL["CRIMSON"]), (6, 5, PAL["CRIMSON_HI"]),
        (7, 6, PAL["GOLD_HI"]), (6, 7, PAL["CRIMSON"]), (7, 8, PAL["CRIMSON_HI"]),
        (8, 9, PAL["VIOLET_BRIGHT"]), (9, 10, PAL["VIOLET_MID"]),
        (8, 5, PAL["CRIMSON"]), (9, 4, PAL["VIOLET_MID"]),
    ):
        px[x, y] = col
    px[3, 4] = PAL["STEEL_LIGHT"]
    px[4, 4] = PAL["WHITE_HI"]
    draw_outline(img)
    return img


def gen_ball_vampire():
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["OUTLINE"], PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"]))
    px = img.load()
    # Dark shadowed crescent on lower-right + twin pale fang glints
    for y in range(14):
        for x in range(14):
            if _in_ball(x, y) and (x + y > 16) and bayer2(x, y) < 3:
                px[x, y] = PAL["BG_DEEP"]
    px[4, 3] = PAL["WHITE_HI"]
    px[5, 3] = PAL["CRIMSON_HI"]
    px[4, 4] = PAL["WHITE_HI"]
    px[8, 4] = PAL["WHITE_HI"]
    px[8, 5] = PAL["CRIMSON_HI"]
    draw_outline(img)
    return img


def gen_ball_magneto():
    img = new_canvas(14, 14)
    px = img.load()
    # Left pole: magnetic cyan-steel; Right pole: magnetic crimson-steel
    left_img = new_canvas(14, 14)
    right_img = new_canvas(14, 14)
    draw_sphere(left_img, 6.5, 6.5, 5.5, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]))
    draw_sphere(right_img, 6.5, 6.5, 5.5, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"]))
    lpx, rpx = left_img.load(), right_img.load()
    for y in range(14):
        for x in range(14):
            if not _in_ball(x, y):
                continue
            if x < 6:
                px[x, y] = lpx[x, y]
            elif x > 7:
                px[x, y] = rpx[x, y]
            else:
                px[x, y] = PAL["STEEL_LIGHT"] if (y < 6) else PAL["STEEL_DARK"]
    # Bright central polarity spark
    px[6, 6] = PAL["WHITE_HI"]
    px[7, 6] = PAL["GOLD_HI"]
    px[3, 4] = PAL["WHITE_HI"]
    draw_outline(img)
    return img


def gen_ball_plasma():
    img = new_canvas(14, 14)
    px = img.load()
    # Electric violet rim wrapping an incandescent cyan-white plasma core
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - 6.5, y - 6.5)
            if d > 5.5:
                continue
            if d < 2.2:
                px[x, y] = PAL["WHITE_HI"]
            elif d < 3.4:
                px[x, y] = PAL["CYAN_HI"] if (bayer2(x, y) < 3) else PAL["WHITE_HI"]
            elif d < 4.5:
                px[x, y] = PAL["CYAN_BRIGHT"] if (bayer2(x, y) < 2) else PAL["VIOLET_BRIGHT"]
            else:
                px[x, y] = PAL["VIOLET_MID"] if ((x + y) & 1) else PAL["VIOLET_DARK"]
    px[3, 3] = PAL["WHITE_HI"]
    px[10, 4] = PAL["CYAN_HI"]
    px[4, 10] = PAL["CYAN_HI"]
    draw_outline(img)
    return img


def gen_ball_gambler():
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    px = img.load()
    # Roulette-wheel alternating crimson/obsidian inlay ring + crisp ivory center pip
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - 6.5, y - 6.5)
            if 2.4 <= d <= 4.3:
                ang = math.atan2(y - 6.5, x - 6.5)
                sector = int((ang + math.pi) / (math.pi / 3.0))
                px[x, y] = PAL["CRIMSON"] if (sector & 1) else PAL["BG_DEEP"]
            elif d < 2.1:
                px[x, y] = PAL["WHITE_HI"] if (x + y < 14) else PAL["GOLD_HI"]
    px[4, 3] = PAL["WHITE_HI"]
    draw_outline(img)
    return img


def gen_ball_reaper():
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["BG_DEEP"], PAL["BG_SLATE"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], PAL["WHITE_HI"]))
    px = img.load()
    # Spectral skull-mask band + twin glowing crimson soul eyes
    for y in range(8, 12):
        for x in range(4, 10):
            if _in_ball(x, y) and bayer2(x, y) < 2:
                px[x, y] = PAL["BG_DEEP"]
    px[4, 6] = PAL["BG_DEEP"]
    px[5, 6] = PAL["CRIMSON_HI"]
    px[8, 6] = PAL["CRIMSON_HI"]
    px[9, 6] = PAL["BG_DEEP"]
    px[4, 7] = PAL["CRIMSON"]
    px[9, 7] = PAL["CRIMSON"]
    px[5, 3] = PAL["WHITE_HI"]
    px[6, 3] = PAL["WHITE_HI"]
    draw_outline(img)
    return img


# --- 4 HARD-MODE-ONLY APEX BALLS (14x14) ---

def gen_ball_sovereign():
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    px = img.load()
    # Royal crimson-gold equatorial band + radiant 4-point star glint
    for x in range(2, 12):
        if _in_ball(x, 7):
            px[x, 7] = PAL["CRIMSON"]
        if _in_ball(x, 8):
            px[x, 8] = PAL["CRIMSON_DARK"]
    for sx, sy in ((5, 4), (5, 3), (5, 5), (4, 4), (6, 4)):
        px[sx, sy] = PAL["WHITE_HI"]
    px[6, 7] = PAL["GOLD_HI"]
    px[7, 7] = PAL["WHITE_HI"]
    draw_outline(img)
    return img


def gen_ball_antimatter():
    img = new_canvas(14, 14)
    px = img.load()
    # Pitch-black singularity core ringed by an inverted violet-to-cyan event horizon
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - 6.5, y - 6.5)
            if d > 5.5:
                continue
            if d < 2.8:
                px[x, y] = PAL["OUTLINE"]
            elif d < 3.9:
                px[x, y] = PAL["VIOLET_HI"] if (x + y < 13) else PAL["VIOLET_BRIGHT"]
            elif d < 4.9:
                px[x, y] = PAL["CYAN_BRIGHT"] if (x + y < 13) else PAL["VIOLET_MID"]
            else:
                px[x, y] = PAL["CYAN_HI"] if (x < 6 and y < 6) else PAL["VIOLET_DARK"]
    px[4, 4] = PAL["WHITE_HI"]
    px[9, 9] = PAL["CYAN_HI"]
    draw_outline(img)
    return img


def gen_ball_chrono():
    img = new_canvas(14, 14)
    px = img.load()
    # Brass clockwork rim encircling a translucent cyan-glass core with clock hands
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - 6.5, y - 6.5)
            if d > 5.5:
                continue
            if d >= 4.4:
                px[x, y] = PAL["GOLD_HI"] if (x + y < 13) else PAL["BRASS_MID"]
            elif d >= 3.2:
                px[x, y] = PAL["CYAN_MID"] if (bayer2(x, y) < 2) else PAL["CYAN_DARK"]
            else:
                px[x, y] = PAL["CYAN_BRIGHT"] if (x + y < 13) else PAL["CYAN_MID"]
    # Crisp glass highlight arc + tiny gold clock hands
    px[4, 4] = PAL["WHITE_HI"]
    px[5, 3] = PAL["CYAN_HI"]
    px[6, 6] = PAL["GOLD_HI"]
    px[6, 4] = PAL["WHITE_HI"]
    px[6, 5] = PAL["WHITE_HI"]
    px[7, 6] = PAL["GOLD_HI"]
    px[8, 6] = PAL["AMBER"]
    draw_outline(img)
    return img


def gen_ball_bloodstar():
    img = new_canvas(14, 14)
    px = img.load()
    # Dark iron eclipse shell cracking open with a blazing crimson-gold supernova core
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - 6.5, y - 6.5)
            if d > 5.5:
                continue
            if d < 2.2:
                px[x, y] = PAL["WHITE_HI"] if (x + y < 14) else PAL["GOLD_HI"]
            elif d < 3.6:
                px[x, y] = PAL["AMBER"] if (bayer2(x, y) < 2) else PAL["CRIMSON_HI"]
            elif d < 4.7:
                px[x, y] = PAL["CRIMSON"] if (bayer2(x, y) < 3) else PAL["CRIMSON_DARK"]
            else:
                px[x, y] = PAL["STEEL_DARK"] if ((x ^ y) & 1) else PAL["CRIMSON_DARK"]
    # 4 cardinal flare spikes breaking through the crust
    for fx, fy in ((6, 2), (7, 2), (2, 6), (11, 7), (6, 11)):
        px[fx, fy] = PAL["GOLD_HI"]
    draw_outline(img)
    return img


# --- 6 REUSABLE COMPOSABLE CARD FRAMES ---

def _fill_dither_rect(img, x0, y0, x1, y1, c_base, c_pat, mode):
    px = img.load()
    cx = (x0 + x1) * 0.5
    cy = (y0 + y1) * 0.5
    rx = max(1.0, (x1 - x0) * 0.5)
    ry = max(1.0, (y1 - y0) * 0.5)
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            px[x, y] = c_base
            if mode == "volt":
                if ((x + y) % 8 == 0) and bayer2(x, y) == 0:
                    px[x, y] = c_pat
            elif mode == "swarm":
                if ((x % 6 == 0) or (y % 6 == 0)) and bayer2(x, y) == 0:
                    px[x, y] = c_pat
            elif mode == "kinetic":
                if ((x - y) % 7 == 0) and (bayer2(x, y) & 1) == 0:
                    px[x, y] = c_pat
            elif mode == "greed":
                if ((abs(x - int(cx)) + abs(y - int(cy))) % 9 == 0) and bayer2(x, y) == 0:
                    px[x, y] = c_pat
            elif mode == "cursed":
                nd = math.hypot((x - cx) / rx, (y - cy) / ry)
                if nd > 0.72 and bayer2(x, y) < 2:
                    px[x, y] = c_pat
            elif mode == "apex":
                hsh = (x * 73856093 ^ y * 19349663) & 127
                if hsh == 0:
                    px[x, y] = PAL["GOLD_HI"]
                elif hsh < 4:
                    px[x, y] = c_pat


def gen_composable_card_frame(w, h, style):
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)

    palettes = {
        "volt":    (PAL["CYAN_HI"],     PAL["CYAN_BRIGHT"],   PAL["CYAN_DARK"],    PAL["CYAN_DARK"],    PAL["BG_DEEP"], PAL["CYAN_MID"]),
        "swarm":   (PAL["VIOLET_HI"],   PAL["VIOLET_BRIGHT"], PAL["VIOLET_DARK"],  PAL["VIOLET_DARK"],  PAL["BG_DEEP"], PAL["VIOLET_MID"]),
        "kinetic": (PAL["STEEL_LIGHT"], PAL["STEEL_MID"],     PAL["STEEL_DARK"],   PAL["BG_SLATE"],     PAL["BG_DEEP"], PAL["GOLD_HI"]),
        "greed":   (PAL["GOLD_HI"],     PAL["AMBER"],         PAL["BRASS_DARK"],   PAL["BRASS_DARK"],   PAL["BG_DEEP"], PAL["GOLD_HI"]),
        "cursed":  (PAL["CRIMSON_HI"],  PAL["CRIMSON"],       PAL["CRIMSON_DARK"], PAL["CRIMSON_DARK"], PAL["BG_DEEP"], PAL["CRIMSON_HI"]),
        "apex":    (PAL["GOLD_HI"],     PAL["AMBER"],         PAL["CRIMSON_DARK"], PAL["VIOLET_DARK"],  PAL["BG_DEEP"], PAL["WHITE_HI"]),
    }
    hi, mid, dk, pat, win_bg, accent = palettes[style]

    # Outer dark outline + 3px beveled metallic/archetype body
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["OUTLINE"])
    d.rectangle((1, 1, w - 2, h - 2), fill=mid)
    d.line((1, 1, w - 2, 1), fill=hi)
    d.line((1, 1, 1, h - 2), fill=hi)
    d.line((2, 2, w - 3, 2), fill=hi if style == "apex" else mid)
    d.line((1, h - 2, w - 2, h - 2), fill=dk)
    d.line((w - 2, 1, w - 2, h - 2), fill=dk)
    d.rectangle((3, 3, w - 4, h - 4), fill=PAL["STEEL_DARK"] if style != "apex" else PAL["CRIMSON_DARK"])

    # Upper Art Window (leaves roomy centered slot for 2x-scaled 20x20 icons)
    art_y0 = 6
    art_y1 = int(h * 0.54)
    d.rectangle((5, art_y0 - 1, w - 6, art_y1 + 1), fill=PAL["OUTLINE"])
    _fill_dither_rect(img, 6, art_y0, w - 7, art_y1, win_bg, pat, style)
    # Recessed inner bevel on art window
    d.line((6, art_y0, w - 7, art_y0), fill=PAL["OUTLINE"])
    d.line((6, art_y0, 6, art_y1), fill=PAL["OUTLINE"])
    d.line((6, art_y1, w - 7, art_y1), fill=dk)
    d.line((w - 7, art_y0, w - 7, art_y1), fill=dk)

    # Subtle center framing cross-ticks inside the art window
    cx = w // 2
    cy = (art_y0 + art_y1) // 2
    d.rectangle((cx - 23, cy - 23, cx - 20, cy - 23), fill=dk)
    d.rectangle((cx - 23, cy - 23, cx - 23, cy - 20), fill=dk)
    d.rectangle((cx + 20, cy - 23, cx + 23, cy - 23), fill=dk)
    d.rectangle((cx + 23, cy - 23, cx + 23, cy - 20), fill=dk)
    d.rectangle((cx - 23, cy + 23, cx - 20, cy + 23), fill=dk)
    d.rectangle((cx - 23, cy + 20, cx - 23, cy + 23), fill=dk)
    d.rectangle((cx + 20, cy + 23, cx + 23, cy + 23), fill=dk)
    d.rectangle((cx + 23, cy + 20, cx + 23, cy + 23), fill=dk)

    # Divider rail between art window and label/charge plate
    div_y = art_y1 + 3
    d.line((4, div_y, w - 5, div_y), fill=mid)
    d.line((cx - 10, div_y, cx + 10, div_y), fill=hi)

    # Lower Name + Charge Plate (clean dark slate for zero-glare PixelFont text)
    plate_y0 = div_y + 2
    plate_y1 = h - 6
    d.rectangle((5, plate_y0 - 1, w - 6, plate_y1 + 1), fill=PAL["OUTLINE"])
    d.rectangle((6, plate_y0, w - 7, plate_y1), fill=PAL["BG_SLATE"])
    d.line((6, plate_y0, w - 7, plate_y0), fill=PAL["BG_DEEP"])
    d.line((6, plate_y1, w - 7, plate_y1), fill=PAL["BG_EDGE"])

    # Archetype-signature corner metalwork & top crest
    corners = ((2, 2), (w - 6, 2), (2, h - 6), (w - 6, h - 6))
    if style == "volt":
        for bx, by in corners:
            d.rectangle((bx, by, bx + 3, by + 3), fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"])
        d.line((cx - 6, 2, cx - 1, 2), fill=PAL["WHITE_HI"])
        d.line((cx + 1, 2, cx + 6, 2), fill=PAL["WHITE_HI"])
    elif style == "swarm":
        for bx, by in corners:
            d.rectangle((bx, by, bx + 3, by + 3), fill=PAL["STEEL_DARK"], outline=PAL["VIOLET_HI"])
            d.point((bx + 1, by + 1), fill=PAL["WHITE_HI"])
        for px_dot in (cx - 6, cx, cx + 6):
            d.rectangle((px_dot - 1, 1, px_dot + 1, 3), fill=PAL["VIOLET_HI"])
    elif style == "kinetic":
        # Heavy brass-bolted armor corner caps
        for bx, by in corners:
            d.rectangle((bx - 1, by - 1, bx + 4, by + 4), fill=PAL["BRASS_MID"], outline=PAL["OUTLINE"])
            d.rectangle((bx, by, bx + 2, by + 2), fill=PAL["GOLD_HI"])
        d.rectangle((cx - 9, 1, cx + 9, 3), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    elif style == "greed":
        for bx, by in corners:
            d.polygon([(bx + 2, by - 1), (bx + 4, by + 1), (bx + 2, by + 4), (bx - 1, by + 1)], fill=PAL["GOLD_HI"])
        d.polygon([(cx, 0), (cx + 5, 3), (cx, 5), (cx - 5, 3)], fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
    elif style == "cursed":
        # Sharp crimson corner barbs + top blood-rune triangle
        for bx, by in corners:
            d.rectangle((bx, by, bx + 3, by + 3), fill=PAL["OUTLINE"], outline=PAL["CRIMSON_HI"])
            d.point((bx + 1, by + 1), fill=PAL["CRIMSON"])
        d.polygon([(cx, 0), (cx + 6, 4), (cx - 6, 4)], fill=PAL["CRIMSON"], outline=PAL["CRIMSON_HI"])
        d.point((cx, 2), fill=PAL["WHITE_HI"])
    elif style == "apex":
        # Hard-Mode Sovereign double-gold crown crest + radiant 4 corners
        for bx, by in corners:
            d.rectangle((bx - 1, by - 1, bx + 4, by + 4), fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
            d.point((bx + 1, by + 1), fill=PAL["WHITE_HI"])
        d.polygon([(cx - 10, 4), (cx - 7, 0), (cx - 3, 3), (cx, 0), (cx + 3, 3), (cx + 7, 0), (cx + 10, 4)],
                  fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
        d.point((cx, 2), fill=PAL["CRIMSON_HI"])
        d.rectangle((cx - 2, div_y - 1, cx + 2, div_y + 1), fill=PAL["WHITE_HI"])

    return img


BALL_BUILDERS = (
    ("ball_obsidian",   "01 OBSIDIAN",         gen_ball_obsidian),
    ("ball_vampire",    "02 VAMPIRE",          gen_ball_vampire),
    ("ball_magneto",    "03 MAGNETO",          gen_ball_magneto),
    ("ball_plasma",     "04 PLASMA",           gen_ball_plasma),
    ("ball_gambler",    "05 GAMBLER",          gen_ball_gambler),
    ("ball_reaper",     "06 REAPER",           gen_ball_reaper),
    ("ball_sovereign",  "07 SOVEREIGN [HARD]", gen_ball_sovereign),
    ("ball_antimatter", "08 ANTIMATTER [HARD]",gen_ball_antimatter),
    ("ball_chrono",     "09 CHRONO [HARD]",    gen_ball_chrono),
    ("ball_bloodstar",  "10 BLOODSTAR [HARD]", gen_ball_bloodstar),
)

FRAME_SPECS = (
    ("frame_card_volt",    "F1 VOLT",        "volt"),
    ("frame_card_swarm",   "F2 SWARM",       "swarm"),
    ("frame_card_kinetic", "F3 KINETIC",     "kinetic"),
    ("frame_card_greed",   "F4 GREED",       "greed"),
    ("frame_card_cursed",  "F5 CURSED",      "cursed"),
    ("frame_card_apex",    "F6 APEX [HARD]", "apex"),
)


def _card_dims():
    cw, ch = 88, 110
    ref = os.path.join(RAW_DIR, "card_volt.png")
    if os.path.exists(ref):
        with Image.open(ref) as r:
            cw, ch = r.size
    return cw, ch


def generate(content_manifest):
    os.makedirs(RAW_DIR, exist_ok=True)
    balls_out = []
    for name, label, fn in BALL_BUILDERS:
        img = fn()
        fn_png = f"{name}.png"
        img.save(os.path.join(RAW_DIR, fn_png))
        content_manifest.append((name, fn_png, img.width, img.height))
        balls_out.append((label, img))

    cw, ch = _card_dims()
    frames_out = []
    for name, label, style in FRAME_SPECS:
        img = gen_composable_card_frame(cw, ch, style)
        fn_png = f"{name}.png"
        img.save(os.path.join(RAW_DIR, fn_png))
        content_manifest.append((name, fn_png, img.width, img.height))
        frames_out.append((label, img))
    return balls_out, frames_out


def save_contact_sheet(balls_out, frames_out, out_path):
    b_scale, f_scale = 6, 2
    b_cols, f_cols = 5, 3
    bw, bh = 14 * b_scale + 36, 14 * b_scale + 38
    fw_raw, fh_raw = frames_out[0][1].size
    fw, fh = fw_raw * f_scale + 28, fh_raw * f_scale + 36

    total_w = max(b_cols * bw, f_cols * fw) + 24
    balls_h = 2 * bh + 28
    frames_h = 2 * fh + 28
    sheet = Image.new("RGBA", (total_w, balls_h + frames_h + 24), PAL["BG_DEEP"])
    d = ImageDraw.Draw(sheet)

    d.text((14, 8), "STARTER BALLS (6X ZOOM - 14X14 NATIVE)", fill=PAL["CYAN_HI"])
    for i, (label, img) in enumerate(balls_out):
        c, r = i % b_cols, i // b_cols
        x0 = 12 + c * bw
        y0 = 26 + r * bh
        is_hard = "[HARD]" in label
        d.rectangle((x0 + 3, y0 + 3, x0 + bw - 4, y0 + bh - 4),
                    fill=PAL["BG_SLATE"], outline=PAL["CRIMSON"] if is_hard else PAL["STEEL_MID"])
        z = img.resize((14 * b_scale, 14 * b_scale), Image.NEAREST)
        sheet.alpha_composite(z, (x0 + (bw - 14 * b_scale) // 2, y0 + 10))
        d.text((x0 + 8, y0 + 14 * b_scale + 16), label, fill=PAL["CRIMSON_HI"] if is_hard else PAL["GOLD_HI"])

    fy_base = balls_h + 18
    d.text((14, fy_base - 14), f"COMPOSABLE CARD FRAMES (2X ZOOM - {fw_raw}X{fh_raw} NATIVE)", fill=PAL["CYAN_HI"])
    for i, (label, img) in enumerate(frames_out):
        c, r = i % f_cols, i // f_cols
        x0 = 12 + c * fw
        y0 = fy_base + 6 + r * fh
        is_hard = "[HARD]" in label
        d.rectangle((x0 + 3, y0 + 3, x0 + fw - 4, y0 + fh - 4),
                    fill=PAL["BG_SLATE"], outline=PAL["GOLD_HI"] if is_hard else PAL["STEEL_MID"])
        z = img.resize((fw_raw * f_scale, fh_raw * f_scale), Image.NEAREST)
        sheet.alpha_composite(z, (x0 + (fw - fw_raw * f_scale) // 2, y0 + 8))
        d.text((x0 + 14, y0 + fh_raw * f_scale + 14), label, fill=PAL["CRIMSON_HI"] if is_hard else PAL["GOLD_HI"])

    sheet.save(out_path)


if __name__ == "__main__":
    m = []
    balls, frames = generate(m)
    preview = os.path.join(ASSETS_DIR, "preview_batch2_balls_frames.png")
    save_contact_sheet(balls, frames, preview)
    print(f"Generated {len(balls)} balls + {len(frames)} card frames + preview: {preview}")
