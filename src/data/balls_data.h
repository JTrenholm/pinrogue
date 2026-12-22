#pragma once

#include <cstdint>

namespace data {

enum class StarterBallId : uint8_t {
    Steel = 0,
    Ironclad,
    Feather,
    VoltCore,
    Gilded,
    TwinSplit,
    Obsidian,
    Vampire,
    Magneto,
    Plasma,
    Gambler,
    Reaper,
    Sovereign,
    Antimatter,
    ChronoGlass,
    Bloodstar,
    Ricochet,
    Merchant,
    Alchemist,
    Architect,
    Juggernaut,
    Phantom,
    Voidwalker,
    Overdrive,
    Rainbow,
    Cluster,
    Count
};

enum class BallGimmick : uint8_t {
    None = 0,
    ObsidianCursedCrit,
    VampireHullHeal,
    MagnetoTargetSteer,
    PlasmaSpeedAoE,
    GamblerLaunchRoll,
    ReaperSacrificeDmg,
    SovereignSynergyBoost,
    AntimatterBarrierPhase,
    ChronoSlowDread,
    BloodstarCurseCrit,
    RicochetComboDouble,
    MerchantCoinPower,
    AlchemistEcho,
    ArchitectStarterPieces,
    JuggernautDreadFury,
    PhantomFloorRescue,
    VoidwalkerPortalMaster,
    OverdriveRampAccel,
    RainbowChaos,
    ClusterFiveBall
};

struct StarterBallDef {
    StarterBallId id = StarterBallId::Steel;
    const char* name = "STEEL";
    const char* tagLine = "BALANCED DEFAULT";
    uint8_t visualBallType = 0;
    float gravityScale = 1.0f;
    float densityScale = 1.0f;
    float restitutionDelta = 0.0f;
    float frictionScale = 1.0f;
    float bossDmgMult = 1.0f;
    float comboWindowScale = 1.0f;
    float coinYieldMult = 1.0f;
    bool piercesMinions = false;
    bool spawnsMiniCompanion = false;
    uint8_t chainEveryNHits = 0;
    uint8_t holdDrainCoinsPerSec = 0;
    int unlockTokens = 0;
    const char* unlockHint = "DEFAULT BALL";
    bool hardOnly = false;
    int16_t contentSpriteIdx = -1;
    BallGimmick gimmick = BallGimmick::None;
};

inline constexpr int kStarterBallCount = static_cast<int>(StarterBallId::Count);

inline constexpr StarterBallDef kStarterBalls[kStarterBallCount] = {

    {
        StarterBallId::Steel, "STEEL", "BALANCED 1.0X DMG",
        0, 1.00f, 1.00f,  0.00f, 1.00f, 1.00f, 1.00f, 1.00f,
        false, false, 0, 0, 0, "STARTER BALL",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::Ironclad, "IRONCLAD", "HEAVY +55% BOSS DMG",
        2, 1.16f, 1.32f, -0.05f, 0.95f, 1.55f, 0.90f, 1.00f,
        true, false, 0, 0, 0, "TRIAL: SHATTER 25 BARRIERS",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::Feather, "FEATHER", "LIGHT +25% COMBO WIN",
        0, 0.80f, 0.78f,  0.05f, 0.90f, 0.82f, 1.25f, 1.00f,
        false, false, 0, 0, 0, "TRIAL: CLEAR F4 MEGA BOSS",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::VoltCore, "VOLT CORE", "FAST + ARC EVERY 4TH",
        1, 1.02f, 0.92f,  0.04f, 0.65f, 1.10f, 1.10f, 1.00f,
        false, false, 4, 0, 0, "TRIAL: HIT 25X COMBO",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::Gilded, "GILDED", "+50% COINS + PASSIVE C",
        2, 1.05f, 1.12f, -0.02f, 1.00f, 1.00f, 1.00f, 1.50f,
        false, false, 0, 1, 0, "TRIAL: HOLD 250 COINS",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::TwinSplit, "TWIN SPLIT", "STARTS +1 MINI BALL",
        3, 0.98f, 0.90f,  0.03f, 0.95f, 0.72f, 1.05f, 1.00f,
        false, true, 0, 0, 0, "TRIAL: 12 MULTIBALLS",
        false, -1, BallGimmick::None
    },

    {
        StarterBallId::Obsidian, "OBSIDIAN", "STARTS CURSED +50% CRIT",
        2, 1.14f, 1.28f, -0.04f, 0.95f, 1.30f, 0.95f, 1.00f,
        true, false, 0, 0, 0, "TRIAL: HOLD 3 CURSED RELICS",
        false, 11, BallGimmick::ObsidianCursedCrit
    },
    {
        StarterBallId::Vampire, "VAMPIRE", "+1 HULL / 3 BOSS (-XP)",
        2, 1.04f, 1.08f,  0.00f, 0.96f, 1.12f, 1.00f, 0.90f,
        false, false, 0, 0, 0, "TRIAL: 6 FLAWLESS BOSSES",
        false, 12, BallGimmick::VampireHullHeal
    },
    {
        StarterBallId::Magneto, "MAGNETO", "STEERS TO LIT TARGETS",
        1, 0.94f, 0.95f,  0.02f, 0.85f, 0.95f, 1.15f, 1.05f,
        false, false, 0, 0, 0, "TRIAL: CLEAR 40 RAMPS",
        false, 13, BallGimmick::MagnetoTargetSteer
    },
    {
        StarterBallId::Plasma, "PLASMA", "HIGH SPEED AOE BLAST",
        1, 1.06f, 0.94f,  0.06f, 0.68f, 1.18f, 1.05f, 1.00f,
        false, false, 5, 0, 0, "TRIAL: HIT 40X COMBO",
        false, 14, BallGimmick::PlasmaSpeedAoE
    },
    {
        StarterBallId::Gambler, "GAMBLER", "RANDOM LAUNCH +40% COIN",
        0, 1.00f, 1.00f,  0.03f, 0.92f, 1.05f, 1.00f, 1.40f,
        false, false, 0, 0, 0, "TRIAL: HOLD 400 COINS",
        false, 15, BallGimmick::GamblerLaunchRoll
    },
    {
        StarterBallId::Reaper, "REAPER", "SACRIFICE +8 RUN DMG",
        2, 1.08f, 1.12f, -0.02f, 0.95f, 1.10f, 0.95f, 0.95f,
        false, false, 0, 0, 0, "TRIAL: SACRIFICE 6 IN 1 RUN",
        false, 16, BallGimmick::ReaperSacrificeDmg
    },

    {
        StarterBallId::Sovereign, "SOVEREIGN", "HARD: 1.5X SYNERGY PROCS",
        2, 1.00f, 1.05f,  0.02f, 0.85f, 1.35f, 1.15f, 1.25f,
        true, false, 4, 0, 0, "HARD: BEAT F20 3-WAVE",
        true, 17, BallGimmick::SovereignSynergyBoost
    },
    {
        StarterBallId::Antimatter, "ANTIMATTER", "HARD: PHASE BARRIERS",
        0, 1.22f, 1.20f,  0.04f, 0.72f, 1.42f, 0.90f, 1.00f,
        true, false, 0, 0, 0, "HARD: CLEAR FLOOR 12",
        true, 18, BallGimmick::AntimatterBarrierPhase
    },
    {
        StarterBallId::ChronoGlass, "CHRONO", "HARD: -40% DREAD (2 HULL)",
        1, 0.86f, 0.85f,  0.04f, 0.80f, 1.15f, 1.35f, 1.10f,
        false, false, 0, 0, 0, "HARD: BOSS IN <= 20 SEC",
        true, 19, BallGimmick::ChronoSlowDread
    },
    {
        StarterBallId::Bloodstar, "BLOODSTAR", "HARD: +35% CRIT / CURSE",
        2, 1.12f, 1.16f,  0.02f, 0.84f, 1.25f, 1.00f, 1.15f,
        true, false, 0, 0, 0, "HARD: 3 CURSES + BOSS",
        true, 20, BallGimmick::BloodstarCurseCrit
    },

    {
        StarterBallId::Ricochet, "RICOCHET", "HIGH BOUNCE / 2X COMBO",
        1, 0.94f, 0.88f,  0.14f, 0.62f, 0.85f, 1.45f, 1.00f,
        false, false, 0, 0, 0, "TRIAL: HIT 30X COMBO",
        false, 99, BallGimmick::RicochetComboDouble
    },
    {
        StarterBallId::Merchant, "MERCHANT", "START +40C / COIN DMG",
        2, 1.02f, 1.06f, -0.01f, 0.96f, 0.90f, 1.00f, 1.45f,
        false, false, 0, 0, 0, "TRIAL: CLEAR 12 ENCOUNTERS",
        false, 100, BallGimmick::MerchantCoinPower
    },
    {
        StarterBallId::Alchemist, "ALCHEMIST", "35% FREE CARD ECHO",
        1, 0.96f, 0.92f,  0.03f, 0.88f, 0.88f, 1.15f, 1.00f,
        false, false, 0, 0, 0, "TRIAL: HIT TIER 4 SYNERGY",
        false, 101, BallGimmick::AlchemistEcho
    },
    {
        StarterBallId::Architect, "ARCHITECT", "STARTS +2 TABLE PIECES",
        2, 1.04f, 1.10f,  0.00f, 0.95f, 0.95f, 1.05f, 1.00f,
        false, false, 0, 0, 0, "TRIAL: CLEAR 4 BIOME MEGAS",
        false, 102, BallGimmick::ArchitectStarterPieces
    },
    {
        StarterBallId::Juggernaut, "JUGGERNAUT", "2 HULL / +65% DREAD DMG",
        2, 1.20f, 1.42f, -0.07f, 0.95f, 1.35f, 0.85f, 1.00f,
        true, false, 0, 0, 0, "TRIAL: DEAL 160+ IN 1 HIT",
        false, 103, BallGimmick::JuggernautDreadFury
    },
    {
        StarterBallId::Phantom, "PHANTOM", "1 AUTO DRAIN RESCUE/FLOOR",
        0, 0.82f, 0.74f,  0.05f, 0.84f, 0.82f, 1.20f, 1.00f,
        false, false, 0, 0, 0, "TRIAL: CLEAR ACT 0 CARDS",
        false, 104, BallGimmick::PhantomFloorRescue
    },
    {
        StarterBallId::Voidwalker, "VOIDWALKER", "1 RAMP+DROP PORTAL / 2X",
        0, 0.90f, 0.90f,  0.04f, 0.82f, 1.15f, 1.25f, 1.15f,
        false, false, 0, 0, 0, "TRIAL: 12 SECRET VAULTS",
        false, 105, BallGimmick::VoidwalkerPortalMaster
    },
    {
        StarterBallId::Overdrive, "OVERDRIVE", "HARD: RAMPS BOOST DMG",
        1, 1.06f, 0.95f,  0.08f, 0.56f, 1.28f, 1.10f, 1.05f,
        true, false, 0, 0, 0, "INFINITE: REACH FLOOR 25",
        true, 106, BallGimmick::OverdriveRampAccel
    },
    {
        StarterBallId::Rainbow, "RAINBOW", "RANDOM STATS + RANDOM MULTIBALL",
        0, 1.00f, 1.00f,  0.02f, 0.88f, 1.05f, 1.10f, 1.10f,
        false, false, 0, 0, 10, "META UNLOCK: 10 TOKENS",
        false, 166, BallGimmick::RainbowChaos
    },
    {
        StarterBallId::Cluster, "CLUSTER", "5-BALL MULTIBALL OVERLOAD",
        1, 1.00f, 0.96f,  0.02f, 0.88f, 1.00f, 1.15f, 1.00f,
        false, false, 0, 0, 12, "META UNLOCK: 12 TOKENS",
        false, 167, BallGimmick::ClusterFiveBall
    }
};

inline const StarterBallDef& getStarterBallDef(StarterBallId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kStarterBallCount) ? kStarterBalls[idx] : kStarterBalls[0];
}

inline int starterBallDisplayIndex(int browseSlot) {
    if (browseSlot < 0 || browseSlot >= kStarterBallCount) return 0;
    int cur = 0;
    for (int pass = 0; pass < 2; ++pass) {
        const bool wantHard = (pass == 1);
        for (int i = 0; i < kStarterBallCount; ++i) {
            if (kStarterBalls[i].hardOnly == wantHard) {
                if (cur == browseSlot) return i;
                ++cur;
            }
        }
    }
    return 0;
}

inline int starterBallBrowseSlot(StarterBallId id) {
    const int target = static_cast<int>(id);
    for (int slot = 0; slot < kStarterBallCount; ++slot) {
        if (starterBallDisplayIndex(slot) == target) return slot;
    }
    return 0;
}

}
