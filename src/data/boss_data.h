#pragma once

#include <cstdint>

#include "data/tables_data.h"

namespace data {

enum class BossId : uint8_t {
    // Existing 7 (sprites.t3x spriteKind 0..6)
    ClockworkMechBeast = 0,
    VoltSentinel,
    TinWardenMega,
    BrassLeviathanMega,
    CroupierMega,
    AstralWeaverMega,
    CosmicCoreFinal,
    // 6 New Floor Bosses (content.t3x 0..5 -> spriteKind 7..12)
    HiveMatriarch,
    MirrorTwins,
    IronBastion,
    SiphonLeech,
    MortarRig,
    PhantomWeaver,
    // 5 New Biome Mega Bosses (content.t3x 6..10 -> spriteKind 13..17)
    ReactorKrakenMega,
    VaultGolemMega,
    PlagueBroodMega,
    GlacierColossusMega,
    FurnaceTitanMega,
    Count
};

enum class BossMovePattern : uint8_t {
    PendulumSweep = 0,
    FigureEight,
    WardenPatrol,
    WarpBlink,
    OrbitSplit,
    StationaryTurret
};

enum class BossAttackKind : uint8_t {
    ChargedBarrier = 0,
    MinionWave,
    FlipperJamPulse,
    IronGateSweep,
    SiphonDrain,
    MortarBarrage,
    ShieldPlates
};

enum class FloorEncounterKind : uint8_t {
    StandardBoss = 0,
    MegaBoss,
    FinalBoss,
    SurvivalGauntlet,
    VaultHeist,
    MinionSiege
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
    uint8_t spriteKind = 0; // 0..6 = sprites.t3x; 7..17 = content.t3x (spriteKind - 7)
};

inline constexpr int kBossCatalogCount = static_cast<int>(BossId::Count);

inline constexpr BossDef kBossCatalog[kBossCatalogCount] = {
    // --- EXISTING 7 (spriteKind 0..6 -> sprites.t3x) ---
    {
        BossId::ClockworkMechBeast, "MECH-BEAST", "CLOCKWORK STALKER",
        false, false, 560, 165, 19.0f, 119.0f, 132.0f, 58.0f, 18.0f, 1.30f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::ChargedBarrier, BossAttackKind::MinionWave,
        6.2f, 1.15f, 12, 0, 0
    },
    {
        BossId::VoltSentinel, "VOLT SENTINEL", "ARC WARDEN",
        false, false, 500, 155, 18.0f, 119.0f, 124.0f, 64.0f, 26.0f, 1.65f,
        BossMovePattern::FigureEight,
        BossAttackKind::FlipperJamPulse, BossAttackKind::ChargedBarrier,
        5.8f, 1.20f, 14, 0, 1
    },
    {
        BossId::TinWardenMega, "TIN WARDEN", "CRYPT MEGA BOSS",
        true, false, 1020, 205, 22.0f, 119.0f, 128.0f, 62.0f, 20.0f, 1.45f,
        BossMovePattern::WardenPatrol,
        BossAttackKind::IronGateSweep, BossAttackKind::MinionWave,
        5.1f, 1.08f, 28, 3, 2
    },
    {
        BossId::BrassLeviathanMega, "BRASS TITAN", "FOUNDRY MEGA BOSS",
        true, false, 1180, 195, 23.0f, 119.0f, 126.0f, 58.0f, 18.0f, 1.35f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::IronGateSweep, BossAttackKind::ChargedBarrier,
        4.9f, 1.05f, 34, 4, 3
    },
    {
        BossId::CroupierMega, "CROUPIER", "CASINO MEGA BOSS",
        true, false, 1280, 185, 22.0f, 119.0f, 128.0f, 64.0f, 26.0f, 1.60f,
        BossMovePattern::FigureEight,
        BossAttackKind::FlipperJamPulse, BossAttackKind::MinionWave,
        4.8f, 1.00f, 38, 5, 4
    },
    {
        BossId::AstralWeaverMega, "ASTRAL WEAVER", "VOID MEGA BOSS",
        true, false, 1420, 180, 22.0f, 64.0f, 118.0f, 55.0f, 18.0f, 1.50f,
        BossMovePattern::WarpBlink,
        BossAttackKind::ChargedBarrier, BossAttackKind::FlipperJamPulse,
        4.6f, 0.98f, 44, 6, 5
    },
    {
        BossId::CosmicCoreFinal, "COSMIC CORE", "3-STAGE FINAL BOSS",
        true, true, 1950, 195, 24.0f, 119.0f, 122.0f, 56.0f, 22.0f, 1.55f,
        BossMovePattern::FigureEight,
        BossAttackKind::ChargedBarrier, BossAttackKind::IronGateSweep,
        4.3f, 0.95f, 80, 12, 6
    },

    // --- 6 NEW FLOOR BOSSES (spriteKind 7..12 -> content.t3x 0..5) ---
    {
        BossId::HiveMatriarch, "HIVE MATRIARCH", "SWARM BROOD QUEEN",
        false, false, 530, 160, 20.0f, 119.0f, 126.0f, 52.0f, 16.0f, 1.25f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::MinionWave, BossAttackKind::ChargedBarrier,
        5.4f, 1.10f, 14, 0, 7
    },
    {
        BossId::MirrorTwins, "MIRROR TWINS", "PHASED DUO CORE",
        false, false, 520, 160, 18.0f, 119.0f, 124.0f, 68.0f, 24.0f, 1.70f,
        BossMovePattern::OrbitSplit,
        BossAttackKind::FlipperJamPulse, BossAttackKind::ChargedBarrier,
        5.6f, 1.12f, 15, 0, 8
    },
    {
        BossId::IronBastion, "IRON BASTION", "ARMORED CITADEL",
        false, false, 640, 175, 21.0f, 119.0f, 134.0f, 38.0f, 10.0f, 0.95f,
        BossMovePattern::WardenPatrol,
        BossAttackKind::ShieldPlates, BossAttackKind::IronGateSweep,
        5.8f, 1.15f, 16, 0, 9
    },
    {
        BossId::SiphonLeech, "SIPHON LEECH", "GREED DRAINER",
        false, false, 510, 155, 19.0f, 119.0f, 130.0f, 54.0f, 22.0f, 1.45f,
        BossMovePattern::FigureEight,
        BossAttackKind::SiphonDrain, BossAttackKind::MinionWave,
        5.5f, 1.10f, 15, 0, 10
    },
    {
        BossId::MortarRig, "MORTAR RIG", "SIEGE TURRET",
        false, false, 590, 165, 20.0f, 119.0f, 116.0f, 26.0f, 6.0f, 0.80f,
        BossMovePattern::StationaryTurret,
        BossAttackKind::MortarBarrage, BossAttackKind::ChargedBarrier,
        5.0f, 1.08f, 15, 0, 11
    },
    {
        BossId::PhantomWeaver, "PHANTOM WEAVER", "BLINKING SPECTER",
        false, false, 470, 150, 18.0f, 66.0f, 120.0f, 54.0f, 18.0f, 1.55f,
        BossMovePattern::WarpBlink,
        BossAttackKind::FlipperJamPulse, BossAttackKind::MinionWave,
        5.3f, 1.05f, 16, 0, 12
    },

    // --- 5 NEW BIOME MEGA BOSSES (spriteKind 13..17 -> content.t3x 6..10) ---
    {
        BossId::ReactorKrakenMega, "REACTOR KRAKEN", "REACTOR MEGA BOSS",
        true, false, 1220, 190, 23.0f, 119.0f, 126.0f, 60.0f, 20.0f, 1.42f,
        BossMovePattern::FigureEight,
        BossAttackKind::SiphonDrain, BossAttackKind::ChargedBarrier,
        4.9f, 1.04f, 36, 4, 13
    },
    {
        BossId::VaultGolemMega, "VAULT GOLEM", "VAULT MEGA BOSS",
        true, false, 1360, 195, 23.0f, 119.0f, 130.0f, 44.0f, 14.0f, 1.10f,
        BossMovePattern::WardenPatrol,
        BossAttackKind::ShieldPlates, BossAttackKind::IronGateSweep,
        5.0f, 1.05f, 40, 5, 14
    },
    {
        BossId::PlagueBroodMega, "PLAGUE BROOD", "WARREN MEGA BOSS",
        true, false, 1200, 190, 22.0f, 119.0f, 126.0f, 58.0f, 22.0f, 1.52f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::MinionWave, BossAttackKind::MortarBarrage,
        4.6f, 1.02f, 38, 5, 15
    },
    {
        BossId::GlacierColossusMega, "GLACIER TITAN", "FROST MEGA BOSS",
        true, false, 1320, 185, 23.0f, 119.0f, 124.0f, 56.0f, 18.0f, 1.38f,
        BossMovePattern::WarpBlink,
        BossAttackKind::ChargedBarrier, BossAttackKind::FlipperJamPulse,
        4.8f, 1.02f, 42, 5, 16
    },
    {
        BossId::FurnaceTitanMega, "FURNACE TITAN", "FURNACE MEGA BOSS",
        true, false, 1450, 195, 24.0f, 119.0f, 126.0f, 52.0f, 16.0f, 1.32f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::MortarBarrage, BossAttackKind::IronGateSweep,
        4.6f, 1.00f, 46, 6, 17
    }
};

inline constexpr int kFloorBossPoolCount = 8;
inline constexpr BossId kFloorBossPool[kFloorBossPoolCount] = {
    BossId::ClockworkMechBeast,
    BossId::VoltSentinel,
    BossId::HiveMatriarch,
    BossId::MirrorTwins,
    BossId::IronBastion,
    BossId::SiphonLeech,
    BossId::MortarRig,
    BossId::PhantomWeaver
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
        case BiomeId::SunkenReactor:    return BossId::ReactorKrakenMega;
        case BiomeId::ObsidianVault:    return BossId::VaultGolemMega;
        case BiomeId::PlagueWarren:     return BossId::PlagueBroodMega;
        case BiomeId::FrostSpire:       return BossId::GlacierColossusMega;
        case BiomeId::EmberFurnace:     return BossId::FurnaceTitanMega;
        default:                        return BossId::TinWardenMega;
    }
}

