#pragma once

#include <cstddef>
#include <cstdint>

#include "core/boss_system.h"
#include "core/challenge_system.h"
#include "core/event_bus.h"
#include "core/item_effects.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/save_system.h"
#include "core/seed_codec.h"
#include "data/balls_data.h"
#include "data/boss_data.h"
#include "data/constants.h"
#include "data/custom_table.h"
#include "data/items_data.h"
#include "data/tuning.h"

namespace core {

enum class ShopMerchantKind : uint8_t {
    FlipAndFlop = 0,
    SoloFlipPieces,
    SoloFlopRelics,
    DevilCursed
};

struct OfferSlot {
    uint16_t itemId = 0;
    int cost = 0;
    bool sold = false;
};

struct SynergyCounts {
    int kinetic = 0;
    int swarm = 0;
    int volt = 0;
    int greed = 0;
};

struct PrepLootDrone {
    bool active = false;
    uint8_t kind = 0;
    float xPx = 0.0f;
    float yPx = 0.0f;
    float vxPx = 0.0f;
    float vyPx = 0.0f;
    float radiusPx = 10.5f;
    float spinRad = 0.0f;
    float lifeSec = 0.0f;
};

enum class BonusRoomKind : uint8_t {
    None = 0,
    CoinRush,
    ShadowMiniBoss,
    VaultLock
};

struct BonusTarget {
    bool active = false;
    float xPx = 0.0f;
    float yPx = 0.0f;
    float vxPx = 0.0f;
    float radiusPx = 11.0f;
    int hp = 1;
    int maxHp = 1;
};

class GameState {
public:
    static constexpr int kMaxOfferSlots = 4;
    static constexpr int kMaxPrepDrones = 2;
    static constexpr int kMaxBonusTargets = 6;
    static constexpr float kSecretPortalXPx = 119.0f;
    static constexpr float kSecretPortalYPx = 126.0f;
    static constexpr float kSecretPortalRadiusPx = 15.0f;
    static constexpr float kSecretPortalDurationSec = 18.0f;
    static constexpr float kBonusRoomDurationSec = 15.0f;
    static constexpr float kVaultBonusDurationSec = 30.0f;
    static constexpr float kVaultPinRadiusPx = 14.5f;
    static constexpr data::Vec2 kVaultPinPos[3] = {
        {64.0f, 104.0f}, {119.0f, 86.0f}, {174.0f, 104.0f}
    };
    static int miniActFloorInAct(int floorNum, bool isInfinite);
    static const char* bossArenaStyleLabel(data::BossArenaStyle style);

    void bindSlot(SaveSlot* slot, int slotIndex);
    void beginNewRun(Rng& rng, data::StarterBallId ballId = data::StarterBallId::Steel,
                     uint8_t modeFlags = 0, uint32_t fixedSeed = 0u);
    void beginDailyRun(uint32_t ymd, PinballWorld& world, BossSystem& boss,
                       EventBus& bus, Rng& rng);
    void formatActiveSeedCode(char outBuf[16]) const;
    void resumeFromSave(PinballWorld& world, BossSystem& boss, Rng& rng);
    bool saveLaunchCheckpointToSlot();
    void flushPendingSave();
    void abandonRun();

    void beginFreePlay(Rng& rng, data::BiomeId biome, data::StarterBallId ballId,
                       PinballWorld& world, BossSystem& boss);
    void beginCustomFreePlay(Rng& rng, const data::CustomTableSpec& spec, data::StarterBallId ballId,
                             PinballWorld& world, BossSystem& boss);
    void exitFreePlay();
    bool isFreePlay() const { return freePlayActive_; }
    bool isCustomFreePlay() const { return freePlayActive_ && freePlayIsCustom_; }
    const char* freePlayBoardTitle() const;
    bool isFreePlayGameOver() const { return freePlayActive_ && freePlayGameOver_; }
    int32_t freePlayScore() const { return freePlayScore_; }
    bool freePlayNewRecord() const { return freePlayNewRecord_; }

