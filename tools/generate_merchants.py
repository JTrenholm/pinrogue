import math
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW_DIR = os.path.join(ROOT, "assets", "raw")
T3S_PATH = os.path.join(ROOT, "gfx", "content.t3s")
PREVIEW_PATH = os.path.join(ROOT, "assets", "preview_merchants.png")

OUTLINE = (12, 15, 24, 255)
WHITE = (246, 250, 255, 255)
EYE_SHADE = (188, 206, 224, 255)


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def lerp(a, b, t):
    return int(round(a + (b - a) * clamp(t, 0.0, 1.0)))


def lerp_rgb(c1, c2, t):
    return (lerp(c1[0], c2[0], t), lerp(c1[1], c2[1], t), lerp(c1[2], c2[2], t))


def capsule_sdf(x, y, ax, ay, ra, bx, by, rb):
    abx, aby = bx - ax, by - ay
    l2 = abx * abx + aby * aby
    t = clamp(((x - ax) * abx + (y - ay) * aby) / l2, 0.0, 1.0)
    px, py = ax + t * abx, ay + t * aby
    r = ra + t * (rb - ra)
    return math.hypot(x - px, y - py) - r, t, (y - py) / max(1.0, r)


def draw_oval_eye(px, cx, cy, rx, ry, pupil_dx, pupil_dy, lid_rows, iris_rgb, monocle=False):
    for y in range(int(cy - ry - 2), int(cy + ry + 3)):
        for x in range(int(cx - rx - 2), int(cx + rx + 3)):
            if not (0 <= x < 32 and 0 <= y < 32):
                continue
            nd = math.hypot((x - cx) / rx, (y - cy) / ry)
            if nd <= 1.32 and nd > 0.96:
                px[x, y] = (255, 212, 72, 255) if monocle else OUTLINE
            elif nd <= 0.96:
                if y < cy - ry + lid_rows:
                    px[x, y] = OUTLINE
                elif y >= cy + ry - 1.1:
                    px[x, y] = EYE_SHADE
                else:
                    px[x, y] = WHITE

    # Crisp 2x2 pupil with 1px specular catchlight
    px0 = int(round(cx + pupil_dx))
    py0 = int(round(cy + pupil_dy))
    for dy in (0, 1):
        for dx in (0, 1):
            xx, yy = px0 + dx, py0 + dy
            if 0 <= xx < 32 and 0 <= yy < 32:
                px[xx, yy] = (*iris_rgb, 255) if (dx == 1 and dy == 1) else OUTLINE
    if 0 <= px0 - 1 < 32 and 0 <= py0 - 1 < 32:
        if px[px0 - 1, py0 - 1] != OUTLINE:
            px[px0 - 1, py0 - 1] = WHITE


