#pragma once

#include <cstddef>
#include <cstdint>

#include "data/balls_data.h"
#include "data/boss_data.h"
#include "data/constants.h"
#include "data/items_data.h"

namespace core {

inline constexpr int kMaxSaveSlots = 3;
inline constexpr int kPlayerNameMax = 16;
inline constexpr int kMetaUpgradeCount = 4;
inline constexpr int kMaxBallMarkSlots = 32;
inline constexpr int kMaxFreePlayBoards = 16;
inline constexpr int kFreePlayUnlockTokens = 25;
inline constexpr const char* kSaveDirPath = "sdmc:/3ds/pinrogue";
inline constexpr const char* kSettingsPath = "sdmc:/3ds/pinrogue/settings.cfg";

enum class ColorblindMode : uint8_t {
    Default = 0,
    Deuteranopia,
    HighContrast
};

enum class FlipperMap : uint8_t {
    ShoulderButtons = 0,
    DpadAndFace
};

enum class NudgeSens : uint8_t {
    Low = 0,
    Medium,
    High
};

enum class RunPhase : uint8_t {
    None = 0,
    StarterPick,
    PrepBalls,
    LevelUpDraft,
    BossBattle,
    BetweenShop,
    BoardRoulette,
    RunSummary,
    FreePlay
};

struct UserSettings {
    bool sfxEnabled = true;
    bool bgmEnabled = true;
    float sfxVolume01 = 1.0f;
    float shakeScale = 0.85f;
    bool hitStopFlash = true;
    ColorblindMode colorblind = ColorblindMode::Default;
    uint8_t defaultCameraMode = 0;
    FlipperMap flipperMap = FlipperMap::ShoulderButtons;
    NudgeSens nudgeSens = NudgeSens::Medium;
    bool stereo3dEnabled = false;
};

struct ActiveRunSave {
    uint8_t active = 0;
    uint8_t phase = static_cast<uint8_t>(RunPhase::None);
    uint8_t modeFlags = 0;
    uint8_t starterBallId = static_cast<uint8_t>(data::StarterBallId::Steel);

    uint8_t currentMutatorId = static_cast<uint8_t>(data::FloorMutatorId::StandardCrypt);
    uint8_t nextOptionA = static_cast<uint8_t>(data::FloorMutatorId::StandardCrypt);
    uint8_t nextOptionB = static_cast<uint8_t>(data::FloorMutatorId::LowGravity);
    uint8_t activeBossId = static_cast<uint8_t>(data::BossId::ClockworkMechBeast);

    uint8_t currentBiomeId = 0;
    uint8_t nextBiomeA = 0;
    uint8_t nextBiomeB = 1;
    uint8_t activeFloorVariant = 0;

    uint16_t visitedBiomesMask = 0;
    uint8_t nextVariantA = 0;
    uint8_t nextVariantB = 1;

    uint32_t runSeed = 0x50494E31u;
    uint32_t foughtBossesMask = 0u;
    int32_t floorNum = 1;
    int32_t prepBallsLeft = 3;
    int32_t bossHullHearts = 3;
    int32_t xp = 0;
    int32_t coins = 0;
    int32_t runLegendEarned = 0;
    int32_t baseDamageBonus = 0;
    int32_t shopDmgBuys = 0;
    int32_t shopRerollsThisFloor = 0;
    float dread01 = 0.0f;

    int32_t handCardCount = 0;
    uint16_t handCardIds[data::kMaxHandCards]{};
    uint8_t handCardDurations[data::kMaxHandCards]{};
    uint8_t handCardUpgradedMask = 0u;
    uint8_t encounterKind = 0u;
    uint8_t runCardsCastInAct = 0u;
    uint8_t runActNoCardCleared = 0u;

    int32_t relicCount = 0;
    uint16_t relicIds[data::kMaxRunRelics]{};
    uint8_t relicDurations[data::kMaxRunRelics]{};

    uint8_t socketPieces[cfg::kMaxSockets]{};
    uint8_t socketDurations[cfg::kMaxSockets]{};

