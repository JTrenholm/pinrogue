import os
import sys
from PIL import ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, new_canvas, draw_outline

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
]


def mk(fn):
    img = new_canvas(20, 20)
    d = ImageDraw.Draw(img)
    fn(d)
    draw_outline(img)
    return img


def draw_icon(name):
    def f(d):
        if name == "ico_v2_volt_bolt":
            d.polygon([(11, 2), (5, 10), (10, 10), (7, 17), (15, 9), (10, 9)], fill=PAL["CYAN_BRIGHT"])
            d.line([(10, 4), (7, 9), (11, 9), (9, 14)], fill=PAL["WHITE_HI"], width=1)
        elif name == "ico_v2_mini_split":
            d.ellipse((3, 9, 9, 15), fill=PAL["VIOLET_BRIGHT"])
            d.ellipse((10, 9, 16, 15), fill=PAL["CYAN_BRIGHT"])
            d.ellipse((6, 3, 13, 10), fill=PAL["VIOLET_HI"])
            d.point((8, 5), fill=PAL["WHITE_HI"])
            d.point((5, 11), fill=PAL["WHITE_HI"])
            d.point((12, 11), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_mag_field":
            d.arc((4, 4, 15, 15), 180, 360, fill=PAL["CRIMSON"], width=3)
            d.rectangle((4, 9, 6, 15), fill=PAL["CRIMSON"])
            d.rectangle((13, 9, 15, 15), fill=PAL["CYAN_BRIGHT"])
            d.rectangle((4, 14, 6, 16), fill=PAL["WHITE_HI"])
            d.rectangle((13, 14, 15, 16), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_overclock":
            d.ellipse((3, 3, 16, 16), fill=PAL["BG_SLATE"], outline=PAL["CYAN_BRIGHT"], width=2)
            d.line([(10, 10), (14, 5)], fill=PAL["GOLD_HI"], width=2)
            d.point((10, 10), fill=PAL["WHITE_HI"])
            d.arc((5, 5, 14, 14), 210, 330, fill=PAL["AMBER"], width=1)
        elif name == "ico_v2_aegis_post":
            d.rectangle((7, 4, 12, 16), fill=PAL["STEEL_LIGHT"])
            d.rectangle((5, 14, 14, 16), fill=PAL["BRASS_MID"])
            d.ellipse((6, 2, 13, 8), fill=PAL["CYAN_BRIGHT"])
            d.point((9, 4), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_gold_burst":
            d.ellipse((5, 5, 14, 14), fill=PAL["AMBER"], outline=PAL["GOLD_HI"])
            for a, b in [((10, 1), (10, 4)), ((10, 15), (10, 18)), ((1, 10), (4, 10)), ((15, 10), (18, 10)),
                         ((3, 3), (5, 5)), ((14, 14), (16, 16)), ((16, 3), (14, 5)), ((3, 16), (5, 14))]:
                d.line([a, b], fill=PAL["GOLD_HI"])
            d.point((9, 8), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_nova_blast":
            d.polygon([(10, 2), (12, 7), (17, 10), (12, 12), (10, 17), (7, 12), (2, 10), (7, 7)], fill=PAL["CYAN_BRIGHT"])
            d.ellipse((7, 7, 12, 12), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_pin_turret":
            d.rectangle((4, 12, 15, 16), fill=PAL["STEEL_MID"])
            d.rectangle((6, 8, 13, 12), fill=PAL["VIOLET_MID"])
            d.rectangle((7, 3, 8, 8), fill=PAL["CYAN_HI"])
            d.rectangle((11, 3, 12, 8), fill=PAL["CYAN_HI"])
        elif name == "ico_v2_cursed_pact":
            d.rectangle((4, 3, 15, 16), fill=PAL["VIOLET_DARK"], outline=PAL["CRIMSON"])
            d.line([(6, 6), (13, 13)], fill=PAL["CRIMSON_HI"], width=2)
            d.line([(13, 6), (6, 13)], fill=PAL["CRIMSON_HI"], width=2)
            d.ellipse((8, 8, 11, 11), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_lead_core":
            d.polygon([(7, 4), (12, 4), (15, 15), (4, 15)], fill=PAL["STEEL_DARK"])
            d.line([(7, 5), (12, 5)], fill=PAL["STEEL_LIGHT"])
            d.arc((7, 2, 12, 6), 180, 360, fill=PAL["STEEL_LIGHT"], width=1)
            d.rectangle((8, 9, 11, 12), fill=PAL["CRIMSON"])
        elif name == "ico_v2_glass_flip":
            d.polygon([(3, 6), (6, 5), (16, 13), (14, 15)], fill=PAL["CYAN_HI"])
            d.line([(5, 7), (14, 13)], fill=PAL["WHITE_HI"])
            d.line([(9, 8), (11, 12)], fill=PAL["CRIMSON_HI"])
        elif name == "ico_v2_debt_tax":
            d.rectangle((4, 3, 15, 16), fill=PAL["AMBER"])
            d.rectangle((6, 5, 13, 14), fill=PAL["BG_DEEP"])
            d.line([(7, 7), (12, 7)], fill=PAL["CRIMSON_HI"])
            d.line([(7, 10), (12, 10)], fill=PAL["GOLD_HI"])
            d.line([(7, 13), (11, 13)], fill=PAL["CRIMSON_HI"])
        elif name == "ico_v2_phoenix":
            d.polygon([(10, 3), (17, 7), (14, 12), (10, 16), (5, 12), (2, 7)], fill=PAL["CRIMSON"])
            d.polygon([(10, 5), (14, 8), (10, 14), (6, 8)], fill=PAL["AMBER"])
            d.ellipse((8, 7, 11, 10), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_last_stand":
            d.polygon([(4, 4), (15, 4), (15, 11), (10, 17), (4, 11)], fill=PAL["CRIMSON"])
            d.polygon([(6, 6), (13, 6), (13, 10), (10, 14), (6, 10)], fill=PAL["STEEL_DARK"])
            d.rectangle((9, 7, 10, 12), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_arc_relay":
            d.rectangle((3, 5, 6, 15), fill=PAL["STEEL_LIGHT"])
            d.rectangle((13, 5, 16, 15), fill=PAL["STEEL_LIGHT"])
            d.line([(6, 9), (9, 6), (11, 12), (13, 8)], fill=PAL["CYAN_HI"], width=2)
        elif name == "ico_v2_gold_mint":
            d.ellipse((3, 3, 16, 16), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"], width=2)
            d.ellipse((6, 6, 13, 13), fill=PAL["AMBER"])
            d.line([(9, 7), (9, 12)], fill=PAL["WHITE_HI"])
        elif name == "ico_v2_shatter_relic":
            d.polygon([(4, 4), (9, 4), (8, 15), (4, 11)], fill=PAL["CYAN_BRIGHT"])
            d.polygon([(11, 4), (16, 4), (16, 11), (12, 15)], fill=PAL["AMBER"])
            d.line([(10, 2), (9, 17)], fill=PAL["WHITE_HI"])
        elif name == "ico_v2_auto_turret":
            d.ellipse((5, 7, 14, 16), fill=PAL["STEEL_MID"])
            d.rectangle((8, 2, 11, 9), fill=PAL["GOLD_HI"])
            d.ellipse((7, 9, 12, 14), fill=PAL["CYAN_BRIGHT"])
            d.point((9, 11), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_copper_coil":
            for y in (4, 8, 12):
                d.rounded_rectangle((4, y, 15, y + 3), radius=1, fill=PAL["AMBER"], outline=PAL["BRASS_DARK"])
            d.line([(6, 5), (13, 5)], fill=PAL["GOLD_HI"])
            d.line([(6, 9), (13, 9)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_live_wire":
            d.line([(3, 15), (7, 11), (12, 11), (16, 5)], fill=PAL["AMBER"], width=2)
            d.line([(7, 4), (10, 8), (13, 4)], fill=PAL["CYAN_HI"], width=1)
            d.point((10, 9), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_capacitor":
            d.rectangle((5, 4, 14, 15), fill=PAL["CYAN_DARK"], outline=PAL["STEEL_LIGHT"])
            d.rectangle((7, 2, 8, 4), fill=PAL["GOLD_HI"])
            d.rectangle((11, 2, 12, 4), fill=PAL["GOLD_HI"])
            d.line([(7, 9), (12, 9)], fill=PAL["CYAN_HI"], width=2)
            d.line([(9, 7), (9, 12)], fill=PAL["WHITE_HI"])
        elif name == "ico_v2_volt_cell":
            d.rectangle((6, 4, 13, 16), fill=PAL["STEEL_DARK"], outline=PAL["CYAN_BRIGHT"])
            d.rectangle((8, 2, 11, 4), fill=PAL["STEEL_LIGHT"])
            d.rectangle((7, 7, 12, 10), fill=PAL["CYAN_HI"])
            d.rectangle((7, 12, 12, 14), fill=PAL["CYAN_BRIGHT"])
        elif name == "ico_v2_surge_amp":
            d.polygon([(4, 15), (10, 3), (15, 15)], fill=PAL["VIOLET_MID"], outline=PAL["CYAN_BRIGHT"])
            d.line([(10, 6), (8, 11), (12, 11), (10, 14)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_ion_drone":
            d.polygon([(10, 3), (16, 10), (10, 15), (3, 10)], fill=PAL["STEEL_LIGHT"])
            d.ellipse((7, 7, 12, 12), fill=PAL["CYAN_BRIGHT"])
            d.point((9, 9), fill=PAL["WHITE_HI"])
            d.line([(4, 15), (7, 12)], fill=PAL["CYAN_HI"])
            d.line([(15, 15), (12, 12)], fill=PAL["CYAN_HI"])
        elif name == "ico_v2_supercond":
            d.ellipse((3, 3, 16, 16), outline=PAL["CYAN_HI"], width=2)
            d.ellipse((6, 6, 13, 13), fill=PAL["VIOLET_BRIGHT"])
            d.ellipse((8, 8, 11, 11), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_brood_sac":
            d.ellipse((4, 5, 15, 16), fill=PAL["VIOLET_DARK"], outline=PAL["VIOLET_BRIGHT"])
            d.ellipse((6, 8, 9, 11), fill=PAL["AMBER"])
            d.ellipse((10, 10, 13, 13), fill=PAL["CYAN_HI"])
            d.ellipse((9, 6, 11, 8), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_drone_bay":
            d.rectangle((3, 4, 16, 15), fill=PAL["STEEL_DARK"], outline=PAL["VIOLET_BRIGHT"])
            d.polygon([(6, 11), (10, 6), (13, 11)], fill=PAL["CYAN_BRIGHT"])
            d.line([(5, 13), (14, 13)], fill=PAL["AMBER"])
        elif name == "ico_v2_micro_pod":
            d.ellipse((5, 4, 14, 13), fill=PAL["VIOLET_MID"])
            d.rectangle((7, 13, 12, 16), fill=PAL["STEEL_LIGHT"])
            d.ellipse((8, 7, 11, 10), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_split_lens":
            d.polygon([(10, 3), (16, 15), (3, 15)], fill=PAL["CYAN_MID"], outline=PAL["WHITE_HI"])
            d.line([(2, 10), (7, 10)], fill=PAL["WHITE_HI"])
            d.line([(12, 9), (17, 6)], fill=PAL["VIOLET_HI"])
            d.line([(13, 12), (17, 14)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_twin_relay":
            d.ellipse((3, 5, 10, 12), fill=PAL["VIOLET_BRIGHT"])
            d.ellipse((9, 7, 16, 14), fill=PAL["CYAN_BRIGHT"])
            d.line([(7, 8), (12, 10)], fill=PAL["WHITE_HI"])
        elif name == "ico_v2_brood_crown":
            d.polygon([(3, 14), (3, 6), (7, 10), (10, 4), (13, 10), (16, 6), (16, 14)], fill=PAL["VIOLET_BRIGHT"])
            d.rectangle((3, 13, 16, 15), fill=PAL["GOLD_HI"])
            d.point((10, 7), fill=PAL["CRIMSON_HI"])
        elif name == "ico_v2_kin_battery":
            d.rectangle((4, 5, 15, 15), fill=PAL["BRASS_DARK"], outline=PAL["AMBER"])
            d.rectangle((6, 3, 8, 5), fill=PAL["STEEL_LIGHT"])
            d.rectangle((11, 3, 13, 5), fill=PAL["STEEL_LIGHT"])
            d.polygon([(7, 12), (10, 7), (13, 12)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_steel_toe":
            d.polygon([(5, 4), (10, 4), (10, 11), (16, 12), (16, 15), (5, 15)], fill=PAL["STEEL_MID"])
            d.rectangle((12, 12, 16, 15), fill=PAL["WHITE_HI"])
            d.line([(6, 5), (6, 14)], fill=PAL["STEEL_LIGHT"])
        elif name == "ico_v2_anvil_head":
            d.polygon([(3, 6), (16, 6), (13, 10), (14, 15), (5, 15), (7, 10)], fill=PAL["STEEL_MID"])
            d.line([(4, 6), (15, 6)], fill=PAL["WHITE_HI"])
            d.rectangle((8, 10, 11, 14), fill=PAL["AMBER"])
        elif name == "ico_v2_armor_crack":
            d.rectangle((4, 4, 15, 15), fill=PAL["STEEL_DARK"], outline=PAL["STEEL_LIGHT"])
            d.line([(5, 5), (10, 10), (8, 12), (14, 15)], fill=PAL["CRIMSON_HI"], width=2)
            d.point((10, 10), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_extra_ball":
            d.ellipse((4, 4, 15, 15), fill=PAL["STEEL_LIGHT"])
            d.ellipse((6, 6, 11, 11), fill=PAL["WHITE_HI"])
            d.line([(13, 3), (17, 3)], fill=PAL["GOLD_HI"])
            d.line([(15, 1), (15, 5)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_rebar_hull":
            d.polygon([(4, 7), (7, 4), (10, 7), (13, 4), (16, 7), (10, 15)], fill=PAL["CRIMSON"])
            d.line([(6, 8), (14, 8)], fill=PAL["STEEL_LIGHT"], width=2)
            d.line([(8, 11), (12, 11)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_rail_guide":
            d.arc((3, 3, 16, 16), 180, 340, fill=PAL["AMBER"], width=2)
            d.arc((6, 6, 14, 14), 180, 340, fill=PAL["GOLD_HI"], width=1)
            d.polygon([(14, 5), (17, 8), (13, 9)], fill=PAL["CYAN_HI"])
        elif name == "ico_v2_coin_purse":
            d.ellipse((4, 7, 15, 16), fill=PAL["BRASS_MID"])
            d.rectangle((7, 4, 12, 7), fill=PAL["AMBER"])
            d.line([(6, 7), (13, 7)], fill=PAL["GOLD_HI"])
            d.ellipse((8, 10, 11, 13), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_vip_pass":
            d.rectangle((3, 5, 16, 14), fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
            d.rectangle((5, 7, 14, 12), fill=PAL["VIOLET_DARK"])
            d.line([(7, 9), (12, 9)], fill=PAL["GOLD_HI"], width=2)
        elif name == "ico_v2_gem_cutter":
            d.polygon([(10, 3), (16, 8), (10, 16), (3, 8)], fill=PAL["CYAN_BRIGHT"])
            d.polygon([(10, 4), (13, 8), (10, 12), (6, 8)], fill=PAL["CYAN_HI"])
            d.line([(4, 8), (15, 8)], fill=PAL["WHITE_HI"])
        elif name == "ico_v2_tax_bot":
            d.rectangle((5, 5, 14, 14), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"])
            d.point((8, 8), fill=PAL["CYAN_HI"])
            d.point((11, 8), fill=PAL["CYAN_HI"])
            d.line([(7, 11), (12, 11)], fill=PAL["GOLD_HI"])
            d.line([(9, 2), (9, 5)], fill=PAL["AMBER"])
        elif name == "ico_v2_midas_hand":
            d.rectangle((6, 9, 14, 16), fill=PAL["GOLD_HI"])
            for x in (6, 8, 10, 12, 14):
                d.line([(x, 4 if x != 14 else 7), (x, 9)], fill=PAL["AMBER"])
            d.point((10, 12), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_high_stake":
            d.rectangle((3, 5, 10, 12), fill=PAL["WHITE_HI"], outline=PAL["CRIMSON"])
            d.rectangle((9, 8, 16, 15), fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
            d.point((6, 8), fill=PAL["CRIMSON"])
            d.point((11, 10), fill=PAL["BG_DEEP"])
            d.point((14, 13), fill=PAL["BG_DEEP"])
        elif name == "ico_v2_dread_furnace":
            d.rectangle((4, 4, 15, 16), fill=PAL["STEEL_DARK"], outline=PAL["CRIMSON"])
            d.polygon([(6, 14), (10, 6), (13, 14)], fill=PAL["CRIMSON_HI"])
            d.polygon([(8, 14), (10, 9), (11, 14)], fill=PAL["GOLD_HI"])
        elif name == "ico_v2_blood_chalice":
            d.polygon([(5, 4), (14, 4), (12, 10), (7, 10)], fill=PAL["GOLD_HI"])
            d.rectangle((6, 5, 13, 7), fill=PAL["CRIMSON_HI"])
            d.rectangle((9, 10, 10, 14), fill=PAL["AMBER"])
            d.rectangle((6, 14, 13, 16), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_curse_bone":
            d.line([(5, 5), (14, 14)], fill=PAL["WHITE_HI"], width=3)
            d.ellipse((3, 3, 7, 7), fill=PAL["WHITE_HI"])
            d.ellipse((12, 12, 16, 16), fill=PAL["WHITE_HI"])
            d.line([(13, 5), (6, 14)], fill=PAL["CRIMSON_HI"], width=1)
        elif name == "ico_v2_hex_seal":
            d.polygon([(10, 2), (17, 6), (17, 13), (10, 17), (3, 13), (3, 6)], fill=PAL["VIOLET_DARK"], outline=PAL["CRIMSON_HI"])
            d.polygon([(10, 5), (14, 12), (6, 12)], outline=PAL["GOLD_HI"])
            d.point((10, 10), fill=PAL["CRIMSON_HI"])
        elif name == "ico_v2_wither_ring":
            d.ellipse((4, 5, 15, 16), outline=PAL["VIOLET_BRIGHT"], width=3)
            d.polygon([(8, 4), (10, 2), (12, 4), (10, 7)], fill=PAL["CRIMSON_HI"])
        elif name == "ico_v2_glass_ball":
            d.ellipse((3, 3, 16, 16), fill=PAL["CYAN_DARK"], outline=PAL["CYAN_HI"], width=2)
            d.line([(6, 5), (10, 10), (14, 8)], fill=PAL["WHITE_HI"])
            d.line([(10, 10), (8, 15)], fill=PAL["CRIMSON_HI"])
        elif name == "ico_v2_chrono_cog":
            d.ellipse((4, 4, 15, 15), fill=PAL["BRASS_MID"], outline=PAL["GOLD_HI"], width=2)
            for px, py in ((9, 2), (9, 16), (2, 9), (16, 9)):
                d.rectangle((px, py, px + 1, py + 1), fill=PAL["GOLD_HI"])
            d.ellipse((7, 7, 12, 12), fill=PAL["CYAN_BRIGHT"])
        elif name == "ico_v2_time_piece":
            d.ellipse((4, 5, 15, 16), fill=PAL["GOLD_HI"], outline=PAL["BRASS_DARK"])
            d.ellipse((6, 7, 13, 14), fill=PAL["BG_DEEP"])
            d.rectangle((8, 2, 11, 5), fill=PAL["AMBER"])
            d.line([(10, 10), (10, 8)], fill=PAL["CYAN_HI"])
            d.line([(10, 10), (12, 11)], fill=PAL["WHITE_HI"])
        elif name == "ico_v2_guard_bot":
            d.polygon([(5, 4), (14, 4), (15, 12), (10, 16), (4, 12)], fill=PAL["STEEL_LIGHT"])
            d.rectangle((6, 7, 13, 10), fill=PAL["CYAN_BRIGHT"])
            d.point((8, 8), fill=PAL["WHITE_HI"])
            d.point((11, 8), fill=PAL["WHITE_HI"])
        elif name == "ico_v2_aegis_crown":
            d.polygon([(3, 13), (3, 6), (7, 9), (10, 4), (13, 9), (16, 6), (16, 13)], fill=PAL["STEEL_LIGHT"])
            d.rectangle((3, 12, 16, 15), fill=PAL["CYAN_BRIGHT"])
            d.point((10, 7), fill=PAL["GOLD_HI"])
        elif name == "ico_v2_warp_anchor":
            d.line([(10, 4), (10, 15)], fill=PAL["CYAN_HI"], width=2)
            d.line([(6, 7), (14, 7)], fill=PAL["VIOLET_HI"], width=2)
            d.arc((4, 9, 15, 16), 0, 180, fill=PAL["CYAN_BRIGHT"], width=2)
            d.ellipse((8, 2, 11, 5), outline=PAL["GOLD_HI"])
        elif name == "ico_v2_eclipse_orb":
            d.ellipse((4, 4, 15, 15), fill=PAL["BG_DEEP"], outline=PAL["GOLD_HI"], width=2)
            d.arc((3, 3, 16, 16), 220, 40, fill=PAL["VIOLET_BRIGHT"], width=2)
            d.point((14, 6), fill=PAL["WHITE_HI"])
    return mk(f)


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    for name in ICON_NAMES:
        img = draw_icon(name)
        img.save(os.path.join(RAW_DIR, f"{name}.png"))
    print(f"Generated {len(ICON_NAMES)} unique Pass D pixel icons (indices 110..{109 + len(ICON_NAMES)}).")


if __name__ == "__main__":
    main()
