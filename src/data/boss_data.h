#pragma once

#include <cstdint>

#include "data/tables_data.h"

namespace data {

enum class BossId : uint8_t {
    ClockworkMechBeast = 0,
    VoltSentinel,
    TinWardenMega,
    BrassLeviathanMega,
    CroupierMega,
    AstralWeaverMega,
    CosmicCoreFinal,
    Count
};

enum class BossMovePattern : uint8_t {
    PendulumSweep = 0,
    FigureEight,
    WardenPatrol,
    WarpBlink
};

enum class BossAttackKind : uint8_t {
    ChargedBarrier = 0,
    MinionWave,
    FlipperJamPulse,
    IronGateSweep
};

struct BossDef {
    BossId id = BossId::ClockworkMechBeast;
    const char* name = "";
    const char* subtitle = "";
    bool isMegaBoss = false;
    bool isFinalBoss = false;
    int baseHp = 300;
    int hpPerFloor = 90;
    float radiusPx = 19.0f;
    float homeXPx = 119.0f;
    float homeYPx = 128.0f;
    float moveAmpXPx = 56.0f;
    float moveAmpYPx = 22.0f;
    float moveSpeed = 1.35f;
    BossMovePattern pattern = BossMovePattern::PendulumSweep;
    BossAttackKind primaryAttack = BossAttackKind::ChargedBarrier;
    BossAttackKind secondaryAttack = BossAttackKind::MinionWave;
    float attackCooldownSec = 6.5f;
    float telegraphSec = 1.15f;
    int rewardLegendTokens = 12;
    int rewardCosmicShards = 0;
    uint8_t spriteKind = 0; // 0=MechBeast, 1=Sentinel, 2=TinWarden, 3=Leviathan, 4=Croupier, 5=Weaver, 6=CosmicCore
};

inline constexpr int kBossCatalogCount = static_cast<int>(BossId::Count);

inline constexpr BossDef kBossCatalog[kBossCatalogCount] = {
    {
        BossId::ClockworkMechBeast, "MECH-BEAST", "CLOCKWORK STALKER",
        false, false, 540, 160, 19.0f, 119.0f, 132.0f, 58.0f, 18.0f, 1.30f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::ChargedBarrier, BossAttackKind::MinionWave,
        6.2f, 1.15f, 12, 0, 0
    },
    {
        BossId::VoltSentinel, "VOLT SENTINEL", "ARC WARDEN",
        false, false, 480, 150, 18.0f, 119.0f, 124.0f, 64.0f, 26.0f, 1.65f,
        BossMovePattern::FigureEight,
        BossAttackKind::FlipperJamPulse, BossAttackKind::ChargedBarrier,
        5.8f, 1.20f, 14, 0, 1
    },
    {
        BossId::TinWardenMega, "TIN WARDEN", "CRYPT MEGA BOSS",
        true, false, 950, 200, 22.0f, 119.0f, 128.0f, 62.0f, 20.0f, 1.45f,
        BossMovePattern::WardenPatrol,
        BossAttackKind::IronGateSweep, BossAttackKind::MinionWave,
        5.2f, 1.10f, 28, 3, 2
    },
    {
        BossId::BrassLeviathanMega, "BRASS TITAN", "FOUNDRY MEGA BOSS",
        true, false, 1150, 190, 23.0f, 119.0f, 126.0f, 58.0f, 18.0f, 1.35f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::IronGateSweep, BossAttackKind::ChargedBarrier,
        4.9f, 1.05f, 36, 4, 3
    },
    {
        BossId::CroupierMega, "CROUPIER", "CASINO MEGA BOSS",
        true, false, 1280, 180, 22.0f, 119.0f, 128.0f, 64.0f, 26.0f, 1.60f,
        BossMovePattern::FigureEight,
        BossAttackKind::FlipperJamPulse, BossAttackKind::MinionWave,
        4.8f, 1.00f, 44, 5, 4
    },
    {
        BossId::AstralWeaverMega, "ASTRAL WEAVER", "VOID MEGA BOSS",
        true, false, 1420, 175, 22.0f, 64.0f, 118.0f, 55.0f, 18.0f, 1.50f,
        BossMovePattern::WarpBlink,
        BossAttackKind::ChargedBarrier, BossAttackKind::FlipperJamPulse,
        4.6f, 0.98f, 52, 6, 5
    },
    {
        BossId::CosmicCoreFinal, "COSMIC CORE", "3-STAGE FINAL BOSS",
        true, true, 1850, 190, 24.0f, 119.0f, 122.0f, 56.0f, 22.0f, 1.55f,
        BossMovePattern::FigureEight,
        BossAttackKind::ChargedBarrier, BossAttackKind::IronGateSweep,
        4.4f, 0.95f, 80, 12, 6
    }
};

inline const BossDef& getBossDef(BossId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBossCatalogCount) ? kBossCatalog[idx] : kBossCatalog[0];
}

