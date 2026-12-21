import math
import os
from PIL import Image, ImageDraw
from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
ASSETS_DIR = os.path.join(ROOT_DIR, "assets")


def _px(img, x, y, col):
    if 0 <= x < img.width and 0 <= y < img.height:
        img.putpixel((x, y), col)


# ======================== VOLT (01..08) ========================

def gen_ico_storm_bolt():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Dark storm anvil top + jagged multi-tone lightning bolt
    d.ellipse((3, 2, 11, 7), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.ellipse((8, 2, 16, 7), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    d.polygon([(11, 5), (5, 11), (10, 11), (7, 18), (15, 10), (10, 10)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(11, 6), (7, 10), (10, 10), (9, 15), (13, 10), (10, 10)], fill=PAL["WHITE_HI"])
    _px(img, 4, 14, PAL["CYAN_HI"])
    _px(img, 15, 15, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_railgun():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Angled twin-rail electromagnetic barrel with glowing cyan coils
    d.polygon([(2, 13), (14, 3), (17, 6), (5, 16)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((4, 14, 15, 5), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((5, 13, 15, 5), fill=PAL["WHITE_HI"], width=1)
    for ox, oy in ((6, 11), (9, 8), (12, 6)):
        d.line((ox - 1, oy - 1, ox + 1, oy + 1), fill=PAL["BRASS_MID"], width=1)
        _px(img, ox, oy, PAL["GOLD_HI"])
    # Muzzle flash star at upper right
    d.ellipse((14, 2, 18, 6), fill=PAL["CYAN_HI"])
    _px(img, 16, 4, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_static_flip():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Mini stylized arcade flipper crackling with cyan static
    d.polygon([(3, 7), (16, 12), (16, 15), (4, 12), (2, 9)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((6, 9, 15, 13), fill=PAL["CYAN_BRIGHT"], width=2)
    d.line((6, 9, 14, 12), fill=PAL["WHITE_HI"], width=1)
    d.ellipse((2, 7, 6, 11), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    # Crackling arc lines above blade
    d.line((6, 5, 9, 3, 11, 6, 15, 4), fill=PAL["CYAN_HI"], width=1)
    _px(img, 9, 3, PAL["WHITE_HI"])
    _px(img, 15, 4, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_arc_orb():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.arc((2, 2, 17, 17), start=20, end=155, fill=PAL["CYAN_BRIGHT"], width=1)
    d.arc((2, 2, 17, 17), start=200, end=335, fill=PAL["CYAN_HI"], width=1)
    draw_sphere(img, 9.5, 9.5, 5.2, (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    _px(img, 3, 7, PAL["WHITE_HI"])
    _px(img, 16, 12, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_dynamo():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Steel end-caps + wound copper/brass dynamo cylinder + top spark
    d.rectangle((3, 6, 5, 16), fill=PAL["STEEL_LIGHT"], outline=PAL["STEEL_DARK"])
    d.rectangle((14, 6, 16, 16), fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.rectangle((6, 7, 13, 15), fill=PAL["BRASS_MID"])
    for cx in (7, 9, 11, 13):
        d.line((cx, 7, cx, 15), fill=PAL["GOLD_HI"] if (cx & 2) else PAL["BRASS_DARK"])
    d.line((6, 8, 13, 8), fill=PAL["GOLD_HI"])
    # Electric arc jumping across top terminals
    d.rectangle((5, 4, 6, 6), fill=PAL["CYAN_MID"])
    d.rectangle((13, 4, 14, 6), fill=PAL["CYAN_MID"])
    d.line((6, 4, 9, 2, 11, 5, 13, 4), fill=PAL["CYAN_HI"], width=1)
    _px(img, 9, 2, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_overload():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    for i in range(8):
        a = i * math.pi / 4.0
        r = 7.5 if (i % 2 == 0) else 5.5
        ex, ey = int(round(9.5 + math.cos(a) * r)), int(round(9.5 + math.sin(a) * r))
        d.line((9, 9, ex, ey), fill=PAL["CYAN_BRIGHT"] if (i % 2 == 0) else PAL["GOLD_HI"], width=2)
    draw_sphere(img, 9.5, 9.5, 4.0, (PAL["CYAN_MID"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_tesla_spire():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Stepped brass base + tapered coil spire + glowing crown toroid
    d.rectangle((5, 15, 14, 17), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((8, 7, 11, 15), fill=PAL["BRASS_MID"])
    for ry in (9, 11, 13):
        d.line((7, ry, 12, ry), fill=PAL["GOLD_HI"])
    draw_sphere(img, 9.5, 5.5, 3.0, (PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.line((6, 5, 3, 3, 2, 6), fill=PAL["CYAN_HI"])
    d.line((13, 5, 16, 3, 17, 6), fill=PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_emp_wave():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Nested expanding sonar shock arcs shattering a right-side shield
    d.arc((2, 3, 13, 16), start=295, end=65, fill=PAL["CYAN_MID"], width=2)
    d.arc((5, 5, 15, 14), start=295, end=65, fill=PAL["CYAN_BRIGHT"], width=2)
    d.arc((8, 7, 17, 12), start=295, end=65, fill=PAL["WHITE_HI"], width=1)
    draw_sphere(img, 4.5, 9.5, 2.5, (PAL["CYAN_MID"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    # Cracked crimson barrier fragments peeling off right edge
    d.line((15, 3, 17, 7), fill=PAL["CRIMSON_HI"], width=2)
    d.line((17, 12, 15, 16), fill=PAL["CRIMSON_HI"], width=2)
    _px(img, 16, 9, PAL["GOLD_HI"])
    draw_outline(img)
    return img


# ======================== SWARM (09..16) ========================

def gen_ico_clone_orbs():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Linking triangular split trails + 3 shaded mini-balls
    d.line((9, 5, 5, 14), fill=PAL["VIOLET_MID"], width=1)
    d.line((9, 5, 14, 14), fill=PAL["VIOLET_MID"], width=1)
    d.line((5, 14, 14, 14), fill=PAL["VIOLET_DARK"], width=1)
    draw_sphere(img, 9.5, 5.5, 3.3, (PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"]))
    draw_sphere(img, 5.5, 13.5, 3.2, (PAL["CYAN_DARK"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_sphere(img, 13.5, 13.5, 3.2, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_drone_wing():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Swept stealth interceptor drone pointing up
    d.polygon([(9, 2), (17, 14), (12, 13), (9, 17), (7, 13), (2, 14)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(9, 4), (13, 12), (9, 14), (6, 12)], fill=PAL["VIOLET_MID"])
    d.line((9, 3, 9, 14), fill=PAL["VIOLET_HI"])
    d.rectangle((8, 7, 11, 9), fill=PAL["CYAN_HI"])
    _px(img, 9, 16, PAL["GOLD_HI"])
    _px(img, 10, 16, PAL["AMBER"])
    draw_outline(img)
    return img


def gen_ico_turret_pod():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Tripod legs + gunmetal dome + glowing twin cannon barrels
    d.line((6, 13, 3, 17), fill=PAL["STEEL_LIGHT"], width=2)
    d.line((13, 13, 16, 17), fill=PAL["STEEL_LIGHT"], width=2)
    d.line((9, 14, 9, 17), fill=PAL["STEEL_MID"], width=2)
    d.rectangle((7, 2, 8, 8), fill=PAL["STEEL_LIGHT"])
    d.rectangle((11, 2, 12, 8), fill=PAL["STEEL_LIGHT"])
    _px(img, 7, 2, PAL["GOLD_HI"])
    _px(img, 11, 2, PAL["GOLD_HI"])
    draw_sphere(img, 9.5, 10.5, 4.6, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"]))
    d.line((6, 11, 13, 11), fill=PAL["STEEL_DARK"])
    draw_outline(img)
    return img


def gen_ico_hive_egg():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Organic armored brood pod with glowing amber core ribs
    draw_sphere(img, 9.5, 10.0, 6.2, (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"]))
    draw_sphere(img, 9.5, 10.5, 3.4, (PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    d.arc((4, 6, 15, 11), start=190, end=350, fill=PAL["STEEL_DARK"], width=1)
    d.arc((4, 10, 15, 15), start=190, end=350, fill=PAL["STEEL_DARK"], width=1)
    draw_outline(img)
    return img


def gen_ico_prism_beam():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line((2, 13, 7, 10), fill=PAL["WHITE_HI"], width=2)
    d.line((12, 9, 17, 5), fill=PAL["CYAN_HI"], width=2)
    d.line((12, 11, 17, 11), fill=PAL["VIOLET_HI"], width=2)
    d.line((12, 13, 17, 16), fill=PAL["GOLD_HI"], width=2)
    d.polygon([(9, 4), (14, 15), (5, 15)], fill=PAL["VIOLET_DARK"], outline=PAL["WHITE_HI"])
    d.polygon([(9, 5), (9, 14), (6, 14)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(9, 5), (13, 14), (9, 14)], fill=PAL["VIOLET_MID"])
    draw_outline(img)
    return img


def gen_ico_swarm_fang():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Triple sweeping diagonal energy claw slashes
    for off in (-4, 0, 4):
        d.line((3 + max(0, off), 15 + min(0, off), 15 + min(0, off), 3 + max(0, off)),
               fill=PAL["VIOLET_BRIGHT"], width=3)
        d.line((4 + max(0, off), 14 + min(0, off), 14 + min(0, off), 4 + max(0, off)),
               fill=PAL["WHITE_HI"], width=1)
    draw_outline(img)
    return img


def gen_ico_nano_cloud():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Swirling cluster of mini-swarm nodes around bright core
    orbs = ((9.5, 9.5, 3.0, True), (5, 6, 1.8, False), (14, 5, 1.8, True),
            (15, 12, 1.9, False), (6, 14, 1.8, True), (11, 15, 1.6, False), (4, 10, 1.5, False))
    for cx, cy, r, bright in orbs:
        ramp = (PAL["VIOLET_MID"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"]) if bright else (PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"])
        draw_sphere(img, cx, cy, r, ramp)
    draw_outline(img)
    return img


def gen_ico_echo_mirror():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Ornate silver/brass oval mirror with diagonal glass sheen & violet reflection
    d.ellipse((4, 2, 15, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.ellipse((6, 4, 13, 15), fill=PAL["VIOLET_DARK"], outline=PAL["CYAN_HI"])
    d.line((7, 7, 11, 5), fill=PAL["WHITE_HI"])
    d.line((7, 10, 12, 7), fill=PAL["CYAN_BRIGHT"])
    draw_sphere(img, 9.5, 11.5, 2.2, (PAL["VIOLET_MID"], PAL["VIOLET_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


# ======================== KINETIC (17..24) ========================

def gen_ico_meteor_ball():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Blazing comet flame tail streaking from upper-right to heavy meteor ball
    d.polygon([(17, 2), (12, 4), (7, 9), (10, 13), (15, 8)], fill=PAL["CRIMSON"])
    d.polygon([(16, 3), (12, 6), (8, 10), (10, 12), (14, 7)], fill=PAL["AMBER"])
    d.line((15, 4, 10, 9), fill=PAL["GOLD_HI"], width=1)
    draw_sphere(img, 7.0, 12.5, 4.4, (PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_sledge_hammer():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Diagonal heavy warhammer haft + beveled steel-and-brass head
    d.line((3, 16, 12, 7), fill=PAL["BRASS_MID"], width=3)
    d.line((3, 16, 11, 8), fill=PAL["GOLD_HI"], width=1)
    d.polygon([(8, 4), (12, 2), (17, 7), (15, 11), (10, 6)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((11, 3, 16, 8), fill=PAL["WHITE_HI"])
    d.line((9, 5, 14, 10), fill=PAL["STEEL_DARK"])
    draw_outline(img)
    return img


def gen_ico_shatter_shield():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Left & right cracked halves of a heavy cyan-steel shield splitting apart
    d.polygon([(8, 3), (3, 5), (4, 13), (8, 17), (7, 11), (9, 8)], fill=PAL["STEEL_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(11, 3), (16, 5), (15, 13), (11, 17), (12, 10), (10, 7)], fill=PAL["STEEL_DARK"], outline=PAL["CYAN_BRIGHT"])
    d.line((9, 4, 10, 8, 8, 12, 10, 16), fill=PAL["GOLD_HI"], width=1)
    _px(img, 9, 9, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_rocket_boot():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Pointed kinetic thruster cone firing hot exhaust downward
    d.polygon([(9, 2), (14, 10), (13, 13), (6, 13), (5, 10)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line((9, 3, 7, 11), fill=PAL["WHITE_HI"])
    d.rectangle((6, 10, 13, 12), fill=PAL["BRASS_MID"])
    d.polygon([(6, 13), (13, 13), (9, 18)], fill=PAL["CRIMSON"])
    d.polygon([(7, 13), (12, 13), (9, 17)], fill=PAL["AMBER"])
    d.polygon([(8, 13), (11, 13), (9, 15)], fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_rail_track():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Twin brass wireform rails with bright glowing upward boost chevrons
    d.line((4, 17, 7, 3), fill=PAL["BRASS_MID"], width=2)
    d.line((15, 17, 12, 3), fill=PAL["BRASS_MID"], width=2)
    d.line((4, 17, 7, 3), fill=PAL["GOLD_HI"], width=1)
    for cy, col in ((14, PAL["CYAN_MID"]), (10, PAL["CYAN_BRIGHT"]), (6, PAL["WHITE_HI"])):
        d.line((7, cy + 1, 9, cy - 1), fill=col, width=2)
        d.line((12, cy + 1, 10, cy - 1), fill=col, width=2)
    draw_outline(img)
    return img


def gen_ico_crosshair():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((3, 3, 16, 16), outline=PAL["STEEL_LIGHT"], width=2)
    d.ellipse((5, 5, 14, 14), outline=PAL["CRIMSON"], width=1)
    d.line((9, 1, 9, 6), fill=PAL["WHITE_HI"], width=2)
    d.line((9, 13, 9, 18), fill=PAL["WHITE_HI"], width=2)
    d.line((1, 9, 6, 9), fill=PAL["WHITE_HI"], width=2)
    d.line((13, 9, 18, 9), fill=PAL["WHITE_HI"], width=2)
    d.rectangle((9, 9, 10, 10), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_impact_star():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    pts = []
    for i in range(12):
        a = i * math.pi / 6.0 - math.pi / 2.0
        r = 7.8 if (i % 2 == 0) else 3.6
        pts.append((int(round(9.5 + math.cos(a) * r)), int(round(9.5 + math.sin(a) * r))))
    d.polygon(pts, fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    draw_sphere(img, 9.5, 9.5, 3.6, (PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_iron_fist():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Armored gauntlet punch silhouette with brass cuff & highlighted knuckles
    d.rectangle((5, 14, 14, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.polygon([(4, 6), (15, 6), (16, 13), (14, 14), (5, 14), (3, 11)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    for kx in (5, 8, 11, 14):
        d.rectangle((kx, 5, kx + 1, 7), fill=PAL["WHITE_HI"])
    d.line((5, 9, 14, 9), fill=PAL["STEEL_DARK"])
    d.rectangle((3, 9, 6, 12), fill=PAL["STEEL_LIGHT"])
    draw_outline(img)
    return img


# ======================== GREED (25..32) ========================

def gen_ico_gold_crown():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 15), (2, 6), (6, 10), (9, 4), (13, 10), (17, 6), (17, 15)], fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    d.rectangle((3, 13, 16, 15), fill=PAL["BRASS_MID"])
    d.line((3, 13, 16, 13), fill=PAL["GOLD_HI"])
    _px(img, 9, 4, PAL["WHITE_HI"])
    _px(img, 2, 6, PAL["WHITE_HI"])
    _px(img, 17, 6, PAL["WHITE_HI"])
    # Inlaid crown jewels
    d.rectangle((9, 11, 10, 12), fill=PAL["CRIMSON_HI"])
    _px(img, 5, 12, PAL["CYAN_HI"])
    _px(img, 14, 12, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_bribe_sack():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Tied treasure sack with brass collar & gleaming coins spilling out top
    draw_sphere(img, 9.5, 12.0, 5.6, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    d.rectangle((6, 6, 13, 8), fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
    d.polygon([(6, 3), (13, 3), (12, 6), (7, 6)], fill=PAL["BRASS_MID"])
    draw_sphere(img, 8.0, 4.0, 1.8, (PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_sphere(img, 11.5, 4.5, 1.8, (PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    # Stamped currency diamond on belly of pouch
    d.polygon([(9, 10), (12, 12), (9, 15), (7, 12)], fill=PAL["BRASS_DARK"])
    _px(img, 9, 12, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_diamond_gem():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Faceted gleaming cyan-white cut diamond
    d.polygon([(5, 4), (14, 4), (17, 8), (9, 17), (2, 8)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(5, 4), (14, 4), (12, 8), (7, 8)], fill=PAL["WHITE_HI"])
    d.polygon([(2, 8), (7, 8), (9, 17)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(12, 8), (17, 8), (9, 17)], fill=PAL["CYAN_DARK"])
    d.line((7, 8, 9, 16), fill=PAL["CYAN_HI"])
    _px(img, 6, 5, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_golden_key():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Diagonal ornate vault key with jeweled bow & notched bit
    d.ellipse((2, 9, 9, 16), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    d.ellipse((4, 11, 7, 14), fill=PAL["BG_DEEP"])
    d.line((8, 11, 16, 3), fill=PAL["AMBER"], width=3)
    d.line((8, 10, 15, 3), fill=PAL["WHITE_HI"], width=1)
    d.line((13, 6, 16, 9), fill=PAL["GOLD_HI"], width=2)
    d.line((15, 4, 17, 6), fill=PAL["GOLD_HI"], width=2)
    draw_outline(img)
    return img


def gen_ico_poker_chip():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    draw_sphere(img, 9.5, 9.5, 7.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"]))
    # Crisp white-and-gold casino chip edge stripes
    for sx, sy in ((9, 2), (9, 16), (2, 9), (16, 9), (4, 4), (14, 4), (4, 14), (14, 14)):
        d.rectangle((sx, sy, sx + 1, sy + 1), fill=PAL["WHITE_HI"])
    d.ellipse((5, 5, 14, 14), fill=PAL["BG_DEEP"], outline=PAL["GOLD_HI"])
    d.polygon([(9, 6), (11, 9), (9, 13), (7, 9)], fill=PAL["GOLD_HI"])
    _px(img, 9, 9, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_scale_balance():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Brass balance pillar + tilted gold beam + twin pans
    d.rectangle((6, 16, 13, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.line((9, 4, 9, 16), fill=PAL["AMBER"], width=2)
    d.line((3, 6, 16, 4), fill=PAL["GOLD_HI"], width=2)
    # Left hanging pan (heavier, holding gold coin)
    d.line((4, 6, 3, 11), fill=PAL["STEEL_LIGHT"])
    d.line((4, 6, 6, 11), fill=PAL["STEEL_LIGHT"])
    d.arc((2, 9, 7, 14), start=0, end=180, fill=PAL["GOLD_HI"], width=2)
    # Right hanging pan
    d.line((15, 4, 13, 9), fill=PAL["STEEL_LIGHT"])
    d.line((15, 4, 17, 9), fill=PAL["STEEL_LIGHT"])
    d.arc((12, 7, 17, 12), start=0, end=180, fill=PAL["AMBER"], width=2)
    draw_outline(img)
    return img


def gen_ico_vault_door():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 2, 17, 17), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.ellipse((4, 4, 15, 15), fill=PAL["BG_SLATE"], outline=PAL["BRASS_MID"])
    for i in range(6):
        a = i * math.pi / 3.0
        d.line((9, 9, int(round(9.5 + math.cos(a) * 5.2)), int(round(9.5 + math.sin(a) * 5.2))),
               fill=PAL["GOLD_HI"], width=1)
    draw_sphere(img, 9.5, 9.5, 2.5, (PAL["BRASS_DARK"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_jackpot_7():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Bold beveled golden arcade "7" with sparkling highlights
    d.polygon([(4, 3), (16, 3), (16, 6), (10, 17), (6, 17), (12, 6), (4, 6)], fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    d.line((5, 4, 15, 4), fill=PAL["WHITE_HI"])
    d.line((13, 6, 8, 16), fill=PAL["GOLD_HI"])
    _px(img, 3, 2, PAL["WHITE_HI"])
    _px(img, 16, 11, PAL["CRIMSON_HI"])
    _px(img, 4, 12, PAL["CYAN_HI"])
    draw_outline(img)
    return img


# ======================== BLOOD / CURSED (33..40) ========================

def gen_ico_blood_drop():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Sculpted glossy 3D crimson drop
    d.polygon([(9, 2), (14, 10), (5, 10)], fill=PAL["CRIMSON"])
    draw_sphere(img, 9.5, 11.8, 5.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"]))
    d.line((9, 3, 7, 9), fill=PAL["CRIMSON_HI"])
    _px(img, 7, 10, PAL["WHITE_HI"])
    _px(img, 8, 9, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_reaper_scythe():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Sweeping curved death-scythe blade + obsidian/crimson pole
    d.line((5, 17, 13, 4), fill=PAL["STEEL_DARK"], width=2)
    d.line((6, 16, 13, 5), fill=PAL["CRIMSON"], width=1)
    d.polygon([(14, 3), (5, 3), (2, 7), (6, 6), (12, 7)], fill=PAL["STEEL_LIGHT"])
    d.line((13, 3, 5, 3), fill=PAL["WHITE_HI"])
    d.line((5, 3, 2, 7), fill=PAL["WHITE_HI"])
    d.line((11, 6, 4, 6), fill=PAL["STEEL_MID"])
    draw_outline(img)
    return img


def gen_ico_cursed_skull():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Horned bone cranium + glowing crimson eye sockets
    d.polygon([(3, 3), (6, 5), (5, 8), (3, 6)], fill=PAL["CRIMSON"])
    d.polygon([(16, 3), (13, 5), (14, 8), (16, 6)], fill=PAL["CRIMSON"])
    d.ellipse((4, 3, 15, 14), fill=PAL["WHITE_HI"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((6, 12, 13, 17), fill=PAL["STEEL_LIGHT"])
    d.rectangle((6, 8, 8, 10), fill=PAL["BG_DEEP"])
    d.rectangle((11, 8, 13, 10), fill=PAL["BG_DEEP"])
    _px(img, 7, 9, PAL["CRIMSON_HI"])
    _px(img, 12, 9, PAL["CRIMSON_HI"])
    for tx in (7, 9, 11):
        d.line((tx, 14, tx, 16), fill=PAL["WHITE_HI"])
        d.line((tx + 1, 14, tx + 1, 16), fill=PAL["BG_DEEP"])
    draw_outline(img)
    return img


def gen_ico_dread_eye():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Almond occult eye with crimson iris and vertical obsidian slit pupil
    d.polygon([(2, 9), (6, 4), (13, 4), (17, 9), (13, 15), (6, 15)], fill=PAL["VIOLET_DARK"], outline=PAL["CRIMSON_HI"])
    d.polygon([(4, 9), (7, 6), (12, 6), (15, 9), (12, 13), (7, 13)], fill=PAL["WHITE_HI"])
    draw_sphere(img, 9.5, 9.5, 3.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["GOLD_HI"]))
    d.line((9, 7, 9, 12), fill=PAL["OUTLINE"], width=2)
    _px(img, 8, 8, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_pact_scroll():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Dark occult scroll with brass rollers, glowing runes & red wax seal
    d.rectangle((3, 3, 16, 5), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((3, 14, 16, 16), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((4, 5, 15, 14), fill=PAL["BG_SLATE"], outline=PAL["STEEL_MID"])
    d.line((6, 7, 13, 7), fill=PAL["CRIMSON_HI"])
    d.line((6, 9, 11, 9), fill=PAL["VIOLET_HI"])
    d.line((6, 11, 10, 11), fill=PAL["CRIMSON"])
    draw_sphere(img, 13.0, 12.0, 2.2, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"]))
    draw_outline(img)
    return img


def gen_ico_glass_shard():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Razor-sharp fractured translucent crystal blade
    d.polygon([(14, 2), (16, 6), (8, 17), (4, 15), (7, 10), (5, 9)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(14, 3), (10, 11), (8, 15), (6, 14)], fill=PAL["CYAN_BRIGHT"])
    d.line((14, 3, 7, 14), fill=PAL["WHITE_HI"])
    _px(img, 14, 3, PAL["WHITE_HI"])
    _px(img, 12, 13, PAL["CYAN_HI"])
    _px(img, 4, 6, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_soul_jar():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Corked glass phylactery containing a bright spectral wisp
    d.rectangle((7, 2, 12, 5), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((6, 5, 13, 7), fill=PAL["STEEL_LIGHT"])
    d.rounded_rectangle((4, 7, 15, 17), radius=3, fill=PAL["BG_DEEP"], outline=PAL["CYAN_HI"])
    draw_sphere(img, 9.5, 12.0, 3.3, (PAL["VIOLET_DARK"], PAL["VIOLET_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    d.line((5, 9, 5, 14), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_iron_chain():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Three interlocking heavy forged steel chain links diagonally
    for x0, y0, hi in ((2, 11, True), (6, 7, False), (10, 3, True)):
        d.rounded_rectangle((x0, y0, x0 + 7, y0 + 6), radius=2, outline=PAL["STEEL_LIGHT"] if hi else PAL["STEEL_MID"], width=2)
        _px(img, x0 + 1, y0 + 1, PAL["WHITE_HI"] if hi else PAL["STEEL_LIGHT"])
    draw_outline(img)
    return img


# ======================== CONTROL / HARD-APEX (41..48) ========================

def gen_ico_hourglass():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 2, 15, 4), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((4, 15, 15, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.polygon([(5, 4), (14, 4), (10, 9), (14, 15), (5, 15), (9, 9)], fill=PAL["BG_DEEP"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(6, 5), (13, 5), (9, 8)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(9, 12), (13, 14), (6, 14)], fill=PAL["GOLD_HI"])
    d.line((9, 9, 9, 13), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_bullet_time():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Sleek cyan chrono-watch with motion-trailed sweeping hand
    d.ellipse((2, 3, 17, 18), fill=PAL["STEEL_MID"], outline=PAL["CYAN_HI"])
    d.ellipse((4, 5, 15, 16), fill=PAL["BG_DEEP"], outline=PAL["CYAN_MID"])
    d.rectangle((8, 1, 11, 3), fill=PAL["GOLD_HI"])
    d.polygon([(9, 10), (9, 6), (13, 8)], fill=PAL["CYAN_DARK"])
    d.line((9, 10, 9, 6), fill=PAL["WHITE_HI"], width=1)
    d.line((9, 10, 14, 10), fill=PAL["GOLD_HI"], width=1)
    _px(img, 9, 10, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_aegis_wall():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Reinforced hexagonal cyan energy barrier with brass clamps
    d.polygon([(3, 6), (9, 3), (16, 6), (16, 13), (9, 16), (3, 13)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"])
    d.polygon([(5, 7), (9, 5), (14, 7), (14, 12), (9, 14), (5, 12)], fill=PAL["CYAN_BRIGHT"])
    d.line((6, 7, 13, 12), fill=PAL["WHITE_HI"])
    d.rectangle((2, 8, 4, 11), fill=PAL["GOLD_HI"])
    d.rectangle((15, 8, 17, 11), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_warp_ring():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 4, 17, 15), outline=PAL["VIOLET_BRIGHT"], width=3)
    d.ellipse((3, 5, 16, 14), outline=PAL["CYAN_HI"], width=1)
    d.ellipse((6, 7, 13, 12), fill=PAL["BG_DEEP"])
    d.line((7, 9, 12, 9), fill=PAL["WHITE_HI"])
    d.line((9, 7, 9, 12), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_sovereign_star():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Radiant 8-point Hard-Mode gold & crimson sovereign crest
    for i in range(8):
        a = i * math.pi / 4.0
        r = 7.8 if (i % 2 == 0) else 5.2
        ex, ey = int(round(9.5 + math.cos(a) * r)), int(round(9.5 + math.sin(a) * r))
        d.line((9, 9, ex, ey), fill=PAL["GOLD_HI"] if (i % 2 == 0) else PAL["CRIMSON"], width=2)
    d.polygon([(9, 4), (14, 9), (9, 15), (5, 9)], fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
    draw_sphere(img, 9.5, 9.5, 2.8, (PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_antimatter_orb():
    img = new_canvas(20, 20)
    px = img.load()
    for y in range(2, 18):
        for x in range(2, 18):
            dist = math.hypot(x - 9.5, y - 9.5)
            if dist <= 3.8:
                px[x, y] = PAL["OUTLINE"]
            elif dist <= 5.2:
                px[x, y] = PAL["VIOLET_HI"] if (x + y < 19) else PAL["VIOLET_BRIGHT"]
            elif dist <= 6.8:
                px[x, y] = PAL["CYAN_HI"] if (x + y < 19) else PAL["VIOLET_MID"]
    _px(img, 6, 5, PAL["WHITE_HI"])
    _px(img, 14, 13, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_cosmic_eye():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Celestial gold astrolabe rings encircling a supernova eye
    d.ellipse((2, 5, 17, 14), outline=PAL["GOLD_HI"], width=2)
    d.ellipse((5, 2, 14, 17), outline=PAL["VIOLET_BRIGHT"], width=2)
    draw_sphere(img, 9.5, 9.5, 3.8, (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["WHITE_HI"]))
    d.rectangle((9, 9, 10, 10), fill=PAL["BG_DEEP"])
    _px(img, 8, 8, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_apex_blade():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Vertical Hard-Mode crimson-and-gold greatsword pointing skyward
    d.polygon([(9, 1), (12, 5), (11, 13), (8, 13), (7, 5)], fill=PAL["CRIMSON"], outline=PAL["GOLD_HI"])
    d.line((9, 2, 9, 12), fill=PAL["WHITE_HI"])
    d.polygon([(4, 12), (15, 12), (13, 14), (6, 14)], fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
    d.line((9, 14, 9, 17), fill=PAL["BRASS_MID"], width=2)
    d.rectangle((8, 17, 10, 18), fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


ICON_BUILDERS = (
    # Volt (01..08)
    ("ico_storm_bolt",     "01 STORM BOLT",     gen_ico_storm_bolt),
    ("ico_railgun",        "02 RAILGUN",        gen_ico_railgun),
    ("ico_static_flip",    "03 STATIC FLIP",    gen_ico_static_flip),
    ("ico_arc_orb",        "04 ARC ORB",        gen_ico_arc_orb),
    ("ico_dynamo",         "05 DYNAMO",         gen_ico_dynamo),
    ("ico_overload",       "06 OVERLOAD",       gen_ico_overload),
    ("ico_tesla_spire",    "07 TESLA SPIRE",    gen_ico_tesla_spire),
    ("ico_emp_wave",       "08 EMP WAVE",       gen_ico_emp_wave),
    # Swarm (09..16)
    ("ico_clone_orbs",     "09 CLONE ORBS",     gen_ico_clone_orbs),
    ("ico_drone_wing",     "10 DRONE WING",     gen_ico_drone_wing),
    ("ico_turret_pod",     "11 TURRET POD",     gen_ico_turret_pod),
    ("ico_hive_egg",       "12 HIVE EGG",       gen_ico_hive_egg),
    ("ico_prism_beam",     "13 PRISM BEAM",     gen_ico_prism_beam),
    ("ico_swarm_fang",     "14 SWARM FANG",     gen_ico_swarm_fang),
    ("ico_nano_cloud",     "15 NANO CLOUD",     gen_ico_nano_cloud),
    ("ico_echo_mirror",    "16 ECHO MIRROR",    gen_ico_echo_mirror),
    # Kinetic (17..24)
    ("ico_meteor_ball",    "17 METEOR BALL",    gen_ico_meteor_ball),
    ("ico_sledge_hammer",  "18 SLEDGEHAMMER",   gen_ico_sledge_hammer),
    ("ico_shatter_shield", "19 SHATTER SHLD",   gen_ico_shatter_shield),
    ("ico_rocket_boot",    "20 ROCKET THRUST",  gen_ico_rocket_boot),
    ("ico_rail_track",     "21 RAIL TRACK",     gen_ico_rail_track),
    ("ico_crosshair",      "22 CROSSHAIR",      gen_ico_crosshair),
    ("ico_impact_star",    "23 IMPACT STAR",    gen_ico_impact_star),
    ("ico_iron_fist",      "24 IRON FIST",      gen_ico_iron_fist),
    # Greed (25..32)
    ("ico_gold_crown",     "25 GOLD CROWN",     gen_ico_gold_crown),
    ("ico_bribe_sack",     "26 BRIBE SACK",     gen_ico_bribe_sack),
    ("ico_diamond_gem",    "27 DIAMOND GEM",    gen_ico_diamond_gem),
    ("ico_golden_key",     "28 GOLDEN KEY",     gen_ico_golden_key),
    ("ico_poker_chip",     "29 POKER CHIP",     gen_ico_poker_chip),
    ("ico_scale_balance",  "30 BALANCE",        gen_ico_scale_balance),
    ("ico_vault_door",     "31 VAULT DOOR",     gen_ico_vault_door),
    ("ico_jackpot_7",      "32 JACKPOT 7",      gen_ico_jackpot_7),
    # Blood / Cursed (33..40)
    ("ico_blood_drop",     "33 BLOOD DROP",     gen_ico_blood_drop),
    ("ico_reaper_scythe",  "34 REAPER SCYTHE",  gen_ico_reaper_scythe),
    ("ico_cursed_skull",   "35 CURSED SKULL",   gen_ico_cursed_skull),
    ("ico_dread_eye",      "36 DREAD EYE",      gen_ico_dread_eye),
    ("ico_pact_scroll",    "37 PACT SCROLL",    gen_ico_pact_scroll),
    ("ico_glass_shard",    "38 GLASS SHARD",    gen_ico_glass_shard),
    ("ico_soul_jar",       "39 SOUL JAR",       gen_ico_soul_jar),
    ("ico_iron_chain",     "40 IRON CHAIN",     gen_ico_iron_chain),
    # Control / Hard-Apex (41..48)
    ("ico_hourglass",      "41 HOURGLASS",      gen_ico_hourglass),
    ("ico_bullet_time",    "42 BULLET TIME",    gen_ico_bullet_time),
    ("ico_aegis_wall",     "43 AEGIS WALL",     gen_ico_aegis_wall),
    ("ico_warp_ring",      "44 WARP RING",      gen_ico_warp_ring),
    ("ico_sovereign_star", "45 SOVEREIGN [H]",  gen_ico_sovereign_star),
    ("ico_antimatter_orb", "46 ANTIMATTER [H]", gen_ico_antimatter_orb),
    ("ico_cosmic_eye",     "47 COSMIC EYE [H]", gen_ico_cosmic_eye),
    ("ico_apex_blade",     "48 APEX BLADE [H]", gen_ico_apex_blade),
)


def generate(content_manifest):
    os.makedirs(RAW_DIR, exist_ok=True)
    generated = []
    for name, label, fn in ICON_BUILDERS:
        img = fn()
        fn_png = f"{name}.png"
        img.save(os.path.join(RAW_DIR, fn_png))
        content_manifest.append((name, fn_png, img.width, img.height))
        generated.append((label, img))
    return generated


def save_contact_sheet(generated, out_path):
    cols, scale = 8, 5
    rows = (len(generated) + cols - 1) // cols
    cell_w, cell_h = 20 * scale + 26, 20 * scale + 34
    row_colors = (PAL["CYAN_BRIGHT"], PAL["VIOLET_BRIGHT"], PAL["STEEL_LIGHT"],
                  PAL["GOLD_HI"], PAL["CRIMSON"], PAL["CYAN_HI"])
    sheet = Image.new("RGBA", (cols * cell_w + 16, rows * cell_h + 28), PAL["BG_DEEP"])
    d = ImageDraw.Draw(sheet)
    d.text((12, 6), "BATCH 4: 48 HAND-SCULPTED 20X20 CARD & RELIC ICONS (5X ZOOM)", fill=PAL["CYAN_HI"])
    for idx, (label, img) in enumerate(generated):
        c, r = idx % cols, idx // cols
        x0 = 8 + c * cell_w
        y0 = 24 + r * cell_h
        border = row_colors[r % len(row_colors)]
        d.rectangle((x0 + 3, y0 + 3, x0 + cell_w - 4, y0 + cell_h - 4), fill=PAL["BG_SLATE"], outline=border)
        z = img.resize((20 * scale, 20 * scale), Image.NEAREST)
        sheet.alpha_composite(z, (x0 + (cell_w - 20 * scale) // 2, y0 + 8))
        d.text((x0 + 7, y0 + 20 * scale + 13), label, fill=PAL["GOLD_HI"] if "[H]" not in label else PAL["CRIMSON_HI"])
    sheet.save(out_path)


if __name__ == "__main__":
    m = []
    gen = generate(m)
    preview = os.path.join(ASSETS_DIR, "preview_batch4_icons.png")
    save_contact_sheet(gen, preview)
    print(f"Generated {len(gen)} icons -> {preview}")
