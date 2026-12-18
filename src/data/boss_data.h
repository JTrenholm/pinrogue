#pragma once

#include <cstdint>

namespace data {

enum class BossId : uint8_t {
    ClockworkMechBeast = 0,
    VoltSentinel,
    TinWardenMega,
    Count
};

enum class BossMovePattern : uint8_t {
    PendulumSweep = 0,
    FigureEight,
    WardenPatrol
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
    uint8_t spriteKind = 0; // 0=MechBeast, 1=VoltSentinel, 2=TinWarden
};

inline constexpr int kBossCatalogCount = static_cast<int>(BossId::Count);

inline constexpr BossDef kBossCatalog[kBossCatalogCount] = {
    {
        BossId::ClockworkMechBeast, "MECH-BEAST", "CLOCKWORK STALKER",
        false, 540, 160, 19.0f, 119.0f, 132.0f, 58.0f, 18.0f, 1.30f,
        BossMovePattern::PendulumSweep,
        BossAttackKind::ChargedBarrier, BossAttackKind::MinionWave,
        6.2f, 1.15f, 12, 0, 0
    },
    {
        BossId::VoltSentinel, "VOLT SENTINEL", "ARC WARDEN",
        false, 480, 150, 18.0f, 119.0f, 124.0f, 64.0f, 26.0f, 1.65f,
        BossMovePattern::FigureEight,
        BossAttackKind::FlipperJamPulse, BossAttackKind::ChargedBarrier,
        5.8f, 1.20f, 14, 0, 1
    },
    {
        BossId::TinWardenMega, "TIN WARDEN", "CRYPT MEGA BOSS",
        true, 950, 220, 22.0f, 119.0f, 128.0f, 62.0f, 20.0f, 1.45f,
        BossMovePattern::WardenPatrol,
        BossAttackKind::IronGateSweep, BossAttackKind::MinionWave,
        5.2f, 1.10f, 28, 3, 2
    }
};

inline const BossDef& getBossDef(BossId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBossCatalogCount) ? kBossCatalog[idx] : kBossCatalog[0];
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
