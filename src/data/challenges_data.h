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
    // --- TIER 0: INITIATE (0..14 - Intentional Early Goals, No Run-1 Gimmes) ---
    {  0, "BOSS HUNTER",     "SLAY 5 BOSSES LIFETIME",     "5 LEGEND TOKENS",    0, -1,  0, false, ChallengeMetric::BossesDefeated,        5, ChallengeRewardKind::LegendTokens,    5,  0 },
    {  1, "SHIELD CRACKER",  "SHATTER 25 BOSS BARRIERS",   "IRONCLAD BALL",      0, -1,  0, false, ChallengeMetric::BarriersBroken,       25, ChallengeRewardKind::UnlockBall,      1,  2 },
    {  2, "MEGA SLAYER I",   "CLEAR FLOOR 4 MEGA BOSS",    "FEATHER BALL",       0, -1,  0, false, ChallengeMetric::BestFloor,             5, ChallengeRewardKind::UnlockBall,      2,  3 },
    {  3, "ARC SURGE 25",    "REACH A 25X COMBO",          "VOLT CORE BALL",     0, -1,  2, false, ChallengeMetric::MaxCombo,             25, ChallengeRewardKind::UnlockBall,      3,  3 },
    {  4, "VAULT SAVER",     "HOLD 250 COINS AT ONCE",     "GILDED BALL",        0, -1,  2, false, ChallengeMetric::MaxCoinsHeld,        250, ChallengeRewardKind::UnlockBall,      4,  3 },
    {  5, "CHAOS ENGINE",    "TRIGGER 12 MULTIBALLS TOTAL","TWIN SPLIT BALL",    0,  0,  2, false, ChallengeMetric::MultiballsTotal,      12, ChallengeRewardKind::UnlockBall,      5,  3 },
    {  6, "DARK OFFERING",   "SACRIFICE 15 BALLS TOTAL",   "GOLD BURST CARD",    0, -1,  2, false, ChallengeMetric::TotalSacrifices,      15, ChallengeRewardKind::UnlockItem,      6,  3 },
    {  7, "VAULT CRACKER",   "TRIGGER 5 SECRET VAULTS",    "AUTO TURRET HELPER", 0,  0,  3, false, ChallengeMetric::SecretVaultsTriggered, 5, ChallengeRewardKind::UnlockItem,     35,  3 },
    {  8, "CLEAN FIGHT",     "BEAT 3 BOSSES WITH 3/3 HULL","5 LEGEND TOKENS",    0,  0,  3, false, ChallengeMetric::FlawlessBosses,        3, ChallengeRewardKind::LegendTokens,    5,  0 },
    {  9, "RAIL RUNNER",     "CLEAR 40 OVERHEAD RAMPS",    "MAGNETO BALL",       0, -1,  2, false, ChallengeMetric::TotalRampsCleared,    40, ChallengeRewardKind::UnlockBall,      8,  3 },
    { 10, "GAUNTLET TEST",   "CLEAR 12 FLOOR ENCOUNTERS",  "MERCHANT BALL",      0,  0,  3, false, ChallengeMetric::EncountersCleared,    12, ChallengeRewardKind::UnlockBall,     17,  3 },
    { 11, "VETERAN FLIPPER", "COMPLETE 10 RUNS TOTAL",     "6 LEGEND TOKENS",    0, -1,  2, false, ChallengeMetric::TotalRuns,            10, ChallengeRewardKind::LegendTokens,    6,  0 },
    { 12, "RICOCHET MASTER", "REACH A 30X COMBO",          "RICOCHET BALL",      0,  3,  3, false, ChallengeMetric::MaxCombo,             30, ChallengeRewardKind::UnlockBall,     16,  3 },
    { 13, "SWARM CLEANER",   "DESTROY 75 BOSS MINIONS",    "5 LEGEND TOKENS",    0,  0,  3, false, ChallengeMetric::TotalMinionsKilled,   75, ChallengeRewardKind::LegendTokens,    5,  0 },
    { 14, "HEAVY SMASH",     "DEAL 160+ IN ONE BOSS HIT",  "JUGGERNAUT BALL",    0,  1,  4, false, ChallengeMetric::BestSingleHit,       160, ChallengeRewardKind::UnlockBall,     20,  4 },

    // --- TIER 1: BUILD PUZZLES (15..29 - Requires Deliberate Builds) ---
    { 15, "MEGA SLAYER II",  "CLEAR FLOOR 8 MEGA BOSS",    "2 COSMIC SHARDS",    1,  2,  4, false, ChallengeMetric::BestFloor,             9, ChallengeRewardKind::CosmicShards,    2,  4 },
    { 16, "CURSE BEARER",    "HOLD 3 CURSED RELICS IN RUN","OBSIDIAN BALL",      1,  6,  4, false, ChallengeMetric::RunCursedRelics,       3, ChallengeRewardKind::UnlockBall,      6,  4 },
    { 17, "UNTOUCHED VI",    "SLAY 6 BOSSES FLAWLESSLY",   "VAMPIRE BALL",       1,  8,  5, false, ChallengeMetric::FlawlessBosses,        6, ChallengeRewardKind::UnlockBall,      7,  5 },
    { 18, "OVERDRIVE 40",    "REACH A 40X COMBO",          "PLASMA BALL",        1, 12,  5, false, ChallengeMetric::MaxCombo,             40, ChallengeRewardKind::UnlockBall,      9,  5 },
    { 19, "TYCOON HOARD",    "HOLD 400 COINS AT ONCE",     "GAMBLER BALL",       1,  4,  6, false, ChallengeMetric::MaxCoinsHeld,        400, ChallengeRewardKind::UnlockBall,     10,  5 },
    { 20, "BLOOD RITUAL",    "SACRIFICE 6 BALLS IN 1 RUN", "REAPER BALL",        1,  6,  5, false, ChallengeMetric::RunSacrifices,         6, ChallengeRewardKind::UnlockBall,     11,  5 },
    { 21, "SPEED DEMON",     "SLAY A BOSS IN <= 25 SEC",   "CHRONO COG RELIC",   1,  0,  5, false, ChallengeMetric::FastestBossSec,       25, ChallengeRewardKind::UnlockItem,    178,  5 },
    { 22, "ARC MASTERY",     "REACH TIER 4 IN ANY SYNERGY","ALCHEMIST BALL",     1,  3,  6, false, ChallengeMetric::RunSynergyTier4,       1, ChallengeRewardKind::UnlockBall,     18,  5 },
    { 23, "NO-CARD PURIST",  "CLEAR AN ACT CASTING 0 CARD","PHANTOM BALL",       1,  2,  6, false, ChallengeMetric::RunNoCardActCleared,   1, ChallengeRewardKind::UnlockBall,     21,  6 },
    { 24, "SWARM OVERLORD",  "TRIGGER 4 MULTIBALLS IN RUN","CLONE SURGE CARD",   1,  5,  6, false, ChallengeMetric::RunMultiballs,         4, ChallengeRewardKind::UnlockItem,     48,  5 },
    { 25, "BUMPER STORM",    "HIT 2000 BUMPERS LIFETIME",  "MIDAS TOUCH CARD",   1,  4,  5, false, ChallengeMetric::TotalBumpersHit,    2000, ChallengeRewardKind::UnlockItem,     65,  5 },
    { 26, "SIEGE BREAKER",   "CLEAR 25 FLOOR ENCOUNTERS",  "OVERLOAD CARD",      1, 10,  6, false, ChallengeMetric::EncountersCleared,    25, ChallengeRewardKind::UnlockItem,     45,  5 },
    { 27, "BLOOD ALTARIST",  "SACRIFICE 35 BALLS LIFETIME","BLOOD ALTAR PIECE",  1,  6,  6, false, ChallengeMetric::TotalSacrifices,      35, ChallengeRewardKind::UnlockItem,     99,  5 },
    { 28, "PRISM ARCHITECT", "TRIGGER 25 MULTIBALLS TOTAL","PRISM SPLITTER PC",  1,  5,  7, false, ChallengeMetric::MultiballsTotal,      25, ChallengeRewardKind::UnlockItem,     87,  5 },
    { 29, "WORLD WALKER",    "CLEAR 4 BIOME MEGA BOSSES",  "ARCHITECT BALL",     1,  2,  6, false, ChallengeMetric::BiomesClearedCount,    4, ChallengeRewardKind::UnlockBall,     19,  6 },

    // --- TIER 2: MASTERY (30..44 - Deep Campaign Milestones) ---
    { 30, "MEGA SLAYER III", "CLEAR FLOOR 12 MEGA BOSS",   "3 COSMIC SHARDS",    2, 15,  8, false, ChallengeMetric::BestFloor,            13, ChallengeRewardKind::CosmicShards,    3,  6 },
    { 31, "MEGA SLAYER IV",  "CLEAR FLOOR 16 MEGA BOSS",   "4 COSMIC SHARDS",    2, 30, 12, false, ChallengeMetric::BestFloor,            17, ChallengeRewardKind::CosmicShards,    4,  8 },
    { 32, "PORTAL SEEKER",   "TRIGGER 12 SECRET VAULTS",   "VOIDWALKER BALL",    2,  7,  8, false, ChallengeMetric::SecretVaultsTriggered,12, ChallengeRewardKind::UnlockBall,     22,  8 },
    { 33, "ALL REALMS CLEAR","CLEAR ALL 10 BIOME MEGAs",   "EXTRA BALL RELIC",   2, 29, 14, false, ChallengeMetric::BiomesClearedCount,   10, ChallengeRewardKind::UnlockItem,    145, 10 },
    { 34, "PINBALL GOD 60",  "REACH A 60X COMBO",          "ARC TEMPEST CARD",   2, 18, 10, false, ChallengeMetric::MaxCombo,             60, ChallengeRewardKind::UnlockItem,     43,  8 },
    { 35, "IRON FORTRESS",   "BEAT 15 BOSSES FLAWLESSLY",  "AEGIS CROWN RELIC",  2, 17, 10, false, ChallengeMetric::FlawlessBosses,       15, ChallengeRewardKind::UnlockItem,    186,  8 },
    { 36, "RAIL LEGEND",     "CLEAR 120 OVERHEAD RAMPS",   "NITRO PLUNGER RLC",  2,  9, 10, false, ChallengeMetric::TotalRampsCleared,   120, ChallengeRewardKind::UnlockItem,    140,  7 },
    { 37, "BROOD EXTERMIN",  "DESTROY 300 BOSS MINIONS",   "HIVE QUEEN RELIC",   2, 13, 10, false, ChallengeMetric::TotalMinionsKilled,  300, ChallengeRewardKind::UnlockItem,    129,  8 },
    { 38, "TITAN IMPACT",    "DEAL 240+ IN ONE BOSS HIT",  "GLASS EDGE CARD",    2, 14, 10, false, ChallengeMetric::BestSingleHit,       240, ChallengeRewardKind::UnlockItem,     73,  8 },
    { 39, "SHIELD BREAKER X","SHATTER 75 BOSS BARRIERS",   "SUPERCONDUCTOR RLC", 2,  1, 10, false, ChallengeMetric::BarriersBroken,       75, ChallengeRewardKind::UnlockItem,    117,  8 },
    { 40, "GOLD EMPEROR",    "HOLD 650 COINS AT ONCE",     "MIDAS CORE RELIC",   2, 19, 12, false, ChallengeMetric::MaxCoinsHeld,        650, ChallengeRewardKind::UnlockItem,    149,  9 },
    { 41, "CURSED COLLECTOR","HOLD 4 CURSED RELICS IN RUN","CURSE BONE RELIC",   2, 16, 12, false, ChallengeMetric::RunCursedRelics,       4, ChallengeRewardKind::UnlockItem,    166,  8 },
    { 42, "DREAD SURFER",    "SLAY 35 BOSSES LIFETIME",    "DREAD NOVA CARD",    2,  0, 10, false, ChallengeMetric::BossesDefeated,       35, ChallengeRewardKind::UnlockItem,     71,  8 },
    { 43, "BALL COLLECTOR",  "UNLOCK 14 STARTER BALLS",    "GOLD BALL SKIN",     2,  5, 10, false, ChallengeMetric::BallsUnlockedCount,   14, ChallengeRewardKind::UnlockCosmetic,  1,  9 },
    { 44, "COSMIC BREAKER",  "DEFEAT FLOOR 20 FINAL BOSS", "HARD + INFINITE",    2, 31, 16, false, ChallengeMetric::NormalF20Clears,       1, ChallengeRewardKind::CosmicShards,    8, 15 },

    // --- TIER 3: HARD-MODE-ONLY & INFINITE APEX (45..59) ---
    { 45, "HARD INITIATE",   "HARD: CLEAR FLOOR 4 MEGA",   "BLOOD PACT [HARD]",  3, 44, 20, true,  ChallengeMetric::HardBestFloor,         5, ChallengeRewardKind::UnlockItem,    175, 10 },
    { 46, "HARD VANGUARD",   "HARD: CLEAR FLOOR 8 MEGA",   "CHRONO DIAL [HARD]", 3, 45, 20, true,  ChallengeMetric::HardBestFloor,         9, ChallengeRewardKind::UnlockItem,    102, 12 },
    { 47, "HARD CONQUEROR",  "HARD: CLEAR FLOOR 12 MEGA",  "ANTIMATTER BALL",    3, 46, 20, true,  ChallengeMetric::HardBestFloor,        13, ChallengeRewardKind::UnlockBall,     13, 14 },
    { 48, "HARD APEX",       "HARD: CLEAR FLOOR 16 MEGA",  "SINGULARITY [HARD]", 3, 47, 20, true,  ChallengeMetric::HardBestFloor,        17, ChallengeRewardKind::UnlockItem,    103, 16 },
    { 49, "SOVEREIGN SLAYER","HARD: BEAT F20 3-WAVE BOSS", "SOVEREIGN BALL",     3, 48, 20, true,  ChallengeMetric::HardF20Clears,         1, ChallengeRewardKind::UnlockBall,     12, 25 },
    { 50, "BLITZ HARDKILL",  "HARD: SLAY BOSS IN <= 20S",  "CHRONO-GLASS BALL",  3, 44, 20, true,  ChallengeMetric::FastestBossSec,       20, ChallengeRewardKind::UnlockBall,     14, 15 },
    { 51, "BLOODSTAR TRIAL", "HARD: BEAT BOSS W/ 3 CURSES","BLOODSTAR BALL",     3, 44, 20, true,  ChallengeMetric::HardBoss3Curses,       1, ChallengeRewardKind::UnlockBall,     15, 16 },
    { 52, "SOUL HARVESTER",  "SACRIFICE 65 BALLS LIFETIME","SOUL PYRE [HARD]",   3, 27, 20, true,  ChallengeMetric::TotalSacrifices,      65, ChallengeRewardKind::UnlockItem,    176, 12 },
    { 53, "MARKED ACOLYTE",  "EARN 16 BALL MARKS TOTAL",   "SOVEREIGN CARD [H]", 3, 44, 20, true,  ChallengeMetric::TotalMarksEarned,     16, ChallengeRewardKind::UnlockItem,     77, 14 },
    { 54, "MARKED MASTER",   "EARN 36 BALL MARKS TOTAL",   "SOVEREIGN CORE [H]", 3, 53, 20, true,  ChallengeMetric::TotalMarksEarned,     36, ChallengeRewardKind::UnlockItem,    104, 18 },
    { 55, "MARKED LEGEND",   "EARN 64 BALL MARKS TOTAL",   "COSMIC BALL SKIN",   3, 54, 20, true,  ChallengeMetric::TotalMarksEarned,     64, ChallengeRewardKind::UnlockCosmetic,  2, 25 },
    { 56, "ENDLESS DESCENT", "INFINITE: REACH FLOOR 25",   "OVERDRIVE BALL [H]", 3, 44, 20, true,  ChallengeMetric::InfiniteBestFloor,    25, ChallengeRewardKind::UnlockBall,     23, 15 },
    { 57, "ABYSSAL RUNNER",  "INFINITE: REACH FLOOR 35",   "CHRONO LOCK [H]",    3, 56, 20, true,  ChallengeMetric::InfiniteBestFloor,    35, ChallengeRewardKind::UnlockItem,     79, 18 },
    { 58, "ETERNAL FLIPPER", "INFINITE: REACH FLOOR 50",   "CROWN OF FLIPPERS",  3, 57, 20, true,  ChallengeMetric::InfiniteBestFloor,    50, ChallengeRewardKind::UnlockCosmetic,  3, 25 },
    { 59, "GODSLAYER HIT",   "DEAL 320+ IN ONE BOSS HIT",  "APEX CLEAVE [HARD]", 3, 38, 20, true,  ChallengeMetric::BestSingleHit,       320, ChallengeRewardKind::UnlockItem,     80, 20 }
};

inline const ChallengeDef& getChallengeDef(int id) {
    return (id >= 0 && id < kChallengeCount) ? kChallenges[id] : kChallenges[0];
}

} // namespace data
