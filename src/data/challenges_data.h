#pragma once

#include <cstdint>

namespace data {

inline constexpr int kChallengeCount = 60;

enum class ChallengeMetric : uint8_t {
    BestFloor = 0,
    TotalRuns,
    BossesDefeated,
    BarriersBroken,
    MultiballsTotal,
    RunMultiballs,
    MaxCombo,
    MaxCoinsHeld,
    TotalSacrifices,
    RunSacrifices,
    TotalRampsCleared,
    TotalMinionsKilled,
    TotalBumpersHit,
    FastestBossSec,       // <= target seconds (0 means not yet recorded)
    BestSingleHit,
    FlawlessBosses,
    BiomesClearedCount,
    BallsUnlockedCount,
    RunCursedRelics,
    RunSynergyTier4,
    NormalF20Clears,
    HardF20Clears,
    InfiniteBestFloor,
    TotalMarksEarned,
    SecretVaultsTriggered,
    EncountersCleared,
    HardBestFloor,
    RunNoCardActCleared,
    HardBoss3Curses
};

enum class ChallengeRewardKind : uint8_t {
    LegendTokens = 0,
    CosmicShards,
    UnlockBall,
    UnlockItem,
    UnlockCosmetic
};

struct ChallengeDef {
    uint8_t id = 0;
    const char* title = "";
    const char* hint = "";
    const char* rewardName = "";
    uint8_t tier = 0;          // 0=Initiate, 1=Build Puzzles, 2=Mastery, 3=Hard/Apex
    int8_t prereqId = -1;
    uint8_t minBestFloor = 0;
    bool requiresHard = false;
    ChallengeMetric metric = ChallengeMetric::BestFloor;
    int32_t target = 1;
    ChallengeRewardKind rewardKind = ChallengeRewardKind::LegendTokens;
    uint16_t rewardValue = 0;
    uint16_t bonusTokens = 0;
};

inline constexpr ChallengeDef kChallenges[kChallengeCount] = {
    // --- TIER 0: INITIATE (0..14 ? Earned Across Runs 1..5) ---
    {  0, "FIRST BLOOD",     "SLAY YOUR FIRST BOSS",       "25 LEGEND TOKENS",   0, -1,  0, false, ChallengeMetric::BossesDefeated,        1, ChallengeRewardKind::LegendTokens,   25,  0 },
    {  1, "SHIELD CRACKER",  "SHATTER 12 BOSS BARRIERS",   "IRONCLAD BALL",      0, -1,  0, false, ChallengeMetric::BarriersBroken,       12, ChallengeRewardKind::UnlockBall,      1, 15 },
    {  2, "MEGA SLAYER I",   "CLEAR FLOOR 4 MEGA BOSS",    "FEATHER BALL",       0, -1,  0, false, ChallengeMetric::BestFloor,             5, ChallengeRewardKind::UnlockBall,      2, 20 },
    {  3, "ARC SURGE 20",    "REACH A 20X COMBO",          "VOLT CORE BALL",     0, -1,  1, false, ChallengeMetric::MaxCombo,             20, ChallengeRewardKind::UnlockBall,      3, 20 },
    {  4, "VAULT SAVER",     "HOLD 500 COINS AT ONCE",     "GILDED BALL",        0, -1,  2, false, ChallengeMetric::MaxCoinsHeld,        500, ChallengeRewardKind::UnlockBall,      4, 25 },
    {  5, "CHAOS ENGINE",    "TRIGGER 8 MULTIBALLS TOTAL", "TWIN SPLIT BALL",    0,  0,  1, false, ChallengeMetric::MultiballsTotal,       8, ChallengeRewardKind::UnlockBall,      5, 25 },
    {  6, "DARK OFFERING",   "SACRIFICE 10 BALLS TOTAL",   "GOLD BURST CARD",    0, -1,  2, false, ChallengeMetric::TotalSacrifices,      10, ChallengeRewardKind::UnlockItem,      6, 20 },
    {  7, "VAULT CRACKER",   "TRIGGER 3 SECRET VAULTS",    "AUTO TURRET HELPER", 0,  0,  2, false, ChallengeMetric::SecretVaultsTriggered, 3, ChallengeRewardKind::UnlockItem,     35, 20 },
    {  8, "CLEAN FIGHT",     "BEAT 2 BOSSES WITH 3/3 HULL","35 LEGEND TOKENS",   0,  0,  2, false, ChallengeMetric::FlawlessBosses,        2, ChallengeRewardKind::LegendTokens,   35,  0 },
    {  9, "RAIL RUNNER",     "CLEAR 25 OVERHEAD RAMPS",    "MAGNETO BALL",       0, -1,  2, false, ChallengeMetric::TotalRampsCleared,    25, ChallengeRewardKind::UnlockBall,      8, 25 },
    { 10, "GAUNTLET TEST",   "CLEAR 5 FLOOR ENCOUNTERS",   "30 LEGEND TOKENS",   0,  0,  2, false, ChallengeMetric::EncountersCleared,     5, ChallengeRewardKind::LegendTokens,   30,  0 },
    { 11, "VETERAN FLIPPER", "COMPLETE 5 RUNS TOTAL",      "30 LEGEND TOKENS",   0, -1,  1, false, ChallengeMetric::TotalRuns,             5, ChallengeRewardKind::LegendTokens,   30,  0 },
    { 12, "BUMPER STORM",    "HIT 600 BUMPERS LIFETIME",   "35 LEGEND TOKENS",   0, -1,  2, false, ChallengeMetric::TotalBumpersHit,     600, ChallengeRewardKind::LegendTokens,   35,  0 },
    { 13, "SWARM CLEANER",   "DESTROY 40 BOSS MINIONS",    "35 LEGEND TOKENS",   0,  0,  2, false, ChallengeMetric::TotalMinionsKilled,   40, ChallengeRewardKind::LegendTokens,   35,  0 },
    { 14, "HEAVY SMASH",     "DEAL 100+ IN ONE BOSS HIT",  "40 LEGEND TOKENS",   0,  1,  3, false, ChallengeMetric::BestSingleHit,       100, ChallengeRewardKind::LegendTokens,   40,  0 },

    // --- TIER 1: BUILD PUZZLES (15..29 ? Requires Intentional Builds) ---
    { 15, "MEGA SLAYER II",  "CLEAR FLOOR 8 MEGA BOSS",    "2 COSMIC SHARDS",    1,  2,  4, false, ChallengeMetric::BestFloor,             9, ChallengeRewardKind::CosmicShards,    2, 25 },
    { 16, "CURSE BEARER",    "HOLD 3 CURSED RELICS IN RUN","OBSIDIAN BALL",      1,  6,  4, false, ChallengeMetric::RunCursedRelics,       3, ChallengeRewardKind::UnlockBall,      6, 30 },
    { 17, "UNTOUCHED V",     "SLAY 5 BOSSES FLAWLESSLY",   "VAMPIRE BALL",       1,  8,  5, false, ChallengeMetric::FlawlessBosses,        5, ChallengeRewardKind::UnlockBall,      7, 35 },
    { 18, "OVERDRIVE 35",    "REACH A 35X COMBO",          "PLASMA BALL",        1,  3,  5, false, ChallengeMetric::MaxCombo,             35, ChallengeRewardKind::UnlockBall,      9, 35 },
    { 19, "TYCOON HOARD",    "HOLD 750 COINS AT ONCE",     "GAMBLER BALL",       1,  4,  6, false, ChallengeMetric::MaxCoinsHeld,        750, ChallengeRewardKind::UnlockBall,     10, 40 },
    { 20, "BLOOD RITUAL",    "SACRIFICE 6 BALLS IN 1 RUN", "REAPER BALL",        1,  6,  5, false, ChallengeMetric::RunSacrifices,         6, ChallengeRewardKind::UnlockBall,     11, 35 },
    { 21, "SPEED DEMON",     "SLAY A BOSS IN <= 28 SEC",   "CHRONO COG RELIC",   1,  0,  5, false, ChallengeMetric::FastestBossSec,       28, ChallengeRewardKind::UnlockItem,    178, 30 },
    { 22, "ARC MASTERY",     "REACH TIER 4 IN ANY SYNERGY","OVRCAPACITOR RELIC", 1,  3,  6, false, ChallengeMetric::RunSynergyTier4,       1, ChallengeRewardKind::UnlockItem,    105, 35 },
    { 23, "NO-CARD PURIST",  "CLEAR 4 FLOORS NO CARDS",    "PRISM CORE RELIC",   1,  2,  6, false, ChallengeMetric::RunNoCardActCleared,   1, ChallengeRewardKind::UnlockItem,    131, 40 },
    { 24, "SWARM OVERLORD",  "TRIGGER 4 MULTIBALLS IN RUN","CLONE SURGE CARD",   1,  5,  6, false, ChallengeMetric::RunMultiballs,         4, ChallengeRewardKind::UnlockItem,     48, 35 },
    { 25, "MIDAS TOUCH",     "HOLD 600 COINS IN ONE RUN",  "MIDAS TOUCH CARD",   1,  4,  5, false, ChallengeMetric::MaxCoinsHeld,        600, ChallengeRewardKind::UnlockItem,     65, 30 },
    { 26, "SOCKET MASTER",   "CLEAR 20 FLOOR ENCOUNTERS",  "OVERLOAD CARD",      1, 10,  6, false, ChallengeMetric::EncountersCleared,    20, ChallengeRewardKind::UnlockItem,     45, 35 },
    { 27, "BLOOD ALTARIST",  "SACRIFICE 25 BALLS LIFETIME","BLOOD ALTAR PIECE",  1,  6,  6, false, ChallengeMetric::TotalSacrifices,      25, ChallengeRewardKind::UnlockItem,     99, 35 },
    { 28, "PRISM ARCHITECT", "TRIGGER 20 MULTIBALLS TOTAL","PRISM SPLITTER PC",  1,  5,  7, false, ChallengeMetric::MultiballsTotal,      20, ChallengeRewardKind::UnlockItem,     87, 35 },
    { 29, "WORLD WALKER",    "CLEAR 4 BIOME MEGA BOSSES",  "ECHO MIRROR CARD",   1,  2,  6, false, ChallengeMetric::BiomesClearedCount,    4, ChallengeRewardKind::UnlockItem,     54, 35 },

    // --- TIER 2: MASTERY (30..44 ? Mid/Late Progression Toward F20) ---
    { 30, "MEGA SLAYER III", "CLEAR FLOOR 12 MEGA BOSS",   "3 COSMIC SHARDS",    2, 15,  8, false, ChallengeMetric::BestFloor,            13, ChallengeRewardKind::CosmicShards,    3, 40 },
    { 31, "MEGA SLAYER IV",  "CLEAR FLOOR 16 MEGA BOSS",   "4 COSMIC SHARDS",    2, 30, 12, false, ChallengeMetric::BestFloor,            17, ChallengeRewardKind::CosmicShards,    4, 50 },
    { 32, "REALM CONQUEROR", "CLEAR 7 BIOME MEGA BOSSES",  "WARP ANCHOR RELIC",  2, 29, 10, false, ChallengeMetric::BiomesClearedCount,    7, ChallengeRewardKind::UnlockItem,    182, 50 },
    { 33, "ALL REALMS CLEAR","CLEAR ALL 10 BIOME MEGAs",   "EXTRA BALL RELIC",   2, 32, 14, false, ChallengeMetric::BiomesClearedCount,   10, ChallengeRewardKind::UnlockItem,    145, 65 },
    { 34, "PINBALL GOD 55",  "REACH A 55X COMBO",          "ARC TEMPEST CARD",   2, 18, 10, false, ChallengeMetric::MaxCombo,             55, ChallengeRewardKind::UnlockItem,     43, 50 },
    { 35, "IRON FORTRESS",   "BEAT 12 BOSSES FLAWLESSLY",  "AEGIS CROWN RELIC",  2, 17, 10, false, ChallengeMetric::FlawlessBosses,       12, ChallengeRewardKind::UnlockItem,    186, 55 },
    { 36, "RAIL LEGEND",     "CLEAR 100 OVERHEAD RAMPS",   "NITRO PLUNGER RLC",  2,  9, 10, false, ChallengeMetric::TotalRampsCleared,   100, ChallengeRewardKind::UnlockItem,    140, 45 },
    { 37, "BROOD EXTERMIN",  "DESTROY 250 BOSS MINIONS",   "HIVE QUEEN RELIC",   2, 13, 10, false, ChallengeMetric::TotalMinionsKilled,  250, ChallengeRewardKind::UnlockItem,    129, 50 },
    { 38, "TITAN IMPACT",    "DEAL 200+ IN ONE BOSS HIT",  "GLASS EDGE CARD",    2, 14, 10, false, ChallengeMetric::BestSingleHit,       200, ChallengeRewardKind::UnlockItem,     73, 50 },
    { 39, "SHIELD BREAKER X","SHATTER 60 BOSS BARRIERS",   "SUPERCONDUCTOR RLC", 2,  1, 10, false, ChallengeMetric::BarriersBroken,       60, ChallengeRewardKind::UnlockItem,    117, 50 },
    { 40, "GOLD EMPEROR",    "HOLD 1000 COINS AT ONCE",    "MIDAS CORE RELIC",   2, 19, 12, false, ChallengeMetric::MaxCoinsHeld,       1000, ChallengeRewardKind::UnlockItem,    149, 60 },
    { 41, "CURSED COLLECTOR","HOLD 4 CURSED RELICS IN RUN","CURSE BONE RELIC",   2, 16, 12, false, ChallengeMetric::RunCursedRelics,       4, ChallengeRewardKind::UnlockItem,    166, 55 },
    { 42, "DREAD SURFER",    "SLAY 25 BOSSES LIFETIME",    "DREAD NOVA CARD",    2,  0, 10, false, ChallengeMetric::BossesDefeated,       25, ChallengeRewardKind::UnlockItem,     71, 50 },
    { 43, "BALL COLLECTOR",  "UNLOCK 10 STARTER BALLS",    "GOLD BALL SKIN",     2,  5, 10, false, ChallengeMetric::BallsUnlockedCount,   10, ChallengeRewardKind::UnlockCosmetic,  1, 55 },
    { 44, "COSMIC BREAKER",  "DEFEAT FLOOR 20 FINAL BOSS", "HARD + INFINITE",    2, 31, 16, false, ChallengeMetric::NormalF20Clears,       1, ChallengeRewardKind::CosmicShards,    8, 85 },

    // --- TIER 3: HARD-MODE-ONLY & INFINITE APEX (45..59) ---
    { 45, "HARD INITIATE",   "HARD: CLEAR FLOOR 4 MEGA",   "BLOOD PACT [HARD]",  3, 44, 20, true,  ChallengeMetric::HardBestFloor,         5, ChallengeRewardKind::UnlockItem,    175, 60 },
    { 46, "HARD VANGUARD",   "HARD: CLEAR FLOOR 8 MEGA",   "CHRONO DIAL [HARD]", 3, 45, 20, true,  ChallengeMetric::HardBestFloor,         9, ChallengeRewardKind::UnlockItem,    102, 70 },
    { 47, "HARD CONQUEROR",  "HARD: CLEAR FLOOR 12 MEGA",  "ANTIMATTER BALL",    3, 46, 20, true,  ChallengeMetric::HardBestFloor,        13, ChallengeRewardKind::UnlockBall,     13, 80 },
    { 48, "HARD APEX",       "HARD: CLEAR FLOOR 16 MEGA",  "SINGULARITY [HARD]", 3, 47, 20, true,  ChallengeMetric::HardBestFloor,        17, ChallengeRewardKind::UnlockItem,    103, 90 },
    { 49, "SOVEREIGN SLAYER","HARD: BEAT F20 3-WAVE BOSS", "SOVEREIGN BALL",     3, 48, 20, true,  ChallengeMetric::HardF20Clears,         1, ChallengeRewardKind::UnlockBall,     12, 120 },
    { 50, "BLITZ HARDKILL",  "HARD: SLAY BOSS IN <= 20S",  "CHRONO-GLASS BALL",  3, 44, 20, true,  ChallengeMetric::FastestBossSec,       20, ChallengeRewardKind::UnlockBall,     14, 85 },
    { 51, "BLOODSTAR TRIAL", "HARD: BEAT BOSS W/ 3 CURSES","BLOODSTAR BALL",     3, 44, 20, true,  ChallengeMetric::HardBoss3Curses,       1, ChallengeRewardKind::UnlockBall,     15, 90 },
    { 52, "SOUL HARVESTER",  "SACRIFICE 50 BALLS LIFETIME","SOUL PYRE [HARD]",   3, 27, 20, true,  ChallengeMetric::TotalSacrifices,      50, ChallengeRewardKind::UnlockItem,    176, 75 },
    { 53, "MARKED ACOLYTE",  "EARN 12 BALL MARKS TOTAL",   "SOVEREIGN CARD [H]", 3, 44, 20, true,  ChallengeMetric::TotalMarksEarned,     12, ChallengeRewardKind::UnlockItem,     77, 80 },
    { 54, "MARKED MASTER",   "EARN 28 BALL MARKS TOTAL",   "SOVEREIGN CORE [H]", 3, 53, 20, true,  ChallengeMetric::TotalMarksEarned,     28, ChallengeRewardKind::UnlockItem,    104, 100 },
    { 55, "MARKED LEGEND",   "EARN 48 BALL MARKS TOTAL",   "COSMIC BALL SKIN",   3, 54, 20, true,  ChallengeMetric::TotalMarksEarned,     48, ChallengeRewardKind::UnlockCosmetic,  2, 150 },
    { 56, "ENDLESS DESCENT", "INFINITE: REACH FLOOR 25",   "ANTIMATTER CRD [H]", 3, 44, 20, true,  ChallengeMetric::InfiniteBestFloor,    25, ChallengeRewardKind::UnlockItem,     78, 75 },
    { 57, "ABYSSAL RUNNER",  "INFINITE: REACH FLOOR 35",   "CHRONO LOCK [H]",    3, 56, 20, true,  ChallengeMetric::InfiniteBestFloor,    35, ChallengeRewardKind::UnlockItem,     79, 95 },
    { 58, "ETERNAL FLIPPER", "INFINITE: REACH FLOOR 50",   "CROWN OF FLIPPERS",  3, 57, 20, true,  ChallengeMetric::InfiniteBestFloor,    50, ChallengeRewardKind::UnlockCosmetic,  3, 150 },
    { 59, "GODSLAYER HIT",   "DEAL 350+ IN ONE BOSS HIT",  "APEX CLEAVE [HARD]", 3, 38, 20, true,  ChallengeMetric::BestSingleHit,       350, ChallengeRewardKind::UnlockItem,     80, 100 }
};

inline const ChallengeDef& getChallengeDef(int id) {
    return (id >= 0 && id < kChallengeCount) ? kChallenges[id] : kChallenges[0];
}

} // namespace data
