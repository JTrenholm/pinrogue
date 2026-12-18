import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
ASSETS_DIR = os.path.join(ROOT_DIR, "assets")


def _dither_fill_poly(img, pts, c_dark, c_light):
    mask = Image.new("L", img.size, 0)
    ImageDraw.Draw(mask).polygon(pts, fill=255)
    mpx = mask.load()
    px = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            if mpx[x, y]:
                px[x, y] = c_light if (bayer2(x, y) < 2) else c_dark


def _thick_bezier(img, p0, p1, p2, r0, r1, c_dark, c_mid, c_hi, steps=22):
    d = ImageDraw.Draw(img)
    pts = []
    for i in range(steps + 1):
        t = i / float(steps)
        mt = 1.0 - t
        x = mt * mt * p0[0] + 2 * mt * t * p1[0] + t * t * p2[0]
        y = mt * mt * p0[1] + 2 * mt * t * p1[1] + t * t * p2[1]
        r = r0 + (r1 - r0) * t
        pts.append((x, y, r))
    for x, y, r in pts:
        d.ellipse((x - r, y - r, x + r, y + r), fill=c_dark)
    for x, y, r in pts:
        rm = max(0.6, r - 0.7)
        d.ellipse((x - rm - 0.3, y - rm - 0.3, x + rm - 0.2, y + rm - 0.2), fill=c_mid)
    for i, (x, y, r) in enumerate(pts):
        if r >= 1.2 and (i % 2 == 0):
            hx, hy = int(round(x - r * 0.35)), int(round(y - r * 0.35))
            if 0 <= hx < img.width and 0 <= hy < img.height:
                img.putpixel((hx, hy), c_hi)


