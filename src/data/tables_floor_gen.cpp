#include "data/tables_data.h"

#include <algorithm>
#include <cmath>

namespace data {
namespace {

float pointToSegmentDist(Vec2 p, Vec2 a, Vec2 b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float lenSq = dx * dx + dy * dy;
    if (lenSq < 0.0001f) return std::hypot(p.x - a.x, p.y - a.y);
    const float u = std::max(0.0f, std::min(1.0f, ((p.x - a.x) * dx + (p.y - a.y) * dy) / lenSq));
    return std::hypot(p.x - (a.x + dx * u), p.y - (a.y + dy * u));
}

bool isClearPoint(const TableDef& t, Vec2 p, float minDist) {
    if (p.y > t.funnelTopYPx - 76.0f) return false;
    for (int i = 0; i < t.bumperCount; ++i) {
        if (std::hypot(p.x - t.bumpers[i].posPx.x, p.y - t.bumpers[i].posPx.y) < minDist + t.bumpers[i].radiusPx) return false;
    }
    for (int i = 0; i < t.gearCount; ++i) {
        if (std::hypot(p.x - t.gears[i].centerPx.x, p.y - t.gears[i].centerPx.y) < minDist + t.gears[i].radiusPx) return false;
    }
    for (int i = 0; i < t.holeCount; ++i) {
        if (std::hypot(p.x - t.holes[i].posPx.x, p.y - t.holes[i].posPx.y) < minDist + 14.0f) return false;
    }
    for (int i = 0; i < t.movingObstacleCount; ++i) {
        const auto& mo = t.movingObstacles[i];
        if (pointToSegmentDist(p, mo.startPx, mo.endPx) < minDist + mo.radiusPx + 8.0f) return false;
    }
    if (t.hasWarpPair) {
        if (std::hypot(p.x - t.warpA.x, p.y - t.warpA.y) < minDist + t.warpRadiusPx) return false;
        if (std::hypot(p.x - t.warpB.x, p.y - t.warpB.y) < minDist + t.warpRadiusPx) return false;
    }
    for (int i = 0; i < t.upperFlipperCount; ++i) {
        if (std::hypot(p.x - t.upperFlippers[i].pivotPx.x, p.y - t.upperFlippers[i].pivotPx.y) < minDist + 32.0f) return false;
    }
    for (int w = 6; w < t.wallCount; ++w) {
        const auto& poly = t.walls[w];
        for (int s = 0; s + 1 < poly.count; ++s) {
            if (pointToSegmentDist(p, poly.pts[s], poly.pts[s + 1]) < minDist + 6.0f) return false;
        }
    }
    return true;
}

bool tryApplyAddition(TableDef& t, int kind, int slotHint) {
    const float dy = static_cast<float>(t.boardH - 380);
    const Vec2 centerAnchors[4] = {
        {119.0f, 152.0f},
        {90.0f, 200.0f + dy * 0.45f},
        {148.0f, 200.0f + dy * 0.45f},
        {119.0f, 232.0f + dy * 0.65f}
    };
    const Vec2 vaultAnchors[3] = {
        {119.0f, 146.0f},
        {88.0f, 194.0f + dy * 0.45f},
        {150.0f, 194.0f + dy * 0.45f}
    };
    if (kind == 0 && t.gearCount < kMaxGears) {
        for (int k = 0; k < 4; ++k) {
            const Vec2 p = centerAnchors[(slotHint + k) % 4];
            if (!isClearPoint(t, p, 24.0f)) continue;
            t.gears[t.gearCount++] = {p, 12.0f, ((slotHint + k) & 1) ? -3.4f : 3.4f, 2.0f, 2.0f};
            return true;
        }
    } else if (kind == 1 && !t.hasWarpPair) {
        const float warpY = 222.0f + dy * 0.55f;
        const Vec2 a{46.0f, warpY}, b{192.0f, warpY};
        if (isClearPoint(t, a, 16.0f) && isClearPoint(t, b, 16.0f)) {
            t.hasWarpPair = true; t.warpA = a; t.warpB = b; t.warpRadiusPx = 11.5f;
            return true;
        }
    } else if (kind == 2 && t.bumperCount < kMaxBumpers) {
        for (int k = 0; k < 4; ++k) {
            const Vec2 p = centerAnchors[(slotHint + k) % 4];
            if (!isClearPoint(t, p, 24.0f)) continue;
            t.bumpers[t.bumperCount++] = {p, 12.5f, true};
            return true;
        }
    } else if (kind == 3 && t.holeCount < kMaxHoles) {
        for (int k = 0; k < 3; ++k) {
            const Vec2 p = vaultAnchors[(slotHint + k) % 3];
            if (!isClearPoint(t, p, 22.0f)) continue;
            const float ejX = (p.x < 119.0f) ? 3.2f : -3.2f;
            t.holes[t.holeCount++] = {p, 8.5f, HoleKind::Secret, ejX, 11.5f, p, p, false};
            return true;
        }
    }
    return false;
}

const char* addTagName(int kind) {
    static constexpr const char* kTags[4] = {"+GEAR", "+WARP", "+BUMPER", "+VAULT"};
    return kTags[kind & 3];
}

} // namespace

const char* biomeName(BiomeId id) {
    static constexpr const char* kNames[kBiomeCount] = {
        "ARCADE CRYPT", "CLOCKWORK FOUNDRY", "NEON CASINO", "VOID OBSERVATORY", "COSMIC CORE",
        "SUNKEN REACTOR", "OBSIDIAN VAULT", "PLAGUE WARREN", "FROST SPIRE", "EMBER FURNACE"
    };
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBiomeCount) ? kNames[idx] : kNames[0];
}

