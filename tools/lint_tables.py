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


def point_to_segment_dist(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    len_sq = dx * dx + dy * dy
    if len_sq < 1e-6:
        return math.hypot(px - ax, py - ay)
    u = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / len_sq))
    return math.hypot(px - (ax + dx * u), py - (ay + dy * u))


def parse_tables():
    tables = []
    full = "\n".join(open(p, "r", encoding="ascii").read() for p in SRC_FILES)
    fn_re = re.compile(r"TableDef\s+(build\w+Table)\(\)\s*\{(.*?)\n\}", re.S)
    for m in fn_re.finditer(full):
        name, body = m.group(1), m.group(2)
        bh_m = re.search(r"makeBaseCabinetCore\([^,]+,\s*\"[^\"]+\"\s*,\s*(\d+)\s*\)", body)
        board_h = int(bh_m.group(1)) if bh_m else 380
        dy = board_h - 380
        t = {
            "name": name.replace("build", "").replace("Table", ""),
            "board_h": board_h,
            "walls": [],
            "gates": [],
            "bumpers": [],
            "gears": [],
            "moving": [],
            "sockets": [],
            "posts": [],
            "uppers": [],
            "slingshots": [
                [(52.0, 258.0 + dy), (52.0, 291.0 + dy), (73.0, 297.0 + dy)],
                [(186.0, 258.0 + dy), (186.0, 291.0 + dy), (165.0, 297.0 + dy)],
            ],
            "rollover_reward": "DefensePostKick",
            "issues": [],
        }
        rr_m = re.search(r"rolloverReward\s*=\s*RolloverRewardKind::(\w+)", body)
        if rr_m:
            t["rollover_reward"] = rr_m.group(1)

        # Custom slingshots
        for sm in re.finditer(
            r"slingshots\[(\d)\]\s*=\s*\{\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*\}",
            body,
        ):
            idx = int(sm.group(1))
            t["slingshots"][idx] = [
                (float(sm.group(2)), float(sm.group(3))),
                (float(sm.group(4)), float(sm.group(5))),
                (float(sm.group(6)), float(sm.group(7))),
            ]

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

        # Manual hole gates (e.g. ObsidianVault top-center Vault)
        for hm in re.finditer(
            r"holes\[t\.holeCount\+\+\]\s*=\s*\{\s*\{[^}]+\}\s*,\s*[^,]+,\s*[^,]+,\s*[^,]+,\s*[^,]+,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}",
            body,
        ):
            t["gates"].append(((float(hm.group(1)), float(hm.group(2))), (float(hm.group(3)), float(hm.group(4)))))

        # Up to 2 upper flippers
        for um in re.finditer(
            r"addUpperFlipperWithGuide\([^,]+,\s*(true|false)\s*,\s*(-?\d+(?:\.\d+)?)f?(?:,\s*(-?\d+(?:\.\d+)?)f?)?",
            body,
        ):
            is_r = (um.group(1) == "true")
            py = float(um.group(2))
            ln = float(um.group(3)) if um.group(3) else 30.0
            wx, px, bx = (232.0, 221.0, 224.0) if is_r else (6.0, 17.0, 14.0)
            t["walls"].append([(wx, py - 11.2), (px, py - 6.2)])
            t["walls"].append([(wx, py + 13.0), (bx, py + 6.5)])
            t["uppers"].append((px, py, ln, is_r))

        # Custom wall blocks (only walls[t.wallCount], ignoring walls[5] overrides)
        for block in re.split(r"\+\+t\.wallCount;", body)[:-1]:
            pts = [(float(x), float(y)) for x, y in re.findall(r"walls\[t\.wallCount\]\.pts\[\d+\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", block)]
            if len(pts) >= 2:
                t["walls"].append(pts)

        for pm in re.finditer(r"posts\[t\.postCount\+\+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["posts"].append((float(pm.group(1)), float(pm.group(2)), float(pm.group(3))))

        for bm in re.finditer(r"bumpers\[\d+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["bumpers"].append((float(bm.group(1)), float(bm.group(2)), float(bm.group(3))))
        for gm in re.finditer(r"gears\[\d+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["gears"].append((float(gm.group(1)), float(gm.group(2)), float(gm.group(3))))
        for mm in re.finditer(
            r"movingObstacles\[\d+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?",
            body,
        ):
            t["moving"].append((float(mm.group(1)), float(mm.group(2)), float(mm.group(3)), float(mm.group(4)), float(mm.group(5))))
        for sk in re.finditer(r"sockets\[\d+\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body):
            t["sockets"].append((float(sk.group(1)), float(sk.group(2))))
        tables.append(t)
    return tables


def lint(tables):
    total_issues = 0
    for t in tables:
        dy = t["board_h"] - 380
        lower_inlane_top_r = 250.0 + dy
        lower_inlane_top_l = 258.0 + dy
        for poly in t["walls"]:
            for (x1, y1), (x2, y2) in zip(poly, poly[1:]):
                dx, ady = abs(x2 - x1), abs(y2 - y1)
                if dx >= 14.0:
                    ang = math.degrees(math.atan2(ady, dx))
                    if ang < 15.0:
                        t["issues"].append(f"FLAT WALL ({x1:.0f},{y1:.0f})-({x2:.0f},{y2:.0f}) {ang:.1f}deg")
        for (x1, y1), (x2, y2) in t["gates"]:
            dx, ady = abs(x2 - x1), abs(y2 - y1)
            ang = math.degrees(math.atan2(ady, max(0.1, dx)))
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

        for sx, sy, ex, ey, mr in t["moving"]:
            for name, cx, cy, cr in circles:
                gap = point_to_segment_dist(cx, cy, sx, sy, ex, ey) - cr - mr
                if gap < 16.0:
                    t["issues"].append(f"TIGHT MOVING-{name}: {gap:.1f}px (<16px)")

        for px, py, ln, is_r in t["uppers"]:
            wall_gap = (232.0 - px) if is_r else (px - 6.0)
            if wall_gap >= 13.5:
                t["issues"].append(f"UPPER FLIPPER BACK GAP {wall_gap:.1f}px (>=13.5px)")
            inlane_limit = (lower_inlane_top_r if is_r else lower_inlane_top_l)
            if py + 13.0 > inlane_limit + 4.0 and t["name"] != "EmberFurnace":
                t["issues"].append(f"UPPER FLIPPER NEAR LOWER INLANE y={py:.0f} limit={inlane_limit:.0f}")

        total_issues += len(t["issues"])
        status = "OK" if not t["issues"] else f"{len(t['issues'])} ISSUE(S)"
        print(
            f"[{status:10}] {t['name']:18} h={t['board_h']:3} | "
            f"bumps={len(t['bumpers'])} gears={len(t['gears'])} mov={len(t['moving'])} "
            f"upper={len(t['uppers'])} rr={t['rollover_reward']}"
        )
        for iss in t["issues"]:
            print(f"    -> {iss}")
    return total_issues


def render_board_sheet(tables):
    bw = 260
    max_bh = max(t["board_h"] for t in tables) if tables else 444
    cols, rows = 5, 2
    sheet = Image.new("RGB", (cols * bw, rows * (max_bh + 28)), (12, 15, 24))
    d = ImageDraw.Draw(sheet)
    for idx, t in enumerate(tables):
        bh = t["board_h"]
        dy = bh - 380
        ox, oy = (idx % cols) * bw, (idx // cols) * (max_bh + 28)
        d.rectangle((ox + 2, oy + 2, ox + bw - 3, oy + bh + 24), outline=(60, 75, 100))
        d.text(
            (ox + 8, oy + 6),
            f"{t['name']} {bh}px ({'OK' if not t['issues'] else 'WARN'})",
            fill=(100, 240, 255) if not t["issues"] else (255, 90, 90),
        )
        ty = oy + 22
        # Playfield outer walls + shooter lane
        d.rectangle((ox + 6, ty + 20, ox + 232, ty + 350 + dy), outline=(45, 55, 75))
        d.line((ox + 29, ty + 258 + dy, ox + 29, ty + 307 + dy, ox + 69, ty + 329 + dy), fill=(120, 140, 170), width=2)
        inlane_r_top = 222 if t["name"] == "EmberFurnace" else 250 + dy
        inlane_r_mid = 240 if t["name"] == "EmberFurnace" else 270 + dy
        d.line((ox + 232, ty + inlane_r_top, ox + 220, ty + inlane_r_mid, ox + 220, ty + 301 + dy, ox + 169, ty + 329 + dy), fill=(120, 140, 170), width=2)
        d.rectangle((ox + 11, ty + 288 + dy, ox + 24, ty + 316 + dy), outline=(80, 220, 255))
        # Slingshots
        for tri in t["slingshots"]:
            pts = [(ox + x, ty + y) for x, y in tri]
            d.polygon(pts, outline=(180, 140, 80))
        # Main flippers
        d.line((ox + 70, ty + 336 + dy, ox + 70 + 42.5 * math.cos(0.44), ty + 336 + dy + 42.5 * math.sin(0.44)), fill=(80, 240, 255), width=4)
        d.line((ox + 168, ty + 336 + dy, ox + 168 - 42.5 * math.cos(0.44), ty + 336 + dy + 42.5 * math.sin(0.44)), fill=(255, 190, 70), width=4)
        for poly in t["walls"]:
            for (x1, y1), (x2, y2) in zip(poly, poly[1:]):
                d.line((ox + x1, ty + y1, ox + x2, ty + y2), fill=(210, 220, 240), width=2)
        for (x1, y1), (x2, y2) in t["gates"]:
            d.line((ox + x1, ty + y1, ox + x2, ty + y2), fill=(255, 80, 120), width=2)
        for x, y, r in t["bumpers"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), outline=(80, 230, 255), width=2)
        for x, y, r in t["gears"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), outline=(255, 170, 50), width=2)
        for sx, sy, ex, ey, mr in t["moving"]:
            d.line((ox + sx, ty + sy, ox + ex, ty + ey), fill=(255, 90, 110), width=3)
            d.ellipse((ox + sx - mr, ty + sy - mr, ox + sx + mr, ty + sy + mr), outline=(255, 130, 140), width=1)
            d.ellipse((ox + ex - mr, ty + ey - mr, ox + ex + mr, ty + ey + mr), outline=(255, 130, 140), width=1)
        for x, y, r in t["posts"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), fill=(255, 210, 100), outline=(255, 240, 180))
        for x, y in t["sockets"]:
            d.ellipse((ox + x - 5, ty + y - 5, ox + x + 5, ty + y + 5), outline=(170, 110, 255))
        for px, py, ln, is_r in t["uppers"]:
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
