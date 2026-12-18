#pragma once

#include <cstddef>
#include <cstdint>

#include "core/save_system.h"
#include "data/challenges_data.h"

namespace core {

inline constexpr int kMaxUnlockToasts = 6;
inline constexpr int kUnlockToastTextLen = 48;

struct RunChallengeSnapshot {
    int32_t runMultiballs = 0;
    int32_t runSacrifices = 0;
    int32_t runCursedRelics = 0;
    int32_t runSynergyTier4 = 0;
};

struct ChallengeToast {
    char title[28]{};
    char detail[kUnlockToastTextLen]{};
};

class ChallengeToastQueue {
public:
    void clear() { count_ = 0; activeTimer_ = 0.0f; }
    void push(const char* title, const char* detail);
    void update(float dtSec);

    bool hasActive() const { return count_ > 0; }
    const ChallengeToast& current() const { return items_[0]; }
    float activeTimer() const { return activeTimer_; }

private:
    ChallengeToast items_[kMaxUnlockToasts]{};
    int count_ = 0;
    float activeTimer_ = 0.0f;
};

bool isChallengeRevealed(const SaveSlot& slot, int id);
void formatChallengeLockGate(const SaveSlot& slot, int id, char* outBuf, size_t outSize);
int32_t getChallengeProgress(const SaveSlot& slot, const RunChallengeSnapshot& run, int id);
bool isChallengeMet(const SaveSlot& slot, const RunChallengeSnapshot& run, int id);

int countChallengesCompleted(const SaveSlot& slot);
int countChallengesRevealed(const SaveSlot& slot);

// Evaluates all 40 trials, unlocks any newly completed rewards onto `slot`,
// queues celebratory toasts, and returns true if `slot` changed.
bool evaluateChallenges(SaveSlot& slot, const RunChallengeSnapshot& run, ChallengeToastQueue& toasts);

// Stamps an Isaac-style Completion Mark on a Starter Ball (bit0=Act2, bit1=Act4, bit2=F20N, bit3=F20H).
bool awardBallCompletionMark(SaveSlot& slot, data::StarterBallId ball, uint8_t markBit,
                             ChallengeToastQueue& toasts);

} // namespace core
