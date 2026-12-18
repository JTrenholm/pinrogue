import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
ASSETS_DIR = os.path.join(ROOT_DIR, "assets")


def _base_socket(img, rim_col=None, inner_col=None):
    d = ImageDraw.Draw(img)
    rim = rim_col if rim_col else PAL["STEEL_MID"]
    inner = inner_col if inner_col else PAL["BG_DEEP"]
    d.ellipse((1, 1, 20, 20), fill=PAL["STEEL_DARK"], outline=rim)
    d.ellipse((3, 3, 18, 18), fill=inner)
    for rx, ry in ((4, 4), (17, 4), (4, 17), (17, 17)):
        img.putpixel((rx, ry), PAL["STEEL_LIGHT"])


def _plate_base(img, hi, mid, dk):
    d = ImageDraw.Draw(img)
    d.rectangle((2, 2, 19, 19), fill=mid)
    d.line((2, 2, 19, 2), fill=hi)
    d.line((2, 2, 2, 19), fill=hi)
    d.line((2, 19, 19, 19), fill=dk)
    d.line((19, 2, 19, 19), fill=dk)
    d.rectangle((4, 4, 17, 17), fill=PAL["BG_DEEP"])


# --- UPGRADED EXISTING PIECES (04..06, also used by art_biomes_expansion.py) ---