inline BossId megaBossForBiome(BiomeId biome) {
    switch (biome) {
        case BiomeId::ArcadeCrypt:      return BossId::TinWardenMega;
        case BiomeId::ClockworkFoundry: return BossId::BrassLeviathanMega;
        case BiomeId::NeonCasino:       return BossId::CroupierMega;
        case BiomeId::VoidObservatory:  return BossId::AstralWeaverMega;
        case BiomeId::CosmicCore:       return BossId::CosmicCoreFinal;
        case BiomeId::SunkenReactor:    return BossId::BrassLeviathanMega;
        case BiomeId::ObsidianVault:    return BossId::TinWardenMega;
        case BiomeId::PlagueWarren:     return BossId::CroupierMega;
        case BiomeId::FrostSpire:       return BossId::AstralWeaverMega;
        case BiomeId::EmberFurnace:     return BossId::BrassLeviathanMega;
        default:                        return BossId::TinWardenMega;
    }
}

inline BossId bossIdForFloorAndBiome(int floorNum, BiomeId biome) {
    if (floorNum >= 20 && (floorNum % 20) == 0) return BossId::CosmicCoreFinal;
    if (floorNum > 0 && (floorNum % 4) == 0) return megaBossForBiome(biome);
    return ((floorNum % 2) == 1) ? BossId::ClockworkMechBeast : BossId::VoltSentinel;
}

// Modular Floor Mutators used by the 2-Board Roulette & Hard/Infinite Modes
enum class FloorMutatorId : uint8_t {
    StandardCrypt = 0,
    LowGravity,
    OverclockedBumpers,
    GildedVault,
    RisingDread,
    TwinKickbacks,
    Count
};

struct FloorMutatorDef {
    FloorMutatorId id = FloorMutatorId::StandardCrypt;
    const char* name = "";
    const char* summary = "";
    float gravityScale = 1.0f;
    float bumperImpulseScale = 1.0f;
    float xpMult = 1.0f;
    float coinMult = 1.0f;
    float dreadRateMult = 1.0f;
    bool armBothKickbacks = false;
};

inline constexpr int kFloorMutatorCount = static_cast<int>(FloorMutatorId::Count);

inline constexpr FloorMutatorDef kFloorMutators[kFloorMutatorCount] = {
    { FloorMutatorId::StandardCrypt,      "CRYPT HALL",   "BALANCED BOARD",       1.00f, 1.00f, 1.00f, 1.00f, 1.00f, false },
    { FloorMutatorId::LowGravity,         "LOW GRAVITY",  "FLOATY / +15% XP",     0.82f, 0.92f, 1.15f, 1.00f, 1.00f, false },
    { FloorMutatorId::OverclockedBumpers, "ARC SURGE",    "HOT BUMPERS +25% XP",  1.04f, 1.22f, 1.25f, 1.00f, 1.10f, false },
    { FloorMutatorId::GildedVault,        "GOLD VAULT",   "+50% COINS / +DREAD",  1.05f, 1.05f, 0.95f, 1.50f, 1.25f, false },
    { FloorMutatorId::RisingDread,        "DREAD CRYPT",  "FAST BOSS / +35% XP",  1.08f, 1.10f, 1.35f, 1.25f, 1.45f, false },
    { FloorMutatorId::TwinKickbacks,      "SAFE HAVEN",   "DUAL KICKBACKS",       0.98f, 1.00f, 0.90f, 1.00f, 0.90f, true  }
};

inline const FloorMutatorDef& getFloorMutatorDef(FloorMutatorId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kFloorMutatorCount) ? kFloorMutators[idx] : kFloorMutators[0];
}

} // namespace data