    int32_t runBumpersHit = 0;
    int32_t runRampsCleared = 0;
    int32_t runBossDamage = 0;
    int32_t runMinionsKilled = 0;
    int32_t runDivesUsed = 0;
    int32_t runMaxCombo = 0;
    int32_t runMultiballs = 0;
    int32_t runEncountersCleared = 0;
    uint8_t runSynergyTier4Hit = 0;
    uint8_t runSecretVaults = 0;
    uint8_t runBossFlawless = 1;
    uint8_t roulettePicksUsed = 0;
};

struct SaveSlot {
    uint8_t occupied = 0;
    uint8_t tutorialDone = 0;
    uint8_t hardModeUnlocked = 0;
    uint8_t infiniteModeUnlocked = 0;

    char playerName[kPlayerNameMax]{};

    int32_t legendaryTokens = 0;
    int32_t cosmicShards = 0;
    uint32_t unlockedBallsMask = 0x1u;
    uint32_t unlockedItemsMask = 0x0u;
    uint64_t unlockedItemsExt[4]{};
    uint64_t challengesMask = 0ull;
    uint16_t clearedBiomesMask = 0u;
    uint16_t unlockedCosmeticsMask = 0x1u;
    uint8_t ballCosmeticId = 0;
    uint8_t metaLevels[kMetaUpgradeCount]{};
    uint8_t freePlayUnlocked = 0;
    uint16_t freePlayBoardsMask = 0x1u;
    uint8_t ballMarks[kMaxBallMarkSlots]{};

    int32_t freePlayHighScores[kMaxFreePlayBoards]{};

    int32_t totalRuns = 0;
    int32_t bestFloor = 0;
    int32_t bossesDefeated = 0;
    int32_t barriersBroken = 0;
    int32_t multiballsTriggered = 0;
    int32_t maxComboEver = 0;
    int32_t maxCoinsHeld = 0;
    int32_t totalSacrifices = 0;
    int32_t totalRampsCleared = 0;
    int32_t totalMinionsKilled = 0;
    int32_t totalBumpersHit = 0;
    int32_t fastestBossSec = 0;
    int32_t bestSingleHit = 0;
    int32_t flawlessBosses = 0;
    int32_t normalF20Clears = 0;
    int32_t hardF20Clears = 0;
    int32_t infiniteBestFloor = 0;
    int32_t secretVaultsTriggered = 0;
    int32_t encountersClearedTotal = 0;
    int32_t hardBestFloor = 0;

    uint8_t reservedFuture[64]{};

    ActiveRunSave run{};

