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
    BloodstarCurseCrit
};

struct StarterBallDef {
    StarterBallId id = StarterBallId::Steel;
    const char* name = "STEEL";
    const char* tagLine = "BALANCED DEFAULT";
    uint8_t visualBallType = 0; // 0=Silver, 1=Volt, 2=Iron, 3=Mini (fallback/trail)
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
    int unlockTokens = 0;       // 0 = unlocked from start or trial-only
    const char* unlockHint = "DEFAULT BALL";
    bool hardOnly = false;
    int16_t contentSpriteIdx = -1; // -1 = sprites.t3x, >=0 = content.t3x index
    BallGimmick gimmick = BallGimmick::None;
};

inline constexpr int kStarterBallCount = static_cast<int>(StarterBallId::Count);

inline constexpr StarterBallDef kStarterBalls[kStarterBallCount] = {
    // --- 6 EXISTING BALLS ---
    {
        StarterBallId::Steel, "STEEL", "BALANCED 1.0X DMG",
        0, 1.00f, 1.00f,  0.00f, 1.00f, 1.00f, 1.00f, 1.00f,
        false, false, 0, 0, 0, "STARTER BALL",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::Ironclad, "IRONCLAD", "HEAVY +60% BOSS DMG",
        2, 1.18f, 1.35f, -0.06f, 0.95f, 1.60f, 0.90f, 1.00f,
        true, false, 0, 0, 35, "SHATTER 12 BARRIERS",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::Feather, "FEATHER", "LIGHT +25% COMBO WIN",
        0, 0.80f, 0.78f,  0.05f, 0.90f, 0.80f, 1.25f, 1.00f,
        false, false, 0, 0, 25, "CLEAR ACT I MEGA BOSS",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::VoltCore, "VOLT CORE", "FAST + ARC EVERY 4TH",
        1, 1.02f, 0.92f,  0.04f, 0.65f, 1.10f, 1.10f, 1.00f,
        false, false, 4, 0, 45, "HIT 20X COMBO",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::Gilded, "GILDED", "+55% COINS / TAX HOLD",
        2, 1.05f, 1.12f, -0.02f, 1.00f, 1.05f, 1.00f, 1.55f,
        false, false, 0, 2, 60, "HOARD 500 COINS",
        false, -1, BallGimmick::None
    },
    {
        StarterBallId::TwinSplit, "TWIN SPLIT", "STARTS +1 MINI BALL",
        3, 0.98f, 0.90f,  0.03f, 0.95f, 0.70f, 1.05f, 1.00f,
        false, true, 0, 0, 55, "TRIGGER 8 MULTIBALLS",
        false, -1, BallGimmick::None
    },

    // --- 6 NEW NORMAL-TRACK BALLS (content.t3x 11..16) ---
    {
        StarterBallId::Obsidian, "OBSIDIAN", "STARTS CURSED +50% CRIT",
        2, 1.14f, 1.28f, -0.04f, 0.95f, 1.35f, 0.95f, 1.00f,
        true, false, 0, 0, 75, "HOLD 3 CURSED RELICS",
        false, 11, BallGimmick::ObsidianCursedCrit
    },
    {
        StarterBallId::Vampire, "VAMPIRE", "+1 HULL / 3 BOSS (-XP)",
        2, 1.04f, 1.08f,  0.00f, 0.96f, 1.15f, 1.00f, 0.90f,
        false, false, 0, 0, 80, "SLAY 5 BOSSES FLAWLESS",
        false, 12, BallGimmick::VampireHullHeal
    },
    {
        StarterBallId::Magneto, "MAGNETO", "STEERS TO LIT TARGETS",
        1, 0.94f, 0.95f,  0.02f, 0.85f, 0.95f, 1.15f, 1.05f,
        false, false, 0, 0, 70, "CLEAR 25 OVERHEAD RAMPS",
        false, 13, BallGimmick::MagnetoTargetSteer
    },
    {
        StarterBallId::Plasma, "PLASMA", "HIGH SPEED AOE BLAST",
        1, 1.06f, 0.94f,  0.06f, 0.68f, 1.20f, 1.05f, 1.00f,
        false, false, 5, 0, 85, "HIT 35X COMBO",
        false, 14, BallGimmick::PlasmaSpeedAoE
    },
    {
        StarterBallId::Gambler, "GAMBLER", "RANDOM LAUNCH +40% COIN",
        0, 1.00f, 1.00f,  0.03f, 0.92f, 1.05f, 1.00f, 1.40f,
        false, false, 0, 0, 90, "HOARD 750 COINS AT ONCE",
        false, 15, BallGimmick::GamblerLaunchRoll
    },
    {
        StarterBallId::Reaper, "REAPER", "SACRIFICE +8 RUN DMG",
        2, 1.08f, 1.12f, -0.02f, 0.95f, 1.10f, 0.95f, 0.95f,
        false, false, 0, 0, 85, "SACRIFICE 6 IN ONE RUN",
        false, 16, BallGimmick::ReaperSacrificeDmg
    },

    // --- 4 HARD-MODE-ONLY APEX BALLS (content.t3x 17..20) ---
    {
        StarterBallId::Sovereign, "SOVEREIGN", "HARD: 1.5X SYNERGY PROCS",
        2, 1.00f, 1.05f,  0.02f, 0.85f, 1.35f, 1.15f, 1.25f,
        true, false, 4, 0, 0, "HARD: BEAT F20 3-WAVE",
        true, 17, BallGimmick::SovereignSynergyBoost
    },
    {
        StarterBallId::Antimatter, "ANTIMATTER", "HARD: PHASE BARRIERS",
        3, 1.24f, 1.20f,  0.04f, 0.72f, 1.45f, 0.90f, 1.00f,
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
    }
};

inline const StarterBallDef& getStarterBallDef(StarterBallId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kStarterBallCount) ? kStarterBalls[idx] : kStarterBalls[0];
}

} // namespace data
