import math
import os
import re
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_FILES = [
    os.path.join(ROOT, "src", "data", "tables_biomes.cpp"),
    os.path.join(ROOT, "src", "data", "tables_biomes2.cpp"),
]
OUT_IMG = os.path.join(ROOT, "assets", "lint_tables.png")

PAIR_RE = re.compile(r"\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}")


def parse_tables():
    tables = []
    full = "\n".join(open(p, "r", encoding="ascii").read() for p in SRC_FILES)
    fn_re = re.compile(r"TableDef\s+(build\w+Table)\(\)\s*\{(.*?)\n\}", re.S)
    for m in fn_re.finditer(full):
        name, body = m.group(1), m.group(2)
        t = {"name": name.replace("build", "").replace("Table", ""), "walls": [], "gates": [],
             "bumpers": [], "gears": [], "sockets": [], "upper": None, "issues": []}
        # Shared pockets
        if "addTopLeftPocket" in body:
            t["walls"].append([(30, 126), (30, 56), (58, 66), (58, 90)])
            t["gates"].append(((30, 102), (58, 90)))
        if "addTopRightPocket" in body:
            t["walls"].append([(208, 126), (208, 56), (180, 66), (180, 90)])
            t["gates"].append(((180, 90), (208, 102)))
        for sm in re.finditer(r"addSidePocket\([^,]+,\s*(true|false)\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            is_r = (sm.group(1) == "true")
            cy = float(sm.group(2))
            wx, ix = (232.0, 198.0) if is_r else (6.0, 40.0)
            t["walls"].append([(wx, cy - 25), (ix, cy - 12), (ix, cy + 8)])
            t["gates"].append(((ix, cy + 8), (wx, cy + 20)) if is_r else ((wx, cy + 20), (ix, cy + 8)))
        for um in re.finditer(r"addUpperFlipperWithGuide\([^,]+,\s*(true|false)\s*,\s*(-?\d+(?:\.\d+)?)f?(?:,\s*(-?\d+(?:\.\d+)?)f?)?", body):
            is_r = (um.group(1) == "true")
            py = float(um.group(2))
            ln = float(um.group(3)) if um.group(3) else 30.0
            wx, px, bx = (232.0, 221.0, 224.0) if is_r else (6.0, 17.0, 14.0)
            t["walls"].append([(wx, py - 11.2), (px, py - 6.2)])
            t["walls"].append([(wx, py + 13.0), (bx, py + 6.5)])
            t["upper"] = (px, py, ln, is_r)
        # Custom wall blocks
        for block in re.split(r"\+\+t\.wallCount;", body)[:-1]:
            pts = [(float(x), float(y)) for x, y in re.findall(r"pts\[\d+\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", block)]
            if len(pts) >= 2:
                t["walls"].append(pts)
        for bm in re.finditer(r"bumpers\[\d+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["bumpers"].append((float(bm.group(1)), float(bm.group(2)), float(bm.group(3))))
        for gm in re.finditer(r"gears\[\d+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["gears"].append((float(gm.group(1)), float(gm.group(2)), float(gm.group(3))))
        for sk in re.finditer(r"sockets\[\d+\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body):
            t["sockets"].append((float(sk.group(1)), float(sk.group(2))))
        tables.append(t)
    return tables


def lint(tables):
    total_issues = 0
    for t in tables:
        for poly in t["walls"]:
            for (x1, y1), (x2, y2) in zip(poly, poly[1:]):
                dx, dy = abs(x2 - x1), abs(y2 - y1)
                if dx >= 14.0:
                    ang = math.degrees(math.atan2(dy, dx))
                    if ang < 15.0:
                        t["issues"].append(f"FLAT WALL ({x1:.0f},{y1:.0f})-({x2:.0f},{y2:.0f}) {ang:.1f}deg")
        for (x1, y1), (x2, y2) in t["gates"]:
            dx, dy = abs(x2 - x1), abs(y2 - y1)
            ang = math.degrees(math.atan2(dy, max(0.1, dx)))
            if dx >= 14.0 and ang < 15.0:
                t["issues"].append(f"FLAT GATE ({x1:.0f},{y1:.0f})-({x2:.0f},{y2:.0f}) {ang:.1f}deg")
        circles = [("BMP", x, y, r) for x, y, r in t["bumpers"]] + [("GEAR", x, y, r) for x, y, r in t["gears"]]
        for i in range(len(circles)):
            for j in range(i + 1, len(circles)):
                n1, x1, y1, r1 = circles[i]
                n2, x2, y2, r2 = circles[j]
                gap = math.hypot(x2 - x1, y2 - y1) - r1 - r2
                if gap < 16.0:
                    t["issues"].append(f"TIGHT GAP {n1}-{n2}: {gap:.1f}px (<16px)")
        if t["upper"]:
            px, py, ln, is_r = t["upper"]
            wall_gap = (232.0 - px) if is_r else (px - 6.0)
            if wall_gap >= 13.5:
                t["issues"].append(f"UPPER FLIPPER BACK GAP {wall_gap:.1f}px (>=13.5px)")
        total_issues += len(t["issues"])
        status = "OK" if not t["issues"] else f"{len(t['issues'])} ISSUE(S)"
        print(f"[{status:10}] {t['name']:18} | bumps={len(t['bumpers'])} gears={len(t['gears'])} upper={'Y' if t['upper'] else 'N'}")
        for iss in t["issues"]:
            print(f"    -> {iss}")
    return total_issues


def render_board_sheet(tables):
    bw, bh = 260, 380
    cols, rows = 5, 2
    sheet = Image.new("RGB", (cols * bw, rows * (bh + 24)), (12, 15, 24))
    d = ImageDraw.Draw(sheet)
    for idx, t in enumerate(tables):
        ox, oy = (idx % cols) * bw, (idx // cols) * (bh + 24)
        d.rectangle((ox + 2, oy + 2, ox + bw - 3, oy + bh + 21), outline=(60, 75, 100))
        d.text((ox + 8, oy + 6), f"{t['name']} ({'OK' if not t['issues'] else 'WARN'})",
               fill=(100, 240, 255) if not t["issues"] else (255, 90, 90))
        ty = oy + 22
        # Playfield outer walls + lower flippers + kickback lane
        d.rectangle((ox + 6, ty + 20, ox + 232, ty + 350), outline=(45, 55, 75))
        d.line((ox + 29, ty + 258, ox + 29, ty + 307, ox + 69, ty + 329), fill=(120, 140, 170), width=2)
        d.line((ox + 232, ty + 250, ox + 220, ty + 270, ox + 220, ty + 301, ox + 169, ty + 329), fill=(120, 140, 170), width=2)
        d.rectangle((ox + 11, ty + 288, ox + 24, ty + 316), outline=(80, 220, 255))
        # Main flippers
        d.line((ox + 70, ty + 336, ox + 70 + 42.5 * math.cos(0.44), ty + 336 + 42.5 * math.sin(0.44)), fill=(80, 240, 255), width=4)
        d.line((ox + 168, ty + 336, ox + 168 - 42.5 * math.cos(0.44), ty + 336 + 42.5 * math.sin(0.44)), fill=(255, 190, 70), width=4)
        for poly in t["walls"]:
            for (x1, y1), (x2, y2) in zip(poly, poly[1:]):
                d.line((ox + x1, ty + y1, ox + x2, ty + y2), fill=(210, 220, 240), width=2)
        for (x1, y1), (x2, y2) in t["gates"]:
            d.line((ox + x1, ty + y1, ox + x2, ty + y2), fill=(255, 80, 120), width=2)
        for x, y, r in t["bumpers"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), outline=(80, 230, 255), width=2)
        for x, y, r in t["gears"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), outline=(255, 170, 50), width=2)
        for x, y in t["sockets"]:
            d.ellipse((ox + x - 5, ty + y - 5, ox + x + 5, ty + y + 5), outline=(170, 110, 255))
        if t["upper"]:
            px, py, ln, is_r = t["upper"]
            dir_x = -1.0 if is_r else 1.0
            a0, a1 = (-0.42, 0.56) if is_r else (0.42, -0.56)
            d.line((ox + px, ty + py, ox + px + dir_x * ln * math.cos(a0), ty + py + dir_x * ln * math.sin(a0)), fill=(100, 255, 160), width=4)
            d.line((ox + px, ty + py, ox + px + dir_x * ln * math.cos(a1), ty + py + dir_x * ln * math.sin(a1)), fill=(60, 160, 110), width=2)
    sheet.save(OUT_IMG)
    print(f"Saved visual board audit: {OUT_IMG}")


if __name__ == "__main__":
    tables = parse_tables()
    issues = lint(tables)
    render_board_sheet(tables)
    print(f"Total geometry warnings: {issues}")