const char* biomeShortName(BiomeId id) {
    static constexpr const char* kShort[kBiomeCount] = {
        "CRYPT", "FOUNDRY", "CASINO", "VOID", "COSMIC",
        "REACTOR", "VAULT", "WARREN", "FROST", "FURNACE"
    };
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBiomeCount) ? kShort[idx] : kShort[0];
}

bool isStandardActBiome(BiomeId id) {
    return id != BiomeId::CosmicCore && static_cast<int>(id) < kBiomeCount;
}

BiomeId biomeForFloor(int floorNum) {
    if (floorNum >= 17 && floorNum <= 20) return BiomeId::CosmicCore;
    return static_cast<BiomeId>(((std::max(1, floorNum) - 1) / 4) % kBiomeCount);
}

const TableDef& getTableForBiome(BiomeId id) {
    static const TableDef kTables[kBiomeCount] = {
        detail::buildArcadeCryptTable(), detail::buildClockworkFoundryTable(),
        detail::buildNeonCasinoTable(), detail::buildVoidObservatoryTable(),
        detail::buildCosmicCoreTable(), detail::buildSunkenReactorTable(),
        detail::buildObsidianVaultTable(), detail::buildPlagueWarrenTable(),
        detail::buildFrostSpireTable(), detail::buildEmberFurnaceTable()
    };
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBiomeCount) ? kTables[idx] : kTables[0];
}

const TableDef& getArcadeCryptTable() { return getTableForBiome(BiomeId::ArcadeCrypt); }

const char* floorVariantTag(BiomeId id, int floorInAct, uint8_t variantSeed) {
    if (floorInAct <= 1) return "BASE";
    int primary = static_cast<int>(variantSeed) & 3;
    if (primary == 1 && getTableForBiome(id).hasWarpPair) primary = 2;
    if (floorInAct >= 4) {
        static constexpr const char* kDoubleTags[4] = {"+GEAR+", "+WARP+", "+BMP+", "+VLT+"};
        return kDoubleTags[primary];
    }
    return addTagName(primary);
}

TableDef buildFloorTable(BiomeId id, int floorInAct, uint8_t variantSeed, const char** outTag) {
    TableDef t = getTableForBiome(id);
    if (floorInAct <= 1) {
        if (outTag) *outTag = "BASE";
        return t;
    }
    const int count = (floorInAct >= 4) ? 2 : 1;
    int firstKind = static_cast<int>(variantSeed) & 3;
    int appliedKind = firstKind;
    for (int step = 0; step < count; ++step) {
        const int startK = (firstKind + step * 2) & 3;
        for (int off = 0; off < 4; ++off) {
            const int k = (startK + off) & 3;
            if (tryApplyAddition(t, k, static_cast<int>(variantSeed >> 2) + step)) {
                if (step == 0) appliedKind = k;
                break;
            }
        }
    }
    if (outTag) *outTag = addTagName(appliedKind);
    return t;
}

} // namespace data

