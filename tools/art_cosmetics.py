import math
import os
import sys
from PIL import Image, ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL, draw_outline, draw_sphere, new_canvas

JADE_DARK = (18, 74, 56, 255)
JADE_MID = (34, 148, 96, 255)
JADE_BRIGHT = (68, 214, 132, 255)
JADE_HI = (168, 255, 196, 255)


def _assert_clean(img, expected_w, expected_h, name):
    assert img.width == expected_w and img.height == expected_h, (
        f"{name}: expected {expected_w}x{expected_h}, got {img.width}x{img.height}"
    )
    soft = 0
    for pixel in img.tobytes()[3::4]:
        if 0 < pixel < 255:
            soft += 1
    assert soft == 0, f"{name}: found {soft} soft-alpha pixels"


def _make_flipper(body_dark, body_mid, body_light, stripe_a, stripe_b, core_hi,
                  pivot_ring, pivot_dot, dual_stripe=False):
    img = new_canvas(48, 14)
    draw = ImageDraw.Draw(img)
    pts = [(7, 1), (44, 4), (46, 7), (44, 10), (7, 13), (2, 10), (1, 7), (2, 4)]
    draw.polygon(pts, fill=body_mid)
    draw.line((7, 1, 44, 4), fill=body_light)
    draw.line((7, 2, 42, 5), fill=body_light)
    draw.line((7, 11, 44, 8), fill=body_dark)
    draw.line((7, 12, 44, 9), fill=body_dark)
    if dual_stripe:
        draw.line((12, 4, 41, 5), fill=stripe_a, width=2)
        draw.line((13, 4, 39, 5), fill=core_hi, width=1)
        draw.line((12, 8, 41, 7), fill=stripe_b, width=2)
        draw.line((13, 8, 39, 7), fill=PAL["VIOLET_HI"], width=1)
    else:
        draw.line((12, 5, 41, 6), fill=stripe_a, width=2)
        draw.line((12, 8, 41, 7), fill=stripe_b, width=1)
        draw.line((13, 5, 39, 6), fill=core_hi, width=1)
    draw.point((43, 6), fill=core_hi)
    draw.point((43, 7), fill=stripe_a)
    draw.ellipse((3, 3, 11, 11), fill=pivot_ring)
    draw.ellipse((5, 5, 9, 9), fill=pivot_dot)
    draw.point((7, 7), fill=body_dark)
    draw_outline(img)
    return img


def _make_bumper(ring_outer, ring_mid, rivet_off, rivet_on, ramp_off, ramp_on,
                 lit, faceted=False, core_cross=None):
    img = new_canvas(26, 26)
    draw = ImageDraw.Draw(img)
    draw.ellipse((1, 1, 24, 24), fill=ring_outer)
    draw.ellipse((2, 2, 23, 23), fill=ring_mid)
    draw.arc((2, 2, 23, 23), 195, 345, fill=rivet_on if lit else rivet_off, width=1)
    draw.ellipse((4, 4, 21, 21), fill=PAL["BG_DEEP"])
    for i in range(8):
        ang = i * (math.pi / 4.0)
        rx = int(round(12.5 + math.cos(ang) * 9.5))
        ry = int(round(12.5 + math.sin(ang) * 9.5))
        draw.point((rx, ry), fill=rivet_on if lit else rivet_off)

    ramp = ramp_on if lit else ramp_off
    if faceted:
        draw_sphere(img, 12.5, 12.5, 7.2, ramp)
        c_hi = PAL["WHITE_HI"] if lit else PAL["CYAN_HI"]
        c_mid = PAL["CYAN_HI"] if lit else PAL["CYAN_BRIGHT"]
        c_dk = PAL["CYAN_MID"] if lit else PAL["CYAN_DARK"]
        draw.polygon([(12, 6), (17, 11), (12, 19), (8, 11)], fill=c_mid, outline=c_dk)
        draw.polygon([(12, 6), (12, 19), (8, 11)], fill=c_hi)
        draw.line((10, 9, 12, 7), fill=PAL["WHITE_HI"])
    else:
        draw_sphere(img, 12.5, 12.5, 7.2, ramp)
        if lit and core_cross is not None:
            draw.line((9, 12, 16, 12), fill=core_cross)
            draw.line((12, 9, 12, 16), fill=core_cross)
            draw.point((12, 12), fill=PAL["WHITE_HI"])
        elif lit:
            draw.line((10, 12, 15, 12), fill=PAL["WHITE_HI"])
            draw.line((12, 10, 12, 15), fill=PAL["WHITE_HI"])
    draw_outline(img)
    return img


