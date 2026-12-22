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
            const float ejX = (p.x < 119.0f) ? 1.6f : -1.6f;
            t.holes[t.holeCount++] = {p, 8.5f, HoleKind::Secret, ejX, -5.2f, p, p, false};
            return true;
        }
    }
    return false;
}

const char* addTagName(int kind) {
    static constexpr const char* kTags[4] = {"+GEAR", "+WARP", "+BUMPER", "+VAULT"};
    return kTags[kind & 3];
}

}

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

TableDef buildFloorTable(BiomeId id, int floorInAct, uint8_t variantSeed, const char** outTag,
                          uint32_t runSeed, int floorNum) {
    TableDef t = getTableForBiome(id);
    if (runSeed != 0u && floorNum > 0) {
        static constexpr HoleKind kFloorTopHolePool[5] = {
            HoleKind::Shop, HoleKind::Overcharge, HoleKind::Bounty, HoleKind::Warp, HoleKind::Secret
        };
        uint32_t h = runSeed ^ (static_cast<uint32_t>(floorNum) * 2654435761u);
        h ^= h >> 16;
        h *= 0x7feb352du;
        h ^= h >> 15;
        const HoleKind pick = kFloorTopHolePool[h % 5u];
        for (int i = 0; i < t.holeCount; ++i) {
            if (t.holes[i].kind != HoleKind::Multiball && t.holes[i].kind != HoleKind::Dive) {
                t.holes[i].kind = pick;
                break;
            }
        }
    }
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

TableDef buildVaultLockTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::ObsidianVault, "VAULT LOCK", 380);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.walls[0] = t.walls[4];
    t.walls[1] = t.walls[5];
    t.wallCount = 2;
    t.rolloverCount = 0;
    t.dropTargetCount = 0;
    t.holeCount = 0;
    t.rampCount = 0;
    t.gearCount = 0;
    t.movingObstacleCount = 0;
    t.upperFlipperCount = 0;
    t.socketCount = 0;
    t.hasWarpPair = false;
    t.spinner = { {0.0f, 0.0f}, 0.0f, 0.0f };
    t.bumperCount = 2;
    t.bumpers[0] = { {42.0f, 178.0f}, 12.0f, true };
    t.bumpers[1] = { {196.0f, 178.0f}, 12.0f, true };
    t.posts[2] = { {28.0f, 118.0f}, 3.5f, true };
    t.posts[3] = { {210.0f, 118.0f}, 3.5f, true };
    t.postCount = 4;
    t.ledCount = 5;
    t.leds[0] = {119.0f, 298.0f}; t.ledRoles[0] = LedRole::ComboLadder;    t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f}; t.ledRoles[1] = LedRole::ComboLadder;    t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 242.0f}; t.ledRoles[2] = LedRole::ComboLadder;    t.ledArgs[2] = 6;
    t.leds[3] = {119.0f, 192.0f}; t.ledRoles[3] = LedRole::ComboLadder;    t.ledArgs[3] = 8;
    t.leds[4] = {119.0f, 344.0f}; t.ledRoles[4] = LedRole::BallSaveShield; t.ledArgs[4] = 0;
    return t;
}

TableDef buildSiegeArenaTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::PlagueWarren, "SWARM GALLERY", 380);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.walls[0] = t.walls[4];
    t.walls[1] = t.walls[5];
    t.walls[2].count = 3;
    t.walls[2].pts[0] = {6.0f, 118.0f};
    t.walls[2].pts[1] = {30.0f, 152.0f};
    t.walls[2].pts[2] = {6.0f, 188.0f};
    t.walls[3].count = 3;
    t.walls[3].pts[0] = {232.0f, 118.0f};
    t.walls[3].pts[1] = {208.0f, 152.0f};
    t.walls[3].pts[2] = {232.0f, 188.0f};
    t.wallCount = 4;
    t.rolloverCount = 0;
    t.dropTargetCount = 0;
    t.holeCount = 0;
    t.rampCount = 0;
    t.gearCount = 0;
    t.movingObstacleCount = 0;
    t.upperFlipperCount = 0;
    t.socketCount = 0;
    t.hasWarpPair = false;
    t.bumperCount = 0;
    t.spinner = { {119.0f, 212.0f}, 16.0f, 6.0f };
    t.posts[2] = { {96.0f, 212.0f}, 3.5f, true };
    t.posts[3] = { {142.0f, 212.0f}, 3.5f, true };
    t.postCount = 4;
    t.ledCount = 5;
    t.leds[0] = {119.0f, 298.0f}; t.ledRoles[0] = LedRole::ComboLadder;    t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f}; t.ledRoles[1] = LedRole::ComboLadder;    t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 244.0f}; t.ledRoles[2] = LedRole::SpinnerLane;    t.ledArgs[2] = 0;
    t.leds[3] = {119.0f, 182.0f}; t.ledRoles[3] = LedRole::ComboLadder;    t.ledArgs[3] = 6;
    t.leds[4] = {119.0f, 344.0f}; t.ledRoles[4] = LedRole::BallSaveShield; t.ledArgs[4] = 0;
    return t;
}

TableDef buildGauntletTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::EmberFurnace, "DREAD GAUNTLET", 380);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.walls[0] = t.walls[4];
    t.walls[1] = t.walls[5];
    t.walls[2].count = 2;
    t.walls[2].pts[0] = {6.0f, 186.0f};
    t.walls[2].pts[1] = {26.0f, 222.0f};
    t.walls[3].count = 2;
    t.walls[3].pts[0] = {232.0f, 186.0f};
    t.walls[3].pts[1] = {212.0f, 222.0f};
    t.wallCount = 4;
    t.rolloverCount = 0;
    t.dropTargetCount = 0;
    t.holeCount = 0;
    t.rampCount = 0;
    t.gearCount = 0;
    t.movingObstacleCount = 0;
    t.upperFlipperCount = 0;
    t.socketCount = 0;
    t.hasWarpPair = false;
    t.spinner = { {0.0f, 0.0f}, 0.0f, 0.0f };
    t.bumperCount = 4;
    t.bumpers[0] = { {62.0f, 100.0f}, 12.5f, true };
    t.bumpers[1] = { {176.0f, 100.0f}, 12.5f, true };
    t.bumpers[2] = { {56.0f, 168.0f}, 12.5f, false };
    t.bumpers[3] = { {182.0f, 168.0f}, 12.5f, false };
    t.posts[2] = { {26.0f, 222.0f}, 3.5f, true };
    t.posts[3] = { {212.0f, 222.0f}, 3.5f, true };
    t.postCount = 4;
    t.ledCount = 5;
    t.leds[0] = {119.0f, 298.0f}; t.ledRoles[0] = LedRole::ComboLadder;    t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f}; t.ledRoles[1] = LedRole::ComboLadder;    t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 242.0f}; t.ledRoles[2] = LedRole::ComboLadder;    t.ledArgs[2] = 6;
    t.leds[3] = {119.0f, 192.0f}; t.ledRoles[3] = LedRole::ComboLadder;    t.ledArgs[3] = 8;
    t.leds[4] = {119.0f, 344.0f}; t.ledRoles[4] = LedRole::BallSaveShield; t.ledArgs[4] = 0;
    return t;
}

}
