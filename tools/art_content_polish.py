import math
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere


def _px(img, x, y, col):
    if 0 <= x < img.width and 0 <= y < img.height:
        img.putpixel((x, y), col)


def _dither_poly(img, pts, c_dark, c_light):
    mask = Image.new("L", img.size, 0)
    ImageDraw.Draw(mask).polygon(pts, fill=255)
    mpx = mask.load()
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            if mpx[x, y]:
                px[x, y] = c_light if (bayer2(x, y) < 2) else c_dark


def _bevel_poly(img, pts, c_dark, c_mid, c_hi):
    d = ImageDraw.Draw(img)
    _dither_poly(img, pts, c_dark, c_mid)
    n = len(pts)
    mid_y = (pts[0][1] + pts[n // 2][1])
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        col = c_hi if (a[1] + b[1]) <= mid_y else c_dark
        d.line((a[0], a[1], b[0], b[1]), fill=col, width=1)


def _thick_bezier(img, p0, p1, p2, r0, r1, c_dark, c_mid, c_hi, steps=20):
    d = ImageDraw.Draw(img)
    pts = []
    for i in range(steps + 1):
        t = i / float(steps)
        mt = 1.0 - t
        x = mt * mt * p0[0] + 2 * mt * t * p1[0] + t * t * p2[0]
        y = mt * mt * p0[1] + 2 * mt * t * p1[1] + t * t * p2[1]
        pts.append((x, y, r0 + (r1 - r0) * t))
    for x, y, r in pts:
        d.ellipse((x - r, y - r, x + r, y + r), fill=c_dark)
    for x, y, r in pts:
        rm = max(0.6, r - 0.7)
        d.ellipse((x - rm - 0.3, y - rm - 0.3, x + rm - 0.2, y + rm - 0.2), fill=c_mid)
    for i, (x, y, r) in enumerate(pts):
        if r >= 1.2 and (i % 2 == 0):
            _px(img, int(round(x - r * 0.35)), int(round(y - r * 0.35)), c_hi)


def _base_socket(img, rim_col, inner_col=None):
    d = ImageDraw.Draw(img)
    d.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"], outline=rim_col)
    d.ellipse((3, 3, 18, 18), fill=inner_col if inner_col else PAL["BG_DEEP"])
    for rx, ry in ((4, 4), (17, 4), (4, 17), (17, 17)):
        img.putpixel((rx, ry), PAL["STEEL_LIGHT"])


# ================= 1. UNIFIED CARD FRAMES (MATCHING EXIST: VOLT/SPLIT) =================

def gen_composable_card_frame(w, h, style):
    img = new_canvas(w, h)
    d = ImageDraw.Draw(img)
    styles = {
        "volt":    (PAL["CYAN_HI"],     PAL["CYAN_BRIGHT"],   PAL["CYAN_DARK"],    PAL["CYAN_MID"],    PAL["CYAN_DARK"]),
        "swarm":   (PAL["VIOLET_HI"],   PAL["VIOLET_BRIGHT"], PAL["VIOLET_DARK"],  PAL["VIOLET_MID"],  PAL["VIOLET_DARK"]),
        "kinetic": (PAL["STEEL_LIGHT"], PAL["STEEL_MID"],     PAL["STEEL_DARK"],   PAL["STEEL_MID"],   PAL["BG_TILE"]),
        "greed":   (PAL["GOLD_HI"],     PAL["AMBER"],         PAL["BRASS_DARK"],   PAL["BRASS_MID"],   PAL["BRASS_DARK"]),
        "cursed":  (PAL["CRIMSON_HI"],  PAL["CRIMSON"],       PAL["CRIMSON_DARK"], PAL["CRIMSON"],     PAL["CRIMSON_DARK"]),
        "apex":    (PAL["GOLD_HI"],     PAL["AMBER"],         PAL["CRIMSON_DARK"], PAL["CRIMSON"],     PAL["VIOLET_DARK"]),
    }
    hi, mid, dk, glow_mid, glow_dk = styles[style]

    # Clean 2px crisp neon/metallic outer border matching EXIST: VOLT & SPLIT
    d.rectangle((0, 0, w - 1, h - 1), fill=PAL["OUTLINE"])
    d.rectangle((1, 1, w - 2, h - 2), fill=mid)
    d.line((1, 1, w - 2, 1), fill=hi)
    d.line((1, 1, 1, h - 2), fill=hi)
    d.line((1, h - 2, w - 2, h - 2), fill=dk)
    d.line((w - 2, 1, w - 2, h - 2), fill=dk)
    d.rectangle((3, 3, w - 4, h - 4), fill=PAL["OUTLINE"])

    # Upper Art Window with pitch-black base + centered radial Bayer spotlight glow
    art_y0 = 4
    art_y1 = int(h * 0.54)
    d.rectangle((4, art_y0, w - 5, art_y1), fill=PAL["BG_DEEP"])
    px = img.load()
    cx = (w - 1) * 0.5
    cy = (art_y0 + art_y1) * 0.5
    max_r = min(w - 12, art_y1 - art_y0 - 2) * 0.52
    for y in range(art_y0, art_y1 + 1):
        for x in range(4, w - 4):
            nd = math.hypot((x - cx) / max_r, (y - cy) / max_r)
            if nd < 0.42:
                if bayer2(x, y) < 2:
                    px[x, y] = glow_mid
                elif bayer2(x, y) == 2:
                    px[x, y] = glow_dk
            elif nd < 0.78:
                if bayer2(x, y) == 0:
                    px[x, y] = glow_dk

    # Clean horizontal divider bar
    div_y = art_y1 + 2
    d.rectangle((2, div_y - 1, w - 3, div_y + 1), fill=PAL["OUTLINE"])
    d.line((3, div_y, w - 4, div_y), fill=mid)
    if style == "apex":
        d.line((w // 2 - 10, div_y, w // 2 + 10, div_y), fill=hi)

    # Pitch-black lower text & charge plate (exact match to EXIST: VOLT/SPLIT/PACT)
    d.rectangle((4, div_y + 2, w - 5, h - 5), fill=PAL["BG_DEEP"])
    d.line((4, h - 5, w - 5, h - 5), fill=PAL["BG_SLATE"])

    # Subtle flush corner pips + minimal top emblem (no bulky overhanging boxes)
    for bx, by in ((2, 2), (w - 4, 2), (2, h - 4), (w - 4, h - 4)):
        d.rectangle((bx, by, bx + 1, by + 1), fill=hi)
    mcx = w // 2
    if style == "kinetic":
        d.line((mcx - 6, 2, mcx + 6, 2), fill=PAL["GOLD_HI"])
    elif style == "cursed":
        d.polygon([(mcx, 1), (mcx + 4, 4), (mcx - 4, 4)], fill=PAL["CRIMSON"], outline=PAL["CRIMSON_HI"])
    elif style == "apex":
        d.rectangle((2, 2, w - 3, h - 3), outline=PAL["CRIMSON"])
        d.polygon([(mcx - 7, 4), (mcx - 4, 1), (mcx, 3), (mcx + 4, 1), (mcx + 7, 4)],
                  fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
        _px(img, mcx, 2, PAL["WHITE_HI"])
    return img


# ================= 2. POLISHED BOSSES (01, 04, 05, 10) =================

def gen_boss_hive_matriarch():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Swept segmented chitin-and-steel insectoid war-wings
    _bevel_poly(img, [(2, 13), (15, 9), (16, 22), (4, 24)], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_HI"])
    _bevel_poly(img, [(45, 13), (32, 9), (31, 22), (43, 24)], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_HI"])
    _bevel_poly(img, [(5, 25), (15, 23), (15, 34), (7, 36)], PAL["BG_SLATE"], PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"])
    _bevel_poly(img, [(42, 25), (32, 23), (32, 34), (40, 36)], PAL["BG_SLATE"], PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"])
    for wy in (16, 29):
        d.line((5, wy, 14, wy - 1), fill=PAL["STEEL_LIGHT"])
        d.line((42, wy, 33, wy - 1), fill=PAL["STEEL_LIGHT"])
    # Heavy beveled armored thorax carapace
    _bevel_poly(img, [(24, 4), (35, 11), (36, 30), (24, 41), (11, 30), (12, 11)],
                PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_LIGHT"])
    # Glowing 3D brood-core abdomen caged by curved brass ribs
    draw_sphere(img, 23.5, 27.5, 8.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    for ry in (24, 29):
        d.line((15, ry, 21, ry + 2), fill=PAL["STEEL_DARK"], width=2)
        d.line((32, ry, 26, ry + 2), fill=PAL["STEEL_DARK"], width=2)
        d.line((16, ry, 20, ry + 1), fill=PAL["BRASS_MID"], width=1)
        d.line((31, ry, 27, ry + 1), fill=PAL["BRASS_MID"], width=1)
    # Sculpted horned queen helm + slanted cyan compound visor eyes
    _bevel_poly(img, [(16, 7), (24, 4), (31, 7), (32, 17), (24, 20), (15, 17)],
                PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    d.polygon([(22, 2), (25, 2), (24, 9)], fill=PAL["GOLD_HI"])
    d.line((17, 12, 21, 14), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((30, 12, 26, 14), fill=PAL["CYAN_BRIGHT"], width=2)
    _px(img, 18, 12, PAL["WHITE_HI"])
    _px(img, 29, 12, PAL["WHITE_HI"])
    # Curved golden-brass pincer mandibles at base
    _thick_bezier(img, (15, 36), (16, 43), (22, 43), 2.0, 0.8, PAL["BRASS_DARK"], PAL["AMBER"], PAL["GOLD_HI"], steps=12)
    _thick_bezier(img, (32, 36), (31, 43), (25, 43), 2.0, 0.8, PAL["BRASS_DARK"], PAL["AMBER"], PAL["GOLD_HI"], steps=12)
    draw_outline(img)
    return img


def gen_boss_siphon_leech():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # 4 sweeping curved biomechanical siphon hoses tipped with glowing violet clamps
    hoses = (
        ((16, 16), (8, 12), (5, 5)),
        ((31, 16), (39, 12), (42, 5)),
        ((16, 31), (8, 35), (5, 42)),
        ((31, 31), (39, 35), (42, 42)),
    )
    for p0, p1, p2 in hoses:
        _thick_bezier(img, p0, p1, p2, 2.5, 1.8, PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["GOLD_HI"], steps=14)
        draw_sphere(img, p2[0], p2[1], 3.4, (PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"]))
    # Beveled steel-and-crimson turbine maw chassis
    d.ellipse((7, 7, 40, 40), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"], width=2)
    d.ellipse((10, 10, 37, 37), fill=PAL["CRIMSON_DARK"], outline=PAL["CRIMSON"], width=2)
    d.ellipse((13, 13, 34, 34), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_BRIGHT"], width=1)
    # 8 tapered steel vortex fangs spiraling inward
    for i in range(8):
        a = i * math.pi / 4.0
        a2 = a + 0.25
        p0 = (int(round(23.5 + math.cos(a) * 14.5)), int(round(23.5 + math.sin(a) * 14.5)))
        p1 = (int(round(23.5 + math.cos(a2) * 8.2)), int(round(23.5 + math.sin(a2) * 8.2)))
        d.line((p0[0], p0[1], p1[0], p1[1]), fill=PAL["STEEL_LIGHT"], width=2)
        _px(img, p1[0], p1[1], PAL["WHITE_HI"])
    # Deep recessed void core with 3D glowing heart
    d.ellipse((16, 16, 31, 31), fill=PAL["BG_DEEP"], outline=PAL["CRIMSON_HI"])
    draw_sphere(img, 23.5, 23.5, 5.4, (PAL["VIOLET_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_boss_mortar_rig():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Heavy beveled riveted tripod legs + rear recoil stabilizer
    _bevel_poly(img, [(13, 27), (17, 31), (8, 43), (4, 41)], PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["GOLD_HI"])
    _bevel_poly(img, [(34, 27), (30, 31), (39, 43), (43, 41)], PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["GOLD_HI"])
    _bevel_poly(img, [(20, 4), (27, 4), (28, 13), (19, 13)], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    # Armored side brass ammo hoppers with gleaming shells
    _bevel_poly(img, [(4, 15), (13, 14), (13, 30), (5, 31)], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    _bevel_poly(img, [(43, 15), (34, 14), (34, 30), (42, 31)], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    for ay in (18, 22, 26):
        d.line((6, ay, 11, ay), fill=PAL["AMBER"], width=2)
        d.line((36, ay, 41, ay), fill=PAL["AMBER"], width=2)
        _px(img, 7, ay, PAL["GOLD_HI"])
        _px(img, 37, ay, PAL["GOLD_HI"])
    # 3D-shaded spherical armored gunmetal turret cupola
    draw_sphere(img, 23.5, 21.5, 12.5, (PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"]))
    d.arc((11, 9, 36, 34), start=200, end=340, fill=PAL["GOLD_HI"], width=1)
    # Recessed twin targeting optics on turret brow
    d.rectangle((16, 13, 31, 17), fill=PAL["BG_DEEP"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((18, 14, 21, 16), fill=PAL["CYAN_HI"])
    d.rectangle((26, 14, 29, 16), fill=PAL["CYAN_HI"])
    # Heavy wide-bore siege cannon barrel + gilded muzzle ring
    _bevel_poly(img, [(16, 19), (31, 19), (32, 38), (15, 38)], PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_LIGHT"])
    _bevel_poly(img, [(13, 35), (34, 35), (34, 42), (13, 42)], PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["GOLD_HI"])
    # Glowing primed magma shell sitting in the breech
    draw_sphere(img, 23.5, 27.5, 6.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_boss_glacier_colossus():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Faceted glacial crown spires (lit left face, deep cyan right face)
    for base_l, tip, base_r in (((18, 15), (24, 3), (29, 15)), ((10, 19), (14, 6), (20, 16)), ((27, 16), (33, 6), (37, 19))):
        mid_x = (base_l[0] + base_r[0]) // 2
        mid_y = (base_l[1] + base_r[1]) // 2
        d.polygon([base_l, tip, (mid_x, mid_y)], fill=PAL["CYAN_HI"])
        d.polygon([(mid_x, mid_y), tip, base_r], fill=PAL["CYAN_MID"])
        d.line((base_l[0], base_l[1], tip[0], tip[1]), fill=PAL["WHITE_HI"])
    # Faceted twin frost shoulders with dark steel cryo-clamps
    d.polygon([(3, 18), (13, 14), (15, 31), (6, 33)], fill=PAL["CYAN_DARK"])
    d.polygon([(3, 18), (13, 14), (10, 24), (6, 33)], fill=PAL["CYAN_BRIGHT"])
    d.line((3, 18, 13, 14), fill=PAL["WHITE_HI"])
    d.polygon([(44, 18), (34, 14), (32, 31), (41, 33)], fill=PAL["CYAN_DARK"])
    d.polygon([(44, 18), (34, 14), (37, 24)], fill=PAL["CYAN_MID"])
    d.line((34, 14, 44, 18), fill=PAL["CYAN_HI"])
    # Multi-faceted diamond ice titan torso
    d.polygon([(24, 12), (37, 24), (24, 43), (10, 24)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_BRIGHT"])
    d.polygon([(24, 12), (24, 24), (10, 24)], fill=PAL["CYAN_HI"])
    d.polygon([(10, 24), (24, 24), (24, 43)], fill=PAL["CYAN_MID"])
    d.polygon([(24, 12), (37, 24), (24, 24)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(24, 14), (33, 24), (24, 36), (15, 24)], fill=PAL["BG_SLATE"], outline=PAL["WHITE_HI"])
    # Steel shoulder rivet braces tying into mechanical palette
    d.rectangle((12, 23, 15, 27), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((32, 23, 35, 27), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    # Glowing frozen reactor core + crisp white eyes
    draw_sphere(img, 23.5, 25.0, 5.2, (PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.line((18, 18, 22, 19), fill=PAL["WHITE_HI"], width=2)
    d.line((29, 18, 25, 19), fill=PAL["WHITE_HI"], width=2)
    draw_outline(img)
    return img


# ================= 3. POLISHED BALLS (01, 04, 08, 09) =================

def gen_ball_obsidian():
    img = new_canvas(14, 14)
    # Brighter obsidian specular ramp so sphere volume pops cleanly on dark floors
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["BG_DEEP"], PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"]))
    px = img.load()
    for x, y, col in (
        (5, 3, PAL["VIOLET_BRIGHT"]), (6, 4, PAL["CRIMSON"]), (6, 5, PAL["CRIMSON_HI"]),
        (7, 6, PAL["GOLD_HI"]), (6, 7, PAL["AMBER"]), (7, 8, PAL["CRIMSON_HI"]),
        (8, 9, PAL["CRIMSON"]), (9, 10, PAL["VIOLET_MID"]), (8, 5, PAL["CRIMSON_HI"]),
    ):
        px[x, y] = col
    px[3, 3] = PAL["WHITE_HI"]
    px[4, 3] = PAL["STEEL_LIGHT"]
    px[3, 4] = PAL["STEEL_LIGHT"]
    draw_outline(img)
    return img


def gen_ball_plasma():
    img = new_canvas(14, 14)
    # Directional top-left 3D plasma sphere matching REF: VOLT/COSMIC
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"],
                                     PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    px = img.load()
    px[3, 3] = PAL["WHITE_HI"]
    px[4, 3] = PAL["WHITE_HI"]
    px[3, 4] = PAL["WHITE_HI"]
    # Crackling violet/cyan surface arcs
    px[9, 4] = PAL["CYAN_HI"]
    px[10, 5] = PAL["WHITE_HI"]
    px[4, 9] = PAL["CYAN_HI"]
    px[5, 10] = PAL["VIOLET_HI"]
    draw_outline(img)
    return img


def gen_ball_antimatter():
    img = new_canvas(14, 14)
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]))
    px = img.load()
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - 6.8, y - 6.8)
            if d < 2.9:
                px[x, y] = PAL["OUTLINE"]
            elif d < 3.7 and (x + y < 14):
                px[x, y] = PAL["WHITE_HI"]
    px[3, 3] = PAL["WHITE_HI"]
    px[4, 3] = PAL["CYAN_HI"]
    draw_outline(img)
    return img


def gen_ball_chrono():
    img = new_canvas(14, 14)
    # Directional 3D translucent cyan-glass sphere inside a shaded brass ring
    draw_sphere(img, 6.5, 6.5, 5.5, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    draw_sphere(img, 6.5, 6.5, 4.1, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]))
    px = img.load()
    # Gold clock hands tucked cleanly under glass glare
    px[6, 4] = PAL["GOLD_HI"]
    px[6, 5] = PAL["GOLD_HI"]
    px[6, 6] = PAL["WHITE_HI"]
    px[7, 6] = PAL["GOLD_HI"]
    px[8, 6] = PAL["AMBER"]
    # Curved top-left glass specular highlight
    px[4, 3] = PAL["WHITE_HI"]
    px[3, 4] = PAL["WHITE_HI"]
    px[4, 4] = PAL["CYAN_HI"]
    draw_outline(img)
    return img


# ================= 4. POLISHED TABLE PIECES (07, 11, 12, 15, 18, 23, 29) =================

def gen_piece_flamethrower():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["BRASS_MID"], PAL["BG_DEEP"])
    # Twin shaded brass canisters + dark riveted iron burner base
    d.rectangle((4, 12, 7, 17), fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
    d.rectangle((14, 12, 17, 17), fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
    d.rectangle((8, 12, 13, 18), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((9, 13, 12, 13), fill=PAL["GOLD_HI"])
    # Sculpted 3-layer flame jet + rising sparks
    d.polygon([(10, 2), (15, 8), (14, 12), (7, 12), (6, 8)], fill=PAL["CRIMSON"])
    d.polygon([(10, 4), (13, 9), (12, 12), (9, 12), (8, 9)], fill=PAL["AMBER"])
    d.polygon([(10, 6), (12, 10), (9, 10)], fill=PAL["GOLD_HI"])
    _px(img, 10, 8, PAL["WHITE_HI"])
    _px(img, 10, 9, PAL["WHITE_HI"])
    _px(img, 6, 4, PAL["GOLD_HI"])
    _px(img, 15, 5, PAL["AMBER"])
    draw_outline(img)
    return img


def gen_piece_laser_prism():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["STEEL_LIGHT"], PAL["BG_DEEP"])
    # Brass side focusing clamps + focused ruby beam
    d.rectangle((5, 9, 7, 15), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((14, 9, 16, 15), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((9, 2, 12, 12), fill=PAL["CRIMSON"])
    d.line((10, 2, 10, 12), fill=PAL["WHITE_HI"])
    d.line((11, 2, 11, 12), fill=PAL["CRIMSON_HI"])
    # Faceted 3D ruby lens crystal at focal point
    draw_sphere(img, 10.5, 13.5, 3.6, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_piece_frost_coil():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_MID"], PAL["BG_DEEP"])
    # 6 metallic emitter fins radiating from faceted 3D ice core
    for i in range(6):
        a = i * math.pi / 3.0
        x1 = int(round(10.5 + math.cos(a) * 7.5))
        y1 = int(round(10.5 + math.sin(a) * 7.5))
        d.line((10, 10, x1, y1), fill=PAL["STEEL_LIGHT"], width=2)
        _px(img, x1, y1, PAL["CYAN_HI"])
    # Shaded 3D faceted crystal diamond
    d.polygon([(10, 4), (16, 10), (10, 17), (5, 10)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"])
    d.polygon([(10, 5), (10, 10), (6, 10)], fill=PAL["WHITE_HI"])
    d.polygon([(10, 5), (15, 10), (10, 10)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(6, 10), (10, 10), (10, 16)], fill=PAL["CYAN_MID"])
    draw_outline(img)
    return img


def gen_piece_warp_node():
    img = new_canvas(22, 22)
    _base_socket(img, PAL["CYAN_HI"], PAL["BG_DEEP"])
    px = img.load()
    cx, cy = 10.5, 10.5
    ramp = (PAL["BG_DEEP"], PAL["CYAN_DARK"], PAL["VIOLET_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"])
    for y in range(3, 19):
        for x in range(3, 19):
            dist = math.hypot(x - cx, y - cy)
            if dist > 7.2:
                continue
            ang = math.atan2(y - cy, x - cx)
            swirl = math.sin(ang * 2.0 - dist * 0.9) * 0.5 + 0.5
            v = max(0.0, min(0.999, swirl * 0.65 + (1.0 - dist / 7.5) * 0.35))
            idx = int(v * (len(ramp) - 1))
            if idx < len(ramp) - 1 and (v * (len(ramp) - 1) - idx) > (bayer2(x, y) + 0.5) / 4.0:
                idx += 1
            px[x, y] = ramp[idx]
    d = ImageDraw.Draw(img)
    d.polygon([(10, 7), (13, 10), (10, 14), (8, 10)], fill=PAL["WHITE_HI"], outline=PAL["CYAN_BRIGHT"])
    draw_outline(img)
    return img


def gen_piece_phase_gate():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["VIOLET_MID"], PAL["BG_DEEP"])
    # Twin beveled chrome/brass pylons framing a clean laser energy curtain
    d.rectangle((4, 5, 7, 16), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((14, 5, 17, 16), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((4, 4, 7, 6), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((14, 4, 17, 6), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((8, 7, 13, 14), fill=PAL["VIOLET_DARK"])
    for ey, col in ((8, PAL["CYAN_BRIGHT"]), (10, PAL["WHITE_HI"]), (11, PAL["CYAN_HI"]), (13, PAL["VIOLET_BRIGHT"])):
        d.line((8, ey, 13, ey), fill=col)
    draw_outline(img)
    return img


def gen_piece_xp_siphon():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_MID"], PAL["BG_DEEP"])
    # 4 tapered brass collector prongs feeding a 3D glowing gold-cyan star core
    for x0, y0, x1, y1 in ((4, 4, 8, 8), (17, 4, 13, 8), (4, 17, 8, 13), (17, 17, 13, 13)):
        d.line((x0, y0, x1, y1), fill=PAL["BRASS_MID"], width=2)
        _px(img, x0, y0, PAL["GOLD_HI"])
    d.polygon([(10, 4), (12, 8), (17, 10), (12, 12), (10, 17), (8, 12), (4, 10), (8, 8)],
              fill=PAL["CYAN_BRIGHT"], outline=PAL["CYAN_HI"])
    draw_sphere(img, 10.5, 10.5, 3.0, (PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_piece_singularity():
    img = new_canvas(22, 22)
    # Dark obsidian containment socket ring so footprint matches all other 22x22 pieces
    _base_socket(img, PAL["GOLD_HI"], PAL["BG_DEEP"])
    px = img.load()
    cx, cy = 10.5, 10.5
    cos_a, sin_a = math.cos(-0.40), math.sin(-0.40)
    for y in range(3, 19):
        for x in range(3, 19):
            dx, dy = x - cx, y - cy
            rx = dx * cos_a - dy * sin_a
            ry = dx * sin_a + dy * cos_a
            e = math.hypot(rx / 8.2, ry / 2.9)
            if 0.45 <= e <= 1.0 and ry < 0:
                px[x, y] = PAL["GOLD_HI"] if e < 0.72 else PAL["CRIMSON"]
    for y in range(5, 17):
        for x in range(5, 17):
            dist = math.hypot(x - cx, y - cy)
            if dist <= 3.7:
                px[x, y] = PAL["OUTLINE"]
            elif dist <= 4.7:
                px[x, y] = PAL["CYAN_HI"] if (x + y < 21) else PAL["VIOLET_BRIGHT"]
    for y in range(3, 19):
        for x in range(3, 19):
            dx, dy = x - cx, y - cy
            rx = dx * cos_a - dy * sin_a
            ry = dx * sin_a + dy * cos_a
            e = math.hypot(rx / 8.2, ry / 2.9)
            if 0.45 <= e <= 1.0 and ry >= 0:
                px[x, y] = PAL["WHITE_HI"] if e < 0.65 else (PAL["AMBER"] if e < 0.85 else PAL["CRIMSON"])
    draw_outline(img)
    return img


# ================= 5. POLISHED ICONS (14 OUTLIERS) =================

def gen_ico_railgun():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Heavy gunmetal breech at bottom-left + parallel chrome rails + glowing cyan coils
    d.polygon([(2, 13), (7, 9), (11, 13), (6, 17), (2, 16)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((6, 10, 15, 3), fill=PAL["STEEL_LIGHT"], width=2)
    d.line((9, 13, 17, 6), fill=PAL["STEEL_MID"], width=2)
    d.line((7, 12, 16, 4), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((8, 11, 16, 4), fill=PAL["WHITE_HI"], width=1)
    for ox, oy in ((8, 10), (11, 8), (13, 6)):
        _px(img, ox, oy, PAL["GOLD_HI"])
    d.ellipse((14, 2, 18, 6), fill=PAL["CYAN_HI"])
    _px(img, 16, 4, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_static_flip():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Chunky recognizable arcade flipper matching flipper_l + bright cyan arcs
    d.polygon([(4, 7), (16, 11), (17, 14), (15, 16), (4, 14), (2, 11)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((6, 9, 15, 12), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((6, 9, 14, 12), fill=PAL["WHITE_HI"], width=1)
    draw_sphere(img, 5.0, 11.0, 2.8, (PAL["BRASS_DARK"], PAL["AMBER"], PAL["GOLD_HI"]))
    d.line((5, 5, 9, 2, 11, 6, 15, 3, 17, 7), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((5, 5, 9, 2, 11, 6, 15, 3), fill=PAL["WHITE_HI"], width=1)
    draw_outline(img)
    return img


def gen_ico_overload():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Bold tapered cyan-and-gold nova burst around 3D power core
    for i in range(8):
        a = i * math.pi / 4.0
        r = 8.0 if (i % 2 == 0) else 6.0
        p_tip = (int(round(9.5 + math.cos(a) * r)), int(round(9.5 + math.sin(a) * r)))
        p_l = (int(round(9.5 + math.cos(a - 0.25) * 3.5)), int(round(9.5 + math.sin(a - 0.25) * 3.5)))
        p_r = (int(round(9.5 + math.cos(a + 0.25) * 3.5)), int(round(9.5 + math.sin(a + 0.25) * 3.5)))
        d.polygon([p_l, p_tip, p_r], fill=PAL["CYAN_BRIGHT"] if (i % 2 == 0) else PAL["GOLD_HI"])
    draw_sphere(img, 9.5, 9.5, 4.4, (PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_tesla_spire():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Wide stepped iron pedestal + stacked glowing copper rings + bright plasma sphere
    d.polygon([(4, 17), (15, 17), (13, 13), (6, 13)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((7, 7, 12, 13), fill=PAL["BRASS_DARK"])
    for ry in (8, 10, 12):
        d.line((6, ry, 13, ry), fill=PAL["GOLD_HI"])
    draw_sphere(img, 9.5, 5.5, 3.2, (PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.line((6, 5, 3, 2, 2, 7), fill=PAL["CYAN_HI"], width=1)
    d.line((13, 5, 16, 2, 17, 7), fill=PAL["CYAN_HI"], width=1)
    _px(img, 3, 2, PAL["WHITE_HI"])
    _px(img, 16, 2, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_emp_wave():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Clean centered metallic EMP emitter pulsing bold concentric cyan shock-rings
    d.ellipse((2, 2, 17, 17), outline=PAL["CYAN_MID"], width=2)
    d.ellipse((5, 5, 14, 14), outline=PAL["CYAN_HI"], width=1)
    draw_sphere(img, 9.5, 9.5, 3.4, (PAL["STEEL_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    for sx, sy in ((9, 1), (10, 1), (9, 18), (10, 18), (1, 9), (1, 10), (18, 9), (18, 10)):
        _px(img, sx, sy, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_hive_egg():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Tapered oval alien cocoon with glowing amber brood-veins & dark chitin cradle
    d.ellipse((4, 2, 15, 17), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_BRIGHT"])
    draw_sphere(img, 9.5, 9.5, 4.8, (PAL["BRASS_DARK"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    # Curved chitin ribs gripping the glowing egg
    d.arc((4, 3, 15, 11), start=15, end=165, fill=PAL["VIOLET_MID"], width=2)
    d.arc((4, 8, 15, 16), start=15, end=165, fill=PAL["STEEL_DARK"], width=2)
    d.polygon([(5, 14), (14, 14), (12, 17), (7, 17)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    draw_outline(img)
    return img


def gen_ico_swarm_fang():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # 3 sharp curved tapered violet-to-white energy claw slashes
    slashes = (
        [(13, 2), (8, 5), (3, 12), (7, 8), (11, 5)],
        [(16, 4), (10, 9), (4, 16), (9, 12), (14, 7)],
        [(17, 9), (12, 13), (7, 17), (12, 15), (16, 12)],
    )
    for poly in slashes:
        d.polygon(poly, fill=PAL["VIOLET_BRIGHT"])
        d.line((poly[0][0], poly[0][1], poly[1][0], poly[1][1]), fill=PAL["WHITE_HI"])
        d.line((poly[1][0], poly[1][1], poly[2][0], poly[2][1]), fill=PAL["VIOLET_HI"])
    draw_outline(img)
    return img


def gen_ico_nano_cloud():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Swirling cohesive cyan/violet nanite vortex around bright nucleus
    d.arc((3, 3, 16, 16), start=20, end=200, fill=PAL["VIOLET_BRIGHT"], width=2)
    d.arc((3, 3, 16, 16), start=210, end=355, fill=PAL["CYAN_BRIGHT"], width=2)
    draw_sphere(img, 9.5, 9.5, 3.6, (PAL["CYAN_MID"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    for nx, ny, col in ((4, 6, PAL["CYAN_HI"]), (15, 5, PAL["VIOLET_HI"]), (15, 14, PAL["CYAN_HI"]), (5, 14, PAL["VIOLET_HI"])):
        d.rectangle((nx, ny, nx + 1, ny + 1), fill=col)
    draw_outline(img)
    return img


def gen_ico_shatter_shield():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # High-contrast bright steel/cyan halves cleanly separated by a golden impact bolt
    d.polygon([(8, 2), (2, 5), (3, 13), (8, 17), (7, 11), (8, 7)], fill=PAL["STEEL_LIGHT"], outline=PAL["WHITE_HI"])
    d.polygon([(7, 4), (4, 6), (5, 12), (7, 14)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(12, 3), (17, 6), (16, 14), (11, 17), (12, 11), (11, 7)], fill=PAL["STEEL_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(12, 5), (15, 7), (14, 12), (12, 14)], fill=PAL["CYAN_MID"])
    d.line((9, 2, 11, 7, 8, 12, 10, 17), fill=PAL["GOLD_HI"], width=2)
    _px(img, 10, 7, PAL["WHITE_HI"])
    _px(img, 9, 12, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_rail_track():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Sweeping diagonal brass wireform pinball rail + gleaming silver ball riding it
    d.line((2, 15, 15, 3), fill=PAL["BRASS_MID"], width=2)
    d.line((5, 17, 18, 6), fill=PAL["GOLD_HI"], width=2)
    for rx, ry in ((5, 14), (9, 11), (13, 7)):
        d.line((rx - 1, ry - 1, rx + 2, ry + 2), fill=PAL["BRASS_DARK"], width=1)
    draw_sphere(img, 11.5, 7.5, 3.6, (PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], PAL["WHITE_HI"]))
    _px(img, 10, 6, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_reaper_scythe():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # High-contrast crimson/brass staff + gleaming silver-white crescent death blade
    d.line((4, 17, 14, 4), fill=PAL["CRIMSON"], width=2)
    d.line((5, 17, 14, 5), fill=PAL["GOLD_HI"], width=1)
    d.polygon([(15, 3), (7, 2), (2, 7), (6, 6), (12, 7)], fill=PAL["STEEL_LIGHT"])
    d.line((14, 3, 7, 2), fill=PAL["WHITE_HI"], width=1)
    d.line((7, 2, 2, 7), fill=PAL["WHITE_HI"], width=1)
    d.line((12, 6, 5, 6), fill=PAL["STEEL_MID"], width=1)
    d.rectangle((12, 4, 15, 6), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_cursed_skull():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Curved crimson horns + rounded bone cranium + tapered jaw + blazing eyes
    d.polygon([(3, 2), (6, 4), (6, 8), (3, 6)], fill=PAL["CRIMSON"], outline=PAL["CRIMSON_HI"])
    d.polygon([(16, 2), (13, 4), (13, 8), (16, 6)], fill=PAL["CRIMSON"], outline=PAL["CRIMSON_HI"])
    d.ellipse((4, 3, 15, 13), fill=PAL["WHITE_HI"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(6, 11), (13, 11), (12, 17), (7, 17)], fill=PAL["STEEL_LIGHT"])
    d.rectangle((6, 7, 8, 10), fill=PAL["BG_DEEP"])
    d.rectangle((11, 7, 13, 10), fill=PAL["BG_DEEP"])
    _px(img, 7, 9, PAL["CRIMSON_HI"])
    _px(img, 12, 9, PAL["CRIMSON_HI"])
    _px(img, 9, 11, PAL["BG_DEEP"])
    for tx in (7, 9, 11):
        d.line((tx, 14, tx, 16), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_iron_chain():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # High-contrast chunky bright-steel chain links with specular glints
    for x0, y0 in ((2, 11), (6, 7), (10, 3)):
        d.rounded_rectangle((x0, y0, x0 + 7, y0 + 6), radius=2, outline=PAL["STEEL_LIGHT"], width=2)
        d.line((x0 + 1, y0, x0 + 5, y0), fill=PAL["WHITE_HI"])
        _px(img, x0 + 1, y0 + 1, PAL["WHITE_HI"])
        _px(img, x0 + 6, y0 + 5, PAL["STEEL_DARK"])
    # Brass locking pin in middle link for warmth & readability
    d.rectangle((9, 9, 10, 10), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_aegis_wall():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Faceted 3D hexagonal cyan energy barrier with sturdy brass/gold side clamps
    d.polygon([(9, 2), (16, 6), (16, 13), (9, 17), (3, 13), (3, 6)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"])
    d.polygon([(9, 3), (15, 6), (9, 10), (4, 6)], fill=PAL["CYAN_HI"])
    d.polygon([(4, 6), (9, 10), (9, 16), (4, 13)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(15, 6), (15, 13), (9, 16), (9, 10)], fill=PAL["CYAN_MID"])
    d.line((5, 7, 13, 12), fill=PAL["WHITE_HI"])
    d.rectangle((2, 7, 4, 12), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    d.rectangle((15, 7, 17, 12), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def _patch_builders(builders, overrides):
    out = []
    for name, label, fn in builders:
        out.append((name, label, overrides.get(name, fn)))
    return tuple(out)


def apply():
    import art_content_bosses
    import art_content_balls_frames
    import art_content_pieces
    import art_content_icons

    art_content_balls_frames.gen_composable_card_frame = gen_composable_card_frame

    art_content_bosses.BOSS_BUILDERS = _patch_builders(art_content_bosses.BOSS_BUILDERS, {
        "boss_hive_matriarch":   gen_boss_hive_matriarch,
        "boss_siphon_leech":     gen_boss_siphon_leech,
        "boss_mortar_rig":       gen_boss_mortar_rig,
        "boss_glacier_colossus": gen_boss_glacier_colossus,
    })

    art_content_balls_frames.BALL_BUILDERS = _patch_builders(art_content_balls_frames.BALL_BUILDERS, {
        "ball_obsidian":   gen_ball_obsidian,
        "ball_plasma":     gen_ball_plasma,
        "ball_antimatter": gen_ball_antimatter,
        "ball_chrono":     gen_ball_chrono,
    })

    art_content_pieces.NEW_PIECE_BUILDERS = _patch_builders(art_content_pieces.NEW_PIECE_BUILDERS, {
        "piece_flamethrower": gen_piece_flamethrower,
        "piece_laser_prism":  gen_piece_laser_prism,
        "piece_frost_coil":   gen_piece_frost_coil,
        "piece_warp_node":    gen_piece_warp_node,
        "piece_phase_gate":   gen_piece_phase_gate,
        "piece_xp_siphon":    gen_piece_xp_siphon,
        "piece_singularity":  gen_piece_singularity,
    })

    art_content_icons.ICON_BUILDERS = _patch_builders(art_content_icons.ICON_BUILDERS, {
        "ico_railgun":        gen_ico_railgun,
        "ico_static_flip":    gen_ico_static_flip,
        "ico_overload":       gen_ico_overload,
        "ico_tesla_spire":    gen_ico_tesla_spire,
        "ico_emp_wave":       gen_ico_emp_wave,
        "ico_hive_egg":       gen_ico_hive_egg,
        "ico_swarm_fang":     gen_ico_swarm_fang,
        "ico_nano_cloud":     gen_ico_nano_cloud,
        "ico_shatter_shield": gen_ico_shatter_shield,
        "ico_rail_track":     gen_ico_rail_track,
        "ico_reaper_scythe":  gen_ico_reaper_scythe,
        "ico_cursed_skull":   gen_ico_cursed_skull,
        "ico_iron_chain":     gen_ico_iron_chain,
        "ico_aegis_wall":     gen_ico_aegis_wall,
    })