inline BossId pickRandomizedFloorBoss(uint32_t seed, int floorNum, uint32_t usedBossMask) {
    BossId avail[kFloorBossPoolCount]{};
    int count = 0;
    for (int i = 0; i < kFloorBossPoolCount; ++i) {
        const uint32_t bit = 1u << static_cast<uint8_t>(kFloorBossPool[i]);
        if ((usedBossMask & bit) == 0u) avail[count++] = kFloorBossPool[i];
    }
    if (count == 0) {
        for (int i = 0; i < kFloorBossPoolCount; ++i) avail[count++] = kFloorBossPool[i];
    }
    const uint32_t h = (seed ^ (static_cast<uint32_t>(floorNum) * 2654435761u)) * 2246822519u;
    return avail[h % static_cast<uint32_t>(count)];
}

inline BossId bossIdForFloorAndBiome(int floorNum, BiomeId biome,
                                     uint32_t seed = 0x50494E31u, uint32_t usedBossMask = 0u) {
    if (floorNum >= 20 && (floorNum % 20) == 0) return BossId::CosmicCoreFinal;
    if (floorNum > 0 && (floorNum % 4) == 0) return megaBossForBiome(biome);
    return pickRandomizedFloorBoss(seed, floorNum, usedBossMask);
}

inline FloorEncounterKind encounterKindForFloor(int floorNum, uint32_t seed) {
    if (floorNum >= 20 && (floorNum % 20) == 0) return FloorEncounterKind::FinalBoss;
    if (floorNum > 0 && (floorNum % 4) == 0) return FloorEncounterKind::MegaBoss;
    if ((floorNum % 2) == 0) return FloorEncounterKind::StandardBoss;
    // Odd floors: Floor 1 is always a crisp Standard Boss intro; later odd floors roll encounters
    if (floorNum <= 1) return FloorEncounterKind::StandardBoss;
    const uint32_t r = ((seed ^ static_cast<uint32_t>(floorNum * 977)) * 1664525u + 1013904223u) >> 16;
    switch (r % 4u) {
        case 0u: return FloorEncounterKind::SurvivalGauntlet;
        case 1u: return FloorEncounterKind::VaultHeist;
        case 2u: return FloorEncounterKind::MinionSiege;
        default: return FloorEncounterKind::StandardBoss;
    }
}

