import math
import os
import sys
from PIL import ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, bayer2, new_canvas, draw_outline, draw_sphere

RAW_DIR = os.path.join(os.path.dirname(TOOLS_DIR), "assets", "raw")

ICON_NAMES = [
    "ico_v2_volt_bolt", "ico_v2_mini_split", "ico_v2_mag_field", "ico_v2_overclock",
    "ico_v2_aegis_post", "ico_v2_gold_burst", "ico_v2_nova_blast", "ico_v2_pin_turret",
    "ico_v2_cursed_pact", "ico_v2_lead_core", "ico_v2_glass_flip", "ico_v2_debt_tax",
    "ico_v2_phoenix", "ico_v2_last_stand", "ico_v2_arc_relay", "ico_v2_gold_mint",
    "ico_v2_shatter_relic", "ico_v2_auto_turret", "ico_v2_copper_coil", "ico_v2_live_wire",
    "ico_v2_capacitor", "ico_v2_volt_cell", "ico_v2_surge_amp", "ico_v2_ion_drone",
    "ico_v2_supercond", "ico_v2_brood_sac", "ico_v2_drone_bay", "ico_v2_micro_pod",
    "ico_v2_split_lens", "ico_v2_twin_relay", "ico_v2_brood_crown", "ico_v2_kin_battery",
    "ico_v2_steel_toe", "ico_v2_anvil_head", "ico_v2_armor_crack", "ico_v2_extra_ball",
    "ico_v2_rebar_hull", "ico_v2_rail_guide", "ico_v2_coin_purse", "ico_v2_vip_pass",
    "ico_v2_gem_cutter", "ico_v2_tax_bot", "ico_v2_midas_hand", "ico_v2_high_stake",
    "ico_v2_dread_furnace", "ico_v2_blood_chalice", "ico_v2_curse_bone", "ico_v2_hex_seal",
    "ico_v2_wither_ring", "ico_v2_glass_ball", "ico_v2_chrono_cog", "ico_v2_time_piece",
    "ico_v2_guard_bot", "ico_v2_aegis_crown", "ico_v2_warp_anchor", "ico_v2_eclipse_orb",
    "ico_v3_volt_bumpers", "ico_v3_midas_bumpers", "ico_v3_vampire_flippers", "ico_v3_ignition_flippers",
    "ico_v3_ricochet_rails", "ico_v3_gravity_rails", "ico_v3_plasma_kickback", "ico_v3_overdrive_board",
]

