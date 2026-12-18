import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
RAW_DIR = os.path.join(os.path.dirname(TOOLS_DIR), "assets", "raw")


def _save(manifest, name, img):
    fn = f"{name}.png"
    img.save(os.path.join(RAW_DIR, fn))
    manifest.append((name, fn, img.width, img.height))


def _apply_board_frame(img, divider_hi):
    w, h = img.size
    draw = ImageDraw.Draw(img)
    draw.rectangle((237, 48, 255, h - 1), fill=PAL["BG_DEEP"])
    for sy in range(304, 372, 6):
        draw.line((240, sy, 252, sy), fill=PAL["STEEL_DARK"], width=1)
    draw.rectangle((232, 52, 236, h - 1), fill=PAL["STEEL_DARK"])
    draw.line((232, 52, 232, h - 1), fill=divider_hi)
    draw.line((236, 52, 236, h - 1), fill=PAL["OUTLINE"])

    ao = new_canvas(w, h)
    ad = ImageDraw.Draw(ao)
    ad.rectangle((0, 0, 5, h - 1), fill=(7, 9, 15, 125))
    ad.rectangle((6, 0, 9, h - 1), fill=(7, 9, 15, 55))
    ad.rectangle((254, 0, w - 1, h - 1), fill=(7, 9, 15, 125))
    ad.rectangle((0, 0, w - 1, 7), fill=(7, 9, 15, 105))
    ad.rectangle((0, 352, 231, 366), fill=(7, 9, 15, 60))
    ad.rectangle((0, 367, 231, h - 1), fill=(7, 9, 15, 135))
    return Image.alpha_composite(img, ao)


def gen_bg_foundry():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 28):
        for x in range(0, 232, 28):
            d.rectangle((x + 1, y + 1, min(231, x + 26), min(h - 1, y + 26)), fill=PAL["STEEL_DARK"])
            d.line((x + 1, y + 1, min(231, x + 26), y + 1), fill=PAL["BG_EDGE"])
            d.point((x + 3, y + 3), fill=PAL["BRASS_DARK"])
            d.point((min(230, x + 24), y + 3), fill=PAL["BRASS_DARK"])
    for gx, gy, gr in ((76, 134, 24), (162, 134, 24), (119, 212, 30)):
        d.ellipse((gx - gr, gy - gr, gx + gr, gy + gr), fill=PAL["BG_DEEP"], outline=PAL["BRASS_DARK"], width=2)
        for i in range(8):
            a = i * math.pi / 4.0
            d.line((gx, gy, int(gx + math.cos(a) * gr), int(gy + math.sin(a) * gr)), fill=PAL["BG_SLATE"], width=2)
        d.ellipse((gx - 7, gy - 7, gx + 7, gy + 7), fill=PAL["BRASS_DARK"])
    for cx in (46, 192):
        d.rectangle((cx - 8, 90, cx + 8, 250), fill=PAL["BG_DEEP"], outline=PAL["BRASS_DARK"])
        for cy in range(98, 246, 12):
            d.line((cx - 5, cy + 4, cx, cy), fill=PAL["BRASS_MID"], width=1)
            d.line((cx + 5, cy + 4, cx, cy), fill=PAL["BRASS_MID"], width=1)
    d.arc((10, 8, 232, 186), start=180, end=360, fill=PAL["BRASS_DARK"], width=3)
    return _apply_board_frame(img, PAL["AMBER"])


