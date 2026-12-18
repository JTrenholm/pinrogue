#pragma once

#include <3ds.h>
#include <cstddef>
#include <cstdint>
#include "core/event_bus.h"

namespace plat {

enum class SfxId : uint8_t {
    FlipperUp = 0,
    FlipperDown,
    BumperHit,
    SlingshotHit,
    SpinnerTick,
    BossDamaged,
    BarrierShattered,
    CardCast,
    UiClick,
    NudgeWarn,
    TiltTriggered,
    Count
};

/**
 * @brief Procedural 22050 Hz PCM16 NDSP sound synthesizer with mandatory silent-fail safety.
 */
class SfxEngine {
public:
    static constexpr int kSampleRateHz = 22050;
    static constexpr int kNumChannels = 8;

    SfxEngine() = default;
    ~SfxEngine();

    SfxEngine(const SfxEngine&) = delete;
    SfxEngine& operator=(const SfxEngine&) = delete;

    bool init();
    void shutdown();

    bool isReady() const { return ready_; }
    void setMasterVolume(float vol01);

    void consumeEvents(const core::EventBus& bus, bool sfxEnabled);
    void play(SfxId id, float pitchRatio = 1.0f, float gain = 0.8f, float pan = 0.0f);

private:
    struct SfxClip {
        int16_t* pcm = nullptr;
        uint32_t sampleCount = 0;
    };

    bool buildAllClips();
    void freeClips();

    SfxClip clips_[static_cast<size_t>(SfxId::Count)]{};
    ndspWaveBuf chnBufs_[kNumChannels]{};
    int nextChannel_ = 0;
    float masterVolume_ = 1.0f;
    bool ready_ = false;
};

} // namespace plat
