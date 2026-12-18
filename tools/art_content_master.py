import os
import sys
from PIL import Image, ImageDraw

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

from palette import PAL
import art_content_bosses
import art_content_balls_frames
import art_content_pieces
import art_content_icons

ROOT_DIR = os.path.dirname(TOOLS_DIR)
RAW_DIR = os.path.join(ROOT_DIR, "assets", "raw")
ASSETS_DIR = os.path.join(ROOT_DIR, "assets")
GFX_DIR = os.path.join(ROOT_DIR, "gfx")


def _load_raw(name):
    p = os.path.join(RAW_DIR, f"{name}.png")
    return Image.open(p).convert("RGBA") if os.path.exists(p) else None


def _compose_card(frame_img, icon_img):
    out = frame_img.copy()
    w, h = out.size
    art_y0 = 6
    art_y1 = int(h * 0.54)
    avail = min(w - 14, art_y1 - art_y0 - 2)
    scale = 2 if avail >= 40 else 1
    scaled = icon_img.resize((icon_img.width * scale, icon_img.height * scale), Image.NEAREST)
    ox = (w - scaled.width) // 2
    oy = art_y0 + (art_y1 - art_y0 - scaled.height) // 2
    out.alpha_composite(scaled, (max(0, ox), max(0, oy)))
    return out


def generate_content_atlas(make_previews=False):
    os.makedirs(RAW_DIR, exist_ok=True)
    os.makedirs(GFX_DIR, exist_ok=True)

    import art_content_polish
    art_content_polish.apply()
    manifest = []
    bosses = art_content_bosses.generate(manifest)
    balls, frames = art_content_balls_frames.generate(manifest)
    pieces = art_content_pieces.generate(manifest)
    icons = art_content_icons.generate(manifest)

    # Write append-friendly secondary atlas gfx/content.t3s (auto-compiled by Makefile)
    seen = set()
    t3s_path = os.path.join(GFX_DIR, "content.t3s")
    with open(t3s_path, "w", encoding="ascii", newline="\n") as f:
        f.write("--atlas -f rgba8888 -z auto\n")
        for _, fn, _, _ in manifest:
            if fn not in seen:
                seen.add(fn)
                f.write(f"../assets/raw/{fn}\n")

    total_px = sum(w * h for _, _, w, h in manifest)
    pct = (total_px / (1024.0 * 1024.0)) * 100.0
    print(f"content.t3s written with {len(seen)} sprites ({total_px:,} px = {pct:.1f}% of 1024x1024).")

    if make_previews:
        b4_path = os.path.join(ASSETS_DIR, "preview_batch4_icons.png")
        art_content_icons.save_contact_sheet(icons, b4_path)
        master_path = os.path.join(ASSETS_DIR, "preview_ALL_consistent.png")
        build_consistency_board(bosses, balls, frames, pieces, icons, master_path)
        print(f"Saved Batch 4 preview:      {b4_path}")
        print(f"Saved Master Consistency:   {master_path}")


