#include "core/challenge_system.h"

#include <cstdio>
#include <cstring>

namespace core {

void ChallengeToastQueue::push(const char* title, const char* detail) {
    if (count_ >= kMaxUnlockToasts) return;
    ChallengeToast& t = items_[count_++];
    std::snprintf(t.title, sizeof(t.title), "%s", title ? title : "UNLOCKED!");
    std::snprintf(t.detail, sizeof(t.detail), "%s", detail ? detail : "");
    if (count_ == 1) activeTimer_ = 3.2f;
}

void ChallengeToastQueue::update(float dtSec) {
    if (count_ <= 0) return;
    activeTimer_ -= dtSec;
    if (activeTimer_ <= 0.0f) {
        for (int i = 1; i < count_; ++i) items_[i - 1] = items_[i];
        --count_;
        activeTimer_ = (count_ > 0) ? 3.2f : 0.0f;
    }
}

bool isChallengeRevealed(const SaveSlot& slot, int id) {
    if (id < 0 || id >= data::kChallengeCount) return false;
    if (isChallengeDone(slot, id)) return true;
    const data::ChallengeDef& def = data::kChallenges[id];
    if (def.requiresHard && !slot.hardModeUnlocked) return false;
    if (slot.bestFloor < static_cast<int32_t>(def.minBestFloor)) return false;
    if (def.prereqId >= 0 && !isChallengeDone(slot, def.prereqId)) return false;
    return true;
}

void formatChallengeLockGate(const SaveSlot& slot, int id, char* outBuf, size_t outSize) {
    if (!outBuf || outSize == 0) return;
    if (id < 0 || id >= data::kChallengeCount) {
        outBuf[0] = '\0';
        return;
    }
    const data::ChallengeDef& def = data::kChallenges[id];
    if (def.requiresHard && !slot.hardModeUnlocked) {
        std::snprintf(outBuf, outSize, "CLEAR FLOOR 20 TO REVEAL");
    } else if (slot.bestFloor < static_cast<int32_t>(def.minBestFloor)) {
        std::snprintf(outBuf, outSize, "REACH FLOOR %u TO REVEAL", static_cast<unsigned>(def.minBestFloor));
    } else if (def.prereqId >= 0 && !isChallengeDone(slot, def.prereqId)) {
        std::snprintf(outBuf, outSize, "CLEAR TRIAL #%02d TO REVEAL", static_cast<int>(def.prereqId) + 1);
    } else {
        std::snprintf(outBuf, outSize, "LOCKED");
    }
}

int32_t getChallengeProgress(const SaveSlot& slot, const RunChallengeSnapshot& run, int id) {
    if (id < 0 || id >= data::kChallengeCount) return 0;
    const data::ChallengeDef& def = data::kChallenges[id];
    switch (def.metric) {
        case data::ChallengeMetric::BestFloor:             return slot.bestFloor;
        case data::ChallengeMetric::TotalRuns:             return slot.totalRuns;
        case data::ChallengeMetric::BossesDefeated:        return slot.bossesDefeated;
        case data::ChallengeMetric::BarriersBroken:        return slot.barriersBroken;
        case data::ChallengeMetric::MultiballsTotal:       return slot.multiballsTriggered;
        case data::ChallengeMetric::RunMultiballs:         return run.runMultiballs;
        case data::ChallengeMetric::MaxCombo:              return slot.maxComboEver;
        case data::ChallengeMetric::MaxCoinsHeld:          return slot.maxCoinsHeld;
        case data::ChallengeMetric::TotalSacrifices:       return slot.totalSacrifices;
        case data::ChallengeMetric::RunSacrifices:         return run.runSacrifices;
        case data::ChallengeMetric::TotalRampsCleared:     return slot.totalRampsCleared;
        case data::ChallengeMetric::TotalMinionsKilled:    return slot.totalMinionsKilled;
        case data::ChallengeMetric::TotalBumpersHit:       return slot.totalBumpersHit;
        case data::ChallengeMetric::FastestBossSec:        return slot.fastestBossSec;
        case data::ChallengeMetric::BestSingleHit:         return slot.bestSingleHit;
        case data::ChallengeMetric::FlawlessBosses:        return slot.flawlessBosses;
        case data::ChallengeMetric::BiomesClearedCount:    return countSetBits32(slot.clearedBiomesMask);
        case data::ChallengeMetric::BallsUnlockedCount:    return countSetBits32(slot.unlockedBallsMask);
        case data::ChallengeMetric::RunCursedRelics:       return run.runCursedRelics;
        case data::ChallengeMetric::RunSynergyTier4:       return run.runSynergyTier4;
        case data::ChallengeMetric::NormalF20Clears:       return slot.normalF20Clears;
        case data::ChallengeMetric::HardF20Clears:         return slot.hardF20Clears;
        case data::ChallengeMetric::InfiniteBestFloor:     return slot.infiniteBestFloor;
        case data::ChallengeMetric::TotalMarksEarned:      return countTotalBallMarks(slot);
        case data::ChallengeMetric::SecretVaultsTriggered: return slot.secretVaultsTriggered;
        case data::ChallengeMetric::EncountersCleared:     return slot.encountersClearedTotal;
        case data::ChallengeMetric::HardBestFloor:         return slot.hardBestFloor;
        case data::ChallengeMetric::RunNoCardActCleared:   return run.runNoCardActCleared;
        case data::ChallengeMetric::HardBoss3Curses:       return run.runHardBossWith3Curses;
    }
    return 0;
}

bool isChallengeMet(const SaveSlot& slot, const RunChallengeSnapshot& run, int id) {
    if (id < 0 || id >= data::kChallengeCount) return false;
    const data::ChallengeDef& def = data::kChallenges[id];
    if (def.requiresHard && !slot.hardModeUnlocked) return false;
    const int32_t val = getChallengeProgress(slot, run, id);
    if (def.metric == data::ChallengeMetric::FastestBossSec) {
        return val > 0 && val <= def.target;
    }
    return val >= def.target;
}

int countChallengesCompleted(const SaveSlot& slot) {
    int c = 0;
    for (int i = 0; i < data::kChallengeCount; ++i) {
        if (isChallengeDone(slot, i)) ++c;
    }
    return c;
}

int countChallengesRevealed(const SaveSlot& slot) {
    int c = 0;
    for (int i = 0; i < data::kChallengeCount; ++i) {
        if (isChallengeRevealed(slot, i)) ++c;
    }
    return c;
}

bool evaluateChallenges(SaveSlot& slot, const RunChallengeSnapshot& run, ChallengeToastQueue& toasts) {
    bool changed = false;
    for (int pass = 0; pass < 2; ++pass) {
        bool passUnlocked = false;
        for (int i = 0; i < data::kChallengeCount; ++i) {
            if (isChallengeDone(slot, i)) continue;
            if (!isChallengeMet(slot, run, i)) continue;

            const data::ChallengeDef& def = data::kChallenges[i];
            setChallengeDone(slot, i);
            slot.legendaryTokens += static_cast<int32_t>(def.bonusTokens);

            switch (def.rewardKind) {
                case data::ChallengeRewardKind::LegendTokens:
                    slot.legendaryTokens += static_cast<int32_t>(def.rewardValue);
                    break;
                case data::ChallengeRewardKind::CosmicShards:
                    slot.cosmicShards += static_cast<int32_t>(def.rewardValue);
                    break;
                case data::ChallengeRewardKind::UnlockBall:
                    unlockBallIndex(slot, static_cast<int>(def.rewardValue));
                    break;
                case data::ChallengeRewardKind::UnlockItem:
                    unlockItem(slot, def.rewardValue);
                    break;
                case data::ChallengeRewardKind::UnlockCosmetic:
                    if (def.rewardValue < 16u) {
                        slot.unlockedCosmeticsMask |= static_cast<uint16_t>(1u << def.rewardValue);
                    }
                    break;
            }

            char detail[kUnlockToastTextLen]{};
            std::snprintf(detail, sizeof(detail), "%s -> %s", def.title, def.rewardName);
            toasts.push("TRIAL COMPLETE!", detail);
            changed = true;
            passUnlocked = true;
        }
        if (!passUnlocked) break;
    }
    return changed;
}

bool awardBallCompletionMark(SaveSlot& slot, data::StarterBallId ball, uint8_t markBit,
                             ChallengeToastQueue& toasts) {
    const int idx = static_cast<int>(ball);
    if (idx < 0 || idx >= kMaxBallMarkSlots || markBit >= 4u) return false;
    if (hasBallMark(slot, idx, markBit)) return false;

    setBallMark(slot, idx, markBit);

    // Every ball mark unlocks a signature pool item on Hard/Normal tracks
    static constexpr uint16_t kMarkItemRewards[4] = { 60, 68, 148, 189 };
    const uint16_t rewardId = kMarkItemRewards[markBit];
    if (markBit < 3u || slot.hardModeUnlocked) {
        unlockItem(slot, rewardId);
    }

    static constexpr const char* kMarkLabels[4] = {
        "ACT II MARK", "ACT IV MARK", "F20 NORMAL MARK", "F20 HARD MARK"
    };
    char detail[kUnlockToastTextLen]{};
    std::snprintf(detail, sizeof(detail), "%s: %s",
                  data::getStarterBallDef(ball).name, kMarkLabels[markBit]);
    toasts.push("MARK STAMPED!", detail);
    return true;
}

} // namespace core
