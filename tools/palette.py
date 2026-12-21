import math
from PIL import Image

PAL = {
    "BG_DEEP":       (11, 14, 22, 255),
    "BG_SLATE":      (20, 25, 38, 255),
    "BG_TILE":       (28, 35, 53, 255),
    "BG_EDGE":       (41, 50, 74, 255),
    "STEEL_DARK":    (30, 36, 51, 255),
    "STEEL_MID":     (55, 65, 92, 255),
    "STEEL_LIGHT":   (92, 106, 138, 255),
    "OUTLINE":       (7, 9, 15, 255),
    "SHADOW":        (0, 0, 0, 115),
    "BRASS_DARK":    (110, 67, 24, 255),
    "BRASS_MID":     (181, 115, 38, 255),
    "AMBER":         (230, 159, 58, 255),
    "GOLD_HI":       (255, 217, 125, 255),
    "CYAN_DARK":     (18, 77, 92, 255),
    "CYAN_MID":      (28, 142, 163, 255),
    "CYAN_BRIGHT":   (46, 204, 214, 255),
    "CYAN_HI":       (158, 240, 255, 255),
    "VIOLET_DARK":   (62, 29, 110, 255),
    "VIOLET_MID":    (106, 49, 186, 255),
    "VIOLET_BRIGHT": (142, 68, 236, 255),
    "VIOLET_HI":     (212, 165, 255, 255),
    "CRIMSON_DARK":  (105, 24, 38, 255),
    "CRIMSON":       (224, 60, 82, 255),
    "CRIMSON_HI":    (255, 138, 153, 255),
    "WHITE_HI":      (242, 246, 255, 255),
}

_BAYER2 = ((0, 2), (3, 1))


def bayer2(x, y):
    return _BAYER2[y & 1][x & 1]


def new_canvas(w, h):
    return Image.new("RGBA", (w, h), (0, 0, 0, 0))


def draw_outline(img, color=None):
    if color is None:
        color = PAL["OUTLINE"]
    w, h = img.size
    src = img.copy().load()
    dst = img.load()
    for y in range(h):
        for x in range(w):
            if src[x, y][3] == 0:
                for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                    if 0 <= nx < w and 0 <= ny < h and src[nx, ny][3] > 0:
                        dst[x, y] = color
                        break


def draw_sphere(img, cx, cy, r, ramp):
    w, h = img.size
    px = img.load()
    lx, ly, lz = -0.45, -0.55, 0.70
    n = len(ramp)
    for y in range(h):
        for x in range(w):
            dx = x - cx
            dy = y - cy
            d2 = dx * dx + dy * dy
            if d2 <= r * r:
                nz = math.sqrt(max(0.0, r * r - d2)) / r
                nx = dx / r
                ny = dy / r
                shade = (nx * lx + ny * ly + nz * lz + 0.35) / 1.35
                shade = max(0.0, min(0.999, shade))
                scaled = shade * (n - 1)
                idx = int(scaled)
                frac = scaled - idx
                if idx < n - 1 and frac > (bayer2(x, y) + 0.5) / 4.0:
                    idx += 1
                px[x, y] = ramp[idx]


def recolor(img, mapping):
    out = img.copy()
    px = out.load()
    w, h = out.size
    for y in range(h):
        for x in range(w):
            c = px[x, y]
            if c in mapping:
                px[x, y] = mapping[c]
    return out
