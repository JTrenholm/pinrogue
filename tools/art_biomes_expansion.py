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


def _apply_board_frame(img, divider_hi, arch_col=None):
    w, h = img.size
    draw = ImageDraw.Draw(img)
    if arch_col is not None:
        draw.arc((10, 8, 232, 186), start=180, end=360, fill=PAL["BG_EDGE"], width=3)
        draw.arc((12, 10, 230, 184), start=180, end=360, fill=arch_col, width=1)
    draw.rectangle((237, 48, 255, h - 1), fill=PAL["BG_DEEP"])
    for sy in range(304, 372, 6):
        draw.line((240, sy, 252, sy), fill=PAL["STEEL_DARK"], width=1)
    draw.rectangle((232, 52, 236, h - 1), fill=PAL["STEEL_DARK"])
    draw.line((232, 52, 232, h - 1), fill=divider_hi)
    draw.line((236, 52, 236, h - 1), fill=PAL["OUTLINE"])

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


def gen_bg_foundry():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 36):
        for x in range(0, 232, 36):
            x1 = min(230, x + 33)
            y1 = min(h - 1, y + 33)
            d.rectangle((x + 2, y + 2, x1, y1), fill=PAL["BG_SLATE"])
            d.line((x + 2, y + 2, x1, y + 2), fill=PAL["STEEL_DARK"])
            d.point((x + 4, y + 4), fill=PAL["BRASS_DARK"])
            d.point((min(229, x + 31), y + 4), fill=PAL["BRASS_DARK"])
    d.ellipse((82, 178, 154, 250), outline=PAL["BRASS_DARK"], width=1)
    return _apply_board_frame(img, PAL["AMBER"], PAL["BRASS_DARK"])