def _bevel_poly(img, pts, c_dark, c_mid, c_hi):
    d = ImageDraw.Draw(img)
    _dither_fill_poly(img, pts, c_dark, c_mid)
    n = len(pts)
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        col = c_hi if (a[1] + b[1]) <= (pts[0][1] + pts[n // 2][1]) else c_dark
        d.line((a[0], a[1], b[0], b[1]), fill=col, width=1)


# --- 6 RANDOMIZED FLOOR BOSSES ---

def gen_boss_hive_matriarch():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.polygon([(3, 14), (15, 11), (14, 23), (5, 24)], fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_MID"])
    d.polygon([(44, 14), (32, 11), (33, 23), (42, 24)], fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_MID"])
    d.polygon([(6, 26), (16, 25), (15, 35), (8, 36)], fill=PAL["BG_EDGE"], outline=PAL["VIOLET_MID"])
    d.polygon([(41, 26), (31, 25), (32, 35), (39, 36)], fill=PAL["BG_EDGE"], outline=PAL["VIOLET_MID"])
    d.polygon([(24, 5), (35, 12), (37, 29), (24, 42), (10, 29), (12, 12)], fill=PAL["VIOLET_MID"])
    d.polygon([(24, 8), (32, 14), (33, 28), (24, 38), (14, 28), (15, 14)], fill=PAL["STEEL_DARK"])
    draw_sphere(img, 24, 27, 8.5, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"]))
    d.polygon([(17, 10), (24, 6), (30, 10), (28, 17), (19, 17)], fill=PAL["STEEL_MID"])
    d.rectangle((18, 12, 21, 15), fill=PAL["CYAN_HI"])
    d.rectangle((26, 12, 29, 15), fill=PAL["CYAN_HI"])
    d.polygon([(16, 37), (19, 44), (22, 39)], fill=PAL["AMBER"])
    d.polygon([(31, 37), (28, 44), (25, 39)], fill=PAL["AMBER"])
    draw_outline(img)
    return img


def gen_boss_mirror_twins():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.line((15, 24, 21, 20, 27, 28, 33, 24), fill=PAL["VIOLET_BRIGHT"], width=3)
    d.line((15, 24, 21, 20, 27, 28, 33, 24), fill=PAL["WHITE_HI"], width=1)
    d.polygon([(24, 19), (27, 24), (24, 29), (21, 24)], fill=PAL["VIOLET_HI"])
    d.ellipse((3, 12, 21, 36), outline=PAL["STEEL_LIGHT"], width=2)
    d.polygon([(12, 9), (19, 24), (12, 39), (5, 24)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_BRIGHT"])
    draw_sphere(img, 12, 24, 5.2, (PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.ellipse((26, 12, 44, 36), outline=PAL["GOLD_HI"], width=2)
    d.polygon([(35, 9), (42, 24), (35, 39), (28, 24)], fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
    draw_sphere(img, 35, 24, 5.2, (PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_boss_iron_bastion():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Curved orbiting energy aegis arcs (top + lower flanks)
    d.arc((8, 2, 39, 22), start=205, end=335, fill=PAL["CYAN_MID"], width=4)
    d.arc((9, 3, 38, 21), start=210, end=330, fill=PAL["CYAN_HI"], width=2)
    d.line((19, 3, 28, 3), fill=PAL["WHITE_HI"], width=1)
    _thick_bezier(img, (5, 21), (3, 31), (11, 41), 1.9, 1.5, PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"])
    _thick_bezier(img, (42, 21), (44, 31), (36, 41), 1.9, 1.5, PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"])
    # Heavy beveled octagonal war-citadel chassis
    outer = [(16, 8), (31, 8), (39, 16), (39, 31), (31, 39), (16, 39), (8, 31), (8, 16)]
    _bevel_poly(img, outer, PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    # 4 diagonal brass armor buttresses with corner rivets
    for poly in (
        [(10, 16), (16, 10), (19, 13), (13, 19)],
        [(37, 16), (31, 10), (28, 13), (34, 19)],
        [(10, 31), (16, 37), (19, 34), (13, 28)],
        [(37, 31), (31, 37), (28, 34), (34, 28)],
    ):
        d.polygon(poly, fill=PAL["BRASS_MID"], outline=PAL["BRASS_DARK"])
    for rx, ry in ((14, 13), (33, 13), (14, 33), (33, 33)):
        d.point((rx, ry), fill=PAL["GOLD_HI"])
    # Recessed inner fortress bunker + side exhaust vents
    d.polygon([(17, 14), (30, 14), (34, 18), (34, 29), (30, 33), (17, 33), (13, 29), (13, 18)],
              fill=PAL["BG_DEEP"], outline=PAL["STEEL_LIGHT"])
    for vy in (19, 23, 27):
        d.line((9, vy, 12, vy), fill=PAL["BG_DEEP"])
        d.line((35, vy, 38, vy), fill=PAL["BG_DEEP"])
    # Armored siege-visor brow + glowing crimson cannon optic
    d.polygon([(15, 16), (32, 16), (30, 20), (17, 20)], fill=PAL["STEEL_MID"])
    d.polygon([(17, 28), (30, 28), (32, 32), (15, 32)], fill=PAL["STEEL_DARK"])
    d.rectangle((16, 21, 31, 26), fill=PAL["CRIMSON_DARK"])
    draw_sphere(img, 23.5, 23.5, 4.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"]))
    # Bottom engine vent glow
    for bx in (19, 23, 27):
        d.rectangle((bx, 37, bx + 1, 39), fill=PAL["AMBER"])
    draw_outline(img)
    return img


def gen_boss_siphon_leech():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    for sx, sy, ex, ey in ((14, 14, 5, 5), (34, 14, 42, 5), (14, 34, 5, 42), (34, 34, 42, 42)):
        d.line((sx, sy, ex, ey), fill=PAL["BRASS_MID"], width=4)
        d.line((sx, sy, ex, ey), fill=PAL["GOLD_HI"], width=1)
        d.ellipse((ex - 3, ey - 3, ex + 3, ey + 3), fill=PAL["VIOLET_BRIGHT"], outline=PAL["VIOLET_HI"])
    d.ellipse((8, 8, 39, 39), fill=PAL["CRIMSON_DARK"], outline=PAL["CRIMSON"], width=2)
    d.ellipse((12, 12, 35, 35), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_BRIGHT"], width=2)
    for i in range(8):
        a = i * math.pi / 4.0
        x0, y0 = int(24 + math.cos(a) * 14), int(24 + math.sin(a) * 14)
        x1, y1 = int(24 + math.cos(a) * 8), int(24 + math.sin(a) * 8)
        d.line((x0, y0, x1, y1), fill=PAL["WHITE_HI"], width=2)
    d.ellipse((17, 17, 30, 30), fill=PAL["BG_DEEP"])
    draw_sphere(img, 24, 24, 5.2, (PAL["VIOLET_MID"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_boss_mortar_rig():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.line((14, 30, 5, 42), fill=PAL["BRASS_MID"], width=4)
    d.line((34, 30, 42, 42), fill=PAL["BRASS_MID"], width=4)
    d.line((24, 14, 24, 5), fill=PAL["STEEL_LIGHT"], width=4)
    d.rectangle((5, 16, 13, 30), fill=PAL["STEEL_DARK"], outline=PAL["BRASS_MID"])
    d.rectangle((34, 16, 42, 30), fill=PAL["STEEL_DARK"], outline=PAL["BRASS_MID"])
    for ay in (19, 23, 27):
        d.line((7, ay, 11, ay), fill=PAL["AMBER"])
        d.line((36, ay, 40, ay), fill=PAL["AMBER"])
    d.ellipse((11, 10, 36, 35), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"], width=2)
    d.rectangle((16, 20, 31, 41), fill=PAL["STEEL_DARK"], outline=PAL["BRASS_MID"])
    d.rectangle((14, 36, 33, 42), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    draw_sphere(img, 24, 27, 6.5, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_boss_phantom_weaver():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.ellipse((7, 4, 40, 37), outline=PAL["CYAN_MID"], width=2)
    d.ellipse((11, 8, 36, 33), outline=PAL["CYAN_HI"], width=1)
    cloak = [(24, 6), (36, 16), (40, 38), (33, 33), (28, 43), (24, 35), (19, 43), (14, 33), (7, 38), (11, 16)]
    _dither_fill_poly(img, cloak, PAL["VIOLET_DARK"], PAL["VIOLET_MID"])
    d.polygon([(24, 9), (33, 18), (33, 31), (24, 36), (14, 31), (14, 18)], fill=PAL["BG_SLATE"], outline=PAL["VIOLET_BRIGHT"])
    d.ellipse((16, 13, 31, 28), fill=PAL["BG_DEEP"])
    d.rectangle((19, 19, 21, 21), fill=PAL["CYAN_HI"])
    d.rectangle((26, 19, 28, 21), fill=PAL["CYAN_HI"])
    d.rectangle((23, 15, 25, 17), fill=PAL["WHITE_HI"])
    d.point((24, 24), fill=PAL["VIOLET_HI"])
    draw_outline(img)
    return img


# --- 5 BIOME MEGA BOSSES ---

def gen_boss_reactor_kraken():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # 6 sweeping, tapered S-curve tentacles with cyan plasma sucker nodes
    curves = (
        ((17, 27), (4, 28), (5, 41), 3.1, 1.0),
        ((20, 29), (10, 37), (15, 44), 2.7, 0.9),
        ((22, 30), (19, 38), (21, 44), 2.3, 0.9),
        ((30, 27), (43, 28), (42, 41), 3.1, 1.0),
        ((27, 29), (37, 37), (32, 44), 2.7, 0.9),
        ((25, 30), (28, 38), (26, 44), 2.3, 0.9),
    )
    for p0, p1, p2, r0, r1 in curves:
        _thick_bezier(img, p0, p1, p2, r0, r1, PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    for nx, ny in ((7, 34), (5, 40), (13, 39), (15, 43), (21, 41), (40, 34), (42, 40), (34, 39), (32, 43), (26, 41)):
        d.rectangle((nx, ny, nx + 1, ny + 1), fill=PAL["CYAN_HI"])
    # Tapered biomechanical cephalopod mantle
    mantle = [(24, 3), (34, 8), (37, 19), (33, 28), (14, 28), (10, 19), (13, 8)]
    _bevel_poly(img, mantle, PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    # Brass diving-bell housing + glowing cyan coolant reactor brain
    d.ellipse((13, 6, 34, 26), fill=PAL["BRASS_DARK"], outline=PAL["BRASS_MID"], width=2)
    draw_sphere(img, 23.5, 16.0, 8.6, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.arc((15, 8, 32, 24), start=210, end=330, fill=PAL["BRASS_MID"], width=1)
    d.line((24, 7, 24, 24), fill=PAL["STEEL_DARK"], width=2)
    d.line((15, 16, 32, 16), fill=PAL["STEEL_DARK"], width=1)
    # Fierce angled armored brow crest + slanted crimson-gold abyssal eyes + beak
    d.polygon([(11, 22), (24, 26), (36, 22), (34, 29), (24, 33), (13, 29)], fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
    d.line((15, 25, 20, 27), fill=PAL["CRIMSON"], width=2)
    d.line((32, 25, 27, 27), fill=PAL["CRIMSON"], width=2)
    d.point((19, 26), fill=PAL["GOLD_HI"])
    d.point((28, 26), fill=PAL["GOLD_HI"])
    d.polygon([(21, 30), (26, 30), (24, 35)], fill=PAL["STEEL_LIGHT"])
    draw_outline(img)
    return img


def gen_boss_vault_golem():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Massive layered obsidian-and-gold pauldrons
    lp = [(3, 15), (12, 9), (17, 14), (14, 25), (5, 24)]
    rp = [(44, 15), (35, 9), (30, 14), (33, 25), (42, 24)]
    _bevel_poly(img, lp, PAL["BG_SLATE"], PAL["STEEL_MID"], PAL["GOLD_HI"])
    _bevel_poly(img, rp, PAL["BG_SLATE"], PAL["STEEL_MID"], PAL["GOLD_HI"])
    # Heavy armored forearms/gauntlets flanking torso
    _bevel_poly(img, [(5, 24), (12, 25), (14, 37), (7, 39), (4, 32)], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["BRASS_MID"])
    _bevel_poly(img, [(42, 24), (35, 25), (33, 37), (40, 39), (43, 32)], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["BRASS_MID"])
    d.line((6, 35, 12, 35), fill=PAL["GOLD_HI"])
    d.line((35, 35, 41, 35), fill=PAL["GOLD_HI"])
    # V-tapered monolithic obsidian torso
    torso = [(12, 13), (35, 13), (32, 35), (24, 43), (15, 35)]
    _bevel_poly(img, torso, PAL["BG_DEEP"], PAL["BG_TILE"], PAL["BRASS_MID"])
    d.line((15, 34, 24, 41), fill=PAL["GOLD_HI"], width=1)
    d.line((32, 34, 24, 41), fill=PAL["GOLD_HI"], width=1)
    # Crowned guardian helm with central gold crest + slanted amber eyes
    helm = [(16, 5), (24, 3), (31, 5), (32, 13), (24, 16), (15, 13)]
    _bevel_poly(img, helm, PAL["BG_SLATE"], PAL["STEEL_MID"], PAL["GOLD_HI"])
    d.polygon([(22, 2), (25, 2), (24, 11)], fill=PAL["GOLD_HI"])
    d.polygon([(17, 9), (22, 11), (22, 12), (17, 11)], fill=PAL["AMBER"])
    d.polygon([(30, 9), (25, 11), (25, 12), (30, 11)], fill=PAL["AMBER"])
    d.point((20, 11), fill=PAL["WHITE_HI"])
    d.point((27, 11), fill=PAL["WHITE_HI"])
    # Recessed octagonal gold vault-wheel chest reactor
    d.ellipse((14, 17, 33, 36), fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"], width=2)
    d.ellipse((16, 19, 31, 34), outline=PAL["GOLD_HI"], width=1)
    for i in range(4):
        a = i * math.pi / 2.0 + math.pi / 4.0
        d.line((23, 26, int(23 + math.cos(a) * 8), int(26 + math.sin(a) * 8)), fill=PAL["GOLD_HI"], width=2)
    draw_sphere(img, 23.5, 26.5, 4.3, (PAL["BRASS_DARK"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_boss_plague_brood():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # 6 articulated two-segment tapered arachnid scythe legs (femur + sharp curved tibia)
    legs = (
        # Rear pair rearing high
        ((17, 13), (11, 7), (8, 6), (4, 14)),
        ((30, 13), (36, 7), (39, 6), (43, 14)),
        # Mid pair arching wide
        ((14, 20), (7, 16), (4, 19), (3, 30)),
        ((33, 20), (40, 16), (43, 19), (44, 30)),
        # Front pair hooking forward
        ((16, 27), (9, 29), (7, 34), (8, 43)),
        ((31, 27), (38, 29), (40, 34), (39, 43)),
    )
    for hip, knee, mid, tip in legs:
        _thick_bezier(img, hip, ((hip[0] + knee[0]) // 2, knee[1] - 1), knee, 2.2, 1.8,
                      PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], steps=12)
        _thick_bezier(img, knee, mid, tip, 1.8, 0.7,
                      PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["WHITE_HI"], steps=14)
        d.rectangle((knee[0] - 1, knee[1] - 1, knee[0], knee[1]), fill=PAL["CRIMSON"])
    # Bulbous dark-chitin brood abdomen with recessed glowing venom sacs
    d.ellipse((11, 6, 36, 31), fill=PAL["BG_SLATE"], outline=PAL["CRIMSON_DARK"], width=2)
    draw_sphere(img, 18, 16, 5.2, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"]))
    draw_sphere(img, 29, 16, 5.2, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"]))
    draw_sphere(img, 23.5, 11, 4.5, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["GOLD_HI"]))
    # Segmented chitin spine armor plates gripping over the sacs
    for cy, hw in ((13, 6), (19, 9), (25, 8)):
        d.polygon([(24 - hw, cy), (24, cy - 3), (24 + hw, cy), (24, cy + 3)],
                  fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    # Predatory cephalothorax head + 6 eyes + curved venom fangs
    _bevel_poly(img, [(16, 25), (31, 25), (30, 36), (24, 39), (17, 36)],
                PAL["BG_DEEP"], PAL["STEEL_DARK"], PAL["STEEL_LIGHT"])
    for ex, ey, col in ((20, 30, PAL["GOLD_HI"]), (26, 30, PAL["GOLD_HI"]),
                        (18, 28, PAL["CRIMSON_HI"]), (29, 28, PAL["CRIMSON_HI"]),
                        (22, 28, PAL["CRIMSON"]), (25, 28, PAL["CRIMSON"])):
        d.rectangle((ex, ey, ex + 1, ey + 1), fill=col)
    _thick_bezier(img, (18, 36), (17, 42), (22, 43), 1.6, 0.7, PAL["VIOLET_MID"], PAL["WHITE_HI"], PAL["WHITE_HI"], steps=10)
    _thick_bezier(img, (29, 36), (30, 42), (25, 43), 1.6, 0.7, PAL["VIOLET_MID"], PAL["WHITE_HI"], PAL["WHITE_HI"], steps=10)
    draw_outline(img)
    return img


def gen_boss_glacier_colossus():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    d.polygon([(24, 3), (29, 15), (19, 15)], fill=PAL["CYAN_HI"], outline=PAL["WHITE_HI"])
    d.polygon([(14, 7), (20, 17), (11, 19)], fill=PAL["CYAN_BRIGHT"], outline=PAL["CYAN_HI"])
    d.polygon([(33, 7), (36, 19), (27, 17)], fill=PAL["CYAN_BRIGHT"], outline=PAL["CYAN_HI"])
    d.polygon([(3, 18), (13, 14), (15, 31), (6, 33)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(44, 18), (34, 14), (32, 31), (41, 33)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(24, 12), (37, 24), (24, 43), (10, 24)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_BRIGHT"])
    d.polygon([(24, 12), (24, 43), (10, 24)], fill=PAL["CYAN_MID"])
    d.polygon([(24, 14), (33, 24), (24, 36), (15, 24)], fill=PAL["BG_SLATE"], outline=PAL["WHITE_HI"])
    draw_sphere(img, 24, 24, 5.5, (PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.rectangle((19, 18, 22, 20), fill=PAL["WHITE_HI"])
    d.rectangle((25, 18, 28, 20), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_boss_furnace_titan():
    img = new_canvas(48, 48)
    d = ImageDraw.Draw(img)
    # Sweeping curved iron foundry horns with glowing ember tips
    _thick_bezier(img, (15, 12), (6, 9), (10, 3), 2.8, 1.0, PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    _thick_bezier(img, (32, 12), (41, 9), (37, 3), 2.8, 1.0, PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    d.point((10, 3), fill=PAL["GOLD_HI"])
    d.point((37, 3), fill=PAL["GOLD_HI"])
    # Massive spiked forge pauldrons with glowing crimson magma vents
    _bevel_poly(img, [(2, 22), (7, 13), (15, 15), (14, 29), (4, 28)], PAL["STEEL_DARK"], PAL["BRASS_MID"], PAL["GOLD_HI"])
    _bevel_poly(img, [(45, 22), (40, 13), (32, 15), (33, 29), (43, 28)], PAL["STEEL_DARK"], PAL["BRASS_MID"], PAL["GOLD_HI"])
    d.line((6, 20, 11, 22), fill=PAL["CRIMSON_HI"], width=2)
    d.line((41, 20, 36, 22), fill=PAL["CRIMSON_HI"], width=2)
    # Heavy tapered iron juggernaut torso
    torso = [(11, 18), (36, 18), (34, 38), (24, 44), (13, 38)]
    _bevel_poly(img, torso, PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"])
    # Roaring incandescent crucible core inside chest
    draw_sphere(img, 23.5, 30.0, 8.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    # Angled V-shaped forged iron ribcage jaws gripping the molten core
    for ry in (24, 29, 34):
        d.line((13, ry - 1, 21, ry + 2), fill=PAL["STEEL_DARK"], width=2)
        d.line((34, ry - 1, 26, ry + 2), fill=PAL["STEEL_DARK"], width=2)
        d.line((14, ry - 1, 20, ry + 1), fill=PAL["STEEL_LIGHT"], width=1)
        d.line((33, ry - 1, 27, ry + 1), fill=PAL["STEEL_LIGHT"], width=1)
    # Anvil jaw chin plate
    d.polygon([(18, 39), (29, 39), (27, 43), (20, 43)], fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    # Fierce recessed forge-demon helm + downward-slanted blazing eyes
    helm = [(14, 8), (24, 6), (33, 8), (34, 18), (24, 21), (13, 18)]
    _bevel_poly(img, helm, PAL["BG_DEEP"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"])
    d.rectangle((23, 8, 24, 19), fill=PAL["BRASS_MID"])
    d.line((16, 13, 21, 15), fill=PAL["CRIMSON"], width=2)
    d.line((31, 13, 26, 15), fill=PAL["CRIMSON"], width=2)
    d.line((17, 13, 20, 14), fill=PAL["GOLD_HI"], width=1)
    d.line((30, 13, 27, 14), fill=PAL["GOLD_HI"], width=1)
    draw_outline(img)
    return img


BOSS_BUILDERS = (
    ("boss_hive_matriarch",  "01 HIVE MATRIARCH",  gen_boss_hive_matriarch),
    ("boss_mirror_twins",    "02 MIRROR TWINS",    gen_boss_mirror_twins),
    ("boss_iron_bastion",    "03 IRON BASTION",    gen_boss_iron_bastion),
    ("boss_siphon_leech",    "04 SIPHON LEECH",    gen_boss_siphon_leech),
    ("boss_mortar_rig",      "05 MORTAR RIG",      gen_boss_mortar_rig),
    ("boss_phantom_weaver",  "06 PHANTOM WEAVER",  gen_boss_phantom_weaver),
    ("boss_reactor_kraken",  "07 REACTOR KRAKEN",  gen_boss_reactor_kraken),
    ("boss_vault_golem",     "08 VAULT GOLEM",     gen_boss_vault_golem),
    ("boss_plague_brood",    "09 PLAGUE BROOD",    gen_boss_plague_brood),
    ("boss_glacier_colossus","10 GLACIER COLOSSUS",gen_boss_glacier_colossus),
    ("boss_furnace_titan",   "11 FURNACE TITAN",   gen_boss_furnace_titan),
)


def generate(content_manifest):
    os.makedirs(RAW_DIR, exist_ok=True)
    generated = []
    for name, label, fn in BOSS_BUILDERS:
        img = fn()
        fn_png = f"{name}.png"
        img.save(os.path.join(RAW_DIR, fn_png))
        content_manifest.append((name, fn_png, img.width, img.height))
        generated.append((label, img))
    return generated


def save_contact_sheet(generated, out_path):
    cols, scale = 4, 4
    rows = (len(generated) + cols - 1) // cols
    cell_w, cell_h = 48 * scale + 28, 48 * scale + 42
    sheet = Image.new("RGBA", (cols * cell_w + 16, rows * cell_h + 16), PAL["BG_DEEP"])
    d = ImageDraw.Draw(sheet)
    for idx, (label, img) in enumerate(generated):
        c, r = idx % cols, idx // cols
        x0 = 8 + c * cell_w
        y0 = 8 + r * cell_h
        d.rectangle((x0 + 4, y0 + 4, x0 + cell_w - 5, y0 + cell_h - 5),
                    fill=PAL["BG_SLATE"], outline=PAL["STEEL_MID"])
        zoomed = img.resize((48 * scale, 48 * scale), Image.NEAREST)
        sheet.alpha_composite(zoomed, (x0 + 14, y0 + 10))
        d.text((x0 + 14, y0 + 48 * scale + 16), label, fill=PAL["GOLD_HI"])
    sheet.save(out_path)


if __name__ == "__main__":
    m = []
    gen = generate(m)
    preview = os.path.join(ASSETS_DIR, "preview_batch1_bosses.png")
    save_contact_sheet(gen, preview)
    print(f"Regenerated {len(gen)} boss sprites + preview sheet: {preview}")
