import math
import os
import sys
import wave
import struct
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from palette import PAL

RAW_DIR = os.path.join(ROOT, "assets", "raw")
META_DIR = os.path.join(ROOT, "meta")

PIXEL_FONT_3X5 = {
    "V": ("#.#", "#.#", "#.#", "#.#", ".#."),
    "3": ("###", "..#", "###", "..#", "###"),
    ".": ("...", "...", "...", "...", ".#."),
    "0": ("###", "#.#", "#.#", "#.#", "###"),
}


def stamp_badge(img, text, bx, by, scale=2):
    tw = len(text) * 4 * scale - scale
    th = 5 * scale
    pad_x, pad_y = 4, 3
    d = ImageDraw.Draw(img)
    d.rectangle((bx - pad_x, by - pad_y, bx + tw + pad_x - 1, by + th + pad_y - 1),
                fill=PAL["BG_DEEP"], outline=PAL["BRASS_MID"], width=1)
    d.line((bx - pad_x + 1, by - pad_y + 1, bx + tw + pad_x - 2, by - pad_y + 1), fill=PAL["GOLD_HI"])
    cx = bx
    for ch in text:
        rows = PIXEL_FONT_3X5.get(ch)
        if rows:
            for ry, row in enumerate(rows):
                for rx, px_ch in enumerate(row):
                    if px_ch == "#":
                        x0 = cx + rx * scale
                        y0 = by + ry * scale
                        d.rectangle((x0 + 1, y0 + 1, x0 + scale, y0 + scale), fill=PAL["OUTLINE"])
                        d.rectangle((x0, y0, x0 + scale - 1, y0 + scale - 1), fill=PAL["GOLD_HI"])
        cx += 4 * scale


def build_icon():
    size = 48
    img = Image.new("RGBA", (size, size), (12, 16, 28, 255))
    d = ImageDraw.Draw(img)

    d.rectangle((2, 2, 45, 45), outline=(245, 198, 72, 255), width=2)
    d.rectangle((5, 5, 42, 42), outline=(64, 210, 255, 255), width=1)

    ball_path = os.path.join(RAW_DIR, "ball_volt.png")
    if not os.path.exists(ball_path):
        ball_path = os.path.join(RAW_DIR, "ball_silver.png")
    if os.path.exists(ball_path):
        with Image.open(ball_path).convert("RGBA") as b:
            b_big = b.resize((24, 24), Image.Resampling.NEAREST)
            img.alpha_composite(b_big, (12, 8))
    else:
        d.ellipse((12, 8, 36, 32), fill=(110, 235, 255, 255), outline=(255, 255, 255, 255))

    d.line((10, 38, 22, 34), fill=(90, 240, 255, 255), width=3)
    d.line((38, 38, 26, 34), fill=(255, 195, 70, 255), width=3)

    out_path = os.path.join(META_DIR, "icon.png")
    img.save(out_path)
    print(f"Wrote {out_path} ({size}x{size})")


def build_banner():
    w, h = 256, 128
    img = Image.new("RGBA", (w, h), (10, 13, 22, 255))
    d = ImageDraw.Draw(img)

    for x in range(0, w, 16):
        d.line((x, 0, x, h - 1), fill=(22, 28, 44, 255), width=1)
    for y in range(0, h, 16):
        d.line((0, y, w - 1, y), fill=(22, 28, 44, 255), width=1)
    d.rectangle((4, 4, w - 5, h - 5), outline=(245, 198, 72, 255), width=2)

    logo_path = os.path.join(RAW_DIR, "logo_pinrogue.png")
    if os.path.exists(logo_path):
        with Image.open(logo_path).convert("RGBA") as logo:
            scale = min((w - 32) / max(1, logo.width), (h - 32) / max(1, logo.height))
            nw = max(1, int(logo.width * scale))
            nh = max(1, int(logo.height * scale))
            resized = logo.resize((nw, nh), Image.Resampling.NEAREST)
            img.alpha_composite(resized, ((w - nw) // 2, (h - nh) // 2 - 4))
    else:
        d.text((w // 2 - 36, h // 2 - 8), "PINROGUE", fill=(255, 220, 90, 255))

    stamp_badge(img, "V3.0", w - 42, h - 22, scale=2)

    out_path = os.path.join(META_DIR, "banner.png")
    img.save(out_path)
    print(f"Wrote {out_path} ({w}x{h})")


def build_chime():
    sample_rate = 22050
    duration = 0.45
    n_samples = int(sample_rate * duration)
    freqs = (523.25, 659.25, 783.99, 1046.50)

    out_path = os.path.join(META_DIR, "banner.wav")
    with wave.open(out_path, "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        frames = bytearray()
        for i in range(n_samples):
            t = i / sample_rate
            idx = min(len(freqs) - 1, int(t / (duration / len(freqs))))
            local_t = t - idx * (duration / len(freqs))
            env = math.exp(-local_t * 14.0) * min(1.0, (duration - t) * 12.0)
            val = math.sin(2.0 * math.pi * freqs[idx] * t) * env * 0.35
            sample = max(-32767, min(32767, int(val * 32767)))
            frames.extend(struct.pack("<h", sample))
        wf.writeframes(frames)
    print(f"Wrote {out_path} ({duration:.2f}s)")


def main():
    os.makedirs(META_DIR, exist_ok=True)
    build_icon()
    build_banner()
    build_chime()


if __name__ == "__main__":
    main()
