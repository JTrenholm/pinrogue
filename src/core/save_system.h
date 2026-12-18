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
inline constexpr const char* kSaveDirPath = "sdmc:/3ds/pinrogue";
inline constexpr const char* kSettingsPath = "sdmc:/3ds/pinrogue/settings.cfg";

enum class ColorblindMode : uint8_t {
    Default = 0,
    Deuteranopia,
    HighContrast
};

enum class FlipperMap : uint8_t {
    ShoulderButtons = 0, // L/ZL + R/ZR
    DpadAndFace          // D-Left + A/B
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
    RunSummary
};

struct UserSettings {
    bool sfxEnabled = true;
    float sfxVolume01 = 1.0f;       // 0.0, 0.5, 1.0
    float shakeScale = 0.85f;       // 0.0 = off, 0.45 = low, 0.85 = full
    bool hitStopFlash = true;
    ColorblindMode colorblind = ColorblindMode::Default;
    uint8_t defaultCameraMode = 0;  // 0 = Follow, 1 = LowerLock
    FlipperMap flipperMap = FlipperMap::ShoulderButtons;
    NudgeSens nudgeSens = NudgeSens::Medium;
};

struct ActiveRunSave {
    uint8_t active = 0;
    uint8_t phase = static_cast<uint8_t>(RunPhase::None);
    uint8_t modeFlags = 0;          // bit0 = Hard, bit1 = Infinite
    uint8_t starterBallId = static_cast<uint8_t>(data::StarterBallId::Steel);

    uint8_t currentMutatorId = static_cast<uint8_t>(data::FloorMutatorId::StandardCrypt);
    uint8_t nextOptionA = static_cast<uint8_t>(data::FloorMutatorId::StandardCrypt);
    uint8_t nextOptionB = static_cast<uint8_t>(data::FloorMutatorId::LowGravity);
    uint8_t activeBossId = static_cast<uint8_t>(data::BossId::ClockworkMechBeast);

    uint8_t currentBiomeId = 0;
    uint8_t nextBiomeA = 0;
    uint8_t nextBiomeB = 1;
    uint8_t reservedPad = 0;

    uint32_t runSeed = 0x50494E31u;
    int32_t floorNum = 1;
    int32_t prepBallsLeft = 3;
    int32_t bossHullHearts = 3;
    int32_t xp = 0;
    int32_t coins = 0;
    int32_t runLegendEarned = 0;
    int32_t baseDamageBonus = 0;
    float dread01 = 0.0f;

    int32_t handCardCount = 0;
    uint16_t handCardIds[data::kMaxHandCards]{};
    uint8_t handCardDurations[data::kMaxHandCards]{};

    int32_t relicCount = 0;
    uint16_t relicIds[data::kMaxRunRelics]{};
    uint8_t relicDurations[data::kMaxRunRelics]{};

    uint8_t socketPieces[cfg::kMaxSockets]{};
    uint8_t socketDurations[cfg::kMaxSockets]{};

    // Run Summary stats
    int32_t runBumpersHit = 0;
    int32_t runRampsCleared = 0;
    int32_t runBossDamage = 0;
    int32_t runMinionsKilled = 0;
    int32_t runDivesUsed = 0;
    int32_t runMaxCombo = 0;
};

struct SaveSlot {
    uint8_t occupied = 0;
    uint8_t tutorialDone = 0;
    uint8_t hardModeUnlocked = 0;
    uint8_t infiniteModeUnlocked = 0;

    char playerName[kPlayerNameMax]{};

    // Permanent meta-progression
    int32_t legendaryTokens = 0;
    int32_t cosmicShards = 0;
    uint32_t unlockedBallsMask = 0x1u; // bit 0 = Steel unlocked by default
    uint32_t unlockedItemsMask = 0x0u;
    uint8_t ballCosmeticId = 0;
    uint8_t metaLevels[kMetaUpgradeCount]{}; // 0=XP+, 1=Coins+, 2=Save+, 3=Dmg+

    // Lifetime milestone counters
    int32_t totalRuns = 0;
    int32_t bestFloor = 0;
    int32_t bossesDefeated = 0;
    int32_t barriersBroken = 0;
    int32_t multiballsTriggered = 0;
    int32_t maxComboEver = 0;
    int32_t maxCoinsHeld = 0;

    // Launch-point mid-run checkpoint
    ActiveRunSave run{};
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

void formatSlotPath(int slotIndex, char* outBuf, size_t outSize);
bool loadSaveSlot(int slotIndex, SaveSlot& out);
bool saveSaveSlot(int slotIndex, const SaveSlot& in);
bool deleteSaveSlot(int slotIndex);
void loadAllSaveSlots(SaveSlot slots[kMaxSaveSlots]);

} // namespace core
