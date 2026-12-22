import glob, math, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
fails, warns = [], []

def rd(rel):
    p = os.path.join(ROOT, rel)
    return open(p, encoding="utf-8", errors="replace").read() if os.path.exists(p) else ""

def ok(m):   print(f"[PASS] {m}")
def warn(m): warns.append(m); print(f"[WARN] {m}")
def fail(m): fails.append(m); print(f"[FAIL] {m}")

# 1. Atlas & PNG presence
t3s = [l.strip() for l in rd("gfx/content.t3s").splitlines() if l.strip() and not l.strip().startswith("-")]
miss_png = [l for l in t3s if not os.path.exists(os.path.normpath(os.path.join(ROOT, "gfx", l)))]
expected_v3 = [
    "../assets/raw/ico_v3_volt_bumpers.png",
    "../assets/raw/ico_v3_midas_bumpers.png",
    "../assets/raw/ico_v3_vampire_flippers.png",
    "../assets/raw/ico_v3_ignition_flippers.png",
    "../assets/raw/ico_v3_ricochet_rails.png",
    "../assets/raw/ico_v3_gravity_rails.png",
    "../assets/raw/ico_v3_plasma_kickback.png",
    "../assets/raw/ico_v3_overdrive_board.png",
]
if len(t3s) >= 176 and not miss_png and t3s[0].endswith("/boss_hive_matriarch.png") and t3s[167].endswith("/ball_cluster.png") and t3s[168:176] == expected_v3:
    ok(f"content.t3s: {len(t3s)} sprites, indices 0..167 unshifted + 168..175 present, all PNGs present")
else:
    fail(f"content.t3s: len={len(t3s)}, missing={len(miss_png)}, tail={t3s[167:176]}")

cos_t3s = [l.strip() for l in rd("gfx/cosmetics.t3s").splitlines() if l.strip() and not l.strip().startswith("-")]
cos_miss = [l for l in cos_t3s if not os.path.exists(os.path.normpath(os.path.join(ROOT, "gfx", l)))]
cos_t3x = os.path.exists(os.path.join(ROOT, "romfs/gfx/cosmetics.t3x"))
if len(cos_t3s) == 20 and not cos_miss and cos_t3x:
    ok("cosmetics.t3s: 20 sprites, all PNGs present, romfs/gfx/cosmetics.t3x built")
else:
    fail(f"cosmetics.t3s: len={len(cos_t3s)}, missing={len(cos_miss)}, t3x={cos_t3x}")

# 2. Full src/core/*.cpp handler coverage (EffectOp for cards/relics, TablePieceKind for pieces)
core_src = "\n".join(rd(os.path.relpath(p, ROOT)) for p in glob.glob(os.path.join(ROOT, "src/core/*.cpp")))
all_src  = "\n".join(rd(os.path.relpath(p, ROOT)) for p in glob.glob(os.path.join(ROOT, "src/**/*.cpp"), recursive=True))

inc_files = ["src/data/items_cards.inc", "src/data/items_pieces.inc",
             "src/data/items_relics_1.inc", "src/data/items_relics_2.inc"]
item_re = re.compile(r'detail::(mkCard|mkPiece|mkItem)\(\s*(\d+)\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*"([^"]+)"(.*?)\)\s*,')

ids, bad_icons, miss_ops, miss_pieces = [], [], set(), set()
for f in inc_files:
    for m in item_re.finditer(rd(f)):
        kind, iid, name, tag, desc, rest = m.group(1), int(m.group(2)), m.group(3), m.group(4), m.group(5), m.group(6)
        ids.append(iid)
        ico = re.search(r',\s*(-?\d+)\s*,\s*UnlockGate::', rest)
        if ico and int(ico.group(1)) != -1 and not (0 <= int(ico.group(1)) < len(t3s)):
            bad_icons.append((iid, name, int(ico.group(1))))
        if kind == "mkPiece":
            pk = re.search(r'TablePieceKind::(\w+)', rest)
            if pk and f"TablePieceKind::{pk.group(1)}" not in core_src:
                miss_pieces.add(pk.group(1))
        else:
            op = re.search(r'EffectOp::(\w+)', rest)
            if op and f"EffectOp::{op.group(1)}" not in core_src:
                miss_ops.add(op.group(1))

dups = sorted(set(i for i in ids if ids.count(i) > 1))
if not dups and len(ids) == 193: ok("Item catalog: 193 unique IDs")
else: fail(f"Item catalog: count={len(ids)}, dups={dups}")
if not bad_icons: ok("All contentIconIdx values in bounds")
else: fail(f"Bad icon indices: {bad_icons[:5]}")
if not miss_ops: ok("Every Card/Relic EffectOp is handled in src/core/")
else: fail(f"Unhandled Card/Relic EffectOps: {sorted(miss_ops)}")
if not miss_pieces: ok("All 30 TablePieceKind handlers are wired in src/core/")
else: fail(f"Unhandled TablePieceKinds: {sorted(miss_pieces)}")

# 3. AppScreen coverage & camera teardown
deck_h = rd("src/platform_3ds/deck_ui.h")
scr_m = re.search(r'enum class AppScreen[^{]*\{([^}]+)\}', deck_h, re.S)
screens = [re.split(r'[=\s]', x.strip())[0] for x in scr_m.group(1).split(",") if x.strip()] if scr_m else []
upd_cpp, drw_cpp = rd("src/platform_3ds/deck_ui_settings.cpp"), rd("src/platform_3ds/deck_ui_play.cpp")
m_u = [s for s in screens if f"AppScreen::{s}" not in upd_cpp]
m_d = [s for s in screens if f"AppScreen::{s}" not in drw_cpp]
if not m_u and not m_d: ok(f"All {len(screens)} AppScreen states wired in update() and draw()")
else: fail(f"Missing AppScreen switches: upd={m_u}, draw={m_d}")