def gen_bg_casino():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for y in range(0, h, 32):
        for x in range(0, 232, 32):
            cx, cy = x + 16, y + 16
            if ((x // 32 + y // 32) & 1) == 0:
                d.polygon([(cx, cy - 14), (cx + 14, cy), (cx, cy + 14), (cx - 14, cy)], fill=PAL["BG_SLATE"])
                d.point((cx, cy), fill=PAL["VIOLET_DARK"])
    d.polygon([(118, 178), (146, 214), (118, 250), (90, 214)], outline=PAL["VIOLET_DARK"])
    return _apply_board_frame(img, PAL["VIOLET_HI"], PAL["VIOLET_MID"])


def gen_bg_void():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    px = img.load()
    for y in range(h):
        for x in range(232):
            dist = math.hypot(x - 118, y - 185)
            if dist < 96 and bayer2(x, y) == 0:
                px[x, y] = PAL["BG_SLATE"]
            hsh = (x * 374761393 + y * 668265263) & 0xFFFF
            if hsh < 14:
                px[x, y] = PAL["CYAN_MID"] if (hsh & 1) else PAL["VIOLET_MID"]
            elif hsh < 44:
                px[x, y] = PAL["BG_EDGE"]
    d.ellipse((74, 141, 162, 229), outline=PAL["VIOLET_DARK"], width=1)
    return _apply_board_frame(img, PAL["CYAN_HI"], PAL["VIOLET_DARK"])


def gen_bg_cosmic():
    w, h = 260, 380
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["BG_DEEP"])
    for row in range(0, h // 24 + 2):
        for col in range(0, 9):
            cx = col * 28 + (14 if (row & 1) else 0)
            cy = row * 24
            pts = [(cx + int(math.cos(i * math.pi / 3) * 12),
                    cy + int(math.sin(i * math.pi / 3) * 12)) for i in range(6)]
            d.polygon(pts, fill=PAL["BG_SLATE"], outline=PAL["BG_DEEP"])
    d.ellipse((76, 170, 160, 254), outline=PAL["CRIMSON_DARK"], width=1)
    return _apply_board_frame(img, PAL["CRIMSON_HI"], PAL["CRIMSON_DARK"])


def gen_boss_tin_warden():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    for x0, x1 in ((4, 13), (34, 43)):
        d.rectangle((x0, 14, x1, 36), fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
        d.line((x0 + 1, 15, x1 - 1, 15), fill=PAL["GOLD_HI"])
        d.line((x0 + 1, 15, x0 + 1, 35), fill=PAL["AMBER"])
        d.line((x0 + 1, 35, x1 - 1, 35), fill=PAL["BRASS_DARK"])
        d.line((x1 - 1, 16, x1 - 1, 35), fill=PAL["BRASS_DARK"])
        d.point((x0 + 2, 17), fill=PAL["GOLD_HI"])
        d.point((x0 + 2, 33), fill=PAL["GOLD_HI"])
    d.polygon([(14, 7), (33, 7), (38, 16), (36, 38), (24, 43), (11, 38), (9, 16)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.line((14, 8, 33, 8), fill=PAL["STEEL_LIGHT"])
    d.line((10, 16, 14, 8), fill=PAL["STEEL_LIGHT"])
    d.polygon([(17, 11), (30, 11), (33, 34), (24, 39), (14, 34)], fill=PAL["STEEL_DARK"], outline=PAL["BG_SLATE"])
    d.line((17, 11, 30, 11), fill=PAL["STEEL_MID"])
    d.rectangle((14, 17, 33, 24), fill=PAL["BG_DEEP"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((16, 19, 31, 22), fill=PAL["CYAN_MID"])
    d.line((16, 19, 31, 19), fill=PAL["CYAN_BRIGHT"])
    d.line((18, 20, 29, 20), fill=PAL["CYAN_HI"])
    d.line((20, 20, 26, 20), fill=PAL["WHITE_HI"])
    d.line((18, 32, 29, 32), fill=PAL["STEEL_MID"])
    d.point((16, 13), fill=PAL["STEEL_LIGHT"])
    d.point((31, 13), fill=PAL["STEEL_LIGHT"])
    d.polygon([(20, 4), (24, 10), (27, 4)], fill=PAL["AMBER"])
    d.line((21, 5, 24, 9), fill=PAL["GOLD_HI"])
    d.point((24, 5), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_boss_brass_leviathan():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.polygon([(8, 12), (24, 4), (39, 12), (43, 28), (34, 41), (13, 41), (4, 28)], fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    d.line((9, 12, 24, 5), fill=PAL["GOLD_HI"], width=2)
    d.line((24, 5, 38, 12), fill=PAL["AMBER"], width=2)
    d.polygon([(12, 15), (24, 9), (35, 15), (37, 27), (24, 34), (10, 27)], fill=PAL["BRASS_DARK"], outline=PAL["BG_DEEP"])
    d.ellipse((15, 13, 33, 30), fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"])
    draw_sphere(img, 24.0, 21.0, 7.6, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    for ex in (12, 30):
        d.rectangle((ex - 1, 13, ex + 6, 18), fill=PAL["BG_DEEP"])
        d.rectangle((ex, 14, ex + 5, 17), fill=PAL["CYAN_BRIGHT"])
        d.line((ex + 1, 14, ex + 4, 14), fill=PAL["CYAN_HI"])
        d.point((ex + 1, 15), fill=PAL["WHITE_HI"])
    for tx in (14, 20, 26, 32):
        d.polygon([(tx, 33), (tx + 3, 40), (tx + 5, 33)], fill=PAL["STEEL_LIGHT"])
        d.line((tx + 1, 33, tx + 3, 39), fill=PAL["WHITE_HI"])
        d.line((tx + 4, 33, tx + 3, 39), fill=PAL["STEEL_MID"])
    for rx, ry in ((9, 24), (38, 24), (14, 11), (33, 11)):
        d.point((rx, ry), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_boss_croupier():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Layered velvet/violet cloak with deep shadow folds and gold trim
    d.polygon([(24, 3), (38, 14), (44, 43), (3, 43), (9, 14)], fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_MID"])
    d.polygon([(24, 6), (34, 16), (38, 42), (9, 42), (13, 16)], fill=PAL["VIOLET_MID"])
    d.polygon([(24, 8), (31, 17), (31, 41), (16, 41), (16, 17)], fill=PAL["CRIMSON_DARK"])
    # Ornate gold collar & lapel trim
    d.line((13, 18, 24, 34, 34, 18), fill=PAL["AMBER"], width=3)
    d.line((13, 18, 24, 33, 34, 18), fill=PAL["GOLD_HI"], width=1)
    # Deep shadow hood + glowing golden eyes + grin mask
    d.ellipse((15, 11, 32, 28), fill=PAL["BG_DEEP"], outline=PAL["VIOLET_HI"])
    d.polygon([(18, 18), (22, 19), (21, 22), (18, 21)], fill=PAL["GOLD_HI"])
    d.polygon([(29, 18), (25, 19), (26, 22), (29, 21)], fill=PAL["GOLD_HI"])
    d.point((19, 19), fill=PAL["WHITE_HI"])
    d.point((28, 19), fill=PAL["WHITE_HI"])
    d.line((20, 24, 27, 24), fill=PAL["CRIMSON_HI"], width=1)
    # Gold bowtie/brooch at chest
    d.polygon([(20, 32), (24, 35), (27, 32), (27, 37), (24, 35), (20, 37)], fill=PAL["GOLD_HI"])
    d.point((24, 35), fill=PAL["CYAN_HI"])
    # Two floating holographic arcade cards with crisp suits
    for cx, cy, col, hi in ((3, 9, PAL["CRIMSON"], PAL["CRIMSON_HI"]), (35, 9, PAL["CYAN_MID"], PAL["CYAN_HI"])):
        d.rectangle((cx, cy, cx + 9, cy + 13), fill=PAL["STEEL_LIGHT"], outline=PAL["GOLD_HI"])
        d.rectangle((cx + 1, cy + 1, cx + 8, cy + 12), fill=PAL["WHITE_HI"])
        d.polygon([(cx + 5, cy + 3), (cx + 7, cy + 6), (cx + 5, cy + 10), (cx + 2, cy + 6)], fill=col)
        d.point((cx + 4, cy + 5), fill=hi)
        d.point((cx + 2, cy + 2), fill=col)
        d.point((cx + 7, cy + 11), fill=col)
    draw_outline(img)
    return img


def gen_boss_astral_weaver():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Floating corner rune shards
    for px, py in ((6, 6), (41, 6), (6, 41), (41, 41)):
        d.polygon([(px, py - 3), (px + 3, py), (px, py + 3), (px - 3, py)], fill=PAL["VIOLET_MID"], outline=PAL["CYAN_HI"])
        d.point((px, py), fill=PAL["WHITE_HI"])
    # Layered brass/cyan astrolabe gyro rings
    d.ellipse((2, 12, 45, 35), outline=PAL["CYAN_DARK"], width=4)
    d.ellipse((3, 13, 44, 34), outline=PAL["CYAN_BRIGHT"], width=2)
    d.arc((3, 13, 44, 34), 190, 340, fill=PAL["CYAN_HI"], width=1)
    d.ellipse((12, 2, 35, 45), outline=PAL["VIOLET_DARK"], width=4)
    d.ellipse((13, 3, 34, 44), outline=PAL["VIOLET_BRIGHT"], width=2)
    d.arc((13, 3, 34, 44), 180, 310, fill=PAL["VIOLET_HI"], width=1)
    # Orbital gold nodes
    for nx, ny in ((24, 3), (24, 44), (3, 24), (44, 24)):
        d.ellipse((nx - 2, ny - 2, nx + 2, ny + 2), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
        d.point((nx, ny), fill=PAL["WHITE_HI"])
    # Shaded nebula orb core + vertical astral slit eye
    draw_sphere(img, 23.5, 23.5, 11.5, (PAL["BG_DEEP"], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["CYAN_MID"], PAL["CYAN_HI"]))
    d.ellipse((16, 17, 31, 30), fill=PAL["BG_DEEP"], outline=PAL["CYAN_BRIGHT"])
    d.ellipse((18, 19, 29, 28), fill=PAL["CYAN_BRIGHT"])
    d.polygon([(24, 18), (26, 23), (24, 29), (21, 23)], fill=PAL["BG_DEEP"])
    d.line((24, 20, 24, 27), fill=PAL["WHITE_HI"], width=1)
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
    if kind in ("piece_sawblade", "piece_grav_well", "piece_coin_mint"):
        import art_content_pieces
        return getattr(art_content_pieces, f"gen_{kind}")()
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







