#pragma once

#include <cstdint>

namespace data {

inline constexpr int kChallengeCount = 40;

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
    SecretVaultsTriggered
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
    uint8_t tier = 0;          // 0=Initiate, 1=Skilled, 2=Mastery, 3=Apex/Secret
    int8_t prereqId = -1;      // -1 or prior challenge id required to reveal
    uint8_t minBestFloor = 0;  // minimum lifetime bestFloor required to reveal
    bool requiresHard = false; // hidden until Hard Mode is unlocked
    ChallengeMetric metric = ChallengeMetric::BestFloor;
    int32_t target = 1;
    ChallengeRewardKind rewardKind = ChallengeRewardKind::LegendTokens;
    uint16_t rewardValue = 0;  // token/shard amount, StarterBallId, ItemId, or cosmeticId
    uint16_t bonusTokens = 0;  // immediate Legendary Token payout on completion
};

inline constexpr ChallengeDef kChallenges[kChallengeCount] = {
    // --- TIER 0: INITIATE (0..9) ---
    {  0, "FIRST BLOOD",     "DEFEAT YOUR FIRST BOSS",      "20 LEGEND TOKENS",
       0, -1,  0, false, ChallengeMetric::BossesDefeated,        1, ChallengeRewardKind::LegendTokens,   20,  0 },
    {  1, "SHIELD BREAKER",  "SHATTER 3 BOSS BARRIERS",     "IRONCLAD BALL",
       0, -1,  0, false, ChallengeMetric::BarriersBroken,        3, ChallengeRewardKind::UnlockBall,      1, 10 },
    {  2, "ACT I SURVIVOR",  "CLEAR FLOOR 4 MEGA BOSS",     "FEATHER BALL",
       0, -1,  0, false, ChallengeMetric::BestFloor,             5, ChallengeRewardKind::UnlockBall,      2, 15 },
    {  3, "ARC SURGE",       "REACH A 12X COMBO",           "VOLT CORE BALL",
       0, -1,  0, false, ChallengeMetric::MaxCombo,             12, ChallengeRewardKind::UnlockBall,      3, 10 },
    {  4, "POCKET HOARDER",  "HOLD 250 COINS AT ONCE",      "GILDED BALL",
       0, -1,  0, false, ChallengeMetric::MaxCoinsHeld,        250, ChallengeRewardKind::UnlockBall,      4, 15 },
    {  5, "CHAOS ENGINE",    "TRIGGER 3 MULTIBALLS TOTAL",  "TWIN SPLIT BALL",
       0,  0,  0, false, ChallengeMetric::MultiballsTotal,       3, ChallengeRewardKind::UnlockBall,      5, 15 },
    {  6, "DARK OFFERING",   "SACRIFICE 3 BALLS TOTAL",     "GOLD BURST CARD",
       0, -1,  1, false, ChallengeMetric::TotalSacrifices,       3, ChallengeRewardKind::UnlockItem,      6, 15 },
    {  7, "SKILL CHAINER",   "TRIGGER 1 SECRET VAULT",      "PIN TURRET ITEM",
       0,  0,  1, false, ChallengeMetric::SecretVaultsTriggered, 1, ChallengeRewardKind::UnlockItem,     35, 15 },
    {  8, "UNTOUCHED",       "BEAT A BOSS WITH 3/3 HULL",   "AEGIS CACHE +25L",
       0,  0,  2, false, ChallengeMetric::FlawlessBosses,        1, ChallengeRewardKind::LegendTokens,   25,  0 },
    {  9, "RAIL RUNNER",     "CLEAR 10 OVERHEAD RAMPS",     "30 LEGEND TOKENS",
       0, -1,  2, false, ChallengeMetric::TotalRampsCleared,    10, ChallengeRewardKind::LegendTokens,   30,  0 },

    // --- TIER 1: SKILLED (10..19) ---
    { 10, "ACT II VICTOR",   "CLEAR FLOOR 8 MEGA BOSS",     "2 COSMIC SHARDS",
       1,  2,  4, false, ChallengeMetric::BestFloor,             9, ChallengeRewardKind::CosmicShards,    2, 20 },
    { 11, "SPEED DEMON",     "SLAY A BOSS IN <= 35 SEC",    "CHRONO POOL UNLOCK",
       1,  0,  4, false, ChallengeMetric::FastestBossSec,       35, ChallengeRewardKind::UnlockItem,     40, 25 },
    { 12, "OVERDRIVE 25",    "REACH A 25X COMBO",           "ARC RELAY POOL",
       1,  3,  4, false, ChallengeMetric::MaxCombo,             25, ChallengeRewardKind::UnlockItem,     41, 25 },
    { 13, "BLOOD RITUAL",    "SACRIFICE 4 BALLS IN 1 RUN",  "CHALICE POOL UNLOCK",
       1,  6,  4, false, ChallengeMetric::RunSacrifices,         4, ChallengeRewardKind::UnlockItem,     42, 25 },
    { 14, "SWARM SLAYER",    "DESTROY 50 BOSS MINIONS",     "DRONE POOL UNLOCK",
       1,  0,  4, false, ChallengeMetric::TotalMinionsKilled,   50, ChallengeRewardKind::UnlockItem,     43, 25 },
    { 15, "CURSE BEARER",    "HOLD 2 CURSED RELICS IN RUN", "PACT POOL UNLOCK",
       1,  6,  5, false, ChallengeMetric::RunCursedRelics,       2, ChallengeRewardKind::UnlockItem,     44, 30 },
    { 16, "SYNERGY APEX",    "REACH TIER 4 IN ANY SYNERGY", "PRISM POOL UNLOCK",
       1,  2,  5, false, ChallengeMetric::RunSynergyTier4,       1, ChallengeRewardKind::UnlockItem,     45, 30 },
    { 17, "HEAVY IMPACT",    "DEAL 85+ IN ONE BOSS HIT",    "ANVIL POOL UNLOCK",
       1,  1,  5, false, ChallengeMetric::BestSingleHit,        85, ChallengeRewardKind::UnlockItem,     46, 25 },
    { 18, "WORLD WALKER",    "CLEAR 3 DISTINCT BIOMES",     "COMPASS POOL UNLOCK",
       1,  2,  5, false, ChallengeMetric::BiomesClearedCount,    3, ChallengeRewardKind::UnlockItem,     47, 30 },
    { 19, "VAULT TYCOON",    "HOLD 450 COINS AT ONCE",      "MIDAS POOL UNLOCK",
       1,  4,  6, false, ChallengeMetric::MaxCoinsHeld,        450, ChallengeRewardKind::UnlockItem,     48, 30 },

    // --- TIER 2: MASTERY (20..29) ---
    { 20, "ACT III VICTOR",  "CLEAR FLOOR 12 MEGA BOSS",    "3 COSMIC SHARDS",
       2, 10,  8, false, ChallengeMetric::BestFloor,            13, ChallengeRewardKind::CosmicShards,    3, 35 },
    { 21, "ACT IV VICTOR",   "CLEAR FLOOR 16 MEGA BOSS",    "4 COSMIC SHARDS",
       2, 20, 12, false, ChallengeMetric::BestFloor,            17, ChallengeRewardKind::CosmicShards,    4, 45 },
    { 22, "REALM CONQUEROR", "CLEAR 6 DISTINCT BIOMES",     "60 LEGEND TOKENS",
       2, 18,  8, false, ChallengeMetric::BiomesClearedCount,    6, ChallengeRewardKind::LegendTokens,   60,  0 },
    { 23, "GRAND CARTOGRAPH","CLEAR 9 DISTINCT BIOMES",     "VOID ANCHOR POOL",
       2, 22, 12, false, ChallengeMetric::BiomesClearedCount,    9, ChallengeRewardKind::UnlockItem,     49, 50 },
    { 24, "BLITZ EXECUTION", "SLAY A BOSS IN <= 22 SEC",    "NITRO POOL UNLOCK",
       2, 11,  8, false, ChallengeMetric::FastestBossSec,       22, ChallengeRewardKind::UnlockItem,     50, 40 },
    { 25, "PINBALL GOD",     "REACH A 40X COMBO",           "PLASMA BALL SLOT",
       2, 12,  8, false, ChallengeMetric::MaxCombo,             40, ChallengeRewardKind::UnlockBall,      6, 40 },
    { 26, "IRON FORTRESS",   "BEAT 5 BOSSES FLAWLESSLY",    "AEGIS CROWN POOL",
       2,  8,  8, false, ChallengeMetric::FlawlessBosses,        5, ChallengeRewardKind::UnlockItem,     51, 40 },
    { 27, "TRIPLE STORM",    "TRIGGER 3 MULTIBALLS IN RUN", "SWARM CORE POOL",
       2,  5,  8, false, ChallengeMetric::RunMultiballs,         3, ChallengeRewardKind::UnlockItem,     52, 40 },
    { 28, "DAMNED COLLECTOR","HOLD 3 CURSED RELICS IN RUN", "OBSIDIAN BALL SLOT",
       2, 15, 10, false, ChallengeMetric::RunCursedRelics,       3, ChallengeRewardKind::UnlockBall,      7, 45 },
    { 29, "COSMIC BREAKER",  "DEFEAT FLOOR 20 FINAL BOSS",  "HARD + INFINITE",
       2, 21, 16, false, ChallengeMetric::NormalF20Clears,       1, ChallengeRewardKind::CosmicShards,    6, 75 },

    // --- TIER 3: APEX & SECRET (30..39) ---
    { 30, "FULL ARSENAL",    "UNLOCK 6 STARTER BALLS",      "GOLD BALL SKIN",
       3,  5,  8, false, ChallengeMetric::BallsUnlockedCount,    6, ChallengeRewardKind::UnlockCosmetic,  1, 45 },
    { 31, "MARKED ACOLYTE",  "EARN 6 BALL COMPLETION MARKS","STARLIGHT POOL",
       3, 29, 16, true,  ChallengeMetric::TotalMarksEarned,      6, ChallengeRewardKind::UnlockItem,     53, 50 },
    { 32, "MARKED MASTER",   "EARN 14 BALL MARKS TOTAL",    "COSMIC BALL SKIN",
       3, 31, 16, true,  ChallengeMetric::TotalMarksEarned,     14, ChallengeRewardKind::UnlockCosmetic,  2, 80 },
    { 33, "SOVEREIGN SLAYER","BEAT HARD F20 3-WAVE BOSS",   "SOVEREIGN CORE POOL",
       3, 29, 20, true,  ChallengeMetric::HardF20Clears,         1, ChallengeRewardKind::UnlockItem,     54, 100 },
    { 34, "SHATTERED REALMS","BREAK 40 BOSS BARRIERS",      "BREAKER BALL SLOT",
       3,  1, 12, false, ChallengeMetric::BarriersBroken,       40, ChallengeRewardKind::UnlockBall,      8, 50 },
    { 35, "ENDLESS DESCENT", "REACH FLOOR 25 IN INFINITE",  "5 COSMIC SHARDS",
       3, 29, 20, true,  ChallengeMetric::InfiniteBestFloor,    25, ChallengeRewardKind::CosmicShards,    5, 60 },
    { 36, "ABYSSAL RUNNER",  "REACH FLOOR 35 IN INFINITE",  "VOID CORE BALL SLOT",
       3, 35, 20, true,  ChallengeMetric::InfiniteBestFloor,    35, ChallengeRewardKind::UnlockBall,      9, 80 },
    { 37, "ETERNAL FLIPPER", "REACH FLOOR 50 IN INFINITE",  "CROWN OF FLIPPERS",
       3, 36, 20, true,  ChallengeMetric::InfiniteBestFloor,    50, ChallengeRewardKind::UnlockCosmetic,  3, 120 },
    { 38, "TITAN CRUSHER",   "DEAL 150+ IN ONE BOSS HIT",   "NOVA CANNON POOL",
       3, 17, 12, true,  ChallengeMetric::BestSingleHit,       150, ChallengeRewardKind::UnlockItem,     55, 65 },
    { 39, "SOUL HARVESTER",  "SACRIFICE 40 BALLS LIFETIME", "REAPER BALL SLOT",
       3, 13, 12, true,  ChallengeMetric::TotalSacrifices,      40, ChallengeRewardKind::UnlockBall,     10, 75 }
};

inline const ChallengeDef& getChallengeDef(int id) {
    return (id >= 0 && id < kChallengeCount) ? kChallenges[id] : kChallenges[0];
}

} // namespace data
