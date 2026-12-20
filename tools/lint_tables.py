import math
import os
import re
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_FILES = [
    os.path.join(ROOT, "src", "data", "tables_biomes.cpp"),
    os.path.join(ROOT, "src", "data", "tables_biomes2.cpp"),
]
WORLD_CPP = os.path.join(ROOT, "src", "core", "pinball_world.cpp")
OUT_IMG = os.path.join(ROOT, "assets", "lint_tables.png")


def detect_max_ball_diam():
    radii = []
    if os.path.exists(WORLD_CPP):
        src = open(WORLD_CPP, "r", encoding="ascii", errors="ignore").read()
        m = re.search(r"float\s+ballRadiusForType\s*\([^)]*\)\s*\{(.*?)\n\}", src, re.S)
        if m:
            for r in re.findall(r"return\s+(\d+(?:\.\d+)?)f?", m.group(1)):
                radii.append(float(r))
    if not radii:
        radii = [6.0]
    min_d, max_d = min(radii) * 2.0, max(radii) * 2.0
    print(f"Ball diameters from pinball_world.cpp: min={min_d:.1f}px max={max_d:.1f}px (radii={sorted(set(radii))})")
    return max_d


def point_to_segment_dist(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    len_sq = dx * dx + dy * dy
    if len_sq < 1e-6:
        return math.hypot(px - ax, py - ay)
    u = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / len_sq))
    return math.hypot(px - (ax + dx * u), py - (ay + dy * u))


def _ccw(ax, ay, bx, by, cx, cy):
    return (cy - ay) * (bx - ax) > (by - ay) * (cx - ax)


def segments_intersect(a, b, c, d):
    return (_ccw(a[0], a[1], c[0], c[1], d[0], d[1]) != _ccw(b[0], b[1], c[0], c[1], d[0], d[1]) and
            _ccw(a[0], a[1], b[0], b[1], c[0], c[1]) != _ccw(a[0], a[1], b[0], b[1], d[0], d[1]))


def segment_to_segment_dist(a, b, c, d):
    if segments_intersect(a, b, c, d):
        return 0.0
    return min(
        point_to_segment_dist(a[0], a[1], c[0], c[1], d[0], d[1]),
        point_to_segment_dist(b[0], b[1], c[0], c[1], d[0], d[1]),
        point_to_segment_dist(c[0], c[1], a[0], a[1], b[0], b[1]),
        point_to_segment_dist(d[0], d[1], a[0], a[1], b[0], b[1]),
    )


def eval_dome(segments=20):
    p0, p1, p2, p3 = (6.0, 56.0), (6.0, -12.0), (254.0, -12.0), (254.0, 56.0)
    pts = []
    for i in range(segments + 1):
        t = i / float(segments)
        u = 1.0 - t
        x = u**3 * p0[0] + 3 * u**2 * t * p1[0] + 3 * u * t**2 * p2[0] + t**3 * p3[0]
        y = u**3 * p0[1] + 3 * u**2 * t * p1[1] + 3 * u * t**2 * p2[1] + t**3 * p3[1]
        pts.append((x, y))
    return pts


def crypt_right_ramp(board_h):
    dy = board_h - 380.0
    return [
        (220, 124), (220, 84), (214, 48), (184, 38), (154, 54), (146, 98),
        (120, 148 + dy * 0.25), (78, 188 + dy * 0.50), (42, 228 + dy * 0.80), (37.5, 276 + dy),
    ]


def left_orbit_ramp(ex, ey, board_h):
    dy = board_h - 380.0
    return [
        (ex, ey - 2), (20, 118), (24, 72), (54, 42), (104, 50), (134, 102),
        (166, 154 + dy * 0.25), (196, 198 + dy * 0.55), (204, 232 + dy * 0.85), (204, 276 + dy),
    ]


