#pragma once

#include <cstdint>

#include "core/boss_system.h"
#include "core/challenge_system.h"
#include "core/event_bus.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/save_system.h"
#include "data/balls_data.h"
#include "data/boss_data.h"
#include "data/constants.h"
#include "data/items_data.h"
#include "data/tuning.h"

namespace core {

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

/**
 * @brief Full pure-C++17 roguelite state machine (StarterPick -> PrepBalls -> Draft -> Boss -> Shop -> Roulette -> Summary).
 */
class GameState {
public:
    void bindSlot(SaveSlot* slot, int slotIndex);
    void beginNewRun(Rng& rng, data::StarterBallId ballId = data::StarterBallId::Steel, uint8_t modeFlags = 0);
    void resumeFromSave(PinballWorld& world, BossSystem& boss, Rng& rng);
    bool saveLaunchCheckpointToSlot();
    void abandonRun();

    bool pickStarterOption(int offerIdx, PinballWorld& world, EventBus& bus, Rng& rng);
    bool buyDraftOption(int offerIdx, PinballWorld& world, EventBus& bus, Rng& rng);
    bool rerollDraftOffers(EventBus& bus, Rng& rng);
    void finishDraftAndLaunch(PinballWorld& world, EventBus& bus, Rng& rng);

    bool buyShopOption(int offerIdx, EventBus& bus);
    bool buyShopBonusUpgrade(EventBus& bus);
    void enterBoardRoulette(EventBus& bus, Rng& rng);
    bool pickRouletteOption(int optIdx, PinballWorld& world, EventBus& bus, Rng& rng);
    void spinFreeRoulette(PinballWorld& world, EventBus& bus, Rng& rng);

    bool isPlacingSocketPiece() const { return pendingSocket_.active; }
    uint16_t pendingSocketItemId() const { return pendingSocket_.itemId; }
    const char* pendingSocketPieceName() const;
    bool placePendingSocketPiece(int socketIdx, PinballWorld& world, EventBus& bus, Rng& rng);
    void cancelPendingSocketPiece(EventBus& bus);

    void debugJumpToBoss(PinballWorld& world, BossSystem& boss, EventBus& bus);
    void debugJumpToFinalBoss(bool hardMode, PinballWorld& world, BossSystem& boss,
                              const cfg::TuningConfig& baseTuning, EventBus& bus);
    void debugJumpToBiome(data::BiomeId biome, PinballWorld& world, BossSystem& boss,
                          const cfg::TuningConfig& baseTuning, EventBus& bus);
    bool castHandCard(int handIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);
    void devFillAndChargeDeck(EventBus& bus);
    void handleDiveSacrifice(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng);

    void stepPlay(float dtSec, PinballWorld& world, BossSystem& boss,
                  const cfg::TuningConfig& baseTuning, EventBus& bus, Rng& rng);

    RunPhase phase() const;
    bool isPlayablePhase() const;
    const ActiveRunSave& run() const;
    const SaveSlot* slot() const { return slot_; }

    SynergyCounts synergies() const;
    const OfferSlot& offer(int i) const { return offers_[(i >= 0 && i < 3) ? i : 0]; }
    float handCharge01(int i) const { return (i >= 0 && i < data::kMaxHandCards) ? handCharge01_[i] : 0.0f; }
    data::TablePieceKind socketPiece(int i) const;
    float socketFlashTimer(int i) const { return (i >= 0 && i < cfg::kMaxSockets) ? socketFlash_[i] : 0.0f; }

    float dread01() const { return run().dread01; }
    bool isDreadWarning() const { return phase() == RunPhase::PrepBalls && run().dread01 >= 0.50f; }
    bool isMagnetActive() const { return magnetTimer_ > 0.0f; }
    int cardShards() const { return cardShards_; }
    const char* statusLine() const { return statusLine_; }

    bool isHardMode() const { return (run().modeFlags & 0x1u) != 0u; }
    bool isInfiniteMode() const { return (run().modeFlags & 0x2u) != 0u; }
    int shopDmgCost() const { return 25 + 15 * static_cast<int>(run().shopDmgBuys); }
    const ChallengeToastQueue& toasts() const { return toasts_; }
    void updateToasts(float dtSec) { toasts_.update(dtSec); }

    cfg::TuningConfig effectiveTuning(const cfg::TuningConfig& base, const PinballWorld& world) const;
    BallType primaryBallType() const;

private:
    void persistCheckpoint();
    void snapshotLaunchCheckpoint();
    void setStatus(const char* fmt, ...);
    void rollOffers(bool isShop, bool isStarter, Rng& rng);
    void rollRouletteOptions(Rng& rng);
    bool applyRouletteChoice(int optIdx, bool isFreeSpin, PinballWorld& world, EventBus& bus);
    bool isItemPoolUnlocked(int catalogIdx) const;
    bool hasRelicOp(data::EffectOp op, float* outSumA = nullptr, float* outSumB = nullptr) const;
    int countSocketPiece(data::TablePieceKind kind) const;
    bool grantItem(uint16_t itemId);
    void grantCardShardReward(EventBus& bus, Rng& rng);
    void tickDurations(data::ItemDuration target);
    void addChargeAll(float delta);
    void addXp(int rawXp);
    void addCoins(int rawCoins);

    void applyPhysicsModifiers(PinballWorld& world, const cfg::TuningConfig& baseTuning, const BossSystem& boss);
    void stepMountedSockets(float dtSec, PinballWorld& world, BossSystem& boss,
                            BossStepResult& bossAccum, EventBus& bus);
    void processPlayEvents(PinballWorld& world, BossSystem& boss,
                           BossStepResult& bossAccum, EventBus& bus, Rng& rng);
    void enterBossBattle(PinballWorld& world, BossSystem& boss, bool enragedBarrier, EventBus& bus);
    void completeBossVictory(BossSystem& boss, EventBus& bus, Rng& rng);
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
    bool hasLaunchCheckpoint_ = false;

    OfferSlot offers_[3]{};
    PendingSocketPlacement pendingSocket_{};
    float handCharge01_[data::kMaxHandCards]{};
    float socketCooldowns_[cfg::kMaxSockets]{};
    float socketFlash_[cfg::kMaxSockets]{};
    char statusLine_[48] = "PICK A STARTER BONUS";

    float voltTimer_ = 0.0f;
    float magnetTimer_ = 0.0f;
    bool overclockActive_ = false;
    bool twinCompanionSpawned_ = false;
    float debtTaxTimer_ = 0.0f;
    float gildedHoldTimer_ = 0.0f;
    int skillChainStage_ = 0;
    float skillChainTimer_ = 0.0f;
    int cardShards_ = 0;
    int voltHitCounter_ = 0;
    int voltCoreHitCounter_ = 0;
    float bossFightSec_ = 0.0f;
    ChallengeToastQueue toasts_{};
};

} // namespace core