def build_consistency_board(bosses, balls, frames, pieces, icons, out_path):
    W = 1660
    sections = []

    # 1. LIVE COMPOSITED CARD COMPARISON (Existing full cards vs 6 new composited frames)
    card_row = []
    for ref_name, tag in (("card_volt", "EXIST: VOLT"), ("card_split", "EXIST: SPLIT"), ("card_cursed_pact", "EXIST: PACT")):
        im = _load_raw(ref_name)
        if im:
            card_row.append((tag, im, PAL["CYAN_MID"]))
    sample_icons = (icons[0][1], icons[8][1], icons[16][1], icons[24][1], icons[32][1], icons[44][1])
    for idx, (flabel, fimg) in enumerate(frames):
        comp = _compose_card(fimg, sample_icons[idx % len(sample_icons)])
        card_row.append((f"COMP {flabel}", comp, PAL["GOLD_HI"]))
    sections.append(("1. LIVE COMPOSITED CARDS VS EXISTING (2X ZOOM)", card_row, 2, 9))

    # 2. ALL BOSSES SIDE-BY-SIDE (Existing refs + 11 new)
    boss_row = []
    for ref_name, tag in (("boss_clockwork", "REF: MECH"), ("boss_tin_warden", "REF: WARDEN"), ("boss_cosmic_core", "REF: COSMIC")):
        im = _load_raw(ref_name)
        if im:
            boss_row.append((tag, im, PAL["CYAN_MID"]))
    for lbl, im in bosses:
        boss_row.append((lbl, im, PAL["STEEL_MID"]))
    sections.append(("2. BOSSES: EXISTING REFERENCES VS 11 NEW (2X ZOOM - 48X48)", boss_row, 2, 7))

    # 3. ALL STARTER BALLS SIDE-BY-SIDE (Existing refs + 10 new)
    ball_row = []
    for ref_name, tag in (("ball_silver", "REF: STEEL"), ("ball_volt", "REF: VOLT"), ("ball_iron", "REF: IRON"),
                          ("ball_gold", "REF: GOLD"), ("ball_cosmic", "REF: COSMIC")):
        im = _load_raw(ref_name)
        if im:
            ball_row.append((tag, im, PAL["CYAN_MID"]))
    for lbl, im in balls:
        bcol = PAL["CRIMSON"] if "[HARD]" in lbl else PAL["STEEL_MID"]
        ball_row.append((lbl.replace(" [HARD]", " [H]"), im, bcol))
    sections.append(("3. STARTER BALLS: EXISTING VS 10 NEW (4X ZOOM - 14X14)", ball_row, 4, 15))

    # 4. ALL 30 MOUNTABLE PIECES SIDE-BY-SIDE
    piece_row = []
    for ref_name, tag in art_content_pieces.EXISTING_PIECES:
        im = _load_raw(ref_name)
        if im:
            piece_row.append((tag.replace(" [EXIST]", "").replace(" [UPG]", "*"), im, PAL["CYAN_MID"]))
    for lbl, im in pieces:
        bcol = PAL["GOLD_HI"] if "[HARD]" in lbl else (PAL["CRIMSON"] if "[CRS]" in lbl else PAL["STEEL_MID"])
        piece_row.append((lbl.replace(" [CRS]", "").replace(" [HARD]", " [H]"), im, bcol))
    sections.append(("4. ALL 30 MOUNTABLE TABLE PIECES (3X ZOOM - 22X22)", piece_row, 3, 15))

    # 5. EXISTING ITEM REFS + ALL 48 NEW 20X20 ICONS
    ico_row = []
    for ref_name, tag in (("item_phoenix_core", "REF: PHOENIX"), ("item_chronometer", "REF: CHRONO"),
                          ("item_lead_core", "REF: LEAD"), ("item_blood_chalice", "REF: CHALICE")):
        im = _load_raw(ref_name)
        if im:
            ico_row.append((tag, im, PAL["CYAN_MID"]))
    for lbl, im in icons:
        ico_row.append((lbl, im, PAL["STEEL_MID"]))
    sections.append(("5. RELIC & CARD ICONS: EXISTING REFS VS 48 NEW (3X ZOOM - 20X20)", ico_row, 3, 13))

    # Measure total height
    pad_x, pad_y = 14, 12
    total_h = pad_y
    layout = []
    for title, items, scale, cols in sections:
        if not items:
            continue
        mw = max(im.width for _, im, _ in items) * scale
        mh = max(im.height for _, im, _ in items) * scale
        cw = max(mw + 16, (W - 2 * pad_x) // cols)
        cw = (W - 2 * pad_x) // cols
        ch = mh + 30
        rows = (len(items) + cols - 1) // cols
        sec_h = 22 + rows * ch + 14
        layout.append((title, items, scale, cols, cw, ch, total_h))
        total_h += sec_h

    sheet = Image.new("RGBA", (W, total_h + pad_y), PAL["BG_DEEP"])
    d = ImageDraw.Draw(sheet)

    for title, items, scale, cols, cw, ch, y_start in layout:
        d.rectangle((pad_x, y_start, W - pad_x, y_start + 18), fill=PAL["BG_TILE"], outline=PAL["BRASS_MID"])
        d.text((pad_x + 8, y_start + 3), title, fill=PAL["GOLD_HI"])
        gy = y_start + 22
        for idx, (lbl, im, bcol) in enumerate(items):
            c, r = idx % cols, idx // cols
            x0 = pad_x + c * cw
            y0 = gy + r * ch
            d.rectangle((x0 + 2, y0 + 2, x0 + cw - 3, y0 + ch - 3), fill=PAL["BG_SLATE"], outline=bcol)
            z = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
            sheet.alpha_composite(z, (x0 + (cw - z.width) // 2, y0 + 6))
            short_lbl = lbl[:14]
            d.text((x0 + 6, y0 + ch - 17), short_lbl, fill=PAL["WHITE_HI"] if bcol != PAL["CYAN_MID"] else PAL["CYAN_HI"])

    sheet.save(out_path)


if __name__ == "__main__":
    generate_content_atlas(make_previews=True)