def parse_tables():
    tables = []
    full = "\n".join(open(p, "r", encoding="ascii").read() for p in SRC_FILES)
    fn_re = re.compile(r"TableDef\s+(build\w+Table)\(\)\s*\{(.*?)\n\}", re.S)
    for m in fn_re.finditer(full):
        name, body = m.group(1), m.group(2)
        bh_m = re.search(r"makeBaseCabinetCore\([^,]+,\s*\"[^\"]+\"\s*,\s*(\d+)\s*\)", body)
        board_h = int(bh_m.group(1)) if bh_m else 380
        dy = board_h - 380.0

        inlane_l = [(25.5, 258.0 + dy), (25.5, 304.2 + dy), (69.0, 329.2 + dy)]
        inlane_r = [(232.0, 250.0 + dy), (220.0, 270.0 + dy), (220.0, 301.5 + dy), (169.0, 329.2 + dy)]
        for ov in re.finditer(r"walls\[5\]\.pts\[(\d)\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body):
            inlane_r[int(ov.group(1))] = (float(ov.group(2)), float(ov.group(3)))

        base_posts = [(25.5, 258.0 + dy, 1.5), (inlane_r[1][0], inlane_r[1][1], 3.0)]
        for ov in re.finditer(r"posts\[1\]\.posPx\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body):
            base_posts[1] = (float(ov.group(1)), float(ov.group(2)), 3.0)

        t = {
            "name": name.replace("build", "").replace("Table", ""),
            "board_h": board_h,
            "rollover_walls": [
                [(81.0, 56.0), (81.0, 78.0)],
                [(106.0, 54.0), (106.0, 78.0)],
                [(132.0, 54.0), (132.0, 78.0)],
                [(157.0, 56.0), (157.0, 78.0)],
            ],
            "inlanes": [inlane_l, inlane_r],
            "walls": [],
            "guide_walls": [],
            "gates": [],
            "holes": [],
            "drops": [],
            "bumpers": [],
            "gears": [],
            "moving": [],
            "sockets": [],
            "posts": list(base_posts),
            "uppers": [],
            "warps": [],
            "ramps": [],
            "spinner": None,
            "slingshots": [
                [(52.0, 258.0 + dy), (52.0, 291.0 + dy), (73.0, 297.0 + dy)],
                [(186.0, 258.0 + dy), (186.0, 291.0 + dy), (165.0, 297.0 + dy)],
            ],
            "rollover_reward": "DefensePostKick",
            "issues": [],
            "warn_pts": [],
        }
        rr_m = re.search(r"rolloverReward\s*=\s*RolloverRewardKind::(\w+)", body)
        if rr_m:
            t["rollover_reward"] = rr_m.group(1)

        sc_m = re.search(r"slingshotCount\s*=\s*(\d+)", body)
        if sc_m:
            t["slingshots"] = t["slingshots"][:int(sc_m.group(1))]
        for sm in re.finditer(
            r"slingshots\[(\d)\]\s*=\s*\{\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*\}",
            body,
        ):
            idx = int(sm.group(1))
            if idx < len(t["slingshots"]):
                t["slingshots"][idx] = [
                    (float(sm.group(2)), float(sm.group(3))),
                    (float(sm.group(4)), float(sm.group(5))),
                    (float(sm.group(6)), float(sm.group(7))),
                ]

        if "addTopLeftPocket" in body:
            t["walls"].append(([(30.0, 126.0), (30.0, 56.0), (58.0, 66.0), (58.0, 90.0)], False))
            t["posts"].extend([(30.0, 126.0, 2.0), (58.0, 90.0, 2.0)])
            t["gates"].append(((30.0, 102.0), (58.0, 90.0)))
            t["holes"].append((44.0, 79.0, 8.5, "Shop"))
        if "addTopRightPocket" in body:
            t["walls"].append(([(208.0, 126.0), (208.0, 56.0), (180.0, 66.0), (180.0, 90.0)], False))
            t["posts"].extend([(208.0, 126.0, 2.0), (180.0, 90.0, 2.0)])
            t["gates"].append(((180.0, 90.0), (208.0, 102.0)))
            t["holes"].append((194.0, 79.0, 8.5, "Multiball"))
        for sm in re.finditer(r"addSidePocket\([^,]+,\s*(true|false)\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*HoleKind::(\w+)", body):
            is_r = (sm.group(1) == "true")
            cy = float(sm.group(2))
            kind = sm.group(3)
            wx, ix, hx = (232.0, 198.0, 215.0) if is_r else (6.0, 40.0, 23.0)
            t["walls"].append(([(wx, cy - 25.0), (ix, cy - 12.0), (ix, cy + 8.0)], False))
            t["posts"].append((ix, cy + 8.0, 2.0))
            t["gates"].append(((ix, cy + 8.0), (wx, cy + 20.0)) if is_r else ((wx, cy + 20.0), (ix, cy + 8.0)))
            t["holes"].append((hx, cy - 1.0, 8.5, kind))

        for hm in re.finditer(
            r"holes\[t\.holeCount\+\+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*HoleKind::(\w+)\s*,\s*[^,]+,\s*[^,]+,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}",
            body,
        ):
            t["holes"].append((float(hm.group(1)), float(hm.group(2)), float(hm.group(3)), hm.group(4)))
            t["gates"].append(((float(hm.group(5)), float(hm.group(6))), (float(hm.group(7)), float(hm.group(8)))))

        for um in re.finditer(
            r"addUpperFlipperWithGuide\([^,]+,\s*(true|false)\s*,\s*(-?\d+(?:\.\d+)?)f?(?:,\s*(-?\d+(?:\.\d+)?)f?)?",
            body,
        ):
            is_r = (um.group(1) == "true")
            py = float(um.group(2))
            ln = float(um.group(3)) if um.group(3) else 30.0
            wx, px, bx = (232.0, 221.0, 224.0) if is_r else (6.0, 17.0, 14.0)
            t["guide_walls"].append([(wx, py - 11.2), (px, py - 6.2)])
            t["guide_walls"].append([(wx, py + 13.0), (bx, py + 6.5)])
            t["uppers"].append((px, py, ln, is_r))

        for block in re.split(r"\+\+t\.wallCount;", body)[:-1]:
            pts = [(float(x), float(y)) for x, y in re.findall(r"walls\[t\.wallCount\]\.pts\[\d+\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", block)]
            retr = ("retractInBoss = true" in block)
            if len(pts) >= 2:
                t["walls"].append((pts, retr))

        for pm in re.finditer(r"posts\[t\.postCount\+\+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["posts"].append((float(pm.group(1)), float(pm.group(2)), float(pm.group(3))))
        for dm in re.finditer(r"dropTargets\[\d+\]\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["drops"].append((float(dm.group(1)), float(dm.group(2)), float(dm.group(3)), float(dm.group(4)), float(dm.group(5))))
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

        sp_m = re.search(r"spinner\s*=\s*\{\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?", body)
        if sp_m:
            t["spinner"] = (float(sp_m.group(1)), float(sp_m.group(2)), float(sp_m.group(3)), float(sp_m.group(4)))

        wa_m = re.search(r"warpA\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body)
        wb_m = re.search(r"warpB\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body)
        wr_m = re.search(r"warpRadiusPx\s*=\s*(-?\d+(?:\.\d+)?)f?", body)
        if wa_m and wb_m:
            wr = float(wr_m.group(1)) if wr_m else 11.5
            t["warps"] = [(float(wa_m.group(1)), float(wa_m.group(2)), wr),
                          (float(wb_m.group(1)), float(wb_m.group(2)), wr)]

        if "setCryptRightRamp(" in body:
            t["ramps"].append(crypt_right_ramp(board_h))
        for rm in re.finditer(r"setLeftOrbitRamp\([^,]+,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?", body):
            t["ramps"].append(left_orbit_ramp(float(rm.group(1)), float(rm.group(2)), board_h))
        custom_r = [(float(x), float(y)) for x, y in re.findall(r"r\.pts\[\d+\]\s*=\s*\{\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*\}", body)]
        if len(custom_r) >= 2:
            t["ramps"].append(custom_r)

        tables.append(t)
    return tables


def lint(tables, max_ball_diam):
    min_chute = max_ball_diam + 2.0
    min_wall = max_ball_diam + 2.5
    min_circ = max_ball_diam + 4.0
    print(f"Clearance thresholds: chute>={min_chute:.1f}px wall>={min_wall:.1f}px circle>={min_circ:.1f}px")

    total_issues = 0
    for t in tables:
        dy = t["board_h"] - 380.0
        lower_inlane_top_r = t["inlanes"][1][0][1]
        lower_inlane_top_l = t["inlanes"][0][0][1]

        # 0. Shooter lane & left outlane chute mouth (including post[0] radius!)
        shooter_w = 254.0 - 236.0
        if shooter_w < min_chute:
            t["issues"].append(f"TIGHT SHOOTER LANE: {shooter_w:.1f}px (<{min_chute:.1f}px)")
            t["warn_pts"].append((245.0, 200.0))
        l_post_x, l_post_y, l_post_r = t["posts"][0]
        outlane_mouth = (l_post_x - l_post_r) - 6.0
        if outlane_mouth < min_chute:
            t["issues"].append(f"TIGHT LEFT OUTLANE MOUTH: {outlane_mouth:.1f}px (<{min_chute:.1f}px)")
            t["warn_pts"].append((15.0, l_post_y))

        # 1. Flat wall & gate checks
        for poly, _ in t["walls"]:
            for (x1, y1), (x2, y2) in zip(poly, poly[1:]):
                dx, ady = abs(x2 - x1), abs(y2 - y1)
                if dx >= 14.0:
                    ang = math.degrees(math.atan2(ady, dx))
                    if ang < 15.0:
                        t["issues"].append(f"FLAT WALL ({x1:.0f},{y1:.0f})-({x2:.0f},{y2:.0f}) {ang:.1f}deg")
                        t["warn_pts"].append(((x1 + x2) * 0.5, (y1 + y2) * 0.5))
        for (x1, y1), (x2, y2) in t["gates"]:
            dx, ady = abs(x2 - x1), abs(y2 - y1)
            ang = math.degrees(math.atan2(ady, max(0.1, dx)))
            if dx >= 14.0 and ang < 15.0:
                t["issues"].append(f"FLAT GATE ({x1:.0f},{y1:.0f})-({x2:.0f},{y2:.0f}) {ang:.1f}deg")
                t["warn_pts"].append(((x1 + x2) * 0.5, (y1 + y2) * 0.5))

        # 2. Wall-to-wall, outer-wall & slingshot pinch checks
        outer_l = [(6.0, 56.0), (6.0, 326.0 + dy), (92.0, 378.0 + dy)]
        outer_r = [(232.0, 56.0), (232.0, 326.0 + dy), (146.0, 378.0 + dy)]
        wall_groups = (
            [("ROLL", w) for w in t["rollover_walls"]] +
            [("INLN", w) for w in t["inlanes"]] +
            [("SLNG", s + [s[0]]) for s in t["slingshots"]] +
            [("WALL", w) for w, _ in t["walls"]]
        )
        for i in range(len(wall_groups)):
            ni, pi = wall_groups[i]
            for j in range(i + 1, len(wall_groups)):
                nj, pj = wall_groups[j]
                if ni == "ROLL" and nj == "ROLL":
                    continue
                min_d = 999.0
                hit_pt = None
                for a, b in zip(pi, pi[1:]):
                    for c, d_pt in zip(pj, pj[1:]):
                        dist = segment_to_segment_dist(a, b, c, d_pt)
                        if dist < min_d:
                            min_d = dist
                            hit_pt = ((a[0] + b[0] + c[0] + d_pt[0]) * 0.25, (a[1] + b[1] + c[1] + d_pt[1]) * 0.25)
                if 0.5 < min_d < min_wall:
                    t["issues"].append(f"PINCH {ni}-{nj}: {min_d:.1f}px (<{min_wall:.1f}px)")
                    if hit_pt:
                        t["warn_pts"].append(hit_pt)

        # Free-standing walls & slingshots vs outer left/right cabinet walls
        for wname, poly in [("WALL", w) for w, _ in t["walls"]] + [("SLNG", s + [s[0]]) for s in t["slingshots"]]:
            touches_l = any(abs(x - 6.0) < 0.6 for x, _ in poly)
            touches_r = any(abs(x - 232.0) < 0.6 for x, _ in poly)
            for side_name, ow, touches in [("OUTER_L", outer_l, touches_l), ("OUTER_R", outer_r, touches_r)]:
                if touches:
                    continue
                min_d = min(segment_to_segment_dist(a, b, c, d_pt)
                            for a, b in zip(poly, poly[1:]) for c, d_pt in zip(ow, ow[1:]))
                if min_d < min_wall:
                    t["issues"].append(f"PINCH {wname}-{side_name}: {min_d:.1f}px (<{min_wall:.1f}px)")
                    t["warn_pts"].append(poly[0])

        # 3. Closed gate vs drop target pinch
        for (gx1, gy1), (gx2, gy2) in t["gates"]:
            for cx, cy, hw, hh, ang in t["drops"]:
                tx, ty = -math.sin(ang) * hh, math.cos(ang) * hh
                da, db = (cx - tx, cy - ty), (cx + tx, cy + ty)
                dist = segment_to_segment_dist((gx1, gy1), (gx2, gy2), da, db) - hw
                if dist < min_wall:
                    t["issues"].append(f"PINCH GATE-DROP: {dist:.1f}px (<{min_wall:.1f}px)")
                    t["warn_pts"].append((cx, cy))

        # 4. Circle-to-circle, moving-to-circle, and circle-to-wall/outer checks
        circles = [("BMP", x, y, r) for x, y, r in t["bumpers"]] + [("GEAR", x, y, r) for x, y, r in t["gears"]]
        for i in range(len(circles)):
            for j in range(i + 1, len(circles)):
                n1, x1, y1, r1 = circles[i]
                n2, x2, y2, r2 = circles[j]
                gap = math.hypot(x2 - x1, y2 - y1) - r1 - r2
                if gap < min_circ:
                    t["issues"].append(f"TIGHT GAP {n1}-{n2}: {gap:.1f}px (<{min_circ:.1f}px)")
                    t["warn_pts"].append(((x1 + x2) * 0.5, (y1 + y2) * 0.5))

        all_walls_for_circ = wall_groups + [("OUTER_L", outer_l), ("OUTER_R", outer_r)]
        for name, cx, cy, cr in circles:
            for wname, poly in all_walls_for_circ:
                for a, b in zip(poly, poly[1:]):
                    gap = point_to_segment_dist(cx, cy, a[0], a[1], b[0], b[1]) - cr
                    if gap < min_wall:
                        t["issues"].append(f"TIGHT {name}-{wname}: {gap:.1f}px (<{min_wall:.1f}px)")
                        t["warn_pts"].append((cx, cy))
                        break

        for sx, sy, ex, ey, mr in t["moving"]:
            for name, cx, cy, cr in circles:
                gap = point_to_segment_dist(cx, cy, sx, sy, ex, ey) - cr - mr
                if gap < min_circ:
                    t["issues"].append(f"TIGHT MOVING-{name}: {gap:.1f}px (<{min_circ:.1f}px)")
                    t["warn_pts"].append((cx, cy))
            for wname, poly in all_walls_for_circ:
                for a, b in zip(poly, poly[1:]):
                    gap = segment_to_segment_dist((sx, sy), (ex, ey), a, b) - mr
                    if gap < min_wall:
                        t["issues"].append(f"TIGHT MOVING-{wname}: {gap:.1f}px (<{min_wall:.1f}px)")
                        t["warn_pts"].append(((sx + ex) * 0.5, (sy + ey) * 0.5))
                        break

        # 5. Upper flipper placement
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
            f"outlane={outlane_mouth:.1f}px bumps={len(t['bumpers'])} gears={len(t['gears'])} mov={len(t['moving'])}"
        )
        for iss in t["issues"]:
            print(f"    -> {iss}")
    return total_issues


def render_board_sheet(tables):
    bw = 260
    max_bh = max(t["board_h"] for t in tables) if tables else 444
    cols, rows = 5, 2
    legend_h = 26
    sheet = Image.new("RGB", (cols * bw, legend_h + rows * (max_bh + 28)), (12, 15, 24))
    d = ImageDraw.Draw(sheet)

    d.rectangle((0, 0, cols * bw - 1, legend_h - 1), fill=(18, 22, 34))
    d.text(
        (10, 7),
        "LEGEND:  WHITE=Walls  SLATE=BossRetract  PINK=Gates  YELLOW=Drops/Pins  CYAN=Bumpers/Rollovers  ORANGE=Gears  CORAL=Moving  PURPLE=Sockets/Holes/Warps  GREEN=UpperFlip  AMBER=Ramps",
        fill=(195, 215, 240),
    )

    dome_pts = eval_dome()
    for idx, t in enumerate(tables):
        bh = t["board_h"]
        dy = bh - 380.0
        ox, oy = (idx % cols) * bw, legend_h + (idx // cols) * (max_bh + 28)
        d.rectangle((ox + 2, oy + 2, ox + bw - 3, oy + bh + 24), outline=(60, 75, 100))
        d.text(
            (ox + 8, oy + 6),
            f"{t['name']} {bh}px ({'OK' if not t['issues'] else 'WARN'})",
            fill=(100, 240, 255) if not t['issues'] else (255, 90, 90),
        )
        ty = oy + 22

        for a, b in zip(dome_pts, dome_pts[1:]):
            d.line((ox + a[0], ty + a[1], ox + b[0], ty + b[1]), fill=(85, 105, 140), width=1)
        d.line((ox + 6, ty + 56, ox + 6, ty + 326 + dy, ox + 92, ty + 378 + dy), fill=(85, 105, 140), width=2)
        d.line((ox + 232, ty + 56, ox + 232, ty + 326 + dy, ox + 146, ty + 378 + dy), fill=(85, 105, 140), width=2)
        d.line((ox + 236, ty + 56, ox + 236, ty + 354 + dy, ox + 254, ty + 354 + dy, ox + 254, ty + 56), fill=(65, 80, 105), width=1)
        d.line((ox + 234, ty + 24, ox + 234, ty + 54), fill=(255, 180, 60), width=2)
        d.line((ox + 92, ty + 376 + dy, ox + 146, ty + 376 + dy), fill=(180, 50, 70), width=1)

        for ramp in t["ramps"]:
            for a, b in zip(ramp, ramp[1:]):
                d.line((ox + a[0], ty + a[1], ox + b[0], ty + b[1]), fill=(115, 88, 36), width=1)

        for rw in t["rollover_walls"]:
            d.line((ox + rw[0][0], ty + rw[0][1], ox + rw[1][0], ty + rw[1][1]), fill=(200, 215, 240), width=2)
        for rx in (93.5, 119.0, 144.5):
            d.line((ox + rx, ty + 60, ox + rx, ty + 72), fill=(70, 220, 255), width=2)

        for inl in t["inlanes"]:
            pts = [(ox + x, ty + y) for x, y in inl]
            d.line(pts, fill=(140, 160, 195), width=2)
        d.rectangle((ox + 7, ty + 282 + dy, ox + 24, ty + 322 + dy), outline=(80, 220, 255))

        for x, y in t["sockets"]:
            d.ellipse((ox + x - 8, ty + y - 8, ox + x + 8, ty + y + 8), outline=(170, 110, 255), width=1)
            d.line((ox + x - 4, ty + y, ox + x + 4, ty + y), fill=(170, 110, 255), width=1)
            d.line((ox + x, ty + y - 4, ox + x, ty + y + 4), fill=(170, 110, 255), width=1)

        for wx, wy, wr in t["warps"]:
            d.ellipse((ox + wx - wr, ty + wy - wr, ox + wx + wr, ty + wy + wr), outline=(190, 110, 255), width=2)
            d.ellipse((ox + wx - wr * 0.55, ty + wy - wr * 0.55, ox + wx + wr * 0.55, ty + wy + wr * 0.55), outline=(80, 240, 255), width=1)
        if t["spinner"]:
            sx, sy, shw, shh = t["spinner"]
            d.rectangle((ox + sx - shw, ty + sy - shh, ox + sx + shw, ty + sy + shh), outline=(90, 240, 255), width=1)

        for tri in t["slingshots"]:
            pts = [(ox + x, ty + y) for x, y in tri]
            d.polygon(pts, outline=(200, 155, 85))

        d.line((ox + 70, ty + 336 + dy, ox + 70 + 42.5 * math.cos(0.44), ty + 336 + dy + 42.5 * math.sin(0.44)), fill=(80, 240, 255), width=4)
        d.line((ox + 168, ty + 336 + dy, ox + 168 - 42.5 * math.cos(0.44), ty + 336 + dy + 42.5 * math.sin(0.44)), fill=(255, 190, 70), width=4)

        for poly, retr in t["walls"]:
            col = (145, 175, 225) if retr else (225, 232, 245)
            for (x1, y1), (x2, y2) in zip(poly, poly[1:]):
                d.line((ox + x1, ty + y1, ox + x2, ty + y2), fill=col, width=2)
        for poly in t["guide_walls"]:
            d.line((ox + poly[0][0], ty + poly[0][1], ox + poly[1][0], ty + poly[1][1]), fill=(120, 220, 160), width=2)
        for (x1, y1), (x2, y2) in t["gates"]:
            d.line((ox + x1, ty + y1, ox + x2, ty + y2), fill=(255, 75, 120), width=2)
        for hx, hy, hr, kind in t["holes"]:
            col = (255, 200, 70) if kind == "Shop" else ((255, 90, 90) if kind == "Battle" else (200, 110, 255))
            d.ellipse((ox + hx - hr, ty + hy - hr, ox + hx + hr, ty + hy + hr), outline=col, width=2)
        for cx, cy, hw, hh, ang in t["drops"]:
            tx, ty_v = -math.sin(ang) * hh, math.cos(ang) * hh
            d.line((ox + cx - tx, ty + cy - ty_v, ox + cx + tx, ty + cy + ty_v), fill=(255, 220, 70), width=4)

        for x, y, r in t["bumpers"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), outline=(80, 230, 255), width=2)
        for x, y, r in t["gears"]:
            d.ellipse((ox + x - r, ty + y - r, ox + x + r, ty + y + r), outline=(255, 170, 50), width=2)
        for sx, sy, ex, ey, mr in t["moving"]:
            d.line((ox + sx, ty + sy, ox + ex, ty + ey), fill=(255, 90, 110), width=3)
            d.ellipse((ox + sx - mr, ty + sy - mr, ox + sx + mr, ty + sy + mr), outline=(255, 130, 140), width=1)
            d.ellipse((ox + ex - mr, ty + ey - mr, ox + ex + mr, ty + ey + mr), outline=(255, 130, 140), width=1)

        for px, py, ln, is_r in t["uppers"]:
            dir_x = -1.0 if is_r else 1.0
            a0, a1 = (-0.42, 0.56) if is_r else (0.42, -0.56)
            d.line((ox + px, ty + py, ox + px + dir_x * ln * math.cos(a0), ty + py + dir_x * ln * math.sin(a0)), fill=(100, 255, 160), width=4)
            d.line((ox + px, ty + py, ox + px + dir_x * ln * math.cos(a1), ty + py + dir_x * ln * math.sin(a1)), fill=(60, 160, 110), width=2)

        for x, y, r in t["posts"]:
            rr = max(2.2, r)
            d.ellipse((ox + x - rr, ty + y - rr, ox + x + rr, ty + y + rr), fill=(255, 225, 90), outline=(255, 255, 255))

        for wx, wy in t["warn_pts"]:
            d.ellipse((ox + wx - 11, ty + wy - 11, ox + wx + 11, ty + wy + 11), outline=(255, 40, 40), width=2)

    sheet.save(OUT_IMG)
    print(f"Saved visual board audit: {OUT_IMG}")


if __name__ == "__main__":
    max_d = detect_max_ball_diam()
    tables = parse_tables()
    issues = lint(tables, max_d)
    render_board_sheet(tables)
    print(f"Total geometry warnings: {issues}")