def make_flipper_bro(is_flop):
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    px = img.load()

    if not is_flop:
        rim_hi = (168, 250, 255)
        rim_mid = (38, 206, 242)
        rim_dk = (16, 108, 148)
        core_hi = (74, 88, 114)
        core_dk = (32, 39, 54)
        bolt_hi = (255, 224, 110)
        bolt_dk = (158, 102, 24)
        iris = (24, 155, 195)
    else:
        rim_hi = (255, 236, 140)
        rim_mid = (246, 162, 36)
        rim_dk = (156, 78, 16)
        core_hi = (82, 78, 102)
        core_dk = (38, 36, 50)
        bolt_hi = (120, 242, 255)
        bolt_dk = (26, 128, 164)
        iris = (195, 102, 20)

    # Flipper capsule (built left-facing first, then mirrored cleanly for Flop)
    ax, ay, ra = 10.0, 21.5, 7.0
    bx, by, rb = 27.0, 17.5, 3.1
    for y in range(32):
        for x in range(32):
            d, t, ny = capsule_sdf(x, y, ax, ay, ra, bx, by, rb)
            if d > 0.35:
                continue
            if d > -0.95:
                px[x, y] = OUTLINE
            elif d > -2.55:
                # Glowing neon rubber bumper rim with top highlight & underside shade
                if ny < -0.25:
                    col = lerp_rgb(rim_hi, rim_mid, (ny + 1.0) / 0.75)
                else:
                    col = lerp_rgb(rim_mid, rim_dk, (ny + 0.25) / 1.25)
                px[x, y] = (*col, 255)
            else:
                # Dark gunmetal flipper core matching in-game flippers
                col = lerp_rgb(core_hi, core_dk, clamp((ny + 0.7) / 1.5, 0.0, 1.0))
                # Inner neon energy stripe along the blade centerline
                if t > 0.22 and abs(ny) < 0.22:
                    col = lerp_rgb(col, rim_mid, 0.65)
                px[x, y] = (*col, 255)

    # Metallic pivot hub bolt on the wide flipper base
    for y in range(18, 26):
        for x in range(6, 14):
            dist = math.hypot(x - 9.5, y - 22.0)
            if dist <= 3.1:
                if dist > 2.1:
                    px[x, y] = OUTLINE
                elif dist < 1.2:
                    px[x, y] = (*bolt_hi, 255)
                else:
                    px[x, y] = (*bolt_dk, 255)

    # Cheeky grin along the mid-blade faceplate
    mouth_pts = [(15, 22), (16, 23), (17, 23), (18, 22), (19, 21)] if not is_flop else [(15, 23), (16, 23), (17, 22), (18, 22), (19, 22)]
    for mx, my in mouth_pts:
        px[mx, my] = OUTLINE
    if not is_flop:
        px[16, 22] = WHITE
        px[17, 22] = WHITE

    # Expressive cartoon eyes perched cleanly on the upper rim of the flipper head
    if not is_flop:
        # Flip: wide-eyed energetic bro glancing right toward Flop
        draw_oval_eye(px, 10.5, 11.5, 3.1, 3.6, 0.6, 0.4, 0.6, iris, monocle=False)
        draw_oval_eye(px, 16.5, 12.2, 2.9, 3.3, 0.6, 0.4, 0.6, iris, monocle=False)
        # Confident tilted gold mechanic brow accent
        for bx_i, by_i in [(7, 7), (8, 7), (9, 7), (10, 8), (15, 8), (16, 8), (17, 7), (18, 7)]:
            px[bx_i, by_i] = (255, 206, 66, 255)
            px[bx_i, by_i - 1] = OUTLINE
    else:
        # Flop: smug half-lidded rival eye + golden monocle on outer eye
        draw_oval_eye(px, 10.5, 11.8, 3.1, 3.4, 0.5, 0.5, 1.5, iris, monocle=True)
        draw_oval_eye(px, 16.5, 12.2, 2.8, 3.2, 0.6, 0.5, 1.3, iris, monocle=False)
        # Subtle monocle chain drop
        for cy_i in (15, 16, 17):
            px[7, cy_i] = (230, 178, 52, 255)
        # Raised skeptical brow
        for bx_i, by_i in [(8, 7), (9, 6), (10, 6), (11, 7), (15, 8), (16, 8), (17, 8)]:
            px[bx_i, by_i] = OUTLINE

    if is_flop:
        img = img.transpose(Image.FLIP_LEFT_RIGHT)
    return img


