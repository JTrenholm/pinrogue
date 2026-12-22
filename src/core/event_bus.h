#pragma once
#include <cstdint>
#include "data/constants.h"

namespace core {
    enum class EventType : uint8_t {
        FlipperUp, FlipperDown, BumperHit, SlingshotHit, SpinnerTick, RampCleared,
        HoleCaptured, HoleEjected, BossDamaged, BarrierHit, BarrierShattered,
        MinionKilled, CardCast, BallSaved, BallDrained, NudgeWarn, TiltTriggered,
        PortalEntered, UiClick, ComboStep, SocketProc, RelicProc, BossDefeated, FlipperHit
    };

    struct GameEvent {
        EventType type = EventType::UiClick;
        float xPx = 0.0f;
        float yPx = 0.0f;
        float intensity = 1.0f;
        int valueInt = 0;
        uint8_t tag = 0;
        float txPx = 0.0f;
        float tyPx = 0.0f;
    };

    class EventBus {
        GameEvent queue_[cfg::kMaxEvents];
        int count_ = 0;
    public:
        void push(const GameEvent& e) {
            if (count_ < cfg::kMaxEvents) {
                queue_[count_++] = e;
            }
        }
        int size() const { return count_; }
        const GameEvent& operator[](int i) const { return queue_[i]; }
        void clear() { count_ = 0; }
    };
}