qr_cpp = rd("src/platform_3ds/qr_scanner.cpp")
if all(k in qr_cpp for k in ("camInit()", "camExit()", "CAMU_StopCapture", "CAMU_Activate(SELECT_NONE)")):
    ok("QrScanner camera lifecycle & teardown verified")
else:
    fail("QrScanner missing camera teardown calls")

# 4. SD directory auto-creation (fresh SD card safety for saves, tables, exports)
sd_paths = [("tables", rd("src/data/custom_table.cpp")), ("exports", rd("src/platform_3ds/qr_card.cpp"))]
for folder, src in sd_paths:
    if "mkdir" in src: ok(f"SD auto-mkdir present for '{folder}/'")
    else: warn(f"No mkdir() found for '{folder}/' - fresh SD cards may fail to write!")

# 5. Version strings, SMDH icon, Old-3DS .rsf & speedup safety
stale_ver_hits = []
for p in glob.glob(os.path.join(ROOT, "src/**/*.*"), recursive=True):
    txt = open(p, encoding="utf-8", errors="replace").read()
    for i, line in enumerate(txt.splitlines(), 1):
        if re.search(r'\bV1\.0\b|\b[Vv]2\.0\b', line):
            stale_ver_hits.append(f"{os.path.relpath(p, ROOT)}:{i}")
if not stale_ver_hits: ok("Zero stray 'V1.0' / 'V2.0' strings in src/")
else: warn(f"Leftover V1.0/V2.0 references: {stale_ver_hits}")

if os.path.exists(os.path.join(ROOT, "icon.png")): ok("SMDH icon.png present")
else: warn("icon.png missing for .3dsx SMDH banner")

rsf = rd("meta/pinrogue.rsf") or rd("pinrogue.rsf")
if rsf:
    if "SystemMode: 64MB" in rsf and "Priority: 16" in rsf and "1ff50000-1ff57fff" in rsf and "1ff70000-1ff77fff" in rsf:
        ok("meta/pinrogue.rsf verified (64MB, Priority: 16, DSP IORegisterMapping)")
    else:
        fail("meta/pinrogue.rsf missing required 64MB / Priority: 16 / DSP IO mappings")
else:
    warn("meta/pinrogue.rsf not found")

comment_hits = []
str_re = re.compile(r'"(?:\\.|[^"\\])*"|' + r"'(?:\\.|[^'\\])*'")
for p in sorted(glob.glob(os.path.join(ROOT, "src/**/*.*"), recursive=True)):
    if not p.endswith((".h", ".cpp", ".inc")):
        continue
    for i, ln in enumerate(open(p, encoding="utf-8", errors="replace").read().splitlines(), 1):
        stripped = str_re.sub('""', ln)
        if "//" in stripped or "/*" in stripped:
            comment_hits.append(f"{os.path.relpath(p, ROOT)}:{i}")
if not comment_hits:
    ok("src/ is 100% comment-free")
else:
    fail(f"Comments found in src/ ({len(comment_hits)}): {comment_hits[:6]}")
if "osSetSpeedupEnable" in all_src: warn("osSetSpeedupEnable found - test 268 MHz Old 3DS perf")
else: ok("No New-3DS-only CPU clock locks in src/")

# 6. Shooter-lane 240Hz clearance & RomFS footprint
ppm = float(re.search(r'kPixelsPerMeter\s*=\s*([0-9.]+)', rd("src/data/constants.h")).group(1))
g0  = float(re.search(r'gravityMps2\s*=\s*([0-9.]+)', rd("src/data/tuning.h")).group(1))
dmp = float(re.search(r'ballLinearDamping\s*=\s*([0-9.]+)', rd("src/data/tuning.h")).group(1))
sub_dt, worst_v = (1.0 / 60.0) / 4.0, 999.0
for bh in (380, 412, 444):
    climb = (344.0 + (bh - 380.0) - 6.0) / ppm
    for mult in (1.0, 1.35, 1.35 * 1.18 * 1.06):
        g = g0 * mult
        y, v = climb, math.sqrt(2.0 * g * climb) * 1.38 * (1.0 + dmp * 1.4)
        for _ in range(400):
            v = (v - g * sub_dt) / (1.0 + dmp * sub_dt)
            y -= v * sub_dt
            if y <= 0.0 or v <= 0.0: break
        if y > 0.0: fail(f"Shooter stall at {bh}px (gMult={mult:.2f})")
        else: worst_v = min(worst_v, v)
if worst_v > 2.0: ok(f"Shooter clearance (380/412/444px x Heavy Ironclad): min exit = {worst_v:.2f} m/s")

t3x_kb = sum(os.path.getsize(p) for p in glob.glob(os.path.join(ROOT, "romfs/gfx/*.t3x"))) / 1024.0
dsx_kb = os.path.getsize(os.path.join(ROOT, "pinrogue.3dsx")) / 1024.0 if os.path.exists(os.path.join(ROOT, "pinrogue.3dsx")) else 0.0
if dsx_kb > 0 and t3x_kb < 4096: ok(f"Footprint: pinrogue.3dsx={dsx_kb:.1f} KB, romfs/gfx={t3x_kb:.1f} KB")
else: fail(f"Footprint check failed: 3dsx={dsx_kb:.1f} KB, t3x={t3x_kb:.1f} KB")

print(f"\nSUMMARY: {len(fails)} FAIL, {len(warns)} WARN")
sys.exit(1 if fails else 0)