def gen_piece_sawblade():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    cx, cy = 10.5, 10.5
    # 8 swept curved shark-fin circular saw teeth
    for i in range(8):
        a0 = i * (math.pi / 4.0)
        a_tip = a0 + 0.34
        a_back = a0 + 0.62
        p0 = (int(round(cx + math.cos(a0) * 5.2)), int(round(cy + math.sin(a0) * 5.2)))
        p1 = (int(round(cx + math.cos(a_tip) * 9.4)), int(round(cy + math.sin(a_tip) * 9.4)))
        p2 = (int(round(cx + math.cos(a_back) * 6.0)), int(round(cy + math.sin(a_back) * 6.0)))
        d.polygon([p0, p1, p2], fill=PAL["STEEL_MID"])
        d.line((p0[0], p0[1], p1[0], p1[1]), fill=PAL["STEEL_LIGHT"])
        if 1 <= p1[0] <= 20 and 1 <= p1[1] <= 20:
            img.putpixel(p1, PAL["WHITE_HI"])
    # Recessed gunmetal hub ring + brass drive bolts
    d.ellipse((4, 4, 17, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
    d.ellipse((6, 6, 15, 15), fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"])
    for bx, by in ((10, 5), (16, 10), (10, 16), (5, 10)):
        img.putpixel((bx, by), PAL["GOLD_HI"])
    # 3D-shaded crimson/gold spinning arbor core
    draw_sphere(img, cx, cy, 3.6, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["GOLD_HI"]))
    img.putpixel((10, 10), PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_piece_grav_well():
    img = new_canvas(22, 22)
    _base_socket(img, PAL["VIOLET_MID"], PAL["BG_DEEP"])
    px = img.load()
    cx, cy = 10.5, 10.5
    ramp = (PAL["BG_DEEP"], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"])
    for y in range(3, 19):
        for x in range(3, 19):
            dx, dy = x - cx, y - cy
            dist = math.hypot(dx, dy)
            if dist > 7.4:
                continue
            if dist < 2.2:
                px[x, y] = PAL["OUTLINE"]
            elif dist < 3.1:
                px[x, y] = PAL["CYAN_HI"] if (dx + dy < 0) else PAL["VIOLET_HI"]
            else:
                ang = math.atan2(dy, dx)
                swirl = math.sin(ang * 3.0 + dist * 0.95) * 0.5 + 0.5
                radial = 1.0 - (dist / 7.6) * 0.45
                v = max(0.0, min(0.999, swirl * 0.68 + radial * 0.32))
                s = v * (len(ramp) - 1)
                idx = int(s)
                if idx < len(ramp) - 1 and (s - idx) > (bayer2(x, y) + 0.5) / 4.0:
                    idx += 1
                px[x, y] = ramp[idx]
    px[9, 9] = PAL["WHITE_HI"]
    for rx, ry in ((4, 4), (17, 4), (4, 17), (17, 17)):
        px[rx, ry] = PAL["CYAN_HI"]
    draw_outline(img)
    return img


def gen_piece_coin_mint():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    cx, cy = 10.5, 10.5
    # Dark outer socket mount + milled gold medallion edge
    d.ellipse((1, 1, 20, 20), fill=PAL["BRASS_DARK"], outline=PAL["STEEL_DARK"])
    draw_sphere(img, cx, cy, 8.6, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    # Milled coin rim notches around perimeter
    for i in range(12):
        a = i * (math.pi / 6.0)
        nx, ny = int(round(cx + math.cos(a) * 8.1)), int(round(cy + math.sin(a) * 8.1))
        img.putpixel((nx, ny), PAL["GOLD_HI"] if (nx + ny < 21) else PAL["BRASS_DARK"])
    # Recessed inner coin ring with crisp beveled rim
    d.ellipse((4, 4, 17, 17), outline=PAL["BRASS_DARK"])
    d.arc((5, 5, 16, 16), start=135, end=315, fill=PAL["GOLD_HI"])
    d.arc((5, 5, 16, 16), start=315, end=135, fill=PAL["BRASS_MID"])
    # Embossed diamond-pillar currency emblem + diagonal specular sheen
    d.polygon([(10, 6), (14, 10), (10, 15), (7, 10)], fill=PAL["BRASS_DARK"])
    d.polygon([(10, 7), (13, 10), (10, 14), (8, 10)], fill=PAL["GOLD_HI"])
    d.line((10, 7, 10, 14), fill=PAL["WHITE_HI"])
    img.putpixel((6, 6), PAL["WHITE_HI"])
    img.putpixel((7, 5), PAL["WHITE_HI"])
    img.putpixel((5, 7), PAL["GOLD_HI"])
    draw_outline(img)
    return img


# --- OFFENSE & COMBAT (07..12) ---

def gen_piece_flamethrower():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["BRASS_MID"], PAL["BG_SLATE"])
    d.rectangle((4, 10, 8, 17), fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    d.rectangle((13, 10, 17, 17), fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    d.rectangle((8, 11, 13, 18), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(10, 2), (16, 10), (13, 12), (8, 12), (5, 10)], fill=PAL["CRIMSON"])
    d.polygon([(10, 4), (14, 10), (11, 12), (7, 10)], fill=PAL["AMBER"])
    d.polygon([(10, 6), (12, 10), (9, 10)], fill=PAL["GOLD_HI"])
    img.putpixel((10, 8), PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_emp_emitter():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_MID"], PAL["BG_DEEP"])
    d.ellipse((4, 4, 17, 17), outline=PAL["CYAN_DARK"], width=1)
    d.ellipse((6, 6, 15, 15), outline=PAL["CYAN_BRIGHT"], width=1)
    for x0, y0, x1, y1 in ((3, 3, 7, 7), (18, 3, 14, 7), (3, 18, 7, 14), (18, 18, 14, 14)):
        d.line((x0, y0, x1, y1), fill=PAL["STEEL_LIGHT"], width=2)
    draw_sphere(img, 10.5, 10.5, 3.4, (PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_piece_plasma_turret():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["STEEL_LIGHT"], PAL["BG_SLATE"])
    d.rectangle((7, 2, 9, 10), fill=PAL["STEEL_LIGHT"], outline=PAL["STEEL_DARK"])
    d.rectangle((12, 2, 14, 10), fill=PAL["STEEL_LIGHT"], outline=PAL["STEEL_DARK"])
    img.putpixel((8, 2), PAL["CYAN_HI"])
    img.putpixel((13, 2), PAL["CYAN_HI"])
    d.ellipse((5, 7, 16, 18), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    draw_sphere(img, 10.5, 12.5, 3.6, (PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_piece_mortar_pad():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _plate_base(img, PAL["BRASS_MID"], PAL["STEEL_DARK"], PAL["OUTLINE"])
    d.ellipse((4, 4, 17, 17), fill=PAL["STEEL_MID"], outline=PAL["BRASS_MID"])
    d.ellipse((6, 6, 15, 15), fill=PAL["BG_DEEP"])
    draw_sphere(img, 10.5, 10.5, 3.8, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"]))
    for sx, sy in ((3, 3), (17, 3), (3, 17), (17, 17)):
        d.rectangle((sx, sy, sx + 1, sy + 1), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_laser_prism():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CRIMSON_DARK"], PAL["BG_DEEP"])
    d.rectangle((9, 1, 12, 11), fill=PAL["CRIMSON"])
    d.line((10, 1, 10, 11), fill=PAL["WHITE_HI"])
    d.line((11, 1, 11, 11), fill=PAL["CRIMSON_HI"])
    d.polygon([(5, 15), (10, 8), (16, 15), (10, 19)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(8, 14), (10, 10), (13, 14), (10, 16)], fill=PAL["CRIMSON_HI"])
    img.putpixel((10, 12), PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_frost_coil():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_BRIGHT"], PAL["BG_DEEP"])
    for i in range(6):
        a = i * math.pi / 3.0
        ex = int(round(10.5 + math.cos(a) * 7.5))
        ey = int(round(10.5 + math.sin(a) * 7.5))
        d.line((10, 10, ex, ey), fill=PAL["CYAN_BRIGHT"], width=2)
        d.line((10, 10, ex, ey), fill=PAL["CYAN_HI"], width=1)
    d.polygon([(10, 6), (14, 10), (10, 15), (6, 10)], fill=PAL["CYAN_HI"], outline=PAL["WHITE_HI"])
    img.putpixel((10, 10), PAL["WHITE_HI"])
    draw_outline(img)
    return img


# --- PHYSICS & BOARD-SCULPTING (13..18) ---

def gen_piece_prism_splitter():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["VIOLET_MID"], PAL["BG_DEEP"])
    # Incoming lower laser beam + refracted split beams
    d.line((10, 19, 10, 13), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((10, 19, 10, 14), fill=PAL["WHITE_HI"], width=1)
    d.line((9, 10, 6, 6), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((12, 10, 15, 6), fill=PAL["VIOLET_BRIGHT"], width=2)
    # Two shaded 3D mini-orbs splitting out top corners
    draw_sphere(img, 5.5, 5.5, 2.6, (PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_sphere(img, 15.5, 5.5, 2.6, (PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"]))
    # Faceted 3D triangular crystal prism (lit left face, shaded right face)
    d.polygon([(10, 7), (15, 15), (6, 15)], fill=PAL["VIOLET_DARK"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(10, 8), (10, 14), (7, 14)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(10, 8), (14, 14), (10, 14)], fill=PAL["VIOLET_MID"])
    d.line((10, 8, 7, 14), fill=PAL["WHITE_HI"])
    img.putpixel((10, 10), PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_pin_cushion():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 2, 19, 19), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    draw_sphere(img, 10.5, 10.5, 6.4, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"]))
    d.ellipse((8, 8, 13, 13), outline=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_warp_node():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_HI"], PAL["BG_DEEP"])
    d.ellipse((4, 4, 17, 17), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_BRIGHT"])
    d.ellipse((6, 6, 15, 15), fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"])
    d.ellipse((8, 8, 13, 13), fill=PAL["BG_DEEP"])
    d.line((7, 12, 10, 8), fill=PAL["WHITE_HI"], width=2)
    d.line((14, 12, 11, 8), fill=PAL["WHITE_HI"], width=2)
    draw_outline(img)
    return img


def gen_piece_repulsor():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    # Beveled octagonal steel emitter base
    pts = [(6, 2), (15, 2), (19, 6), (19, 15), (15, 19), (6, 19), (2, 15), (2, 6)]
    d.polygon(pts, fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(7, 4), (14, 4), (17, 7), (17, 14), (14, 17), (7, 17), (4, 14), (4, 7)], fill=PAL["BG_DEEP"])
    # Twin brass emitter clamps at lower flanks
    d.rectangle((4, 13, 7, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((14, 13, 17, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    # 3D glowing cyan thruster core
    draw_sphere(img, 10.5, 14.5, 3.0, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"]))
    # Layered upward kinetic shockwave chevrons
    d.line((6, 10, 10, 7), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((15, 10, 11, 7), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((7, 9, 10, 7), fill=PAL["WHITE_HI"], width=1)
    d.line((5, 7, 10, 4), fill=PAL["CYAN_MID"], width=2)
    d.line((16, 7, 11, 4), fill=PAL["CYAN_MID"], width=2)
    d.point((10, 4), fill=PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_piece_magnet_post():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["STEEL_LIGHT"], PAL["BG_DEEP"])
    # Shaded 3D curved crimson horseshoe magnet U-body
    px = img.load()
    cx, cy = 10.5, 11.5
    for y in range(6, 19):
        for x in range(4, 18):
            in_u = False
            if y >= 11:
                dist = math.hypot(x - cx, y - cy)
                if 2.6 <= dist <= 6.2:
                    in_u = True
            else:
                if (4 <= x <= 7) or (14 <= x <= 17):
                    in_u = True
            if not in_u:
                continue
            # Top tips (y=6..8) are brushed metallic silver poles
            if y <= 8:
                if x in (4, 14):
                    px[x, y] = PAL["WHITE_HI"] if y == 6 else PAL["STEEL_LIGHT"]
                elif x in (7, 17):
                    px[x, y] = PAL["STEEL_DARK"]
                else:
                    px[x, y] = PAL["STEEL_LIGHT"] if y == 6 else PAL["STEEL_MID"]
            else:
                # Curved bevel shading on crimson horseshoe body
                if x in (4, 14) or (y > 14 and x < 10):
                    px[x, y] = PAL["CRIMSON_HI"] if (y < 14) else PAL["CRIMSON"]
                elif x in (7, 17) or y >= 16:
                    px[x, y] = PAL["CRIMSON_DARK"]
                else:
                    px[x, y] = PAL["CRIMSON"]
    # Pole separator seams + crackling cyan magnetic flux spark
    d.line((4, 9, 7, 9), fill=PAL["OUTLINE"])
    d.line((14, 9, 17, 9), fill=PAL["OUTLINE"])
    d.line((8, 6, 10, 4, 12, 6, 13, 5), fill=PAL["CYAN_BRIGHT"], width=1)
    img.putpixel((10, 4), PAL["WHITE_HI"])
    img.putpixel((10, 7), PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_piece_phase_gate():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 3, 6, 18), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((15, 3, 19, 18), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((3, 4, 5, 6), fill=PAL["CYAN_HI"])
    d.rectangle((16, 4, 18, 6), fill=PAL["CYAN_HI"])
    px = img.load()
    for y in range(5, 17):
        for x in range(7, 15):
            if bayer2(x, y) < 2:
                px[x, y] = PAL["VIOLET_BRIGHT"] if ((x + y) & 1) else PAL["CYAN_BRIGHT"]
            else:
                px[x, y] = PAL["VIOLET_DARK"]
    d.line((7, 10, 14, 10), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


# --- UTILITY, COMBO & DEFENSE (19..24) ---

def gen_piece_combo_beacon():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["AMBER"], PAL["BG_DEEP"])
    d.polygon([(6, 4), (15, 4), (11, 10), (15, 17), (6, 17), (10, 10)], fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.polygon([(8, 6), (13, 6), (10, 9)], fill=PAL["CYAN_HI"])
    d.polygon([(10, 12), (13, 16), (8, 16)], fill=PAL["GOLD_HI"])
    img.putpixel((10, 10), PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_shield_cap():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_BRIGHT"], PAL["BG_SLATE"])
    d.polygon([(10, 3), (17, 6), (16, 14), (10, 19), (5, 14), (4, 6)], fill=PAL["STEEL_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(10, 5), (15, 7), (14, 13), (10, 17), (7, 13), (6, 7)], fill=PAL["CYAN_DARK"])
    d.rectangle((9, 6, 11, 15), fill=PAL["CYAN_BRIGHT"])
    d.line((10, 7, 10, 14), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_hive_beacon():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["VIOLET_BRIGHT"], PAL["BG_DEEP"])
    # Recessed 7-cell armored honeycomb cluster with glowing amber drone pods
    cells = ((10.5, 10.5, True), (10.5, 6.0, False), (10.5, 15.0, False),
             (6.5, 8.2, True), (14.5, 8.2, False), (6.5, 12.8, False), (14.5, 12.8, True))
    for cx, cy, lit in cells:
        pts = [(int(round(cx + math.cos(i * math.pi / 3.0) * 2.7)),
                int(round(cy + math.sin(i * math.pi / 3.0) * 2.7))) for i in range(6)]
        d.polygon(pts, fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_MID"])
        if lit:
            draw_sphere(img, cx, cy, 1.7, (PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
        else:
            img.putpixel((int(cx), int(cy)), PAL["BG_DEEP"])
    # Central high-contrast transmitter glint
    img.putpixel((10, 10), PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_gold_anvil():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["BRASS_MID"], PAL["BG_DEEP"])
    # Classic asymmetric blacksmith anvil: pointed left horn -> flat top face -> stepped right heel
    # Shadowed lower base + waist
    d.polygon([(6, 15), (17, 15), (18, 17), (5, 17)], fill=PAL["BRASS_DARK"])
    d.line((6, 15, 17, 15), fill=PAL["AMBER"])
    d.line((5, 17, 18, 17), fill=PAL["OUTLINE"])
    # Narrow sculpted anvil waist with light-to-dark shading
    d.polygon([(9, 11), (15, 11), (15, 15), (8, 15)], fill=PAL["BRASS_MID"])
    d.line((9, 11, 9, 15), fill=PAL["GOLD_HI"])
    d.line((14, 11, 14, 15), fill=PAL["BRASS_DARK"])
    d.line((15, 11, 15, 15), fill=PAL["BRASS_DARK"])
    # Upper anvil body: sharp tapered left horn + wide flat face + right heel
    top_poly = [(3, 9), (8, 7), (18, 7), (18, 10), (15, 11), (9, 11), (6, 10)]
    d.polygon(top_poly, fill=PAL["AMBER"])
    # Crisp metallic top face specular highlight + bottom bevel shadow
    d.line((7, 7, 18, 7), fill=PAL["WHITE_HI"])
    d.line((4, 8, 17, 8), fill=PAL["GOLD_HI"])
    d.line((6, 10, 15, 10), fill=PAL["BRASS_DARK"])
    d.line((16, 9, 18, 9), fill=PAL["BRASS_MID"])
    # Tiny bright forge sparks popping off the strike face
    img.putpixel((11, 4), PAL["WHITE_HI"])
    img.putpixel((14, 5), PAL["GOLD_HI"])
    img.putpixel((8, 5), PAL["AMBER"])
    draw_outline(img)
    return img


def gen_piece_xp_siphon():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CYAN_MID"], PAL["BG_DEEP"])
    for x0, y0, x1, y1 in ((4, 4, 8, 8), (17, 4, 13, 8), (4, 17, 8, 13), (17, 17, 13, 13)):
        d.line((x0, y0, x1, y1), fill=PAL["CYAN_BRIGHT"], width=2)
    d.polygon([(10, 5), (12, 9), (16, 10), (12, 12), (10, 16), (9, 12), (5, 10), (9, 9)],
              fill=PAL["GOLD_HI"], outline=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_piece_aegis_bumper():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    pts = [(7, 2), (14, 2), (19, 7), (19, 14), (14, 19), (7, 19), (2, 14), (2, 7)]
    d.polygon(pts, fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.ellipse((5, 5, 16, 16), fill=PAL["STEEL_DARK"], outline=PAL["CYAN_HI"])
    draw_sphere(img, 10.5, 10.5, 4.0, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


# --- CURSED & HARD-MODE-ONLY APEX (25..30) ---

def gen_piece_blood_altar():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    # Spiked obsidian octagonal sacrificial dais
    pts = [(6, 2), (15, 2), (19, 6), (19, 15), (15, 19), (6, 19), (2, 15), (2, 6)]
    d.polygon(pts, fill=PAL["BG_SLATE"], outline=PAL["STEEL_MID"])
    d.polygon([(7, 4), (14, 4), (17, 7), (17, 14), (14, 17), (7, 17), (4, 14), (4, 7)],
              fill=PAL["BG_DEEP"], outline=PAL["CRIMSON_DARK"])
    # 4 cardinal iron altar spikes
    for sx, sy in ((10, 1), (11, 1), (10, 20), (11, 20), (1, 10), (1, 11), (20, 10), (20, 11)):
        img.putpixel((sx, sy), PAL["STEEL_LIGHT"])
    # Glowing crimson blood-rune drainage channels converging into center basin
    d.line((5, 5, 16, 16), fill=PAL["CRIMSON_DARK"], width=2)
    d.line((16, 5, 5, 16), fill=PAL["CRIMSON_DARK"], width=2)
    d.line((6, 6, 15, 15), fill=PAL["CRIMSON"], width=1)
    d.line((15, 6, 6, 15), fill=PAL["CRIMSON"], width=1)
    # Recessed brass-rimmed sacrificial basin + 3D pulsing blood-heart orb
    d.ellipse((6, 6, 15, 15), fill=PAL["OUTLINE"], outline=PAL["BRASS_MID"])
    draw_sphere(img, 10.5, 10.5, 3.8, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["GOLD_HI"]))
    # Tiny twin ritual ember sparks flanking the basin
    img.putpixel((5, 10), PAL["GOLD_HI"])
    img.putpixel((16, 10), PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_cursed_idol():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _base_socket(img, PAL["CRIMSON_DARK"], PAL["BG_DEEP"])
    # Sweeping curved obsidian horns framing a carved occult skull-totem
    d.polygon([(4, 4), (7, 5), (9, 9), (6, 9), (4, 6)], fill=PAL["STEEL_LIGHT"])
    d.polygon([(17, 4), (14, 5), (12, 9), (15, 9), (17, 6)], fill=PAL["STEEL_LIGHT"])
    img.putpixel((4, 4), PAL["WHITE_HI"])
    img.putpixel((17, 4), PAL["WHITE_HI"])
    # Sculpted cranium + cheekbones
    d.polygon([(7, 6), (14, 6), (16, 10), (15, 14), (12, 18), (9, 18), (6, 14), (5, 10)],
              fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.line((8, 7, 13, 7), fill=PAL["STEEL_LIGHT"])
    # Deep brow shadow + menacing slanted crimson pinprick eyes
    d.polygon([(6, 10), (10, 11), (10, 13), (7, 13)], fill=PAL["BG_DEEP"])
    d.polygon([(15, 10), (11, 11), (11, 13), (14, 13)], fill=PAL["BG_DEEP"])
    d.line((7, 11, 9, 12), fill=PAL["CRIMSON_HI"])
    d.line((14, 11, 12, 12), fill=PAL["CRIMSON_HI"])
    img.putpixel((8, 11), PAL["GOLD_HI"])
    img.putpixel((13, 11), PAL["GOLD_HI"])
    # Nasal cleft + jagged obsidian/bone teeth
    img.putpixel((10, 13), PAL["OUTLINE"])
    img.putpixel((11, 13), PAL["OUTLINE"])
    for tx in (8, 10, 12):
        d.line((tx, 15, tx, 17), fill=PAL["WHITE_HI"])
        d.line((tx + 1, 15, tx + 1, 17), fill=PAL["BG_DEEP"])
    # Glowing violet third-eye rune on forehead
    img.putpixel((10, 8), PAL["VIOLET_HI"])
    img.putpixel((11, 8), PAL["VIOLET_BRIGHT"])
    draw_outline(img)
    return img


def gen_piece_vault_press():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    _plate_base(img, PAL["STEEL_LIGHT"], PAL["STEEL_MID"], PAL["STEEL_DARK"])
    # Side brass hydraulic piston rods
    d.rectangle((4, 5, 5, 16), fill=PAL["BRASS_MID"])
    d.rectangle((16, 5, 17, 16), fill=PAL["BRASS_MID"])
    img.putpixel((4, 6), PAL["GOLD_HI"])
    img.putpixel((16, 6), PAL["GOLD_HI"])
    # Heavy upper and lower serrated iron press dies
    d.rectangle((6, 4, 15, 8), fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.line((6, 4, 15, 4), fill=PAL["STEEL_LIGHT"])
    d.rectangle((6, 13, 15, 17), fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.line((6, 17, 15, 17), fill=PAL["OUTLINE"])
    # Serrated anvil teeth biting toward center
    for tx in (7, 10, 13):
        img.putpixel((tx, 8), PAL["STEEL_LIGHT"])
        img.putpixel((tx, 13), PAL["STEEL_LIGHT"])
    # Glowing incandescent coin being stamped under pressure
    d.rectangle((6, 9, 15, 12), fill=PAL["CRIMSON_DARK"])
    d.rectangle((7, 9, 14, 12), fill=PAL["AMBER"])
    d.rectangle((8, 10, 13, 11), fill=PAL["GOLD_HI"])
    d.rectangle((10, 10, 11, 11), fill=PAL["WHITE_HI"])
    # Pressure sparks shooting out the sides
    img.putpixel((5, 10), PAL["WHITE_HI"])
    img.putpixel((16, 11), PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_chrono_dial():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    d.ellipse((1, 1, 20, 20), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.ellipse((4, 4, 17, 17), fill=PAL["BG_DEEP"], outline=PAL["CYAN_BRIGHT"])
    for i in range(4):
        a = i * math.pi / 2.0
        tx, ty = int(round(10.5 + math.cos(a) * 6)), int(round(10.5 + math.sin(a) * 6))
        img.putpixel((tx, ty), PAL["GOLD_HI"])
    d.line((10, 10, 10, 6), fill=PAL["WHITE_HI"], width=1)
    d.line((10, 10, 14, 11), fill=PAL["CYAN_HI"], width=1)
    d.rectangle((10, 10, 11, 11), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_piece_singularity():
    img = new_canvas(22, 22)
    px = img.load()
    cx, cy = 10.5, 10.5
    cos_a, sin_a = math.cos(-0.42), math.sin(-0.42)
    # 1) Back half of tilted relativistic accretion disk (behind event horizon)
    for y in range(2, 20):
        for x in range(2, 20):
            dx, dy = x - cx, y - cy
            rx = dx * cos_a - dy * sin_a
            ry = dx * sin_a + dy * cos_a
            e = math.hypot(rx / 9.2, ry / 3.2)
            if 0.45 <= e <= 1.0 and ry < 0:
                if e < 0.68:
                    px[x, y] = PAL["GOLD_HI"] if (bayer2(x, y) < 2) else PAL["AMBER"]
                elif e < 0.85:
                    px[x, y] = PAL["CRIMSON"]
                else:
                    px[x, y] = PAL["VIOLET_MID"]
    # 2) Pitch-black spherical event horizon + bright gravitational photon ring
    for y in range(4, 18):
        for x in range(4, 18):
            dist = math.hypot(x - cx, y - cy)
            if dist <= 4.1:
                px[x, y] = PAL["OUTLINE"]
            elif dist <= 5.2:
                px[x, y] = PAL["CYAN_HI"] if (x + y < 21) else PAL["VIOLET_BRIGHT"]
    # 3) Front half of tilted accretion disk sweeping across the black sphere
    for y in range(2, 20):
        for x in range(2, 20):
            dx, dy = x - cx, y - cy
            rx = dx * cos_a - dy * sin_a
            ry = dx * sin_a + dy * cos_a
            e = math.hypot(rx / 9.2, ry / 3.2)
            if 0.45 <= e <= 1.0 and ry >= 0:
                if e < 0.64:
                    px[x, y] = PAL["WHITE_HI"] if (abs(rx) < 4.5) else PAL["GOLD_HI"]
                elif e < 0.82:
                    px[x, y] = PAL["AMBER"] if (bayer2(x, y) < 3) else PAL["CRIMSON_HI"]
                else:
                    px[x, y] = PAL["CRIMSON"]
    # Gravitational lensing glint arcs above/below core
    px[8, 6] = PAL["WHITE_HI"]
    px[9, 5] = PAL["CYAN_HI"]
    px[17, 4] = PAL["GOLD_HI"]
    px[4, 17] = PAL["CYAN_HI"]
    draw_outline(img)
    return img


def gen_piece_sovereign_core():
    img = new_canvas(22, 22)
    d = ImageDraw.Draw(img)
    for a_deg in range(0, 360, 45):
        a = math.radians(a_deg)
        d.line((10, 10, int(round(10.5 + math.cos(a) * 9)), int(round(10.5 + math.sin(a) * 9))),
               fill=PAL["GOLD_HI"], width=2)
    d.polygon([(10, 3), (17, 10), (10, 18), (3, 10)], fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
    draw_sphere(img, 10.5, 10.5, 4.0, (PAL["CRIMSON_DARK"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


UPGRADED_EXISTING_BUILDERS = (
    ("piece_sawblade",  gen_piece_sawblade),
    ("piece_grav_well", gen_piece_grav_well),
    ("piece_coin_mint", gen_piece_coin_mint),
)

EXISTING_PIECES = (
    ("piece_tesla",     "01 TESLA [EXIST]"),
    ("piece_booster",   "02 BOOSTER [EXIST]"),
    ("piece_spinner",   "03 SPINNER [EXIST]"),
    ("piece_sawblade",  "04 SAWBLADE [UPG]"),
    ("piece_grav_well", "05 GRAV WELL [UPG]"),
    ("piece_coin_mint", "06 COIN MINT [UPG]"),
)

NEW_PIECE_BUILDERS = (
    ("piece_flamethrower",   "07 FLAMETHROWER",      gen_piece_flamethrower),
    ("piece_emp_emitter",    "08 EMP EMITTER",       gen_piece_emp_emitter),
    ("piece_plasma_turret",  "09 PLASMA TURRET",     gen_piece_plasma_turret),
    ("piece_mortar_pad",     "10 MORTAR PAD",        gen_piece_mortar_pad),
    ("piece_laser_prism",    "11 LASER PRISM",       gen_piece_laser_prism),
    ("piece_frost_coil",     "12 FROST COIL",        gen_piece_frost_coil),
    ("piece_prism_splitter", "13 PRISM SPLITTER",    gen_piece_prism_splitter),
    ("piece_pin_cushion",    "14 PIN CUSHION",       gen_piece_pin_cushion),
    ("piece_warp_node",      "15 WARP NODE",         gen_piece_warp_node),
    ("piece_repulsor",       "16 REPULSOR",          gen_piece_repulsor),
    ("piece_magnet_post",    "17 MAGNET POST",       gen_piece_magnet_post),
    ("piece_phase_gate",     "18 PHASE GATE",        gen_piece_phase_gate),
    ("piece_combo_beacon",   "19 COMBO BEACON",      gen_piece_combo_beacon),
    ("piece_shield_cap",     "20 SHIELD CAP",        gen_piece_shield_cap),
    ("piece_hive_beacon",    "21 HIVE BEACON",       gen_piece_hive_beacon),
    ("piece_gold_anvil",     "22 GOLD ANVIL",        gen_piece_gold_anvil),
    ("piece_xp_siphon",      "23 XP SIPHON",         gen_piece_xp_siphon),
    ("piece_aegis_bumper",   "24 AEGIS BUMPER",      gen_piece_aegis_bumper),
    ("piece_blood_altar",    "25 BLOOD ALTAR [CRS]", gen_piece_blood_altar),
    ("piece_cursed_idol",    "26 CURSED IDOL [CRS]", gen_piece_cursed_idol),
    ("piece_vault_press",    "27 VAULT PRESS [CRS]", gen_piece_vault_press),
    ("piece_chrono_dial",    "28 CHRONO [HARD]",     gen_piece_chrono_dial),
    ("piece_singularity",    "29 SINGULAR [HARD]",   gen_piece_singularity),
    ("piece_sovereign_core", "30 SOVEREIGN [HARD]",  gen_piece_sovereign_core),
)


def refresh_existing_raw():
    os.makedirs(RAW_DIR, exist_ok=True)
    for name, fn in UPGRADED_EXISTING_BUILDERS:
        fn().save(os.path.join(RAW_DIR, f"{name}.png"))


def generate(content_manifest):
    refresh_existing_raw()
    generated = []
    for name, label, fn in NEW_PIECE_BUILDERS:
        img = fn()
        fn_png = f"{name}.png"
        img.save(os.path.join(RAW_DIR, fn_png))
        content_manifest.append((name, fn_png, img.width, img.height))
        generated.append((label, img))
    return generated


def save_contact_sheet(generated, out_path):
    entries = []
    for name, label in EXISTING_PIECES:
        p = os.path.join(RAW_DIR, f"{name}.png")
        if os.path.exists(p):
            entries.append((label, Image.open(p).convert("RGBA")))
    entries.extend(generated)

    cols, scale = 5, 5
    rows = (len(entries) + cols - 1) // cols
    cell_w, cell_h = 22 * scale + 34, 22 * scale + 38
    sheet = Image.new("RGBA", (cols * cell_w + 16, rows * cell_h + 28), PAL["BG_DEEP"])
    d = ImageDraw.Draw(sheet)
    d.text((12, 6), "ALL 30 MOUNTABLE TABLE PIECES - POLISHED (5X ZOOM - 22X22)", fill=PAL["CYAN_HI"])

    for idx, (label, img) in enumerate(entries):
        c, r = idx % cols, idx // cols
        x0 = 8 + c * cell_w
        y0 = 24 + r * cell_h
        if "[HARD]" in label:
            border, txt_col = PAL["GOLD_HI"], PAL["CRIMSON_HI"]
        elif "[CRS]" in label:
            border, txt_col = PAL["CRIMSON"], PAL["CRIMSON_HI"]
        elif "[UPG]" in label:
            border, txt_col = PAL["GOLD_HI"], PAL["GOLD_HI"]
        elif "[EXIST]" in label:
            border, txt_col = PAL["CYAN_MID"], PAL["CYAN_HI"]
        else:
            border, txt_col = PAL["STEEL_MID"], PAL["GOLD_HI"]
        d.rectangle((x0 + 3, y0 + 3, x0 + cell_w - 4, y0 + cell_h - 4), fill=PAL["BG_SLATE"], outline=border)
        zoomed = img.resize((22 * scale, 22 * scale), Image.NEAREST)
        sheet.alpha_composite(zoomed, (x0 + (cell_w - 22 * scale) // 2, y0 + 8))
        d.text((x0 + 8, y0 + 22 * scale + 14), label, fill=txt_col)
    sheet.save(out_path)


if __name__ == "__main__":
    m = []
    gen = generate(m)
    preview = os.path.join(ASSETS_DIR, "preview_batch3_pieces.png")
    save_contact_sheet(gen, preview)
    print(f"Refreshed 3 existing + regenerated {len(gen)} new pieces -> {preview}")