def generate_cosmetics(root_dir):
    raw_dir = os.path.join(root_dir, "assets", "raw")
    gfx_dir = os.path.join(root_dir, "gfx")
    os.makedirs(raw_dir, exist_ok=True)
    os.makedirs(gfx_dir, exist_ok=True)

    flipper_specs = [
        ("gold", dict(
            body_dark=PAL["BRASS_DARK"],
            body_mid=PAL["BRASS_MID"],
            body_light=PAL["GOLD_HI"],
            stripe_a=PAL["AMBER"],
            stripe_b=PAL["BRASS_DARK"],
            core_hi=PAL["WHITE_HI"],
            pivot_ring=PAL["BRASS_DARK"],
            pivot_dot=PAL["GOLD_HI"],
            dual_stripe=False,
        )),
        ("crimson", dict(
            body_dark=PAL["BG_DEEP"],
            body_mid=PAL["STEEL_DARK"],
            body_light=PAL["CRIMSON_DARK"],
            stripe_a=PAL["CRIMSON"],
            stripe_b=PAL["CRIMSON_DARK"],
            core_hi=PAL["CRIMSON_HI"],
            pivot_ring=PAL["CRIMSON_DARK"],
            pivot_dot=PAL["CRIMSON_HI"],
            dual_stripe=False,
        )),
        ("neon", dict(
            body_dark=PAL["BG_DEEP"],
            body_mid=PAL["BG_SLATE"],
            body_light=PAL["STEEL_MID"],
            stripe_a=PAL["CYAN_BRIGHT"],
            stripe_b=PAL["VIOLET_BRIGHT"],
            core_hi=PAL["CYAN_HI"],
            pivot_ring=PAL["STEEL_DARK"],
            pivot_dot=PAL["CYAN_HI"],
            dual_stripe=True,
        )),
        ("emerald", dict(
            body_dark=PAL["STEEL_DARK"],
            body_mid=PAL["STEEL_MID"],
            body_light=PAL["STEEL_LIGHT"],
            stripe_a=JADE_BRIGHT,
            stripe_b=JADE_DARK,
            core_hi=JADE_HI,
            pivot_ring=JADE_DARK,
            pivot_dot=JADE_HI,
            dual_stripe=False,
        )),
        ("obsidian", dict(
            body_dark=PAL["BG_DEEP"],
            body_mid=PAL["BG_SLATE"],
            body_light=PAL["STEEL_DARK"],
            stripe_a=PAL["VIOLET_BRIGHT"],
            stripe_b=PAL["VIOLET_MID"],
            core_hi=PAL["WHITE_HI"],
            pivot_ring=PAL["VIOLET_DARK"],
            pivot_dot=PAL["VIOLET_HI"],
            dual_stripe=False,
        )),
    ]

    bumper_specs = [
        ("gold", dict(
            ring_outer=PAL["BRASS_DARK"],
            ring_mid=PAL["BRASS_MID"],
            rivet_off=PAL["AMBER"],
            rivet_on=PAL["GOLD_HI"],
            ramp_off=(PAL["OUTLINE"], PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"]),
            ramp_on=(PAL["BRASS_DARK"], PAL["BRASS_MID"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]),
            faceted=False,
            core_cross=PAL["WHITE_HI"],
        )),
        ("crimson", dict(
            ring_outer=PAL["BG_DEEP"],
            ring_mid=PAL["STEEL_DARK"],
            rivet_off=PAL["CRIMSON_DARK"],
            rivet_on=PAL["AMBER"],
            ramp_off=(PAL["OUTLINE"], PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"]),
            ramp_on=(PAL["CRIMSON_DARK"], PAL["CRIMSON"], PAL["AMBER"], PAL["GOLD_HI"], PAL["WHITE_HI"]),
            faceted=False,
            core_cross=PAL["GOLD_HI"],
        )),
        ("violet", dict(
            ring_outer=PAL["BG_DEEP"],
            ring_mid=PAL["VIOLET_DARK"],
            rivet_off=PAL["STEEL_LIGHT"],
            rivet_on=PAL["CYAN_HI"],
            ramp_off=(PAL["OUTLINE"], PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"]),
            ramp_on=(PAL["VIOLET_DARK"], PAL["VIOLET_MID"], PAL["VIOLET_BRIGHT"], PAL["CYAN_BRIGHT"], PAL["WHITE_HI"]),
            faceted=False,
            core_cross=PAL["CYAN_HI"],
        )),
        ("frost", dict(
            ring_outer=PAL["STEEL_DARK"],
            ring_mid=PAL["STEEL_MID"],
            rivet_off=PAL["STEEL_LIGHT"],
            rivet_on=PAL["CYAN_HI"],
            ramp_off=(PAL["OUTLINE"], PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"]),
            ramp_on=(PAL["CYAN_DARK"], PAL["CYAN_MID"], PAL["CYAN_BRIGHT"], PAL["CYAN_HI"], PAL["WHITE_HI"]),
            faceted=True,
            core_cross=PAL["WHITE_HI"],
        )),
        ("toxic", dict(
            ring_outer=PAL["BRASS_DARK"],
            ring_mid=PAL["BRASS_MID"],
            rivet_off=JADE_MID,
            rivet_on=JADE_HI,
            ramp_off=(PAL["OUTLINE"], JADE_DARK, JADE_MID, JADE_BRIGHT),
            ramp_on=(JADE_DARK, JADE_MID, JADE_BRIGHT, JADE_HI, PAL["WHITE_HI"]),
            faceted=False,
            core_cross=JADE_HI,
        )),
    ]

    entries = []
    for key, spec in flipper_specs:
        left_img = _make_flipper(**spec)
        right_img = left_img.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        name_l = f"cos_flipper_{key}_l.png"
        name_r = f"cos_flipper_{key}_r.png"
        _assert_clean(left_img, 48, 14, name_l)
        _assert_clean(right_img, 48, 14, name_r)
        left_img.save(os.path.join(raw_dir, name_l))
        right_img.save(os.path.join(raw_dir, name_r))
        entries.append(name_l)
        entries.append(name_r)

    for key, spec in bumper_specs:
        off_img = _make_bumper(lit=False, **spec)
        on_img = _make_bumper(lit=True, **spec)
        name_off = f"cos_bumper_{key}_off.png"
        name_on = f"cos_bumper_{key}_on.png"
        _assert_clean(off_img, 26, 26, name_off)
        _assert_clean(on_img, 26, 26, name_on)
        off_img.save(os.path.join(raw_dir, name_off))
        on_img.save(os.path.join(raw_dir, name_on))
        entries.append(name_off)
        entries.append(name_on)

    assert len(entries) == 20, f"expected 20 cosmetic sprites, got {len(entries)}"
    t3s_path = os.path.join(gfx_dir, "cosmetics.t3s")
    with open(t3s_path, "w", encoding="ascii", newline="\n") as f:
        f.write("--atlas -f rgba8888 -z auto\n")
        for filename in entries:
            f.write(f"../assets/raw/{filename}\n")

    print(f"Generated {len(entries)} cosmetic sprites -> gfx/cosmetics.t3s")
    return entries


if __name__ == "__main__":
    generate_cosmetics(os.path.dirname(TOOLS_DIR))