def gen_bg_casino():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 24):
        for x in range(0, 232, 24):
            cx, cy = x + 12, y + 12
            fill = PAL["BG_SLATE"] if ((x // 24 + y // 24) & 1) == 0 else PAL["BG_TILE"]
            d.polygon([(cx, cy - 11), (cx + 11, cy), (cx, cy + 11), (cx - 11, cy)], fill=fill)
            d.point((cx, cy), fill=PAL["VIOLET_DARK"])
    d.ellipse((63, 122, 175, 234), fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"], width=2)
    d.ellipse((74, 133, 164, 223), outline=PAL["VIOLET_MID"], width=2)
    for i in range(12):
        a = i * math.pi / 6.0
        col = PAL["CRIMSON_DARK"] if (i & 1) else PAL["VIOLET_DARK"]
        d.line((119, 178, int(119 + math.cos(a) * 53), int(178 + math.sin(a) * 53)), fill=col, width=2)
    d.ellipse((106, 165, 132, 191), fill=PAL["BRASS_DARK"], outline=PAL["GOLD_HI"])
    for x in (36, 202):
        d.line((x, 60, x, 310), fill=PAL["VIOLET_DARK"], width=2)
    d.arc((12, 10, 230, 184), start=180, end=360, fill=PAL["VIOLET_MID"], width=2)
    return _apply_board_frame(img, PAL["VIOLET_HI"])


def gen_bg_void():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    px = img.load()
    for y in range(h):
        for x in range(232):
            dist = math.hypot(x - 119, y - 165)
            if dist < 110 and bayer2(x, y) == 0:
                px[x, y] = PAL["BG_SLATE"]
            hsh = (x * 374761393 + y * 668265263) & 0xFFFF
            if hsh < 24:
                px[x, y] = PAL["CYAN_HI"] if (hsh & 1) else PAL["VIOLET_HI"]
            elif hsh < 68:
                px[x, y] = PAL["STEEL_MID"]
    for r, col in ((96, PAL["BG_EDGE"]), (68, PAL["VIOLET_DARK"]), (40, PAL["CYAN_DARK"])):
        d.ellipse((119 - r, 165 - r, 119 + r, 165 + r), outline=col, width=1)
    d.line((28, 165, 210, 165), fill=PAL["BG_TILE"], width=1)
    d.line((119, 44, 119, 326), fill=PAL["BG_TILE"], width=1)
    d.line((44, 90, 194, 240), fill=PAL["VIOLET_DARK"], width=1)
    d.line((194, 90, 44, 240), fill=PAL["VIOLET_DARK"], width=1)
    return _apply_board_frame(img, PAL["CYAN_HI"])


def gen_bg_cosmic():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for row in range(0, h // 18 + 2):
        for col in range(0, 12):
            cx = col * 22 + (11 if (row & 1) else 0)
            cy = row * 18
            pts = [(cx + int(math.cos(i * math.pi / 3) * 10),
                    cy + int(math.sin(i * math.pi / 3) * 10)) for i in range(6)]
            d.polygon(pts, fill=PAL["BG_SLATE"], outline=PAL["BG_TILE"])
    for sx, sy in ((20, 60), (218, 60), (20, 290), (218, 290), (119, 40), (119, 330)):
        d.line((sx, sy, 119, 170), fill=PAL["CRIMSON_DARK"], width=3)
        d.line((sx, sy, 119, 170), fill=PAL["BRASS_DARK"], width=1)
    d.ellipse((84, 135, 154, 205), fill=PAL["BG_DEEP"], outline=PAL["CRIMSON_DARK"], width=3)
    d.ellipse((98, 149, 140, 191), outline=PAL["BRASS_MID"], width=2)
    d.ellipse((111, 162, 127, 178), fill=PAL["CRIMSON_DARK"], outline=PAL["GOLD_HI"])
    return _apply_board_frame(img, PAL["CRIMSON_HI"])


def gen_boss_tin_warden():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 14, 13, 36), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((34, 14, 43, 36), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.polygon([(14, 7), (33, 7), (38, 16), (36, 38), (24, 43), (11, 38), (9, 16)], fill=PAL["STEEL_MID"])
    d.polygon([(17, 11), (30, 11), (33, 34), (24, 39), (14, 34)], fill=PAL["STEEL_DARK"])
    d.rectangle((14, 18, 33, 23), fill=PAL["BG_DEEP"])
    d.rectangle((16, 19, 31, 22), fill=PAL["CYAN_BRIGHT"])
    d.line((18, 20, 29, 20), fill=PAL["WHITE_HI"])
    d.polygon([(20, 4), (24, 10), (27, 4)], fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_boss_brass_leviathan():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.polygon([(8, 12), (24, 4), (39, 12), (43, 28), (34, 41), (13, 41), (4, 28)], fill=PAL["BRASS_MID"])
    d.polygon([(12, 15), (24, 9), (35, 15), (37, 27), (24, 34), (10, 27)], fill=PAL["BRASS_DARK"])
    draw_sphere(img, 24, 21, 7.5, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    for tx in (14, 20, 26, 32):
        d.polygon([(tx, 33), (tx + 3, 40), (tx + 5, 33)], fill=PAL["WHITE_HI"])
    d.rectangle((12, 14, 17, 17), fill=PAL["CYAN_HI"])
    d.rectangle((30, 14, 35, 17), fill=PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_boss_croupier():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.polygon([(24, 5), (39, 18), (42, 41), (6, 41), (9, 18)], fill=PAL["VIOLET_DARK"])
    d.polygon([(24, 8), (35, 20), (35, 38), (13, 38), (13, 20)], fill=PAL["VIOLET_MID"])
    d.ellipse((15, 14, 33, 31), fill=PAL["BG_DEEP"])
    d.rectangle((18, 21, 22, 24), fill=PAL["GOLD_HI"])
    d.rectangle((26, 21, 30, 24), fill=PAL["GOLD_HI"])
    for cx, cy, col in ((6, 10, PAL["CRIMSON"]), (35, 10, PAL["CYAN_BRIGHT"])):
        d.rectangle((cx, cy, cx + 7, cy + 10), fill=PAL["WHITE_HI"], outline=col)
        d.point((cx + 3, cy + 5), fill=col)
    draw_outline(img)
    return img


def gen_boss_astral_weaver():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.ellipse((3, 13, 44, 34), outline=PAL["CYAN_BRIGHT"], width=2)
    d.ellipse((13, 3, 34, 44), outline=PAL["VIOLET_BRIGHT"], width=2)
    draw_sphere(img, 24, 24, 11, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["CYAN_MID"], PAL["CYAN_HI"]))
    d.ellipse((19, 19, 28, 28), fill=PAL["BG_DEEP"])
    d.ellipse((21, 21, 26, 26), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_boss_cosmic_core():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    for ang_deg in range(0, 360, 45):
        a = math.radians(ang_deg)
        d.line((24, 24, int(24 + math.cos(a) * 21), int(24 + math.sin(a) * 21)), fill=PAL["GOLD_HI"], width=3)
    d.ellipse((7, 7, 40, 40), fill=PAL["STEEL_DARK"], outline=PAL["AMBER"], width=2)
    draw_sphere(img, 24, 24, 12, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    d.ellipse((21, 21, 26, 26), fill=PAL["BG_DEEP"])
    d.point((23, 23), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_or_hazard(kind):
    sz = 26 if kind.startswith("hazard") else 22
    img = new_canvas(sz, sz)
    d = ImageDraw.Draw(img)
    c = sz // 2
    if kind == "piece_sawblade":
        for i in range(8):
            a = i * math.pi / 4.0
            d.line((c, c, int(c + math.cos(a) * 9), int(c + math.sin(a) * 9)), fill=PAL["STEEL_LIGHT"], width=3)
        d.ellipse((5, 5, sz - 6, sz - 6), fill=PAL["CRIMSON"], outline=PAL["WHITE_HI"])
        d.ellipse((9, 9, sz - 10, sz - 10), fill=PAL["BG_DEEP"])
    elif kind == "piece_grav_well":
        d.ellipse((2, 2, sz - 3, sz - 3), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_HI"])
        d.ellipse((5, 5, sz - 6, sz - 6), outline=PAL["CYAN_BRIGHT"])
        d.ellipse((8, 8, sz - 9, sz - 9), fill=PAL["OUTLINE"])
        d.point((c, c), fill=PAL["WHITE_HI"])
    elif kind == "piece_coin_mint":
        d.ellipse((2, 2, sz - 3, sz - 3), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
        d.ellipse((5, 5, sz - 6, sz - 6), fill=PAL["AMBER"])
        d.rectangle((9, 6, 12, 15), fill=PAL["GOLD_HI"])
    elif kind == "hazard_gear":
        for i in range(8):
            a = i * math.pi / 4.0
            tx, ty = int(c + math.cos(a) * 10), int(c + math.sin(a) * 10)
            d.rectangle((tx - 2, ty - 2, tx + 2, ty + 2), fill=PAL["BRASS_MID"])
        d.ellipse((4, 4, sz - 5, sz - 5), fill=PAL["STEEL_MID"], outline=PAL["GOLD_HI"])
        d.ellipse((9, 9, sz - 10, sz - 10), fill=PAL["BG_DEEP"])
    else:  # hazard_warp
        d.ellipse((2, 2, sz - 3, sz - 3), fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"], width=2)
        d.ellipse((6, 6, sz - 7, sz - 7), fill=PAL["VIOLET_MID"], outline=PAL["WHITE_HI"])
        d.ellipse((10, 10, sz - 11, sz - 11), fill=PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_card_frame(w, h, border_hi, border_mid, border_dark, emblem):
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["OUTLINE"])
    d.rectangle((1, 1, w - 2, h - 2), fill=border_mid)
    d.line((1, 1, w - 2, 1), fill=border_hi)
    d.line((1, 1, 1, h - 2), fill=border_hi)
    d.line((1, h - 2, w - 2, h - 2), fill=border_dark)
    d.line((w - 2, 1, w - 2, h - 2), fill=border_dark)
    art_h = int(h * 0.56)
    d.rectangle((4, 4, w - 5, art_h), fill=PAL["BG_DEEP"], outline=border_dark)
    d.rectangle((4, art_h + 3, w - 5, h - 5), fill=PAL["BG_SLATE"], outline=border_dark)
    cx, cy = w // 2, (4 + art_h) // 2
    if emblem == "overclock":
        d.ellipse((cx - 18, cy - 18, cx + 18, cy + 18), outline=PAL["CYAN_BRIGHT"], width=2)
        d.polygon([(cx + 2, cy - 15), (cx - 10, cy + 2), (cx, cy + 2), (cx - 4, cy + 15), (cx + 10, cy - 2), (cx, cy - 2)], fill=PAL["GOLD_HI"])
    elif emblem == "aegis":
        d.polygon([(cx, cy - 18), (cx + 16, cy - 10), (cx + 13, cy + 8), (cx, cy + 18), (cx - 13, cy + 8), (cx - 16, cy - 10)], fill=PAL["STEEL_MID"], outline=PAL["CYAN_HI"])
        d.line((cx, cy - 12, cx, cy + 12), fill=PAL["CYAN_BRIGHT"], width=3)
    elif emblem == "gold":
        for ox, oy, r in ((-10, 4, 11), (10, 4, 11), (0, -6, 13)):
            draw_sphere(img, cx + ox, cy + oy, r, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    elif emblem == "nova":
        for i in range(8):
            a = i * math.pi / 4.0
            d.line((cx, cy, int(cx + math.cos(a) * 20), int(cy + math.sin(a) * 20)), fill=PAL["CRIMSON_HI"], width=3)
        draw_sphere(img, cx, cy, 11, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["WHITE_HI"]))
    elif emblem == "turret":
        d.rectangle((cx - 14, cy + 4, cx + 14, cy + 14), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
        d.ellipse((cx - 10, cy - 8, cx + 10, cy + 8), fill=PAL["VIOLET_MID"], outline=PAL["VIOLET_HI"])
        d.rectangle((cx - 3, cy - 20, cx + 3, cy - 4), fill=PAL["GOLD_HI"])
    else:  # cursed_pact
        d.polygon([(cx, cy - 17), (cx + 16, cy + 14), (cx - 16, cy + 14)], fill=PAL["CRIMSON_DARK"], outline=PAL["CRIMSON_HI"])
        d.ellipse((cx - 7, cy - 2, cx + 7, cy + 8), fill=PAL["WHITE_HI"])
        d.ellipse((cx - 3, cy + 1, cx + 3, cy + 5), fill=PAL["CRIMSON"])
    return img


def gen_relic_icon(kind):
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    if kind == "last_stand":
        d.polygon([(10, 2), (17, 7), (15, 16), (10, 18), (5, 16), (3, 7)], fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
        d.line((10, 5, 10, 14), fill=PAL["WHITE_HI"], width=2)
    elif kind == "arc_relay":
        d.rectangle((3, 4, 16, 15), fill=PAL["STEEL_DARK"], outline=PAL["CYAN_BRIGHT"])
        d.line((5, 10, 9, 6, 11, 13, 15, 9), fill=PAL["CYAN_HI"], width=2)
    elif kind == "shatter_core":
        d.polygon([(10, 2), (17, 10), (10, 17), (3, 10)], fill=PAL["CYAN_MID"], outline=PAL["WHITE_HI"])
        d.line((6, 6, 14, 14), fill=PAL["OUTLINE"], width=2)
    elif kind == "blood_chalice":
        d.polygon([(4, 3), (15, 3), (13, 10), (6, 10)], fill=PAL["GOLD_HI"])
        d.rectangle((6, 4, 13, 7), fill=PAL["CRIMSON"])
        d.line((9, 10, 9, 16), fill=PAL["AMBER"], width=2)
        d.line((5, 16, 14, 16), fill=PAL["GOLD_HI"], width=2)
    elif kind == "chronometer":
        d.ellipse((3, 4, 16, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
        d.ellipse((5, 6, 14, 15), fill=PAL["BG_DEEP"])
        d.line((10, 10, 10, 7), fill=PAL["CYAN_HI"])
        d.line((10, 10, 13, 11), fill=PAL["WHITE_HI"])
    elif kind == "nitro_plunger":
        d.rectangle((7, 3, 12, 14), fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
        d.polygon([(6, 14), (13, 14), (10, 18)], fill=PAL["AMBER"])
    elif kind == "void_anchor":
        d.ellipse((7, 2, 12, 7), outline=PAL["VIOLET_HI"], width=2)
        d.line((10, 7, 10, 16), fill=PAL["VIOLET_BRIGHT"], width=2)
        d.arc((4, 10, 15, 17), start=0, end=180, fill=PAL["CYAN_HI"], width=2)
    elif kind == "gambler_die":
        d.rectangle((3, 3, 16, 16), fill=PAL["WHITE_HI"], outline=PAL["AMBER"])
        for px, py in ((6, 6), (13, 6), (10, 10), (6, 13), (13, 13)):
            d.rectangle((px, py, px + 1, py + 1), fill=PAL["CRIMSON"])
    elif kind == "rail_cap":
        d.line((3, 14, 16, 5), fill=PAL["GOLD_HI"], width=2)
        d.line((3, 10, 16, 2), fill=PAL["CYAN_BRIGHT"], width=2)
        d.rectangle((5, 13, 14, 17), fill=PAL["STEEL_MID"])
    else:  # boss_bane
        d.ellipse((4, 3, 15, 13), fill=PAL["WHITE_HI"])
        d.rectangle((6, 12, 13, 17), fill=PAL["STEEL_LIGHT"])
        d.rectangle((6, 7, 8, 9), fill=PAL["CRIMSON"])
        d.rectangle((11, 7, 13, 9), fill=PAL["CRIMSON"])
    draw_outline(img)
    return img


def generate(manifest):
    _save(manifest, "bg_foundry", gen_bg_foundry())
    _save(manifest, "bg_casino", gen_bg_casino())
    _save(manifest, "bg_void", gen_bg_void())
    _save(manifest, "bg_cosmic", gen_bg_cosmic())

    _save(manifest, "boss_tin_warden", gen_boss_tin_warden())
    _save(manifest, "boss_brass_leviathan", gen_boss_brass_leviathan())
    _save(manifest, "boss_croupier", gen_boss_croupier())
    _save(manifest, "boss_astral_weaver", gen_boss_astral_weaver())
    _save(manifest, "boss_cosmic_core", gen_boss_cosmic_core())

    for k in ("piece_sawblade", "piece_grav_well", "piece_coin_mint", "hazard_gear", "hazard_warp"):
        _save(manifest, k, gen_piece_or_hazard(k))

    cw, ch = 88, 110
    ref_card = os.path.join(RAW_DIR, "card_volt.png")
    if os.path.exists(ref_card):
        with Image.open(ref_card) as ref:
            cw, ch = ref.size

    cards = (
        ("card_overclock",   PAL["CYAN_HI"],    PAL["CYAN_BRIGHT"],   PAL["CYAN_DARK"],    "overclock"),
        ("card_aegis",       PAL["STEEL_LIGHT"],PAL["STEEL_MID"],     PAL["STEEL_DARK"],   "aegis"),
        ("card_gold_burst",  PAL["GOLD_HI"],    PAL["AMBER"],         PAL["BRASS_DARK"],   "gold"),
        ("card_nova",        PAL["CRIMSON_HI"], PAL["CRIMSON"],       PAL["CRIMSON_DARK"], "nova"),
        ("card_turret",      PAL["VIOLET_HI"],  PAL["VIOLET_BRIGHT"], PAL["VIOLET_DARK"],  "turret"),
        ("card_cursed_pact", PAL["CRIMSON_HI"], PAL["CRIMSON"],       PAL["OUTLINE"],      "cursed"),
    )
    for name, hi, mid, dk, emb in cards:
        _save(manifest, name, gen_card_frame(cw, ch, hi, mid, dk, emb))

    relics = (
        "last_stand", "arc_relay", "shatter_core", "blood_chalice", "chronometer",
        "nitro_plunger", "void_anchor", "gambler_die", "rail_cap", "boss_bane"
    )
    for r in relics:
        _save(manifest, f"item_{r}", gen_relic_icon(r))
