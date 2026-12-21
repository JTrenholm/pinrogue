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
    CardVolt,
    CardSwarm,
    CardKinetic,
    CardGreed,
    CardCursed,
    BossAttack,
    BossMinion,
    ArenaShift,
    PortalWarp,
    UiClick,
    NudgeWarn,
    TiltTriggered,
    BossDefeated,
    SocketZap,
    PlungerTick,
    RailClack,
    Count
};

enum class BgmTrack : uint8_t {
    None = 0,
    Menu,
    Play,
    Boss,
    Shop,
    Count
};

class SfxEngine {
public:
    static constexpr int kSampleRateHz = 22050;
    static constexpr int kNumChannels = 8;
    static constexpr int kBgmChannel = 8;
    static constexpr int kRollChannel = 9;

    SfxEngine() = default;
    ~SfxEngine();

    SfxEngine(const SfxEngine&) = delete;
    SfxEngine& operator=(const SfxEngine&) = delete;

    bool init();
    void shutdown();

    bool isReady() const { return ready_; }
    void setMasterVolume(float vol01);
    void setBgmState(BgmTrack track, bool enabled, bool ducked = false, bool intense = false);
    void updateFoley(float dtSec, bool activePlay, float maxBallSpeedMps,
                     bool anyOnRail, float plungerCharge01, bool sfxEnabled);

    void consumeEvents(const core::EventBus& bus, bool sfxEnabled);
    void play(SfxId id, float pitchRatio = 1.0f, float gain = 0.8f, float pan = 0.0f);

private:
    struct SfxClip {
        int16_t* pcm = nullptr;
        uint32_t sampleCount = 0;
    };

    bool buildAllClips();
    bool buildAllBgmTracks();
    bool buildRollLoop();
    void applyBgmMix();
    void freeClips();

    SfxClip clips_[static_cast<size_t>(SfxId::Count)]{};
    SfxClip bgmClips_[static_cast<size_t>(BgmTrack::Count)]{};
    SfxClip rollClip_{};
    ndspWaveBuf chnBufs_[kNumChannels]{};
    ndspWaveBuf bgmBuf_{};
    ndspWaveBuf rollBuf_{};
    int nextChannel_ = 0;
    float masterVolume_ = 1.0f;
    BgmTrack activeBgm_ = BgmTrack::None;
    bool bgmEnabled_ = true;
    bool bgmDucked_ = false;
    bool bgmIntense_ = false;
    bool rollPaused_ = true;
    float prevPlungerCharge_ = 0.0f;
    float railTickAccum_ = 0.0f;
    float lastRollGain_ = -1.0f;
    float lastRollRate_ = 0.0f;
    bool ready_ = false;
};

}