def make_devil_pinball():
    img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    px = img.load()

    # 1. Curled devil tail sweeping from lower-right with crisp spade tip
    tail_pts = [
        (23, 24), (25, 25), (27, 24), (28, 22), (28, 19), (28, 17)
    ]
    for tx, ty in tail_pts:
        for oy in (-1, 0, 1):
            for ox in (-1, 0, 1):
                if abs(ox) + abs(oy) <= 1 and 0 <= tx + ox < 32 and 0 <= ty + oy < 32:
                    px[tx + ox, ty + oy] = OUTLINE
    for tx, ty in tail_pts:
        px[tx, ty] = (212, 44, 48, 255)
    # Crisp spade tip at (28, 14..16)
    spade_out = [(28, 12), (26, 14), (30, 14), (25, 15), (31, 15), (26, 16), (30, 16)]
    spade_in = [(28, 13), (27, 14), (28, 14), (29, 14), (26, 15), (27, 15), (28, 15), (29, 15), (30, 15), (28, 16)]
    for sx, sy in spade_out:
        if 0 <= sx < 32 and 0 <= sy < 32:
            px[sx, sy] = OUTLINE
    for sx, sy in spade_in:
        px[sx, sy] = (242, 62, 54, 255)
    px[28, 14] = (255, 148, 82, 255)

    # 2. Glossy metallic chrome-crimson pinball sphere (center 15.0, 18.5, r=9.8)
    cx, cy, r = 15.0, 18.5, 9.8
    for y in range(32):
        for x in range(32):
            dist = math.hypot(x - cx, y - cy)
            if dist > r + 0.3:
                continue
            if dist > r - 1.05:
                px[x, y] = OUTLINE
                continue
            # Chrome pinball lighting: bright top-left highlight, deep crimson body, hot amber bounce rim
            ld = math.hypot(x - 11.2, y - 13.5) / 13.0
            if ld < 0.28:
                col = lerp_rgb((255, 198, 172), (235, 58, 52), ld / 0.28)
            elif ld < 0.76:
                col = lerp_rgb((235, 58, 52), (124, 18, 28), (ld - 0.28) / 0.48)
            else:
                col = lerp_rgb((124, 18, 28), (58, 10, 22), (ld - 0.76) / 0.35)
            # Subtle bottom-right hellfire rim reflection
            if dist > r - 2.6 and (x > cx + 2 and y > cy + 2):
                col = lerp_rgb(col, (255, 128, 42), 0.45)
            px[x, y] = (*col, 255)

    # Curved steel-pinball specular glint on upper-left brow
    for sx, sy, c in [(10, 12, (255, 240, 228)), (11, 11, (255, 250, 245)), (12, 11, (255, 212, 196)), (9, 13, (255, 195, 175))]:
        px[sx, sy] = (*c, 255)

    # 3. Smooth curved ivory-to-obsidian devil horns sweeping up & inward
    for side in (-1, 1):
        horn_samples = []
        for i in range(18):
            t = i / 17.0
            # Cubic curve from ball crown outward then hooking sharp inward
            hx = cx + side * (5.2 + 4.4 * math.sin(t * 2.15) - 1.8 * t * t)
            hy = 10.6 - 7.8 * t - 0.8 * math.sin(t * math.pi)
            hr = 2.4 * (1.0 - 0.72 * t)
            horn_samples.append((hx, hy, hr, t))
        # Draw outline pass first, then shaded horn fill
        for hx, hy, hr, _ in horn_samples:
            for yy in range(int(hy - hr - 2), int(hy + hr + 3)):
                for xx in range(int(hx - hr - 2), int(hx + hr + 3)):
                    if 0 <= xx < 32 and 0 <= yy < 32:
                        if math.hypot(xx - hx, yy - hy) <= hr + 0.95:
                            px[xx, yy] = OUTLINE
        for hx, hy, hr, t in horn_samples:
            col = lerp_rgb((92, 68, 72), (244, 232, 206), t)
            for yy in range(int(hy - hr - 1), int(hy + hr + 2)):
                for xx in range(int(hx - hr - 1), int(hx + hr + 2)):
                    if 0 <= xx < 32 and 0 <= yy < 32:
                        if math.hypot(xx - hx, yy - hy) <= hr:
                            px[xx, yy] = (*col, 255)

    # 4. Sharp shadow-rimmed glowing gold devil eyes (angry inward slant)
    eye_mask = [
        # Left eye (x=9..13, y=15..18)
        (9, 15, OUTLINE), (10, 15, OUTLINE), (11, 15, OUTLINE),
        (8, 16, OUTLINE), (9, 16, (255, 224, 52, 255)), (10, 16, (255, 248, 150, 255)), (11, 16, (255, 224, 52, 255)), (12, 16, OUTLINE),
        (9, 17, OUTLINE), (10, 17, (255, 196, 36, 255)), (11, 17, (255, 248, 150, 255)), (12, 17, (255, 196, 36, 255)), (13, 17, OUTLINE),
        (10, 18, OUTLINE), (11, 18, OUTLINE), (12, 18, OUTLINE),
    ]
    for ex, ey, col in eye_mask:
        px[ex, ey] = col
        px[30 - ex, ey] = col

    # 5. Wicked curved crescent grin with crisp white fangs
    grin_out = [
        (10, 22), (11, 23), (12, 23), (13, 24), (14, 24), (15, 24),
        (16, 24), (17, 24), (18, 23), (19, 23), (20, 22),
        (11, 22), (12, 22), (13, 23), (14, 23), (15, 23), (16, 23), (17, 23), (18, 22), (19, 22),
    ]
    for gx, gy in grin_out:
        px[gx, gy] = OUTLINE
    # Two sharp white fangs
    px[12, 22] = WHITE
    px[12, 23] = WHITE
    px[18, 22] = WHITE
    px[18, 23] = WHITE
    return img


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    specs = [
        ("merchant_flip.png", "FLIP", make_flipper_bro(False)),
        ("merchant_flop.png", "FLOP", make_flipper_bro(True)),
        ("merchant_devil.png", "DIABALLO", make_devil_pinball()),
    ]
    for fname, _, im in specs:
        im.save(os.path.join(RAW_DIR, fname))

    lines = [l.rstrip("\r\n") for l in open(T3S_PATH, "r", encoding="ascii").readlines() if l.strip()]
    existing = set(lines[1:])
    added = 0
    for fname, _, _ in specs:
        rel = f"../assets/raw/{fname}"
        if rel not in existing:
            lines.append(rel)
            added += 1
    with open(T3S_PATH, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(lines) + "\n")

    print(f"Regenerated {len(specs)} 32x32 merchant portraits (appended {added} new entries).")

    # Preview: top row 4x zoom, bottom row 1x native 3DS pixel size
    sheet = Image.new("RGBA", (3 * 150, 196), (14, 18, 28, 255))
    draw = ImageDraw.Draw(sheet)
    for i, (_, label, im) in enumerate(specs):
        ox = i * 150
        big = im.resize((128, 128), Image.NEAREST)
        sheet.alpha_composite(big, (ox + 11, 8))
        draw.text((ox + 50, 140), label, fill=(235, 242, 255, 255))
        draw.rectangle((ox + 56, 156, ox + 94, 190), fill=(20, 26, 40, 255), outline=(65, 80, 110, 255))
        sheet.alpha_composite(im, (ox + 59, 157))
    sheet.save(PREVIEW_PATH)
    print(f"Saved preview: {PREVIEW_PATH}")


if __name__ == "__main__":
    main()