    struct alignas(8) V3Ext {
        uint16_t unlockedPalettesMask = 0x1u;
        uint16_t unlockedFlippersMask = 0x1u;
        uint16_t unlockedBumpersMask = 0x1u;
        uint16_t unlockedTrailsMask = 0x1u;
        uint8_t equippedPaletteId = 0u;
        uint8_t equippedFlipperId = 0u;
        uint8_t equippedBumperId = 0u;
        uint8_t equippedTrailId = 0u;
        uint8_t stereo3dEnabled = 0u;
        uint8_t v3Flags = 0u;
        uint16_t dailyGoalsCleared = 0u;
        uint8_t reservedV3[16]{};
    } v3{};
};

UserSettings defaultSettings();
bool loadSettings(const char* path, UserSettings& out);
bool saveSettings(const char* path, const UserSettings& in);

SaveSlot defaultSaveSlot();
void sanitizePlayerName(const char* src, char dst[kPlayerNameMax]);
void initNewProfile(SaveSlot& slot, const char* name);
void clearActiveRun(SaveSlot& slot);

bool isBallUnlocked(const SaveSlot& slot, data::StarterBallId id);
void unlockBall(SaveSlot& slot, data::StarterBallId id);
bool isBallIndexUnlocked(const SaveSlot& slot, int idx);
void unlockBallIndex(SaveSlot& slot, int idx);

bool isItemUnlocked(const SaveSlot& slot, uint16_t itemId);
void unlockItem(SaveSlot& slot, uint16_t itemId);

bool isItemEncountered(const SaveSlot& slot, uint16_t itemId);
void markItemEncountered(SaveSlot& slot, uint16_t itemId);
int countEncounteredItems(const SaveSlot& slot);
bool isSynergyDiscovered(const SaveSlot& slot, int archIdx, bool tier4);
void markSynergyDiscovered(SaveSlot& slot, int archIdx, bool tier4);
int countDiscoveredSynergies(const SaveSlot& slot);

bool isChallengeDone(const SaveSlot& slot, int id);
void setChallengeDone(SaveSlot& slot, int id);

bool hasBallMark(const SaveSlot& slot, int ballIdx, uint8_t markBit);
void setBallMark(SaveSlot& slot, int ballIdx, uint8_t markBit);
int countTotalBallMarks(const SaveSlot& slot);
int countSetBits32(uint32_t mask);
int countSetBits64(uint64_t mask);

inline uint8_t getSocketUpgradedMask(const SaveSlot& slot) { return slot.reservedFuture[33]; }
inline void setSocketUpgradedMask(SaveSlot& slot, uint8_t mask) { slot.reservedFuture[33] = mask; }
inline bool isSocketUpgraded(const SaveSlot& slot, int socketIdx) {
    return (socketIdx >= 0 && socketIdx < cfg::kMaxSockets) && ((slot.reservedFuture[33] & (1u << socketIdx)) != 0u);
}
inline void setSocketUpgraded(SaveSlot& slot, int socketIdx, bool mk2) {
    if (socketIdx < 0 || socketIdx >= cfg::kMaxSockets) return;
    if (mk2) slot.reservedFuture[33] |= static_cast<uint8_t>(1u << socketIdx);
    else slot.reservedFuture[33] &= static_cast<uint8_t>(~(1u << socketIdx));
}
inline uint16_t getRelicUpgradedMask(const SaveSlot& slot) {
    return static_cast<uint16_t>(slot.reservedFuture[34]) |
           (static_cast<uint16_t>(slot.reservedFuture[35]) << 8);
}
inline void setRelicUpgradedMask(SaveSlot& slot, uint16_t mask) {
    slot.reservedFuture[34] = static_cast<uint8_t>(mask & 0xFFu);
    slot.reservedFuture[35] = static_cast<uint8_t>((mask >> 8) & 0xFFu);
}
inline bool isRelicUpgraded(const SaveSlot& slot, int relicIdx) {
    return (relicIdx >= 0 && relicIdx < 16) && ((getRelicUpgradedMask(slot) & (1u << relicIdx)) != 0u);
}
inline void setRelicUpgraded(SaveSlot& slot, int relicIdx, bool mk2) {
    if (relicIdx < 0 || relicIdx >= 16) return;
    uint16_t m = getRelicUpgradedMask(slot);
    if (mk2) m |= static_cast<uint16_t>(1u << relicIdx);
    else m &= static_cast<uint16_t>(~(1u << relicIdx));
    setRelicUpgradedMask(slot, m);
}
inline void clearRunUpgradeMasks(SaveSlot& slot) {
    slot.reservedFuture[33] = 0u;
    slot.reservedFuture[34] = 0u;
    slot.reservedFuture[35] = 0u;
}
inline bool isPortalDiscovered(const SaveSlot& slot, data::BiomeId biome) {
    const int b = static_cast<int>(biome);
    if (b < 0 || b >= 16) return false;
    const uint16_t m = static_cast<uint16_t>(slot.reservedFuture[36]) |
                       (static_cast<uint16_t>(slot.reservedFuture[37]) << 8);
    return (m & (1u << b)) != 0u;
}
inline void markPortalDiscovered(SaveSlot& slot, data::BiomeId biome) {
    const int b = static_cast<int>(biome);
    if (b < 0 || b >= 16) return;
    uint16_t m = static_cast<uint16_t>(slot.reservedFuture[36]) |
                 (static_cast<uint16_t>(slot.reservedFuture[37]) << 8);
    m |= static_cast<uint16_t>(1u << b);
    slot.reservedFuture[36] = static_cast<uint8_t>(m & 0xFFu);
    slot.reservedFuture[37] = static_cast<uint8_t>((m >> 8) & 0xFFu);
}

int freePlayBoardCost(data::BiomeId biome);
bool isFreePlayBoardUnlocked(const SaveSlot& slot, data::BiomeId biome);
void unlockFreePlayBoard(SaveSlot& slot, data::BiomeId biome);
bool recordFreePlayHighScore(SaveSlot& slot, data::BiomeId biome, int32_t score);

void formatSlotPath(int slotIndex, char* outBuf, size_t outSize);
bool loadSaveSlot(int slotIndex, SaveSlot& out);
bool saveSaveSlot(int slotIndex, const SaveSlot& in);
bool deleteSaveSlot(int slotIndex);
void loadAllSaveSlots(SaveSlot slots[kMaxSaveSlots]);

}
