#include "data/custom_table.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

#include "core/save_system.h"
#include "core/seed_codec.h"

namespace data {
namespace {

constexpr uint8_t kPnrgMagic[4] = { 'P', 'N', 'R', 'G' };
constexpr uint8_t kPnrgFormatVer = 1u;
constexpr float kMaxBallDiamPx = 12.0f;
constexpr float kMinWallGapPx = kMaxBallDiamPx + 2.5f;
constexpr float kMinCircleGapPx = kMaxBallDiamPx + 4.0f;

char gActiveCustomTableName[kMaxCustomNameLen + 1] = "CUSTOM TABLE";

float ptToSegDist(float px, float py, Vec2 a, Vec2 b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float lenSq = dx * dx + dy * dy;
    if (lenSq < 1e-5f) return std::hypot(px - a.x, py - a.y);
    const float u = std::max(0.0f, std::min(1.0f, ((px - a.x) * dx + (py - a.y) * dy) / lenSq));
    return std::hypot(px - (a.x + dx * u), py - (a.y + dy * u));
}

bool ccw(Vec2 a, Vec2 b, Vec2 c) {
    return (c.y - a.y) * (b.x - a.x) > (b.y - a.y) * (c.x - a.x);
}

bool segsIntersect(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    return (ccw(a, c, d) != ccw(b, c, d)) && (ccw(a, b, c) != ccw(a, b, d));
}

float segToSegDist(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    if (segsIntersect(a, b, c, d)) return 0.0f;
    return std::min(
        std::min(ptToSegDist(a.x, a.y, c, d), ptToSegDist(b.x, b.y, c, d)),
        std::min(ptToSegDist(c.x, c.y, a, b), ptToSegDist(d.x, d.y, a, b)));
}

void pushWarn(TableValidationResult& res, Vec2 pt, const char* msg) {
    ++res.issueCount;
    if (res.firstIssue[0] == '\0' && msg) {
        std::snprintf(res.firstIssue, sizeof(res.firstIssue), "%s", msg);
    }
    if (res.warnCount < kMaxValidationWarnings) {
        res.warnPts[res.warnCount++] = pt;
    }
}

HoleKind sanitizeCustomHoleKind(uint8_t raw, HoleKind fallback) {
    switch (static_cast<HoleKind>(raw)) {
        case HoleKind::Shop:       return HoleKind::Shop;
        case HoleKind::Multiball:  return HoleKind::Multiball;
        case HoleKind::Secret:     return HoleKind::Secret;
        case HoleKind::Overcharge: return HoleKind::Overcharge;
        case HoleKind::Bounty:     return HoleKind::Bounty;
        case HoleKind::Warp:       return HoleKind::Warp;
        default:                   return fallback;
    }
}

void makeSafeSlug(const char* name, char outSlug[16]) {
    int n = 0;
    if (name) {
        for (const char* p = name; *p && n < 12; ++p) {
            const unsigned char c = static_cast<unsigned char>(*p);
            if (std::isalnum(c)) outSlug[n++] = static_cast<char>(std::tolower(c));
            else if (c == ' ' || c == '-' || c == '_') outSlug[n++] = '_';
        }
    }
    if (n == 0) {
        std::snprintf(outSlug, 16, "custom_table");
    } else {
        outSlug[n] = '\0';
    }
}

}

int customBoardHeightPx(uint8_t heightMode) {
    if (heightMode == 0u) return 348;
    if (heightMode == 2u) return 444;
    return 380;
}

void sanitizeCustomTableName(const char* src, char dst[kMaxCustomNameLen + 1]) {
    int n = 0;
    if (src) {
        for (const char* p = src; *p && n < kMaxCustomNameLen; ++p) {
            const unsigned char c = static_cast<unsigned char>(*p);
            if (std::isalnum(c) || c == ' ' || c == '-') {
                if (c == ' ' && n == 0) continue;
                dst[n++] = static_cast<char>(std::toupper(c));
            }
        }
    }
    while (n > 0 && dst[n - 1] == ' ') --n;
    if (n == 0) {
        std::snprintf(dst, kMaxCustomNameLen + 1, "CUSTOM TABLE");
    } else {
        dst[n] = '\0';
    }
}

CustomTableSpec makeDefaultCustomTable() {
    CustomTableSpec s{};
    sanitizeCustomTableName("MY TABLE", s.name);
    s.biomeId = static_cast<uint8_t>(BiomeId::ArcadeCrypt);
    s.heightMode = 1u;
    s.flags = static_cast<uint8_t>(kCustomFlagLeftRamp | kCustomFlagRightRamp | kCustomFlagLeftPkt | kCustomFlagRightPkt);

    s.bumperCount = 3;
    s.bumpers[0] = { 92,  66, 0 };
    s.bumpers[1] = { 146, 66, 1 };
    s.bumpers[2] = { 119, 86, 0 };

    s.dropCount = 2;
    s.drops[0] = { 34, 92, 0 };
    s.drops[1] = { 204, 92, 1 };

    s.socketCount = 4;
    s.sockets[0] = { 66,  92 };
    s.sockets[1] = { 172, 92 };
    s.sockets[2] = { 86,  112 };
    s.sockets[3] = { 152, 112 };
    return s;
}

TableDef buildCustomTableDef(const CustomTableSpec& spec) {
    sanitizeCustomTableName(spec.name, gActiveCustomTableName);
    const BiomeId bid = (spec.biomeId < static_cast<uint8_t>(BiomeId::Count))
        ? static_cast<BiomeId>(spec.biomeId) : BiomeId::ArcadeCrypt;
    const int boardH = customBoardHeightPx(spec.heightMode);
    const float dy = static_cast<float>(boardH - 380);

    TableDef t = detail::makeBaseCabinetCore(bid, gActiveCustomTableName, boardH);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;

    if ((spec.flags & kCustomFlagLeftPkt) != 0u) {
        detail::addTopLeftPocket(t, sanitizeCustomHoleKind(spec.leftPocketKind, HoleKind::Shop), true);
    }
    if ((spec.flags & kCustomFlagRightPkt) != 0u) {
        detail::addTopRightPocket(t, sanitizeCustomHoleKind(spec.rightPocketKind, HoleKind::Multiball), true);
    }

    t.rampCount = 0;
    if ((spec.flags & kCustomFlagLeftRamp) != 0u && t.rampCount < kMaxRamps) {
        detail::setLeftOrbitRamp(t.ramps[t.rampCount++], 28.0f, 150.0f, -3.6f, boardH);
    }
    if ((spec.flags & kCustomFlagRightRamp) != 0u && t.rampCount < kMaxRamps) {
        detail::setCryptRightRamp(t.ramps[t.rampCount++], boardH);
    }

    t.bumperCount = 0;
    const int nb = std::min<int>(spec.bumperCount, std::min(kMaxCustomBumpers, kMaxBumpers));
    for (int i = 0; i < nb; ++i) {
        t.bumpers[t.bumperCount++] = {
            { static_cast<float>(spec.bumpers[i].x), static_cast<float>(spec.bumpers[i].yHalf) * 2.0f },
            13.0f,
            spec.bumpers[i].isAmber != 0u
        };
    }

    t.gearCount = 0;
    const int ng = std::min<int>(spec.gearCount, std::min(kMaxCustomGears, kMaxGears));
    for (int i = 0; i < ng; ++i) {
        const float dir = (spec.gears[i].cw != 0u) ? 3.2f : -3.2f;
        t.gears[t.gearCount++] = {
            { static_cast<float>(spec.gears[i].x), static_cast<float>(spec.gears[i].yHalf) * 2.0f },
            13.0f, dir, 2.6f, 2.2f
        };
    }

    t.movingObstacleCount = 0;
    const int nm = std::min<int>(spec.moverCount, std::min(kMaxCustomMovers, kMaxMovingObstacles));
    for (int i = 0; i < nm; ++i) {
        t.movingObstacles[t.movingObstacleCount++] = {
            { static_cast<float>(spec.movers[i].x0), static_cast<float>(spec.movers[i].y0Half) * 2.0f },
            { static_cast<float>(spec.movers[i].x1), static_cast<float>(spec.movers[i].y1Half) * 2.0f },
            11.0f, 2.2f, static_cast<float>(i) * 1.57f, 3.2f, (i & 1) == 0
        };
    }

    t.dropTargetCount = 0;
    const int nd = std::min<int>(spec.dropCount, std::min(kMaxCustomDrops, kMaxDropTargets));
    for (int i = 0; i < nd; ++i) {
        const float cx = static_cast<float>(spec.drops[i].x);
        const float cy = static_cast<float>(spec.drops[i].yHalf) * 2.0f;
        float ang = 0.0f;
        Vec2 nrm{ 1.0f, 0.0f };
        if (spec.drops[i].orient == 1u) { ang = 0.0f; nrm = { -1.0f, 0.0f }; }
        else if (spec.drops[i].orient == 2u) { ang = 1.570796f; nrm = { 0.0f, 1.0f }; }
        t.dropTargets[t.dropTargetCount++] = { { cx, cy }, 3.5f, 8.0f, ang, nrm };
    }

    const int nw = std::min<int>(spec.wallCount, kMaxCustomWalls);
    for (int i = 0; i < nw && t.wallCount < kMaxWallPolylines; ++i) {
        WallPolyline& wp = t.walls[t.wallCount++];
        wp = WallPolyline{};
        wp.pts[0] = { static_cast<float>(spec.walls[i].x0), static_cast<float>(spec.walls[i].y0Half) * 2.0f };
        wp.pts[1] = { static_cast<float>(spec.walls[i].x1), static_cast<float>(spec.walls[i].y1Half) * 2.0f };
        wp.count = 2;
        wp.closed = false;
        wp.retractInBoss = false;
    }

    t.hasWarpPair = (spec.flags & kCustomFlagWarpPair) != 0u;
    if (t.hasWarpPair) {
        t.warpA = { static_cast<float>(spec.warpAX), static_cast<float>(spec.warpAYHalf) * 2.0f };
        t.warpB = { static_cast<float>(spec.warpBX), static_cast<float>(spec.warpBYHalf) * 2.0f };
        t.warpRadiusPx = 11.5f;
    }

    t.socketCount = 0;
    const int ns = std::min<int>(spec.socketCount, std::min(kMaxCustomSockets, kMaxTableSockets));
    for (int i = 0; i < ns; ++i) {
        t.sockets[t.socketCount++] = {
            static_cast<float>(spec.sockets[i].x),
            static_cast<float>(spec.sockets[i].yHalf) * 2.0f
        };
    }

    t.spinner = { { 196.0f, 174.0f + dy * 0.4f }, 10.0f, 5.0f };
    const Vec2 rampLed = (t.rampCount > 0)
        ? Vec2{ t.ramps[0].entryCenterPx.x, t.ramps[0].entryCenterPx.y + 14.0f }
        : Vec2{ 119.0f, 118.0f };
    detail::setStandardLeds(t, rampLed, { t.spinner.centerPx.x, t.spinner.centerPx.y + 14.0f });
    return t;
}

TableValidationResult validateCustomTable(const TableDef& tbl) {
    TableValidationResult res{};
    const float dy = static_cast<float>(tbl.boardH - 380);
    const Vec2 outerL[3] = { { 6.0f, 56.0f }, { 6.0f, 326.0f + dy }, { 92.0f, 378.0f + dy } };
    const Vec2 outerR[3] = { { 232.0f, 56.0f }, { 232.0f, 326.0f + dy }, { 146.0f, 378.0f + dy } };

    for (int i = 6; i < tbl.wallCount; ++i) {
        const auto& w = tbl.walls[i];
        for (int k = 0; k + 1 < w.count; ++k) {
            const float dx = std::fabs(w.pts[k + 1].x - w.pts[k].x);
            const float ady = std::fabs(w.pts[k + 1].y - w.pts[k].y);
            if (dx >= 14.0f) {
                const float deg = std::atan2(ady, dx) * 57.29578f;
                if (deg < 15.0f) {
                    pushWarn(res, { 0.5f * (w.pts[k].x + w.pts[k + 1].x), 0.5f * (w.pts[k].y + w.pts[k + 1].y) },
                             "FLAT WALL (<15 DEG SLOPE)");
                }
            }
        }
    }

    for (int i = 6; i < tbl.wallCount; ++i) {
        const auto& wi = tbl.walls[i];
        for (int j = 0; j < tbl.wallCount; ++j) {
            if (j == i || (j > i && j >= 6)) continue;
            const auto& wj = tbl.walls[j];
            float minD = 999.0f;
            Vec2 mid{};
            for (int a = 0; a + 1 < wi.count; ++a) {
                for (int b = 0; b + 1 < wj.count; ++b) {
                    const float d = segToSegDist(wi.pts[a], wi.pts[a + 1], wj.pts[b], wj.pts[b + 1]);
                    if (d < minD) {
                        minD = d;
                        mid = { 0.25f * (wi.pts[a].x + wi.pts[a + 1].x + wj.pts[b].x + wj.pts[b + 1].x),
                                0.25f * (wi.pts[a].y + wi.pts[a + 1].y + wj.pts[b].y + wj.pts[b + 1].y) };
                    }
                }
            }
            if (minD > 0.5f && minD < kMinWallGapPx) {
                pushWarn(res, mid, "WALL PINCH (<14.5PX GAP)");
            }
        }

        bool touchL = false, touchR = false;
        for (int k = 0; k < wi.count; ++k) {
            if (std::fabs(wi.pts[k].x - 6.0f) < 0.8f) touchL = true;
            if (std::fabs(wi.pts[k].x - 232.0f) < 0.8f) touchR = true;
        }
        for (int a = 0; a + 1 < wi.count; ++a) {
            if (!touchL) {
                const float d = std::min(segToSegDist(wi.pts[a], wi.pts[a + 1], outerL[0], outerL[1]),
                                         segToSegDist(wi.pts[a], wi.pts[a + 1], outerL[1], outerL[2]));
                if (d < kMinWallGapPx) pushWarn(res, wi.pts[a], "WALL TOO CLOSE TO LEFT EDGE");
            }
            if (!touchR) {
                const float d = std::min(segToSegDist(wi.pts[a], wi.pts[a + 1], outerR[0], outerR[1]),
                                         segToSegDist(wi.pts[a], wi.pts[a + 1], outerR[1], outerR[2]));
                if (d < kMinWallGapPx) pushWarn(res, wi.pts[a], "WALL TOO CLOSE TO RIGHT EDGE");
            }
            for (int s = 0; s < tbl.slingshotCount; ++s) {
                const auto& sl = tbl.slingshots[s];
                for (int e = 0; e < 3; ++e) {
                    const float d = segToSegDist(wi.pts[a], wi.pts[a + 1], sl.vertsPx[e], sl.vertsPx[(e + 1) % 3]);
                    if (d < kMinWallGapPx) {
                        pushWarn(res, wi.pts[a], "WALL TOO CLOSE TO SLINGSHOT");
                        break;
                    }
                }
            }
        }
    }

    struct Circ { float x, y, r; };
    Circ circs[kMaxBumpers + kMaxGears]{};
    int nc = 0;
    for (int i = 0; i < tbl.bumperCount && nc < (kMaxBumpers + kMaxGears); ++i) {
        circs[nc++] = { tbl.bumpers[i].posPx.x, tbl.bumpers[i].posPx.y, tbl.bumpers[i].radiusPx };
    }
    for (int i = 0; i < tbl.gearCount && nc < (kMaxBumpers + kMaxGears); ++i) {
        circs[nc++] = { tbl.gears[i].centerPx.x, tbl.gears[i].centerPx.y, tbl.gears[i].radiusPx };
    }

    for (int i = 0; i < nc; ++i) {
        for (int j = i + 1; j < nc; ++j) {
            const float gap = std::hypot(circs[j].x - circs[i].x, circs[j].y - circs[i].y) - circs[i].r - circs[j].r;
            if (gap < kMinCircleGapPx) {
                pushWarn(res, { 0.5f * (circs[i].x + circs[j].x), 0.5f * (circs[i].y + circs[j].y) },
                         "BUMPER/GEAR GAP <16PX");
            }
        }
    }

    for (int i = 0; i < nc; ++i) {
        const float cx = circs[i].x, cy = circs[i].y, cr = circs[i].r;
        bool bad = false;
        const float dl = std::min(ptToSegDist(cx, cy, outerL[0], outerL[1]), ptToSegDist(cx, cy, outerL[1], outerL[2])) - cr;
        const float dr = std::min(ptToSegDist(cx, cy, outerR[0], outerR[1]), ptToSegDist(cx, cy, outerR[1], outerR[2])) - cr;
        if (dl < kMinWallGapPx || dr < kMinWallGapPx) {
            pushWarn(res, { cx, cy }, "BUMPER/GEAR PINCHES SIDE WALL");
            bad = true;
        }
        if (!bad) {
            for (int w = 0; w < tbl.wallCount && !bad; ++w) {
                for (int k = 0; k + 1 < tbl.walls[w].count; ++k) {
                    if (ptToSegDist(cx, cy, tbl.walls[w].pts[k], tbl.walls[w].pts[k + 1]) - cr < kMinWallGapPx) {
                        pushWarn(res, { cx, cy }, "BUMPER/GEAR TOO CLOSE TO WALL");
                        bad = true;
                        break;
                    }
                }
            }
        }
        if (!bad) {
            for (int s = 0; s < tbl.slingshotCount && !bad; ++s) {
                for (int e = 0; e < 3; ++e) {
                    const auto& sl = tbl.slingshots[s];
                    if (ptToSegDist(cx, cy, sl.vertsPx[e], sl.vertsPx[(e + 1) % 3]) - cr < kMinWallGapPx) {
                        pushWarn(res, { cx, cy }, "BUMPER/GEAR PINCHES SLINGSHOT");
                        bad = true;
                        break;
                    }
                }
            }
        }
    }

    for (int m = 0; m < tbl.movingObstacleCount; ++m) {
        const auto& mv = tbl.movingObstacles[m];
        const Vec2 mid{ 0.5f * (mv.startPx.x + mv.endPx.x), 0.5f * (mv.startPx.y + mv.endPx.y) };
        for (int i = 0; i < nc; ++i) {
            const float gap = ptToSegDist(circs[i].x, circs[i].y, mv.startPx, mv.endPx) - circs[i].r - mv.radiusPx;
            if (gap < kMinCircleGapPx) {
                pushWarn(res, { circs[i].x, circs[i].y }, "MOVER PINCHES BUMPER/GEAR");
            }
        }
        const float dl = std::min(segToSegDist(mv.startPx, mv.endPx, outerL[0], outerL[1]),
                                  segToSegDist(mv.startPx, mv.endPx, outerL[1], outerL[2])) - mv.radiusPx;
        const float dr = std::min(segToSegDist(mv.startPx, mv.endPx, outerR[0], outerR[1]),
                                  segToSegDist(mv.startPx, mv.endPx, outerR[1], outerR[2])) - mv.radiusPx;
        if (dl < kMinWallGapPx || dr < kMinWallGapPx) {
            pushWarn(res, mid, "MOVER TOO CLOSE TO SIDE WALL");
        }
        for (int w = 0; w < tbl.wallCount; ++w) {
            bool hit = false;
            for (int k = 0; k + 1 < tbl.walls[w].count; ++k) {
                if (segToSegDist(mv.startPx, mv.endPx, tbl.walls[w].pts[k], tbl.walls[w].pts[k + 1]) - mv.radiusPx < kMinWallGapPx) {
                    pushWarn(res, mid, "MOVER PINCHES WALL");
                    hit = true;
                    break;
                }
            }
            if (hit) break;
        }
    }

    if (tbl.hasWarpPair) {
        if (std::hypot(tbl.warpB.x - tbl.warpA.x, tbl.warpB.y - tbl.warpA.y) < 36.0f) {
            pushWarn(res, tbl.warpA, "WARP PORTALS TOO CLOSE (<36PX)");
        }
    }

    return res;
}

size_t encodeCustomTableBinary(const CustomTableSpec& spec, uint8_t* outBuf, size_t maxBytes) {
    if (!outBuf || maxBytes < 24) return 0;
    size_t pos = 0;
    auto pushU8 = [&](uint8_t v) -> bool {
        if (pos >= maxBytes) return false;
        outBuf[pos++] = v;
        return true;
    };

    for (int i = 0; i < 4; ++i) { if (!pushU8(kPnrgMagic[i])) return 0; }
    if (!pushU8(kPnrgFormatVer)) return 0;

    const uint8_t b = (spec.biomeId < static_cast<uint8_t>(BiomeId::Count)) ? spec.biomeId : 0u;
    const uint8_t hm = (spec.heightMode <= 2u) ? spec.heightMode : 1u;
    if (!pushU8(static_cast<uint8_t>((b & 0x0Fu) | ((hm & 0x03u) << 4)))) return 0;
    if (!pushU8(static_cast<uint8_t>(spec.flags & 0x1Fu))) return 0;

    char cleanName[kMaxCustomNameLen + 1]{};
    sanitizeCustomTableName(spec.name, cleanName);
    for (int i = 0; i < kMaxCustomNameLen; ++i) {
        if (!pushU8(static_cast<uint8_t>(cleanName[i]))) return 0;
    }

    const uint8_t nb = std::min<uint8_t>(spec.bumperCount, kMaxCustomBumpers);
    const uint8_t ng = std::min<uint8_t>(spec.gearCount, kMaxCustomGears);
    const uint8_t nm = std::min<uint8_t>(spec.moverCount, kMaxCustomMovers);
    const uint8_t nd = std::min<uint8_t>(spec.dropCount, kMaxCustomDrops);
    const uint8_t nw = std::min<uint8_t>(spec.wallCount, kMaxCustomWalls);
    const uint8_t ns = std::min<uint8_t>(spec.socketCount, kMaxCustomSockets);

    if (!pushU8(static_cast<uint8_t>((nb & 0x0Fu) | ((ng & 0x0Fu) << 4)))) return 0;
    if (!pushU8(static_cast<uint8_t>((nm & 0x0Fu) | ((nd & 0x0Fu) << 4)))) return 0;
    if (!pushU8(static_cast<uint8_t>((nw & 0x0Fu) | ((ns & 0x0Fu) << 4)))) return 0;

    for (uint8_t i = 0; i < nb; ++i) {
        if (!pushU8(spec.bumpers[i].x) || !pushU8(spec.bumpers[i].yHalf) || !pushU8(spec.bumpers[i].isAmber ? 1u : 0u)) return 0;
    }
    for (uint8_t i = 0; i < ng; ++i) {
        if (!pushU8(spec.gears[i].x) || !pushU8(spec.gears[i].yHalf) || !pushU8(spec.gears[i].cw ? 1u : 0u)) return 0;
    }
    for (uint8_t i = 0; i < nm; ++i) {
        if (!pushU8(spec.movers[i].x0) || !pushU8(spec.movers[i].y0Half) ||
            !pushU8(spec.movers[i].x1) || !pushU8(spec.movers[i].y1Half)) return 0;
    }
    for (uint8_t i = 0; i < nd; ++i) {
        if (!pushU8(spec.drops[i].x) || !pushU8(spec.drops[i].yHalf) || !pushU8(spec.drops[i].orient % 3u)) return 0;
    }
    for (uint8_t i = 0; i < nw; ++i) {
        if (!pushU8(spec.walls[i].x0) || !pushU8(spec.walls[i].y0Half) ||
            !pushU8(spec.walls[i].x1) || !pushU8(spec.walls[i].y1Half)) return 0;
    }
    for (uint8_t i = 0; i < ns; ++i) {
        if (!pushU8(spec.sockets[i].x) || !pushU8(spec.sockets[i].yHalf)) return 0;
    }
    if ((spec.flags & kCustomFlagWarpPair) != 0u) {
        if (!pushU8(spec.warpAX) || !pushU8(spec.warpAYHalf) ||
            !pushU8(spec.warpBX) || !pushU8(spec.warpBYHalf)) return 0;
    }
    const uint8_t lk = static_cast<uint8_t>(sanitizeCustomHoleKind(spec.leftPocketKind, HoleKind::Shop));
    const uint8_t rk = static_cast<uint8_t>(sanitizeCustomHoleKind(spec.rightPocketKind, HoleKind::Multiball));
    if (lk != static_cast<uint8_t>(HoleKind::Shop) || rk != static_cast<uint8_t>(HoleKind::Multiball)) {
        if (!pushU8(static_cast<uint8_t>((lk & 0x0Fu) | ((rk & 0x0Fu) << 4)))) return 0;
    }

    const uint16_t crc = core::crc16Pnrg(outBuf, pos);
    if (!pushU8(static_cast<uint8_t>((crc >> 8) & 0xFFu)) || !pushU8(static_cast<uint8_t>(crc & 0xFFu))) return 0;
    return pos;
}

bool decodeCustomTableBinary(const uint8_t* data, size_t len, CustomTableSpec& out) {
    if (!data || len < 24) return false;
    if (std::memcmp(data, kPnrgMagic, 4) != 0) return false;
    if (data[4] != kPnrgFormatVer) return false;

    const uint16_t expCrc = core::crc16Pnrg(data, len - 2);
    const uint16_t gotCrc = static_cast<uint16_t>((static_cast<uint16_t>(data[len - 2]) << 8) | data[len - 1]);
    if (expCrc != gotCrc) return false;

    CustomTableSpec tmp{};
    tmp.biomeId = static_cast<uint8_t>(data[5] & 0x0Fu);
    if (tmp.biomeId >= static_cast<uint8_t>(BiomeId::Count)) tmp.biomeId = 0u;
    tmp.heightMode = static_cast<uint8_t>((data[5] >> 4) & 0x03u);
    if (tmp.heightMode > 2u) tmp.heightMode = 1u;
    tmp.flags = static_cast<uint8_t>(data[6] & 0x1Fu);

    char rawName[kMaxCustomNameLen + 1]{};
    std::memcpy(rawName, data + 7, kMaxCustomNameLen);
    rawName[kMaxCustomNameLen] = '\0';
    sanitizeCustomTableName(rawName, tmp.name);

    tmp.bumperCount = static_cast<uint8_t>(data[19] & 0x0Fu);
    tmp.gearCount   = static_cast<uint8_t>((data[19] >> 4) & 0x0Fu);
    tmp.moverCount  = static_cast<uint8_t>(data[20] & 0x0Fu);
    tmp.dropCount   = static_cast<uint8_t>((data[20] >> 4) & 0x0Fu);
    tmp.wallCount   = static_cast<uint8_t>(data[21] & 0x0Fu);
    tmp.socketCount = static_cast<uint8_t>((data[21] >> 4) & 0x0Fu);

    if (tmp.bumperCount > kMaxCustomBumpers || tmp.gearCount > kMaxCustomGears ||
        tmp.moverCount > kMaxCustomMovers || tmp.dropCount > kMaxCustomDrops ||
        tmp.wallCount > kMaxCustomWalls || tmp.socketCount > kMaxCustomSockets) {
        return false;
    }

    const size_t bodyEnd = len - 2;
    size_t pos = 22;
    auto need = [&](size_t bytes) -> bool { return pos + bytes <= bodyEnd; };
    const uint8_t maxYHalf = static_cast<uint8_t>((customBoardHeightPx(tmp.heightMode) - 122) / 2);
    auto clampX = [](uint8_t x) -> uint8_t { return std::max<uint8_t>(24u, std::min<uint8_t>(214u, x)); };
    auto clampYHalf = [maxYHalf](uint8_t yHalf) -> uint8_t { return std::max<uint8_t>(32u, std::min<uint8_t>(maxYHalf, yHalf)); };

    for (uint8_t i = 0; i < tmp.bumperCount; ++i) {
        if (!need(3)) return false;
        tmp.bumpers[i] = { clampX(data[pos]), clampYHalf(data[pos + 1]), static_cast<uint8_t>(data[pos + 2] ? 1u : 0u) };
        pos += 3;
    }
    for (uint8_t i = 0; i < tmp.gearCount; ++i) {
        if (!need(3)) return false;
        tmp.gears[i] = { clampX(data[pos]), clampYHalf(data[pos + 1]), static_cast<uint8_t>(data[pos + 2] ? 1u : 0u) };
        pos += 3;
    }
    for (uint8_t i = 0; i < tmp.moverCount; ++i) {
        if (!need(4)) return false;
        tmp.movers[i] = { clampX(data[pos]), clampYHalf(data[pos + 1]), clampX(data[pos + 2]), clampYHalf(data[pos + 3]) };
        pos += 4;
    }
    for (uint8_t i = 0; i < tmp.dropCount; ++i) {
        if (!need(3)) return false;
        tmp.drops[i] = { clampX(data[pos]), clampYHalf(data[pos + 1]), static_cast<uint8_t>(data[pos + 2] % 3u) };
        pos += 3;
    }
    for (uint8_t i = 0; i < tmp.wallCount; ++i) {
        if (!need(4)) return false;
        tmp.walls[i] = { clampX(data[pos]), clampYHalf(data[pos + 1]), clampX(data[pos + 2]), clampYHalf(data[pos + 3]) };
        pos += 4;
    }
    for (uint8_t i = 0; i < tmp.socketCount; ++i) {
        if (!need(2)) return false;
        tmp.sockets[i] = { clampX(data[pos]), clampYHalf(data[pos + 1]) };
        pos += 2;
    }
    if ((tmp.flags & kCustomFlagWarpPair) != 0u) {
        if (!need(4)) return false;
        tmp.warpAX = clampX(data[pos]);
        tmp.warpAYHalf = clampYHalf(data[pos + 1]);
        tmp.warpBX = clampX(data[pos + 2]);
        tmp.warpBYHalf = clampYHalf(data[pos + 3]);
        pos += 4;
    }
    tmp.leftPocketKind = static_cast<uint8_t>(HoleKind::Shop);
    tmp.rightPocketKind = static_cast<uint8_t>(HoleKind::Multiball);
    if (pos + 1 == bodyEnd) {
        const uint8_t pktByte = data[pos++];
        tmp.leftPocketKind = static_cast<uint8_t>(sanitizeCustomHoleKind(pktByte & 0x0Fu, HoleKind::Shop));
        tmp.rightPocketKind = static_cast<uint8_t>(sanitizeCustomHoleKind((pktByte >> 4) & 0x0Fu, HoleKind::Multiball));
    }
    if (pos != bodyEnd) return false;

    out = tmp;
    return true;
}

bool saveCustomTableFile(const CustomTableSpec& spec, char* outPath, size_t outPathSize) {
    uint8_t bin[256]{};
    const size_t n = encodeCustomTableBinary(spec, bin, sizeof(bin));
    if (n == 0) return false;

    mkdir("sdmc:/3ds", 0777);
    mkdir(core::kSaveDirPath, 0777);
    mkdir(kCustomTablesDir, 0777);

    char slug[16]{};
    makeSafeSlug(spec.name, slug);
    char path[96]{};
    std::snprintf(path, sizeof(path), "%s/%s.pntbl", kCustomTablesDir, slug);

    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    const size_t written = std::fwrite(bin, 1, n, f);
    std::fclose(f);
    if (written != n) return false;

    if (outPath && outPathSize > 0) {
        std::snprintf(outPath, outPathSize, "%s", path);
    }
    return true;
}

bool loadCustomTableFile(const char* filePath, CustomTableSpec& out) {
    if (!filePath || filePath[0] == '\0') return false;
    FILE* f = std::fopen(filePath, "rb");
    if (!f) return false;
    uint8_t bin[256]{};
    const size_t n = std::fread(bin, 1, sizeof(bin), f);
    std::fclose(f);
    return decodeCustomTableBinary(bin, n, out);
}

int listCustomTableFiles(CustomTableEntry* outList, int maxEntries) {
    if (!outList || maxEntries <= 0) return 0;
    DIR* dir = opendir(kCustomTablesDir);
    if (!dir) return 0;

    int count = 0;
    struct dirent* ent = nullptr;
    while ((ent = readdir(dir)) != nullptr && count < maxEntries) {
        const char* fn = ent->d_name;
        const size_t flen = std::strlen(fn);
        if (flen <= 6 || std::strcmp(fn + flen - 6, ".pntbl") != 0) continue;

        char fullPath[96]{};
        std::snprintf(fullPath, sizeof(fullPath), "%s/%s", kCustomTablesDir, fn);
        CustomTableSpec tmp{};
        if (!loadCustomTableFile(fullPath, tmp)) continue;

        CustomTableEntry& e = outList[count++];
        std::snprintf(e.filePath, sizeof(e.filePath), "%s", fullPath);
        std::snprintf(e.name, sizeof(e.name), "%s", tmp.name);
        e.biomeId = tmp.biomeId;
        e.heightMode = tmp.heightMode;
    }
    closedir(dir);

    std::sort(outList, outList + count, [](const CustomTableEntry& a, const CustomTableEntry& b) {
        return std::strcmp(a.name, b.name) < 0;
    });
    return count;
}

bool deleteCustomTableFile(const char* filePath) {
    if (!filePath || filePath[0] == '\0') return false;
    return std::remove(filePath) == 0;
}

}
