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
    Count
};

struct StarterBallDef {
    StarterBallId id = StarterBallId::Steel;
    const char* name = "STEEL";
    const char* tagLine = "BALANCED DEFAULT";
    uint8_t visualBallType = 0; // 0=Silver, 1=Volt, 2=Iron, 3=Mini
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
    int unlockTokens = 0; // 0 = unlocked from start
    const char* unlockHint = "DEFAULT BALL";
};

inline constexpr int kStarterBallCount = static_cast<int>(StarterBallId::Count);

inline constexpr StarterBallDef kStarterBalls[kStarterBallCount] = {
    {
        StarterBallId::Steel, "STEEL", "BALANCED 1.0X DMG",
        0, 1.00f, 1.00f,  0.00f, 1.00f, 1.00f, 1.00f, 1.00f,
        false, false, 0, 0, 0, "STARTER BALL"
    },
    {
        StarterBallId::Ironclad, "IRONCLAD", "HEAVY +60% BOSS DMG",
        2, 1.18f, 1.35f, -0.06f, 0.95f, 1.60f, 0.90f, 1.00f,
        true, false, 0, 0, 15, "SHATTER 3 BARRIERS"
    },
    {
        StarterBallId::Feather, "FEATHER", "LIGHT +25% COMBO WIN",
        0, 0.80f, 0.78f,  0.05f, 0.90f, 0.75f, 1.25f, 1.00f,
        false, false, 0, 0, 10, "CLEAR FLOOR 1"
    },
    {
        StarterBallId::VoltCore, "VOLT CORE", "FAST + ARC EVERY 4TH",
        1, 1.02f, 0.92f,  0.04f, 0.65f, 1.10f, 1.10f, 1.00f,
        false, false, 4, 0, 20, "HIT 10X COMBO"
    },
    {
        StarterBallId::Gilded, "GILDED", "+60% COINS / TAX HOLD",
        2, 1.05f, 1.12f, -0.02f, 1.00f, 1.05f, 1.00f, 1.60f,
        false, false, 0, 2, 25, "HOARD 250 COINS"
    },
    {
        StarterBallId::TwinSplit, "TWIN SPLIT", "STARTS +1 MINI BALL",
        3, 0.98f, 0.90f,  0.03f, 0.95f, 0.65f, 1.05f, 1.00f,
        false, true, 0, 0, 30, "TRIGGER 3 MULTIBALLS"
    }
};

inline const StarterBallDef& getStarterBallDef(StarterBallId id) {
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kStarterBallCount) ? kStarterBalls[idx] : kStarterBalls[0];
}

} // namespace data