RAMP_CYAN = (PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"])
RAMP_VIOLET = (PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["VIOLET_HI"], PAL["WHITE_HI"])
RAMP_GOLD = (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"])
RAMP_STEEL = (PAL["BG_SLATE"], PAL["STEEL_DARK"], PAL["STEEL_MID"], PAL["STEEL_LIGHT"], PAL["WHITE_HI"])
RAMP_CRIMSON = (PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["CRIMSON_HI"], PAL["WHITE_HI"])


def _px(img, x, y, col):
    if 0 <= x < img.width and 0 <= y < img.height:
        img.putpixel((x, y), col)


def _spark(img, x, y, arm, core=None):
    if core is None:
        core = PAL["WHITE_HI"]
    _px(img, x, y, core)
    for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        _px(img, x + dx, y + dy, arm)


def gen_ico_v2_volt_bolt():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(12, 2), (4, 10), (9, 10), (6, 17), (16, 8), (11, 8)], fill=PAL["CYAN_MID"])
    d.polygon([(11, 3), (5, 10), (10, 10), (7, 16), (15, 9), (10, 9)], fill=PAL["CYAN_BRIGHT"])
    d.line([(11, 4), (7, 9), (11, 9), (8, 14)], fill=PAL["CYAN_HI"], width=1)
    _px(img, 10, 5, PAL["WHITE_HI"])
    _px(img, 9, 9, PAL["WHITE_HI"])
    _px(img, 12, 9, PAL["WHITE_HI"])
    _px(img, 4, 5, PAL["CYAN_HI"])
    _px(img, 15, 14, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_mini_split():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(9, 7), (6, 13)], fill=PAL["VIOLET_HI"], width=1)
    d.line([(10, 7), (13, 13)], fill=PAL["CYAN_HI"], width=1)
    draw_sphere(img, 5.5, 13.5, 3.3, RAMP_VIOLET)
    draw_sphere(img, 13.5, 13.5, 3.3, RAMP_CYAN)
    draw_sphere(img, 9.5, 6.2, 3.8, RAMP_VIOLET)
    _px(img, 8, 4, PAL["WHITE_HI"])
    _px(img, 4, 12, PAL["WHITE_HI"])
    _px(img, 12, 12, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_mag_field():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.arc((3, 3, 16, 16), 180, 360, fill=PAL["CRIMSON_DARK"], width=4)
    d.arc((3, 3, 16, 16), 180, 360, fill=PAL["CRIMSON"], width=3)
    d.arc((4, 4, 15, 15), 205, 320, fill=PAL["CRIMSON_HI"], width=1)
    d.rectangle((3, 9, 6, 13), fill=PAL["CRIMSON"])
    d.line([(4, 9), (4, 13)], fill=PAL["CRIMSON_HI"])
    d.rectangle((13, 9, 16, 13), fill=PAL["CYAN_MID"])
    d.line([(14, 9), (14, 13)], fill=PAL["CYAN_BRIGHT"])
    d.rectangle((3, 13, 6, 16), fill=PAL["STEEL_LIGHT"])
    d.line([(3, 13), (6, 13)], fill=PAL["WHITE_HI"])
    d.rectangle((13, 13, 16, 16), fill=PAL["STEEL_LIGHT"])
    d.line([(13, 13), (16, 13)], fill=PAL["WHITE_HI"])
    d.line([(7, 15), (9, 13), (11, 16), (12, 14)], fill=PAL["CYAN_HI"], width=1)
    _px(img, 9, 13, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_overclock():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((8, 1, 11, 3), fill=PAL["BRASS_MID"])
    d.line([(8, 1), (11, 1)], fill=PAL["GOLD_HI"])
    d.ellipse((2, 3, 17, 18), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
    d.ellipse((3, 4, 16, 17), fill=PAL["BG_DEEP"], outline=PAL["STEEL_MID"])
    d.arc((5, 6, 14, 15), 160, 245, fill=PAL["CYAN_BRIGHT"], width=2)
    d.arc((5, 6, 14, 15), 245, 315, fill=PAL["AMBER"], width=2)
    d.arc((5, 6, 14, 15), 315, 20, fill=PAL["CRIMSON_HI"], width=2)
    d.line([(9, 11), (14, 7)], fill=PAL["GOLD_HI"], width=1)
    d.line([(10, 11), (14, 8)], fill=PAL["WHITE_HI"], width=1)
    d.rectangle((9, 10, 10, 11), fill=PAL["WHITE_HI"])
    _px(img, 5, 5, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_aegis_post():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 14, 15, 17), fill=PAL["BRASS_DARK"], outline=PAL["BRASS_MID"])
    d.line([(5, 14), (14, 14)], fill=PAL["GOLD_HI"])
    d.rectangle((7, 7, 12, 14), fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.line([(8, 8), (8, 13)], fill=PAL["STEEL_LIGHT"])
    d.line([(11, 8), (11, 13)], fill=PAL["BG_SLATE"])
    draw_sphere(img, 9.5, 5.5, 4.0, RAMP_CYAN)
    _px(img, 3, 7, PAL["CYAN_HI"])
    _px(img, 4, 5, PAL["CYAN_BRIGHT"])
    _px(img, 16, 7, PAL["CYAN_HI"])
    _px(img, 15, 5, PAL["CYAN_BRIGHT"])
    draw_outline(img)
    return img


def gen_ico_v2_gold_burst():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    for i in range(8):
        a = i * math.pi / 4.0
        r = 7.6 if (i % 2 == 0) else 5.8
        ex = int(round(9.5 + math.cos(a) * r))
        ey = int(round(9.5 + math.sin(a) * r))
        d.line([(9, 9), (ex, ey)], fill=PAL["AMBER"] if (i % 2) else PAL["GOLD_HI"], width=2 if (i % 2 == 0) else 1)
    draw_sphere(img, 9.5, 9.5, 4.5, RAMP_GOLD)
    _px(img, 8, 8, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_nova_blast():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(10, 2), (12, 7), (17, 10), (12, 12), (10, 17), (7, 12), (2, 10), (7, 7)], fill=PAL["VIOLET_BRIGHT"])
    d.polygon([(10, 3), (11, 8), (16, 10), (11, 11), (10, 16), (8, 11), (3, 10), (8, 8)], fill=PAL["CYAN_BRIGHT"])
    for x, y in ((4, 4), (15, 4), (4, 15), (15, 15)):
        d.line([(9, 9), (x, y)], fill=PAL["CYAN_HI"], width=1)
    draw_sphere(img, 9.5, 9.5, 3.4, (PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]))
    draw_outline(img)
    return img


def gen_ico_v2_pin_turret():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((6, 2, 8, 8), fill=PAL["STEEL_LIGHT"])
    d.line([(6, 2), (6, 7)], fill=PAL["WHITE_HI"])
    d.line([(6, 2), (8, 2)], fill=PAL["CYAN_HI"])
    d.rectangle((11, 2, 13, 8), fill=PAL["STEEL_LIGHT"])
    d.line([(11, 2), (11, 7)], fill=PAL["WHITE_HI"])
    d.line([(11, 2), (13, 2)], fill=PAL["CYAN_HI"])
    d.polygon([(5, 8), (14, 8), (15, 13), (4, 13)], fill=PAL["VIOLET_MID"], outline=PAL["VIOLET_BRIGHT"])
    d.rectangle((3, 13, 16, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    d.line([(4, 14), (15, 14)], fill=PAL["STEEL_LIGHT"])
    d.rectangle((8, 9, 11, 11), fill=PAL["CYAN_BRIGHT"])
    _px(img, 9, 10, PAL["WHITE_HI"])
    _px(img, 5, 15, PAL["BRASS_MID"])
    _px(img, 14, 15, PAL["BRASS_MID"])
    draw_outline(img)
    return img


def gen_ico_v2_cursed_pact():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((3, 2, 16, 4), fill=PAL["BRASS_MID"])
    d.line([(4, 2), (15, 2)], fill=PAL["GOLD_HI"])
    d.rectangle((3, 15, 16, 17), fill=PAL["BRASS_DARK"])
    d.line([(4, 15), (15, 15)], fill=PAL["BRASS_MID"])
    d.rectangle((4, 4, 15, 15), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_MID"])
    d.line([(6, 6), (13, 13)], fill=PAL["CRIMSON"], width=2)
    d.line([(13, 6), (6, 13)], fill=PAL["CRIMSON"], width=2)
    d.line([(6, 6), (13, 13)], fill=PAL["CRIMSON_HI"], width=1)
    d.line([(13, 6), (6, 13)], fill=PAL["CRIMSON_HI"], width=1)
    d.ellipse((8, 8, 11, 11), fill=PAL["AMBER"])
    _px(img, 9, 9, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_lead_core():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.arc((6, 2, 13, 8), 180, 360, fill=PAL["STEEL_LIGHT"], width=2)
    d.polygon([(6, 6), (13, 6), (16, 16), (3, 16)], fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    d.polygon([(7, 7), (10, 7), (8, 15), (5, 15)], fill=PAL["STEEL_MID"])
    d.line([(6, 6), (13, 6)], fill=PAL["STEEL_LIGHT"])
    d.line([(5, 16), (15, 16)], fill=PAL["BG_DEEP"])
    d.polygon([(10, 9), (12, 11), (10, 14), (8, 11)], fill=PAL["CRIMSON"])
    _px(img, 9, 10, PAL["CRIMSON_HI"])
    _px(img, 10, 11, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_glass_flip():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 6), (6, 4), (17, 12), (16, 15), (12, 15), (2, 9)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(4, 6), (15, 13), (12, 14), (3, 8)], fill=PAL["CYAN_BRIGHT"])
    d.line([(5, 5), (15, 12)], fill=PAL["WHITE_HI"])
    d.ellipse((2, 5, 6, 9), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    _px(img, 4, 7, PAL["BG_DEEP"])
    d.line([(9, 7), (10, 10), (8, 11), (11, 14)], fill=PAL["CRIMSON_HI"], width=1)
    _px(img, 13, 7, PAL["CYAN_HI"])
    _px(img, 14, 6, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_debt_tax():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((3, 2, 16, 17), fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
    d.rectangle((4, 3, 6, 16), fill=PAL["CRIMSON_DARK"])
    d.line([(4, 3), (4, 16)], fill=PAL["CRIMSON"])
    d.rectangle((7, 4, 15, 15), fill=PAL["BG_DEEP"])
    d.line([(8, 6), (14, 6)], fill=PAL["GOLD_HI"])
    d.line([(8, 9), (13, 9)], fill=PAL["CRIMSON_HI"])
    d.line([(8, 12), (14, 12)], fill=PAL["AMBER"])
    d.rectangle((14, 8, 16, 11), fill=PAL["GOLD_HI"])
    _px(img, 15, 9, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_phoenix():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    # Outer spread crimson wing tips
    d.polygon([(9, 8), (2, 3), (1, 7), (4, 11), (8, 12)], fill=PAL["CRIMSON"])
    d.polygon([(10, 8), (17, 3), (18, 7), (15, 11), (11, 12)], fill=PAL["CRIMSON"])
    # Upper wing amber feather layer
    d.polygon([(9, 9), (4, 5), (3, 8), (7, 11)], fill=PAL["AMBER"])
    d.polygon([(10, 9), (15, 5), (16, 8), (12, 11)], fill=PAL["AMBER"])
    # Gold leading wing highlights
    d.line([(3, 5), (8, 9)], fill=PAL["GOLD_HI"])
    d.line([(16, 5), (11, 9)], fill=PAL["GOLD_HI"])
    _px(img, 2, 4, PAL["GOLD_HI"])
    _px(img, 17, 4, PAL["GOLD_HI"])
    # Fiery tail plumes
    d.polygon([(8, 12), (11, 12), (12, 17), (10, 15), (9, 18), (7, 15)], fill=PAL["CRIMSON"])
    d.line([(9, 12), (9, 17)], fill=PAL["AMBER"])
    d.line([(10, 12), (10, 15)], fill=PAL["GOLD_HI"])
    # Central torso, neck & crested head
    d.polygon([(9, 3), (11, 5), (11, 12), (8, 12), (8, 5)], fill=PAL["AMBER"])
    d.polygon([(9, 4), (10, 4), (10, 11), (9, 11)], fill=PAL["GOLD_HI"])
    _px(img, 9, 2, PAL["CRIMSON_HI"])
    _px(img, 10, 3, PAL["GOLD_HI"])
    _px(img, 11, 4, PAL["GOLD_HI"])
    _px(img, 9, 5, PAL["WHITE_HI"])
    _px(img, 9, 9, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_last_stand():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(3, 3), (16, 3), (16, 11), (10, 17), (3, 11)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(5, 5), (14, 5), (14, 10), (10, 15), (5, 10)], fill=PAL["CRIMSON_DARK"])
    d.polygon([(5, 5), (10, 5), (10, 15), (5, 10)], fill=PAL["CRIMSON"])
    d.rectangle((9, 6, 10, 11), fill=PAL["GOLD_HI"])
    d.line([(9, 6), (9, 10)], fill=PAL["WHITE_HI"])
    d.rectangle((9, 13, 10, 14), fill=PAL["GOLD_HI"])
    _px(img, 4, 4, PAL["WHITE_HI"])
    _px(img, 15, 4, PAL["STEEL_DARK"])
    draw_outline(img)
    return img


def gen_ico_v2_arc_relay():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 14, 17, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    d.rectangle((3, 5, 6, 15), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((13, 5, 16, 15), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((3, 3, 6, 5), fill=PAL["BRASS_MID"])
    d.rectangle((13, 3, 16, 5), fill=PAL["BRASS_MID"])
    _px(img, 4, 3, PAL["GOLD_HI"])
    _px(img, 14, 3, PAL["GOLD_HI"])
    d.line([(6, 7), (9, 5), (11, 10), (13, 7)], fill=PAL["CYAN_BRIGHT"], width=2)
    d.line([(6, 7), (9, 5), (11, 10), (13, 7)], fill=PAL["WHITE_HI"], width=1)
    _px(img, 9, 12, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_gold_mint():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    draw_sphere(img, 9.5, 9.5, 7.2, RAMP_GOLD)
    d.ellipse((5, 5, 14, 14), outline=PAL["BRASS_DARK"])
    d.ellipse((6, 6, 13, 13), fill=PAL["AMBER"])
    d.rectangle((9, 7, 10, 12), fill=PAL["GOLD_HI"])
    d.line([(8, 7), (10, 7)], fill=PAL["WHITE_HI"])
    d.line([(8, 12), (11, 12)], fill=PAL["BRASS_DARK"])
    _px(img, 5, 5, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_shatter_relic():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 4), (8, 3), (7, 10), (8, 16), (3, 12)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(4, 5), (7, 5), (6, 10), (4, 10)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(11, 3), (17, 4), (16, 12), (11, 16), (12, 10)], fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.polygon([(12, 5), (15, 5), (15, 10), (13, 10)], fill=PAL["AMBER"])
    d.line([(10, 2), (9, 7), (11, 11), (9, 17)], fill=PAL["WHITE_HI"], width=1)
    _px(img, 9, 2, PAL["GOLD_HI"])
    _px(img, 10, 17, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_auto_turret():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((8, 2, 11, 8), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.line([(9, 2), (9, 7)], fill=PAL["WHITE_HI"])
    draw_sphere(img, 9.5, 11.5, 5.4, RAMP_STEEL)
    draw_sphere(img, 9.5, 11.5, 2.7, RAMP_CYAN)
    d.rectangle((3, 14, 16, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    _px(img, 5, 15, PAL["AMBER"])
    _px(img, 14, 15, PAL["AMBER"])
    draw_outline(img)
    return img


def gen_ico_v2_copper_coil():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((5, 2, 14, 4), fill=PAL["STEEL_LIGHT"], outline=PAL["STEEL_DARK"])
    d.rectangle((5, 15, 14, 17), fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    for y in (5, 8, 11):
        d.rectangle((4, y, 15, y + 2), fill=PAL["BRASS_MID"])
        d.line([(5, y), (14, y)], fill=PAL["GOLD_HI"])
        d.line([(5, y + 2), (14, y + 2)], fill=PAL["BRASS_DARK"])
        _px(img, 6, y, PAL["WHITE_HI"])
    _px(img, 3, 6, PAL["CYAN_HI"])
    _px(img, 16, 10, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_live_wire():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(2, 16), (6, 12), (8, 12)], fill=PAL["STEEL_MID"], width=3)
    d.line([(2, 15), (6, 11)], fill=PAL["AMBER"], width=1)
    d.line([(17, 4), (13, 8), (11, 8)], fill=PAL["STEEL_MID"], width=3)
    d.line([(17, 4), (13, 8)], fill=PAL["AMBER"], width=1)
    _px(img, 8, 11, PAL["GOLD_HI"])
    _px(img, 11, 8, PAL["GOLD_HI"])
    d.line([(8, 11), (7, 7), (10, 9), (12, 5), (11, 8)], fill=PAL["CYAN_BRIGHT"], width=1)
    d.line([(9, 10), (10, 9)], fill=PAL["WHITE_HI"], width=2)
    _spark(img, 10, 9, PAL["CYAN_HI"], PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_capacitor():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((6, 2, 7, 5), fill=PAL["GOLD_HI"])
    d.rectangle((12, 2, 13, 5), fill=PAL["GOLD_HI"])
    d.line([(7, 3), (10, 2), (12, 3)], fill=PAL["CYAN_HI"])
    d.rectangle((4, 5, 15, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((6, 7, 13, 15), fill=PAL["CYAN_DARK"])
    d.line([(7, 8), (12, 8)], fill=PAL["CYAN_MID"])
    d.line([(7, 11), (12, 11)], fill=PAL["CYAN_BRIGHT"], width=2)
    d.line([(9, 8), (9, 14)], fill=PAL["CYAN_HI"], width=1)
    _px(img, 9, 11, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_volt_cell():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((7, 2, 12, 4), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((5, 4, 14, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((7, 6, 12, 8), fill=PAL["CYAN_HI"])
    d.line([(7, 6), (10, 6)], fill=PAL["WHITE_HI"])
    d.rectangle((7, 10, 12, 12), fill=PAL["CYAN_BRIGHT"])
    d.rectangle((7, 14, 12, 15), fill=PAL["CYAN_MID"])
    _px(img, 5, 6, PAL["CYAN_BRIGHT"])
    _px(img, 14, 6, PAL["CYAN_BRIGHT"])
    draw_outline(img)
    return img


def gen_ico_v2_surge_amp():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(3, 16), (10, 2), (16, 16)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(5, 15), (10, 5), (14, 15)], fill=PAL["VIOLET_DARK"])
    d.polygon([(6, 14), (10, 6), (13, 14)], fill=PAL["VIOLET_MID"])
    d.line([(10, 6), (8, 11), (11, 11), (9, 14)], fill=PAL["CYAN_HI"], width=1)
    _px(img, 10, 7, PAL["WHITE_HI"])
    _px(img, 9, 11, PAL["GOLD_HI"])
    d.rectangle((3, 15, 16, 17), fill=PAL["BRASS_MID"])
    d.line([(4, 15), (15, 15)], fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_ion_drone():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(10, 2), (17, 10), (14, 13), (10, 11), (5, 13), (2, 10)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(10, 4), (15, 10), (10, 12), (4, 10)], fill=PAL["STEEL_DARK"])
    draw_sphere(img, 9.5, 8.5, 2.8, RAMP_CYAN)
    d.line([(5, 13), (3, 17)], fill=PAL["CYAN_BRIGHT"], width=2)
    d.line([(14, 13), (16, 17)], fill=PAL["CYAN_BRIGHT"], width=2)
    _px(img, 4, 15, PAL["WHITE_HI"])
    _px(img, 15, 15, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_supercond():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 2, 17, 17), outline=PAL["STEEL_MID"], width=3)
    d.ellipse((3, 3, 16, 16), outline=PAL["CYAN_BRIGHT"], width=2)
    d.arc((3, 3, 16, 16), 200, 320, fill=PAL["WHITE_HI"], width=1)
    draw_sphere(img, 9.5, 9.5, 3.6, RAMP_VIOLET)
    _px(img, 8, 8, PAL["WHITE_HI"])
    _px(img, 3, 10, PAL["GOLD_HI"])
    _px(img, 16, 10, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_brood_sac():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    draw_sphere(img, 9.5, 10.5, 6.4, (PAL["BG_DEEP"], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"]))
    d.rectangle((8, 2, 11, 5), fill=PAL["VIOLET_MID"], outline=PAL["VIOLET_HI"])
    draw_sphere(img, 7.0, 10.0, 2.2, RAMP_GOLD)
    draw_sphere(img, 12.2, 12.0, 2.2, RAMP_CYAN)
    draw_sphere(img, 11.5, 7.8, 1.8, RAMP_GOLD)
    draw_outline(img)
    return img


def gen_ico_v2_drone_bay():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 3, 17, 16), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((4, 5, 15, 13), fill=PAL["BG_DEEP"], outline=PAL["VIOLET_MID"])
    d.polygon([(10, 5), (14, 11), (10, 10), (6, 11)], fill=PAL["CYAN_BRIGHT"])
    d.line([(10, 6), (10, 10)], fill=PAL["WHITE_HI"])
    for x in (4, 8, 12):
        d.rectangle((x, 14, x + 2, 15), fill=PAL["AMBER"])
    _px(img, 3, 4, PAL["GOLD_HI"])
    _px(img, 16, 4, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_micro_pod():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(4, 12), (2, 16), (6, 15)], fill=PAL["STEEL_LIGHT"])
    d.polygon([(15, 12), (17, 16), (13, 15)], fill=PAL["STEEL_MID"])
    draw_sphere(img, 9.5, 8.5, 5.2, RAMP_VIOLET)
    d.rectangle((6, 13, 13, 15), fill=PAL["BRASS_MID"])
    d.line([(7, 13), (12, 13)], fill=PAL["GOLD_HI"])
    d.ellipse((7, 6, 12, 10), fill=PAL["BG_DEEP"])
    d.ellipse((8, 7, 11, 9), fill=PAL["AMBER"])
    _px(img, 9, 7, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_split_lens():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(1, 10), (7, 10)], fill=PAL["WHITE_HI"], width=2)
    d.line([(12, 8), (18, 5)], fill=PAL["VIOLET_HI"], width=2)
    d.line([(13, 10), (18, 10)], fill=PAL["CYAN_HI"], width=1)
    d.line([(12, 12), (18, 15)], fill=PAL["GOLD_HI"], width=2)
    d.polygon([(10, 3), (16, 15), (4, 15)], fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"])
    d.polygon([(10, 5), (14, 14), (6, 14)], fill=PAL["CYAN_MID"])
    d.line([(10, 4), (6, 14)], fill=PAL["WHITE_HI"])
    _px(img, 10, 4, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_twin_relay():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(6, 7), (13, 12)], fill=PAL["CYAN_HI"], width=3)
    d.line([(6, 7), (13, 12)], fill=PAL["WHITE_HI"], width=1)
    draw_sphere(img, 6.0, 6.5, 3.8, RAMP_VIOLET)
    draw_sphere(img, 13.5, 13.0, 3.8, RAMP_CYAN)
    _px(img, 5, 5, PAL["WHITE_HI"])
    _px(img, 12, 11, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_brood_crown():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 13), (3, 5), (7, 9), (10, 3), (13, 9), (16, 5), (17, 13)], fill=PAL["VIOLET_MID"], outline=PAL["VIOLET_HI"])
    d.polygon([(6, 12), (10, 5), (13, 12)], fill=PAL["VIOLET_BRIGHT"])
    d.rectangle((2, 12, 17, 16), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.line([(3, 15), (16, 15)], fill=PAL["BRASS_DARK"])
    d.rectangle((9, 6, 10, 9), fill=PAL["CRIMSON_HI"])
    _px(img, 9, 6, PAL["WHITE_HI"])
    _px(img, 5, 13, PAL["CYAN_HI"])
    _px(img, 14, 13, PAL["CYAN_HI"])
    _px(img, 10, 3, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_kin_battery():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((5, 2, 7, 5), fill=PAL["STEEL_LIGHT"])
    d.rectangle((12, 2, 14, 5), fill=PAL["STEEL_LIGHT"])
    d.rectangle((3, 5, 16, 17), fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
    d.rectangle((5, 7, 14, 15), fill=PAL["BG_DEEP"])
    d.polygon([(6, 13), (10, 8), (13, 13), (11, 13), (10, 11), (8, 13)], fill=PAL["GOLD_HI"])
    _px(img, 10, 8, PAL["WHITE_HI"])
    d.line([(4, 5), (15, 5)], fill=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_steel_toe():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(4, 3), (10, 3), (10, 10), (16, 11), (17, 15), (4, 15)], fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    d.rectangle((5, 4, 9, 10), fill=PAL["STEEL_MID"])
    d.line([(5, 4), (5, 13)], fill=PAL["STEEL_LIGHT"])
    d.rectangle((5, 6, 9, 7), fill=PAL["BRASS_MID"])
    d.polygon([(11, 10), (16, 11), (17, 14), (11, 14)], fill=PAL["STEEL_LIGHT"])
    d.line([(12, 11), (16, 12)], fill=PAL["WHITE_HI"])
    d.rectangle((4, 14, 17, 16), fill=PAL["BG_DEEP"])
    for x in (5, 9, 13):
        _px(img, x, 16, PAL["STEEL_MID"])
    _px(img, 17, 9, PAL["GOLD_HI"])
    _px(img, 18, 11, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_anvil_head():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 6), (17, 5), (16, 9), (13, 10), (15, 15), (4, 15), (7, 10), (4, 9)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_DARK"])
    d.line([(3, 6), (16, 5)], fill=PAL["WHITE_HI"])
    d.line([(4, 7), (15, 6)], fill=PAL["STEEL_LIGHT"])
    d.rectangle((5, 14, 14, 15), fill=PAL["BG_SLATE"])
    d.polygon([(9, 9), (11, 9), (12, 13), (8, 13)], fill=PAL["BRASS_MID"])
    _px(img, 10, 10, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_armor_crack():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((3, 3, 16, 16), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((4, 4, 15, 15), fill=PAL["STEEL_DARK"])
    for rx, ry in ((5, 5), (14, 5), (5, 14), (14, 14)):
        _px(img, rx, ry, PAL["STEEL_LIGHT"])
    d.line([(4, 4), (9, 9), (7, 11), (12, 13), (15, 16)], fill=PAL["CRIMSON"], width=3)
    d.line([(4, 4), (9, 9), (7, 11), (12, 13), (15, 16)], fill=PAL["CRIMSON_HI"], width=1)
    _spark(img, 9, 9, PAL["GOLD_HI"], PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_extra_ball():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    draw_sphere(img, 8.5, 11.0, 6.0, RAMP_STEEL)
    _px(img, 6, 8, PAL["WHITE_HI"])
    _px(img, 7, 8, PAL["WHITE_HI"])
    _px(img, 6, 9, PAL["WHITE_HI"])
    d.rectangle((14, 2, 15, 8), fill=PAL["GOLD_HI"])
    d.rectangle((12, 4, 17, 6), fill=PAL["GOLD_HI"])
    _px(img, 14, 4, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_rebar_hull():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(3, 7), (6, 3), (10, 6), (13, 3), (16, 7), (16, 10), (10, 16), (3, 10)], fill=PAL["CRIMSON_DARK"], outline=PAL["CRIMSON"])
    d.polygon([(4, 7), (6, 4), (9, 7), (10, 15), (4, 10)], fill=PAL["CRIMSON"])
    _px(img, 6, 5, PAL["CRIMSON_HI"])
    _px(img, 5, 6, PAL["WHITE_HI"])
    d.rectangle((3, 8, 16, 10), fill=PAL["STEEL_LIGHT"], outline=PAL["STEEL_DARK"])
    d.line([(4, 8), (15, 8)], fill=PAL["WHITE_HI"])
    d.rectangle((6, 12, 13, 13), fill=PAL["STEEL_MID"])
    _px(img, 5, 9, PAL["GOLD_HI"])
    _px(img, 14, 9, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_rail_guide():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.arc((2, 4, 18, 20), 185, 310, fill=PAL["BRASS_MID"], width=3)
    d.arc((2, 4, 18, 20), 190, 305, fill=PAL["GOLD_HI"], width=1)
    d.arc((6, 8, 18, 20), 185, 305, fill=PAL["AMBER"], width=2)
    d.polygon([(12, 3), (17, 6), (13, 10)], fill=PAL["CYAN_BRIGHT"])
    d.line([(13, 5), (16, 6)], fill=PAL["WHITE_HI"])
    _px(img, 5, 13, PAL["STEEL_LIGHT"])
    _px(img, 8, 9, PAL["STEEL_LIGHT"])
    draw_outline(img)
    return img


def gen_ico_v2_coin_purse():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(6, 3), (13, 3), (11, 7), (8, 7)], fill=PAL["AMBER"], outline=PAL["BRASS_DARK"])
    draw_sphere(img, 9.5, 12.0, 5.5, (PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"]))
    d.rectangle((6, 6, 13, 8), fill=PAL["GOLD_HI"])
    d.line([(6, 7), (13, 7)], fill=PAL["CRIMSON"])
    d.ellipse((7, 10, 12, 15), fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
    _px(img, 9, 11, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_vip_pass():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 4, 17, 15), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.line([(2, 15), (17, 15)], fill=PAL["BRASS_DARK"])
    d.rectangle((4, 6, 15, 13), fill=PAL["VIOLET_DARK"])
    d.polygon([(6, 11), (6, 8), (8, 10), (10, 7), (11, 10), (13, 8), (13, 11)], fill=PAL["GOLD_HI"])
    _px(img, 10, 7, PAL["WHITE_HI"])
    _px(img, 3, 5, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_gem_cutter():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(6, 3), (13, 3), (17, 8), (10, 17), (2, 8)], fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.polygon([(6, 3), (13, 3), (12, 8), (7, 8)], fill=PAL["CYAN_HI"])
    d.polygon([(2, 8), (7, 8), (10, 17)], fill=PAL["CYAN_BRIGHT"])
    d.polygon([(12, 8), (17, 8), (10, 17)], fill=PAL["CYAN_DARK"])
    d.line([(6, 4), (12, 4)], fill=PAL["WHITE_HI"])
    _spark(img, 14, 4, PAL["GOLD_HI"], PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_tax_bot():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(9, 2), (9, 5)], fill=PAL["STEEL_LIGHT"], width=2)
    _px(img, 9, 2, PAL["CYAN_HI"])
    d.rectangle((4, 5, 15, 16), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.line([(4, 16), (15, 16)], fill=PAL["BRASS_DARK"])
    d.rectangle((6, 7, 13, 10), fill=PAL["BG_DEEP"])
    d.rectangle((7, 8, 8, 9), fill=PAL["CYAN_HI"])
    d.rectangle((11, 8, 12, 9), fill=PAL["CYAN_HI"])
    d.rectangle((7, 12, 12, 14), fill=PAL["BG_DEEP"])
    d.line([(8, 13), (11, 13)], fill=PAL["GOLD_HI"])
    _px(img, 5, 6, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_midas_hand():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    for x, top in ((5, 4), (8, 2), (11, 3), (14, 5)):
        d.rectangle((x, top, x + 1, 9), fill=PAL["GOLD_HI"])
        d.line([(x + 1, top + 1), (x + 1, 9)], fill=PAL["AMBER"])
    d.polygon([(3, 10), (5, 8), (6, 12), (4, 13)], fill=PAL["AMBER"])
    d.rectangle((5, 9, 15, 14), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    d.rectangle((6, 14, 14, 17), fill=PAL["BRASS_DARK"], outline=PAL["BRASS_MID"])
    _px(img, 8, 3, PAL["WHITE_HI"])
    _px(img, 9, 11, PAL["WHITE_HI"])
    _px(img, 10, 15, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_high_stake():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 3, 10, 11), fill=PAL["STEEL_LIGHT"], outline=PAL["WHITE_HI"])
    d.rectangle((3, 4, 9, 10), fill=PAL["WHITE_HI"])
    _px(img, 4, 5, PAL["CRIMSON"])
    _px(img, 8, 5, PAL["CRIMSON"])
    _px(img, 6, 7, PAL["CRIMSON"])
    _px(img, 4, 9, PAL["CRIMSON"])
    _px(img, 8, 9, PAL["CRIMSON"])
    d.rectangle((8, 8, 17, 16), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((9, 9, 15, 15), fill=PAL["AMBER"])
    d.line([(9, 9), (15, 9)], fill=PAL["GOLD_HI"])
    for px, py in ((10, 10), (14, 10), (10, 14), (14, 14)):
        _px(img, px, py, PAL["BG_DEEP"])
    _px(img, 12, 12, PAL["CRIMSON"])
    draw_outline(img)
    return img


def gen_ico_v2_dread_furnace():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((7, 2, 12, 5), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.rectangle((3, 5, 16, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_MID"])
    d.line([(4, 5), (15, 5)], fill=PAL["STEEL_LIGHT"])
    d.pieslice((5, 7, 14, 16), 180, 360, fill=PAL["BG_DEEP"])
    d.rectangle((5, 11, 14, 15), fill=PAL["BG_DEEP"])
    d.polygon([(6, 15), (10, 8), (13, 15)], fill=PAL["CRIMSON_HI"])
    d.polygon([(8, 15), (10, 10), (12, 15)], fill=PAL["AMBER"])
    _px(img, 10, 13, PAL["WHITE_HI"])
    _px(img, 9, 1, PAL["CRIMSON_HI"])
    _px(img, 11, 2, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_blood_chalice():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(4, 4), (15, 4), (13, 11), (6, 11)], fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    d.polygon([(5, 5), (14, 5), (12, 8), (7, 8)], fill=PAL["CRIMSON"])
    d.line([(6, 5), (13, 5)], fill=PAL["CRIMSON_HI"])
    _px(img, 7, 5, PAL["WHITE_HI"])
    _px(img, 13, 8, PAL["CRIMSON_HI"])
    d.rectangle((9, 11, 10, 14), fill=PAL["BRASS_MID"])
    d.rectangle((8, 12, 11, 13), fill=PAL["GOLD_HI"])
    d.polygon([(5, 16), (14, 16), (12, 14), (7, 14)], fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_curse_bone():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 4, 6, 8), fill=PAL["STEEL_LIGHT"])
    d.ellipse((4, 2, 8, 6), fill=PAL["WHITE_HI"])
    d.ellipse((13, 11, 17, 15), fill=PAL["STEEL_LIGHT"])
    d.ellipse((11, 13, 15, 17), fill=PAL["WHITE_HI"])
    d.line([(5, 5), (14, 14)], fill=PAL["STEEL_LIGHT"], width=4)
    d.line([(5, 5), (13, 13)], fill=PAL["WHITE_HI"], width=2)
    d.line([(7, 10), (11, 6)], fill=PAL["CRIMSON"], width=2)
    d.line([(9, 12), (13, 8)], fill=PAL["CRIMSON_HI"], width=1)
    _px(img, 14, 5, PAL["VIOLET_HI"])
    _px(img, 5, 14, PAL["CRIMSON_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_hex_seal():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(10, 2), (17, 6), (17, 13), (10, 17), (2, 13), (2, 6)], fill=PAL["VIOLET_DARK"], outline=PAL["BRASS_MID"])
    d.polygon([(10, 3), (16, 6), (16, 13), (10, 16), (3, 13), (3, 6)], outline=PAL["CRIMSON_HI"])
    d.polygon([(10, 5), (14, 13), (5, 13)], outline=PAL["GOLD_HI"])
    d.ellipse((8, 9, 11, 12), fill=PAL["CRIMSON"])
    _px(img, 9, 10, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_wither_ring():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((3, 6, 16, 17), outline=PAL["VIOLET_DARK"], width=4)
    d.ellipse((4, 6, 15, 16), outline=PAL["VIOLET_BRIGHT"], width=2)
    d.arc((4, 6, 15, 16), 190, 320, fill=PAL["VIOLET_HI"], width=1)
    d.rectangle((7, 4, 12, 7), fill=PAL["BRASS_MID"])
    d.polygon([(10, 2), (13, 5), (10, 8), (7, 5)], fill=PAL["CRIMSON"])
    _px(img, 9, 4, PAL["CRIMSON_HI"])
    _px(img, 10, 3, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_glass_ball():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    draw_sphere(img, 9.5, 9.5, 6.8, (PAL["BG_SLATE"], PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"]))
    d.line([(6, 5), (9, 9), (14, 7)], fill=PAL["WHITE_HI"], width=1)
    d.line([(9, 9), (8, 14), (11, 15)], fill=PAL["CRIMSON_HI"], width=1)
    _px(img, 6, 6, PAL["WHITE_HI"])
    _px(img, 7, 5, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_chrono_cog():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    for i in range(8):
        a = i * math.pi / 4.0
        tx = int(round(9.5 + math.cos(a) * 7.2))
        ty = int(round(9.5 + math.sin(a) * 7.2))
        d.rectangle((tx - 1, ty - 1, tx + 1, ty + 1), fill=PAL["AMBER"] if i < 4 else PAL["BRASS_MID"])
    d.ellipse((4, 4, 15, 15), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.ellipse((6, 6, 13, 13), fill=PAL["BG_DEEP"])
    draw_sphere(img, 9.5, 9.5, 3.0, RAMP_CYAN)
    draw_outline(img)
    return img


def gen_ico_v2_time_piece():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.arc((7, 1, 12, 5), 180, 360, fill=PAL["GOLD_HI"], width=1)
    d.rectangle((8, 3, 11, 5), fill=PAL["BRASS_MID"])
    draw_sphere(img, 9.5, 11.0, 6.2, RAMP_GOLD)
    d.ellipse((5, 7, 14, 15), fill=PAL["BG_DEEP"], outline=PAL["BRASS_DARK"])
    d.line([(9, 11), (9, 8)], fill=PAL["CYAN_HI"], width=1)
    d.line([(9, 11), (12, 12)], fill=PAL["WHITE_HI"], width=1)
    _px(img, 9, 11, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_guard_bot():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(4, 3), (15, 3), (16, 11), (10, 17), (3, 11)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(6, 4), (13, 4), (14, 11), (10, 15), (5, 11)], fill=PAL["STEEL_DARK"])
    d.rectangle((5, 7, 14, 10), fill=PAL["CYAN_MID"])
    d.line([(6, 8), (13, 8)], fill=PAL["CYAN_BRIGHT"])
    _px(img, 7, 8, PAL["WHITE_HI"])
    _px(img, 12, 8, PAL["WHITE_HI"])
    d.rectangle((8, 12, 11, 14), fill=PAL["BRASS_MID"])
    _px(img, 9, 12, PAL["GOLD_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_aegis_crown():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 13), (3, 5), (7, 9), (10, 3), (13, 9), (16, 5), (17, 13)], fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.polygon([(7, 11), (10, 4), (12, 11)], fill=PAL["STEEL_LIGHT"])
    d.rectangle((2, 12, 17, 16), fill=PAL["CYAN_MID"], outline=PAL["CYAN_HI"])
    d.line([(3, 15), (16, 15)], fill=PAL["CYAN_DARK"])
    d.polygon([(10, 7), (12, 9), (10, 12), (8, 9)], fill=PAL["GOLD_HI"])
    _px(img, 10, 8, PAL["WHITE_HI"])
    _px(img, 10, 3, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_warp_anchor():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((8, 2, 11, 5), outline=PAL["GOLD_HI"])
    d.rectangle((9, 5, 10, 16), fill=PAL["STEEL_LIGHT"])
    d.line([(9, 5), (9, 15)], fill=PAL["WHITE_HI"])
    d.rectangle((5, 7, 14, 8), fill=PAL["VIOLET_BRIGHT"])
    d.line([(6, 7), (13, 7)], fill=PAL["VIOLET_HI"])
    d.arc((3, 8, 16, 17), 10, 170, fill=PAL["CYAN_BRIGHT"], width=2)
    d.polygon([(3, 10), (5, 13), (2, 13)], fill=PAL["CYAN_HI"])
    d.polygon([(16, 10), (17, 13), (14, 13)], fill=PAL["CYAN_HI"])
    _px(img, 4, 11, PAL["WHITE_HI"])
    _px(img, 15, 11, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v2_eclipse_orb():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 2, 17, 17), fill=PAL["VIOLET_MID"])
    d.ellipse((3, 3, 16, 16), fill=PAL["AMBER"])
    d.arc((2, 2, 17, 17), 210, 35, fill=PAL["GOLD_HI"], width=2)
    d.ellipse((4, 4, 14, 14), fill=PAL["BG_DEEP"], outline=PAL["VIOLET_DARK"])
    _spark(img, 14, 5, PAL["GOLD_HI"], PAL["WHITE_HI"])
    _px(img, 4, 14, PAL["VIOLET_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_volt_bumpers():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(2, 5), (5, 7), (3, 10)], fill=PAL["CYAN_HI"], width=1)
    d.line([(17, 5), (14, 7), (16, 10)], fill=PAL["CYAN_HI"], width=1)
    d.line([(6, 17), (9, 15)], fill=PAL["CYAN_BRIGHT"], width=1)
    d.line([(14, 17), (11, 15)], fill=PAL["CYAN_BRIGHT"], width=1)
    d.ellipse((3, 3, 16, 16), fill=PAL["STEEL_DARK"], outline=PAL["BRASS_MID"])
    d.ellipse((4, 4, 15, 15), fill=PAL["CYAN_DARK"])
    draw_sphere(img, 9.5, 9.5, 4.6, RAMP_CYAN)
    d.line([(10, 5), (8, 9), (11, 9), (9, 14)], fill=PAL["WHITE_HI"], width=1)
    for rx, ry in ((5, 5), (14, 5), (5, 14), (14, 14)):
        _px(img, rx, ry, PAL["GOLD_HI"])
    _px(img, 2, 4, PAL["WHITE_HI"])
    _px(img, 17, 4, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_midas_bumpers():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    _spark(img, 3, 4, PAL["AMBER"], PAL["WHITE_HI"])
    _spark(img, 16, 15, PAL["GOLD_HI"], PAL["WHITE_HI"])
    d.ellipse((3, 3, 16, 16), fill=PAL["BRASS_DARK"], outline=PAL["BRASS_MID"])
    d.ellipse((4, 4, 15, 15), fill=PAL["BRASS_MID"])
    draw_sphere(img, 9.5, 9.5, 4.8, RAMP_GOLD)
    d.ellipse((6, 6, 13, 13), outline=PAL["BRASS_DARK"])
    d.line([(9, 7), (9, 12)], fill=PAL["WHITE_HI"], width=2)
    d.line([(10, 7), (10, 12)], fill=PAL["GOLD_HI"], width=1)
    for rx, ry in ((5, 5), (14, 5), (5, 14), (14, 14)):
        _px(img, rx, ry, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_vampire_flippers():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 6), (6, 4), (17, 11), (16, 14), (12, 14), (2, 9)], fill=PAL["STEEL_DARK"], outline=PAL["CRIMSON"])
    d.polygon([(4, 6), (15, 12), (12, 13), (3, 8)], fill=PAL["STEEL_MID"])
    d.line([(5, 5), (16, 11)], fill=PAL["CRIMSON_HI"], width=1)
    d.polygon([(7, 9), (9, 10), (8, 14)], fill=PAL["WHITE_HI"])
    d.polygon([(11, 11), (13, 12), (12, 16)], fill=PAL["WHITE_HI"])
    _px(img, 8, 13, PAL["CRIMSON_HI"])
    _px(img, 12, 15, PAL["CRIMSON_HI"])
    d.ellipse((2, 5, 6, 9), fill=PAL["CRIMSON_DARK"], outline=PAL["CRIMSON_HI"])
    _px(img, 4, 7, PAL["WHITE_HI"])
    d.polygon([(15, 15), (17, 17), (15, 18), (13, 17)], fill=PAL["CRIMSON"])
    _px(img, 15, 16, PAL["CRIMSON_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_ignition_flippers():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.polygon([(6, 2), (9, 6), (12, 3), (14, 8), (17, 6), (16, 12), (5, 10)], fill=PAL["CRIMSON"])
    d.polygon([(7, 4), (10, 8), (12, 5), (14, 10), (16, 9), (15, 12), (6, 10)], fill=PAL["AMBER"])
    d.polygon([(9, 7), (12, 7), (13, 10), (8, 10)], fill=PAL["GOLD_HI"])
    _px(img, 11, 8, PAL["WHITE_HI"])
    d.polygon([(2, 9), (6, 7), (17, 13), (16, 16), (12, 16), (2, 12)], fill=PAL["BRASS_DARK"], outline=PAL["GOLD_HI"])
    d.polygon([(4, 9), (15, 14), (12, 15), (3, 11)], fill=PAL["AMBER"])
    d.line([(5, 8), (15, 13)], fill=PAL["WHITE_HI"], width=1)
    d.ellipse((2, 8, 6, 12), fill=PAL["STEEL_DARK"], outline=PAL["GOLD_HI"])
    _px(img, 4, 10, PAL["WHITE_HI"])
    _px(img, 5, 3, PAL["GOLD_HI"])
    _px(img, 15, 4, PAL["CRIMSON_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_ricochet_rails():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(2, 13), (8, 7), (17, 4)], fill=PAL["STEEL_MID"], width=2)
    d.line([(2, 12), (8, 6), (17, 3)], fill=PAL["STEEL_LIGHT"], width=1)
    d.line([(3, 16), (10, 11), (17, 8)], fill=PAL["STEEL_DARK"], width=2)
    d.line([(3, 15), (10, 10), (17, 7)], fill=PAL["BRASS_MID"], width=1)
    d.line([(12, 10), (16, 10), (14, 14)], fill=PAL["AMBER"], width=2)
    d.line([(13, 11), (16, 10), (14, 13)], fill=PAL["GOLD_HI"], width=1)
    _spark(img, 7, 8, PAL["GOLD_HI"], PAL["WHITE_HI"])
    _spark(img, 15, 4, PAL["AMBER"], PAL["WHITE_HI"])
    draw_sphere(img, 5.2, 10.5, 2.4, RAMP_STEEL)
    draw_outline(img)
    return img


def gen_ico_v3_gravity_rails():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.line([(2, 15), (9, 12), (17, 15)], fill=PAL["STEEL_MID"], width=2)
    d.line([(2, 14), (9, 11), (17, 14)], fill=PAL["STEEL_LIGHT"], width=1)
    d.arc((3, 5, 16, 14), 190, 350, fill=PAL["VIOLET_BRIGHT"], width=2)
    d.arc((4, 6, 15, 13), 200, 340, fill=PAL["VIOLET_HI"], width=1)
    d.arc((5, 2, 14, 9), 190, 350, fill=PAL["CYAN_BRIGHT"], width=1)
    draw_sphere(img, 9.5, 7.2, 3.0, RAMP_VIOLET)
    draw_sphere(img, 14.8, 10.2, 2.0, RAMP_CYAN)
    _px(img, 8, 6, PAL["WHITE_HI"])
    _px(img, 4, 10, PAL["CYAN_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_plasma_kickback():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 13, 15, 17), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
    d.line([(5, 14), (14, 14)], fill=PAL["BRASS_MID"])
    d.rectangle((7, 9, 12, 13), fill=PAL["STEEL_MID"], outline=PAL["STEEL_LIGHT"])
    d.line([(7, 11), (12, 11)], fill=PAL["AMBER"])
    d.polygon([(9, 2), (16, 9), (12, 9), (12, 10), (7, 10), (7, 9), (3, 9)], fill=PAL["VIOLET_BRIGHT"])
    d.polygon([(9, 3), (14, 8), (11, 8), (8, 8), (5, 8)], fill=PAL["CYAN_BRIGHT"])
    d.line([(9, 3), (9, 9)], fill=PAL["WHITE_HI"], width=2)
    _px(img, 3, 5, PAL["CYAN_HI"])
    _px(img, 16, 5, PAL["VIOLET_HI"])
    _px(img, 9, 2, PAL["WHITE_HI"])
    draw_outline(img)
    return img


def gen_ico_v3_overdrive_board():
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 2, 15, 17), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
    d.rectangle((5, 3, 14, 16), fill=PAL["BG_DEEP"])
    d.line([(6, 4), (6, 15)], fill=PAL["CYAN_BRIGHT"], width=1)
    d.line([(13, 4), (13, 15)], fill=PAL["AMBER"], width=1)
    d.ellipse((7, 5, 9, 7), fill=PAL["CYAN_HI"])
    d.ellipse((10, 5, 12, 7), fill=PAL["GOLD_HI"])
    d.line([(7, 13), (9, 15)], fill=PAL["CYAN_HI"], width=2)
    d.line([(12, 13), (10, 15)], fill=PAL["GOLD_HI"], width=2)
    d.polygon([(11, 7), (8, 10), (10, 10), (9, 13), (12, 9), (10, 9)], fill=PAL["WHITE_HI"])
    _spark(img, 2, 5, PAL["CYAN_BRIGHT"], PAL["WHITE_HI"])
    _spark(img, 17, 12, PAL["AMBER"], PAL["WHITE_HI"])
    draw_outline(img)
    return img


GENERATORS = {
    "ico_v2_volt_bolt": gen_ico_v2_volt_bolt,
    "ico_v2_mini_split": gen_ico_v2_mini_split,
    "ico_v2_mag_field": gen_ico_v2_mag_field,
    "ico_v2_overclock": gen_ico_v2_overclock,
    "ico_v2_aegis_post": gen_ico_v2_aegis_post,
    "ico_v2_gold_burst": gen_ico_v2_gold_burst,
    "ico_v2_nova_blast": gen_ico_v2_nova_blast,
    "ico_v2_pin_turret": gen_ico_v2_pin_turret,
    "ico_v2_cursed_pact": gen_ico_v2_cursed_pact,
    "ico_v2_lead_core": gen_ico_v2_lead_core,
    "ico_v2_glass_flip": gen_ico_v2_glass_flip,
    "ico_v2_debt_tax": gen_ico_v2_debt_tax,
    "ico_v2_phoenix": gen_ico_v2_phoenix,
    "ico_v2_last_stand": gen_ico_v2_last_stand,
    "ico_v2_arc_relay": gen_ico_v2_arc_relay,
    "ico_v2_gold_mint": gen_ico_v2_gold_mint,
    "ico_v2_shatter_relic": gen_ico_v2_shatter_relic,
    "ico_v2_auto_turret": gen_ico_v2_auto_turret,
    "ico_v2_copper_coil": gen_ico_v2_copper_coil,
    "ico_v2_live_wire": gen_ico_v2_live_wire,
    "ico_v2_capacitor": gen_ico_v2_capacitor,
    "ico_v2_volt_cell": gen_ico_v2_volt_cell,
    "ico_v2_surge_amp": gen_ico_v2_surge_amp,
    "ico_v2_ion_drone": gen_ico_v2_ion_drone,
    "ico_v2_supercond": gen_ico_v2_supercond,
    "ico_v2_brood_sac": gen_ico_v2_brood_sac,
    "ico_v2_drone_bay": gen_ico_v2_drone_bay,
    "ico_v2_micro_pod": gen_ico_v2_micro_pod,
    "ico_v2_split_lens": gen_ico_v2_split_lens,
    "ico_v2_twin_relay": gen_ico_v2_twin_relay,
    "ico_v2_brood_crown": gen_ico_v2_brood_crown,
    "ico_v2_kin_battery": gen_ico_v2_kin_battery,
    "ico_v2_steel_toe": gen_ico_v2_steel_toe,
    "ico_v2_anvil_head": gen_ico_v2_anvil_head,
    "ico_v2_armor_crack": gen_ico_v2_armor_crack,
    "ico_v2_extra_ball": gen_ico_v2_extra_ball,
    "ico_v2_rebar_hull": gen_ico_v2_rebar_hull,
    "ico_v2_rail_guide": gen_ico_v2_rail_guide,
    "ico_v2_coin_purse": gen_ico_v2_coin_purse,
    "ico_v2_vip_pass": gen_ico_v2_vip_pass,
    "ico_v2_gem_cutter": gen_ico_v2_gem_cutter,
    "ico_v2_tax_bot": gen_ico_v2_tax_bot,
    "ico_v2_midas_hand": gen_ico_v2_midas_hand,
    "ico_v2_high_stake": gen_ico_v2_high_stake,
    "ico_v2_dread_furnace": gen_ico_v2_dread_furnace,
    "ico_v2_blood_chalice": gen_ico_v2_blood_chalice,
    "ico_v2_curse_bone": gen_ico_v2_curse_bone,
    "ico_v2_hex_seal": gen_ico_v2_hex_seal,
    "ico_v2_wither_ring": gen_ico_v2_wither_ring,
    "ico_v2_glass_ball": gen_ico_v2_glass_ball,
    "ico_v2_chrono_cog": gen_ico_v2_chrono_cog,
    "ico_v2_time_piece": gen_ico_v2_time_piece,
    "ico_v2_guard_bot": gen_ico_v2_guard_bot,
    "ico_v2_aegis_crown": gen_ico_v2_aegis_crown,
    "ico_v2_warp_anchor": gen_ico_v2_warp_anchor,
    "ico_v2_eclipse_orb": gen_ico_v2_eclipse_orb,
    "ico_v3_volt_bumpers": gen_ico_v3_volt_bumpers,
    "ico_v3_midas_bumpers": gen_ico_v3_midas_bumpers,
    "ico_v3_vampire_flippers": gen_ico_v3_vampire_flippers,
    "ico_v3_ignition_flippers": gen_ico_v3_ignition_flippers,
    "ico_v3_ricochet_rails": gen_ico_v3_ricochet_rails,
    "ico_v3_gravity_rails": gen_ico_v3_gravity_rails,
    "ico_v3_plasma_kickback": gen_ico_v3_plasma_kickback,
    "ico_v3_overdrive_board": gen_ico_v3_overdrive_board,
}


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    assert set(GENERATORS.keys()) == set(ICON_NAMES), "ICON_NAMES mismatch"
    for name in ICON_NAMES:
        img = GENERATORS[name]()
        img.save(os.path.join(RAW_DIR, f"{name}.png"))
    print(f"Generated {len(ICON_NAMES)} upgraded V3 pixel icons (total {len(ICON_NAMES)}).")


if __name__ == "__main__":
    main()
