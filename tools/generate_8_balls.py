import math
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW_DIR = os.path.join(ROOT, "assets", "raw")
T3S_PATH = os.path.join(ROOT, "gfx", "content.t3s")
PREVIEW_PATH = os.path.join(ROOT, "assets", "preview_new_balls.png")

# (filename, base_rgb, hi_rgb, dark_rgb, rim_rgb, accent_kind)
NEW_BALLS = [
    ("ball_ricochet.png",   (45, 225, 195), (195, 255, 245), (16, 86, 82),   (15, 36, 40),  "ring"),
    ("ball_merchant.png",   (235, 185, 45), (255, 246, 170), (122, 74, 16),  (48, 28, 8),   "gem"),
    ("ball_alchemist.png",  (155, 72, 235), (235, 195, 255), (62, 22, 108),  (28, 10, 48),  "swirl"),
    ("ball_architect.png",  (78, 165, 235), (210, 242, 255), (28, 66, 118),  (14, 28, 52),  "grid"),
    ("ball_juggernaut.png", (195, 58, 48),  (255, 175, 120), (88, 20, 18),   (36, 10, 10),  "band"),
    ("ball_phantom.png",    (165, 210, 240),(245, 252, 255), (62, 92, 125),  (26, 40, 62),  "wisp"),
    ("ball_voidwalker.png", (98, 42, 180),  (125, 235, 255), (26, 12, 58),   (12, 6, 28),   "eye"),
    ("ball_overdrive.png",  (255, 115, 28), (255, 245, 145), (140, 32, 14),  (50, 12, 8),   "bolt"),
]


def lerp(a, b, t):
    return int(max(0, min(255, round(a + (b - a) * t))))


def lerp_rgb(c1, c2, t):
    return (lerp(c1[0], c2[0], t), lerp(c1[1], c2[1], t), lerp(c1[2], c2[2], t))


def make_ball(base, hi, dark, rim, accent):
    img = Image.new("RGBA", (14, 14), (0, 0, 0, 0))
    px = img.load()
    cx, cy, r = 6.5, 6.5, 6.4
    lx, ly = 4.4, 4.2
    for y in range(14):
        for x in range(14):
            d = math.hypot(x - cx, y - cy)
            if d > r:
                continue
            if d > r - 1.15:
                px[x, y] = (*rim, 255)
                continue
            # Spherical shading toward upper-left specular
            ld = math.hypot(x - lx, y - ly) / 9.2
            if ld < 0.28:
                col = lerp_rgb(hi, base, ld / 0.28)
            else:
                col = lerp_rgb(base, dark, min(1.0, (ld - 0.28) / 0.72))

            # Distinct pixel signature per ball
            if accent == "ring" and 2.2 <= d <= 3.4:
                col = lerp_rgb(col, hi, 0.55)
            elif accent == "gem" and abs(x - 7) + abs(y - 7) <= 2:
                col = (55, 235, 145) if (x == 7 and y == 7) else (255, 245, 180)
            elif accent == "swirl" and ((x + y) % 3 == 0) and d < 4.5:
                col = (75, 245, 210)
            elif accent == "grid" and (x in (5, 8) or y in (5, 8)) and d < 4.6:
                col = (245, 200, 75)
            elif accent == "band" and abs(y - 6.5) <= 1.2 and d < 5.2:
                col = (220, 225, 235) if x in (4, 9) else (75, 80, 92)
            elif accent == "wisp" and d < 4.2 and (y >= 7) and ((x + y) % 2 == 0):
                col = lerp_rgb(col, (220, 248, 255), 0.50)
            elif accent == "eye":
                if abs(x - 6.5) <= 2.2 and abs(y - 6.5) <= 1.2:
                    col = (95, 245, 255) if abs(x - 6.5) > 0.8 else (255, 255, 255)
            elif accent == "bolt" and ((x == 7 and y in (3, 4, 5)) or (x == 6 and y in (6, 7, 8)) or (x == 7 and y in (9, 10))):
                col = (255, 252, 180)

            alpha = 215 if (accent == "wisp" and d > 4.6) else 255
            px[x, y] = (*col, alpha)

    # Crisp 2px specular glint
    px[4, 4] = (255, 255, 255, 255)
    px[5, 4] = (*lerp_rgb(hi, (255, 255, 255), 0.6), 255)
    return img


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    imgs = []
    for fname, base, hi, dark, rim, accent in NEW_BALLS:
        im = make_ball(base, hi, dark, rim, accent)
        im.save(os.path.join(RAW_DIR, fname))
        imgs.append((fname.replace("ball_", "").replace(".png", "").upper(), im))

    # Append cleanly to gfx/content.t3s without shifting indices 0..98
    lines = [l.rstrip("\r\n") for l in open(T3S_PATH, "r", encoding="ascii").readlines() if l.strip()]
    existing = set(lines[1:])
    added = 0
    for fname, *_ in NEW_BALLS:
        rel = f"../assets/raw/{fname}"
        if rel not in existing:
            lines.append(rel)
            added += 1
    with open(T3S_PATH, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(lines) + "\n")

    print(f"Generated {len(NEW_BALLS)} ball PNGs; appended {added} entries to gfx/content.t3s.")
    entries = lines[1:]
    for fname, *_ in NEW_BALLS:
        rel = f"../assets/raw/{fname}"
        print(f"  index {entries.index(rel):3d} -> {rel}")

    # 4x preview strip
    cell_w, cell_h = 84, 84
    sheet = Image.new("RGBA", (cell_w * len(imgs), cell_h), (14, 18, 28, 255))
    draw = ImageDraw.Draw(sheet)
    for i, (label, im) in enumerate(imgs):
        big = im.resize((56, 56), Image.NEAREST)
        sheet.alpha_composite(big, (i * cell_w + 14, 6))
        draw.text((i * cell_w + 8, 66), label[:10], fill=(220, 240, 255, 255))
    sheet.save(PREVIEW_PATH)
    print(f"Saved preview strip: {PREVIEW_PATH}")


if __name__ == "__main__":
    main()