inline const char* encounterKindName(FloorEncounterKind k) {
    switch (k) {
        case FloorEncounterKind::StandardBoss:     return "FLOOR BOSS";
        case FloorEncounterKind::MegaBoss:         return "MEGA BOSS";
        case FloorEncounterKind::FinalBoss:        return "FINAL BOSS";
        case FloorEncounterKind::SurvivalGauntlet: return "SURVIVAL 45S";
        case FloorEncounterKind::VaultHeist:       return "VAULT HEIST";
        case FloorEncounterKind::MinionSiege:      return "MINION SIEGE";
    }
    return "FLOOR BOSS";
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
    { FloorMutatorId::StandardCrypt,      "CRYPT HALL",  "BALANCED BOARD",      1.00f, 1.00f, 1.00f, 1.00f, 1.00f, false },
    { FloorMutatorId::LowGravity,         "LOW GRAVITY", "FLOATY / +15% XP",    0.82f, 0.92f, 1.15f, 1.00f, 1.00f, false },
    { FloorMutatorId::OverclockedBumpers, "ARC SURGE",   "HOT BUMPERS +25% XP", 1.04f, 1.22f, 1.25f, 1.00f, 1.10f, false },
    { FloorMutatorId::GildedVault,        "GOLD VAULT",  "+40% COINS / +DREAD", 1.05f, 1.05f, 0.95f, 1.40f, 1.25f, false },
    { FloorMutatorId::RisingDread,        "DREAD CRYPT", "FAST BOSS / +35% XP", 1.08f, 1.10f, 1.35f, 1.20f, 1.45f, false },
    { FloorMutatorId::TwinKickbacks,      "SAFE HAVEN",  "DUAL KICKBACKS",      0.98f, 1.00f, 0.90f, 1.00f, 0.90f, true  }
};

inline const FloorMutatorDef& getFloorMutatorDef(FloorMutatorId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kFloorMutatorCount) ? kFloorMutators[idx] : kFloorMutators[0];
}

} // namespace data
