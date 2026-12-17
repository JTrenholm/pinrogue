#pragma once

#include <cmath>
#include <cstdint>

namespace core {

enum class LightMode : uint8_t {
    Idle = 0,
    Combo,
    BossAlert,
    Multiball,
    Tilt,
    Victory
};

enum class LedColor : uint8_t {
    Off = 0,
    Cyan,
    Amber,
    Violet,
    Crimson
};

struct LedState {
    LedColor color = LedColor::Off;
    float pulse = 0.0f;
};

class LightShow {
public:
    void setBaseMode(LightMode mode) { baseMode_ = mode; }

    void setOverrideMode(LightMode mode, float durationSec) {
        overrideMode_ = mode;
        overrideTimer_ = durationSec;
    }

    void triggerFlash(LedColor color, float durationSec = 0.20f) {
        flashColor_ = color;
        flashTimer_ = durationSec;
    }

    void update(float dtSec, int comboCount = 0) {
        timeSec_ += dtSec;
        combo_ = (comboCount > 0) ? comboCount : 0;
        if (overrideTimer_ > 0.0f) {
            overrideTimer_ -= dtSec;
            if (overrideTimer_ < 0.0f) overrideTimer_ = 0.0f;
        }
        if (flashTimer_ > 0.0f) {
            flashTimer_ -= dtSec;
            if (flashTimer_ < 0.0f) flashTimer_ = 0.0f;
        }
    }

    LightMode activeMode() const {
        return (overrideTimer_ > 0.0f) ? overrideMode_ : baseMode_;
    }

    LedState sample(int index, int totalCount) const {
        if (flashTimer_ > 0.0f) {
            return {flashColor_, 1.0f};
        }

        const int count = (totalCount > 0) ? totalCount : 1;
        const int idx = ((index % count) + count) % count;
        const LightMode mode = activeMode();

        switch (mode) {
            case LightMode::Idle: {
                const int head = static_cast<int>(timeSec_ * 4.5f) % count;
                if (idx == head) return {LedColor::Cyan, 1.0f};
                if (idx == (head + count - 1) % count) return {LedColor::Amber, 0.55f};
                return {LedColor::Off, 0.0f};
            }
            case LightMode::Combo: {
                const float speed = 6.5f + static_cast<float>(combo_ > 12 ? 12 : combo_) * 0.75f;
                const int step = static_cast<int>(timeSec_ * speed);
                const int head = step % count;
                if (idx == head) return {LedColor::Cyan, 1.0f};
                if (idx == (head + count / 2) % count) return {LedColor::Amber, 0.85f};
                if (((idx + step) & 3) == 0) return {LedColor::Violet, 0.5f};
                return {LedColor::Off, 0.0f};
            }
            case LightMode::BossAlert: {
                const float wave = 0.5f + 0.5f * std::sin(timeSec_ * 8.0f + static_cast<float>(idx) * 0.7f);
                return (wave > 0.42f) ? LedState{LedColor::Crimson, wave} : LedState{LedColor::Off, 0.0f};
            }
            case LightMode::Multiball: {
                const int phase = (static_cast<int>(timeSec_ * 12.0f) + idx) % 3;
                if (phase == 0) return {LedColor::Violet, 1.0f};
                if (phase == 1) return {LedColor::Cyan, 1.0f};
                return {LedColor::Amber, 0.9f};
            }
            case LightMode::Tilt: {
                const bool on = (static_cast<int>(timeSec_ * 10.0f) & 1) == 0;
                return on ? LedState{LedColor::Crimson, 1.0f} : LedState{LedColor::Off, 0.0f};
            }
            case LightMode::Victory: {
                const int phase = (static_cast<int>(timeSec_ * 9.0f) + idx) % 4;
                if (phase == 0 || phase == 1) return {LedColor::Amber, 1.0f};
                if (phase == 2) return {LedColor::Violet, 0.85f};
                return {LedColor::Cyan, 0.75f};
            }
        }
        return {LedColor::Off, 0.0f};
    }

private:
    LightMode baseMode_ = LightMode::Idle;
    LightMode overrideMode_ = LightMode::Idle;
    float overrideTimer_ = 0.0f;
    LedColor flashColor_ = LedColor::Cyan;
    float flashTimer_ = 0.0f;
    float timeSec_ = 0.0f;
    int combo_ = 0;
};

} // namespace core