    bool pickStarterOption(int offerIdx, PinballWorld& world, EventBus& bus, Rng& rng);
    bool buyDraftOption(int offerIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    bool rerollDraftOffers(EventBus& bus, Rng& rng);
    void finishDraftAndLaunch(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    bool isPreBossDraft() const { return phase() == RunPhase::LevelUpDraft && pendingBossAfterDraft_; }
    int carryoverBallCount() const { return carryoverExtraBalls_; }

    bool buyShopOption(int offerIdx, EventBus& bus);
    bool buyShopBonusUpgrade(EventBus& bus);
    bool rerollShopOffers(EventBus& bus, Rng& rng);
    bool buyShopHullPatch(EventBus& bus);
    bool buyShopMk2Upgrade(EventBus& bus);
    bool buyShopKickbackUpgrade(EventBus& bus);
    int shopRerollCost() const;
    int roulettePickCost() const;
    int shopKickbackLevel() const;
    int shopKickbackCost() const;
    bool canBuyShopKickback() const;
    bool canBuyShopMk2() const;
    int maxHullHearts(const PinballWorld& world) const;
    void enterBoardRoulette(EventBus& bus, Rng& rng);
    bool pickRouletteOption(int optIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void spinFreeRoulette(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void applyFreeRoulettePick(int optIdx, PinballWorld& world, BossSystem& boss, EventBus& bus);

    bool isBoardIntroActive() const { return boardIntroActive_; }
    void dismissBoardIntro(EventBus& bus);
    bool isForgeActive() const { return forgeActive_; }
    bool hasAnyUpgradeableItem() const;
    bool isItemSlotMk2(uint8_t kind, int slotIdx) const;
    int forgeUpgradeCost(uint8_t kind) const { return (kind == 0u) ? 50 : ((kind == 1u) ? 55 : 60); }
    bool forgeUpgradeItem(uint8_t kind, int slotIdx, EventBus& bus);
    void finishForge(EventBus& bus);
    bool isFloorOverlayActive() const { return boardIntroActive_ || forgeActive_ || pendingSocket_.active || relocatingSockets_; }

    bool isPlacingSocketPiece() const { return pendingSocket_.active; }
    bool isRelocatingSockets() const { return relocatingSockets_; }
    bool isSocketOverlayActive() const { return pendingSocket_.active || relocatingSockets_; }
    int relocateSelectedSocket() const { return relocateFromSocket_; }
    uint16_t pendingSocketItemId() const { return pendingSocket_.itemId; }
    const char* pendingSocketPieceName() const;
    bool placePendingSocketPiece(int socketIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void cancelPendingSocketPiece(EventBus& bus);
    bool selectRelocateSocket(int socketIdx, PinballWorld& world, EventBus& bus);
    bool deleteRelocateSocket(int socketIdx, EventBus& bus);
    void finishRelocateSockets(EventBus& bus);

    void debugJumpToBoss(PinballWorld& world, BossSystem& boss, EventBus& bus);
    void debugJumpToFinalBoss(bool hardMode, PinballWorld& world, BossSystem& boss,
                              const cfg::TuningConfig& baseTuning, EventBus& bus);
    void debugJumpToBiome(data::BiomeId biome, PinballWorld& world, BossSystem& boss,
                          const cfg::TuningConfig& baseTuning, EventBus& bus);
    bool castHandCard(int handIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void devFillAndChargeDeck(EventBus& bus);
    bool devApplyGrant(int grantId, EventBus& bus);
    void handleDiveSacrifice(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);

    void stepPlay(float dtSec, PinballWorld& world, BossSystem& boss,
                  const cfg::TuningConfig& baseTuning, EventBus& bus, Rng& rng);

    RunPhase phase() const;
    bool isPlayablePhase() const;
    const ActiveRunSave& run() const;
    const SaveSlot* slot() const { return slot_; }

    SynergyCounts synergies() const;
    int offerCount() const { return (phase() == RunPhase::BetweenShop) ? 4 : 3; }
    const OfferSlot& offer(int i) const { return offers_[(i >= 0 && i < kMaxOfferSlots) ? i : 0]; }
    ShopMerchantKind shopMerchant() const { return shopMerchant_; }
    const char* shopMerchantTitle() const;
    const char* shopMerchantBanter() const;
    float handCharge01(int i) const { return (i >= 0 && i < data::kMaxHandCards) ? handCharge01_[i] : 0.0f; }
    data::TablePieceKind socketPiece(int i) const;
    float socketFlashTimer(int i) const { return (i >= 0 && i < cfg::kMaxSockets) ? socketFlash_[i] : 0.0f; }

    float dread01() const { return run().dread01; }
    bool isDreadWarning() const { return phase() == RunPhase::PrepBalls && run().dread01 >= 0.50f; }
    bool isMagnetActive() const { return magnetTimer_ > 0.0f; }
    bool isIgnitionActive() const { return ignitionTimer_ > 0.0f; }
    bool isOverdriveBoardActive() const { return overdriveBoardTimer_ > 0.0f; }
    float physicsTimeScale() const { return (bulletTimeTimer_ > 0.0f) ? 0.55f : 1.0f; }
    int cardShards() const { return cardShards_; }
    float cardCastCooldown() const { return cardCastCooldown_; }
    float cardPowerBonus01() const { return cardPowerBonus01_; }
    bool hasPlayfieldBall() const { return prevInPlayfieldBalls_ > 0; }
    int lastBumperXp() const { return lastBumperXp_; }
    int lastFreePlayBumperPts() const { return lastFreePlayBumperPts_; }
    const PrepLootDrone& prepDrone(int i) const;
    bool isSecretPortalOpen() const { return secretPortalOpen_; }
    float secretPortalTimer() const { return secretPortalTimer_; }
    float secretPortalYPx() const { return secretPortalYPx_; }
    bool isInBonusRoom() const { return bonusRoomKind_ != BonusRoomKind::None; }
    BonusRoomKind bonusRoomKind() const { return bonusRoomKind_; }
    float bonusRoomTimer() const { return bonusRoomTimer_; }
    const BonusTarget& bonusTarget(int i) const;
    bool isVaultLockActive() const { return vaultRoomActive_; }
    int vaultPinStep() const { return vaultPinStep_; }
    float vaultPinFlash(int i) const { return (i >= 0 && i < 3) ? vaultPinFlash_[i] : 0.0f; }
    float vaultPinWrongTimer(int i) const { return (i >= 0 && i < 3) ? vaultPinWrongTimer_[i] : 0.0f; }
    bool isDailyObjectiveActive() const { return dailyObjectiveActive_; }
    const DailyChallengeSpec& dailySpec() const { return dailySpec_; }
    int dailyGoalProgress() const { return dailyGoalProgress_; }
    int dailyGoalTarget() const { return dailyGoalTarget_; }
    float dailyTimerSec() const { return dailyTimerSec_; }
    bool dailyGoalWon() const { return dailyGoalWon_; }
    int dailyStreakSnap() const { return dailyStreakSnap_; }
    bool dailyRewardJustEarned() const { return dailyRewardJustEarned_; }
    float dailyProgress01() const;
    void formatDailyHud(char* line1, size_t n1, char* line2, size_t n2) const;
    float arenaBannerTimer() const { return arenaBannerTimer_; }
    const char* statusLine() const { return statusLine_; }

    data::FloorEncounterKind activeEncounterKind() const;
    bool isNonBossEncounterActive() const;
    float encounterTimerSec() const { return encTimerSec_; }
    float encounterProgress01() const;
    void formatEncounterHud(char* line1, size_t n1, char* line2, size_t n2) const;

    bool isHardMode() const { return (run().modeFlags & 0x1u) != 0u; }
    bool isInfiniteMode() const { return (run().modeFlags & 0x2u) != 0u; }
    bool isDailyMode() const { return (run().modeFlags & 0x08u) != 0u; }
    bool isSeededMode() const { return (run().modeFlags & 0x40u) != 0u; }
    int shopDmgCost() const { return 25 + 15 * static_cast<int>(run().shopDmgBuys); }
    const ChallengeToastQueue& toasts() const { return toasts_; }
    void updateToasts(float dtSec) { toasts_.update(dtSec); }

    cfg::TuningConfig effectiveTuning(const cfg::TuningConfig& base, const PinballWorld& world) const;
    BallType primaryBallType() const;

private:
    ActiveRunSave& mutRun();
    RunComputedStats computeStats(const PinballWorld& world) const;
    ItemActionContext makeActionCtx(PinballWorld& world, BossSystem& boss, BossStepResult& accum,
                                    EventBus& bus, Rng& rng, const RunComputedStats& st);
    void resetRuntimeCounters();
    void persistCheckpoint();
    void snapshotLaunchCheckpoint();
    void setStatus(const char* fmt, ...);
    void rollShopMerchant(Rng& rng);
    void rollOffers(bool isShop, bool isStarter, Rng& rng);
    void rollRouletteOptions(Rng& rng);
    bool applyRouletteChoice(int optIdx, bool isFreeSpin, PinballWorld& world, BossSystem& boss, EventBus& bus);
    bool isItemPoolUnlocked(int catalogIdx) const;
    bool grantItem(uint16_t itemId);
    void recordSynergiesDiscovered();
    void grantCardShardReward(EventBus& bus, Rng& rng);
    void tickDurations(data::ItemDuration target);
    void addChargeAll(float delta, const PinballWorld& world);
    void addXp(int rawXp, const PinballWorld& world);
    void addCoins(int rawCoins, const PinballWorld& world);

    void applyPhysicsModifiers(PinballWorld& world, const cfg::TuningConfig& baseTuning, const BossSystem& boss);
    void stepMountedSockets(float dtSec, PinballWorld& world, BossSystem& boss,
                            BossStepResult& bossAccum, EventBus& bus, Rng& rng);
    void clearPrepDrones();
    void stepPrepDrones(float dtSec, PinballWorld& world, BossSystem& boss,
                        BossStepResult& bossAccum, EventBus& bus, Rng& rng);
    void clearBonusRoomState();
    void enterBonusRoom(PinballWorld& world, EventBus& bus, Rng& rng);
    void exitBonusRoom(PinballWorld& world, EventBus& bus, bool completedEarly);
    void stepVaultLock(float dtSec, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void finishDailyObjective(bool won, PinballWorld& world, BossSystem& boss, EventBus& bus);
    void stepSecretPortalAndBonusRoom(float dtSec, PinballWorld& world, EventBus& bus, Rng& rng);
    void stepFreePlay(PinballWorld& world, EventBus& bus, Rng& rng);
    void processFreePlayEvents(PinballWorld& world, EventBus& bus);
    void processPlayEvents(PinballWorld& world, BossSystem& boss,
                           BossStepResult& bossAccum, EventBus& bus, Rng& rng);
    void enterFloorEncounter(PinballWorld& world, BossSystem& boss, EventBus& bus);
    void enterPreBossDraftOrBattle(PinballWorld& world, BossSystem& boss, bool survivedTimer, EventBus& bus, Rng& rng);
    void enterBossBattle(PinballWorld& world, BossSystem& boss, bool enragedBarrier, EventBus& bus);
    void completeEncounterVictory(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void completeBossVictory(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void handleRunDefeat();
    void prepareFloorLaunch(PinballWorld& world, data::BiomeId biomeId, data::FloorMutatorId mutatorId,
                            int floorNum, uint8_t variantSeed);
    RunChallengeSnapshot buildChallengeSnapshot() const;
    void checkChallengesAndPersist();
    BossDamageModifiers buildBossDamageModifiers(const PinballWorld& world) const;

    struct PendingSocketPlacement {
        bool active = false;
        uint16_t itemId = 0;
        int offerIdx = -1;
        int paidCost = 0;
        bool paidInCoins = false;
        RunPhase returnPhase = RunPhase::None;
        bool launchAfterPlace = false;
    };

    SaveSlot* slot_ = nullptr;
    int slotIndex_ = 0;
    ActiveRunSave fallbackRun_{};
    ActiveRunSave summaryCache_{};
    ActiveRunSave launchCheckpoint_{};
    ActiveRunSave freePlayRun_{};
    bool hasLaunchCheckpoint_ = false;
    bool freePlayActive_ = false;
    bool freePlayIsCustom_ = false;
    bool freePlayGameOver_ = false;
    bool freePlayNewRecord_ = false;
    int32_t freePlayScore_ = 0;
    char freePlayCustomName_[data::kMaxCustomNameLen + 1]{};

    OfferSlot offers_[kMaxOfferSlots]{};
    ShopMerchantKind shopMerchant_ = ShopMerchantKind::FlipAndFlop;
    uint8_t shopBanterIdx_ = 0;
    PendingSocketPlacement pendingSocket_{};
    float handCharge01_[data::kMaxHandCards]{};
    float socketCooldowns_[cfg::kMaxSockets]{};
    float socketFlash_[cfg::kMaxSockets]{};
    uint8_t socketCounters_[cfg::kMaxSockets]{};
    char statusLine_[48] = "PICK A STARTER BONUS";

    float voltTimer_ = 0.0f;
    float magnetTimer_ = 0.0f;
    float bulletTimeTimer_ = 0.0f;
    float floatTimer_ = 0.0f;
    float ignitionTimer_ = 0.0f;
    float ignitionBonusPct_ = 0.0f;
    float gravityRailsCd_ = 0.0f;
    float overdriveBoardTimer_ = 0.0f;
    int vampireFlipperHits_ = 0;
    bool vampireHealUsedFloor_ = false;
    float cardCastCooldown_ = 0.0f;
    float cardPowerBonus01_ = 0.0f;
    bool boardIntroActive_ = false;
    bool forgeActive_ = false;
    bool relocatingSockets_ = false;
    int relocateFromSocket_ = -1;
    bool pendingBossAfterDraft_ = false;
    bool pendingBossEnraged_ = false;
    int carryoverExtraBalls_ = 0;
    bool carryoverOverclock_ = false;
    float carryoverMagnetSec_ = 0.0f;
    float carryoverVoltSec_ = 0.0f;
    float carryoverFloatSec_ = 0.0f;
    uint8_t fallbackSocketUpMask_ = 0u;
    uint16_t fallbackRelicUpMask_ = 0u;
    float plasmaAoeCd_ = 0.0f;
    float flipProcCd_ = 0.0f;
    float bossHitProcCd_ = 0.0f;
    bool overclockActive_ = false;
    bool twinCompanionSpawned_ = false;
    bool warpAnchorUsedFloor_ = false;
    bool phantomRescueUsedFloor_ = false;
    bool antimatterPhaseReady_ = true;
    bool freeShopPickAvailable_ = false;
    bool saveDirty_ = false;
    bool dreadCriticalWarned_ = false;
    int prevInPlayfieldBalls_ = 0;
    uint16_t lastCastCardId_ = 0;
    float gamblerGravMult_ = 1.0f;
    float gamblerDmgMult_ = 1.0f;
    float gamblerCoinMult_ = 1.0f;
    float rainbowRestDelta_ = 0.0f;
    float debtTaxTimer_ = 0.0f;
    float gildedHoldTimer_ = 0.0f;
    int skillChainStage_ = 0;
    float skillChainTimer_ = 0.0f;
    int cardShards_ = 0;
    int voltHitCounter_ = 0;
    int voltCoreHitCounter_ = 0;
    int goldMintCounter_ = 0;
    int hiveQueenCounter_ = 0;
    int runBossKillsForVampire_ = 0;
    int32_t runHardBossWith3Curses_ = 0;
    float bossFightSec_ = 0.0f;
    float prepSurvivorDmgBonus_ = 0.0f;
    float prepActivityTimer_ = 4.0f;
    bool prepStallWarned_ = false;
    bool secretPortalUsedFloor_ = false;
    int floorPortalRamps_ = 0;
    bool floorPortalDropBank_ = false;
    int lastBumperXp_ = 1;
    int lastFreePlayBumperPts_ = 25;

    PrepLootDrone prepDrones_[kMaxPrepDrones]{};
    float prepDroneSpawnTimer_ = 3.5f;
    float arenaBannerTimer_ = 0.0f;

    bool secretPortalOpen_ = false;
    float secretPortalTimer_ = 0.0f;
    float secretPortalYPx_ = 234.0f;
    BonusRoomKind bonusRoomKind_ = BonusRoomKind::None;
    float bonusRoomTimer_ = 0.0f;
    BonusTarget bonusTargets_[kMaxBonusTargets]{};
    int bonusCoinsEarned_ = 0;
    int bonusXpEarned_ = 0;
    float bonusHitCd_[cfg::kMaxBalls]{};
    bool vaultRoomActive_ = false;
    bool vaultRoomIsEncounter_ = false;
    int vaultPinStep_ = 0;
    float vaultPinFlash_[3]{};
    float vaultPinWrongTimer_[3]{};
    bool dailyObjectiveActive_ = false;
    DailyChallengeSpec dailySpec_{};
    int dailyGoalProgress_ = 0;
    int dailyGoalTarget_ = 0;
    float dailyTimerSec_ = 0.0f;
    float dailySpawnTimer_ = 0.0f;
    float dailyMortarTimer_ = 0.0f;
    bool dailyGoalWon_ = false;
    int dailyStreakSnap_ = 0;
    bool dailyRewardJustEarned_ = false;

    float encTimerSec_ = 0.0f;
    float encSpawnTimer_ = 0.0f;
    float encMortarTimer_ = 0.0f;
    float encTargetTimer_ = 0.0f;
    int encRampsDone_ = 0, encRampsGoal_ = 0;
    int encDropsDone_ = 0, encDropsGoal_ = 0;
    int encBumpersDone_ = 0, encBumpersGoal_ = 0;
    int encMinionsDone_ = 0, encMinionsGoal_ = 0;

    ChallengeToastQueue toasts_{};

public:
    bool isCurrentBiomePortalDiscovered() const {
        return slot_ && isPortalDiscovered(*slot_, static_cast<data::BiomeId>(run().currentBiomeId));
    }
    bool wantPortalRampSightline() const {
        return !freePlayActive_ && phase() == RunPhase::PrepBalls &&
               isCurrentBiomePortalDiscovered() &&
               !secretPortalUsedFloor_ && !secretPortalOpen_ && !isInBonusRoom() &&
               floorPortalRamps_ < 2;
    }
    bool wantPortalDropSightline() const {
        return !freePlayActive_ && phase() == RunPhase::PrepBalls &&
               isCurrentBiomePortalDiscovered() &&
               !secretPortalUsedFloor_ && !secretPortalOpen_ && !isInBonusRoom() &&
               !floorPortalDropBank_;
    }
};

}
