#include "platform_3ds/sfx_engine.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include "data/constants.h"

namespace plat {

namespace {
constexpr float kTwoPi = 6.28318530718f;
constexpr int kPentatonicSemitones[12] = { 0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26 };

float nextNoise(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    int32_t signedVal = static_cast<int32_t>(state >> 16) - 32768;
    return static_cast<float>(signedVal) / 32768.0f;
}

int16_t clampPcm16(float sample) {
    float scaled = sample * 32000.0f;
    if (scaled > 32000.0f) return 32000;
    if (scaled < -32000.0f) return -32000;
    return static_cast<int16_t>(scaled);
}

float pentatonicRatio(int valueInt, int semitoneOffset = 0) {
    int idx = (valueInt <= 0) ? 0 : ((valueInt - 1) % 12);
    int semitone = kPentatonicSemitones[idx] + semitoneOffset;
    return std::pow(2.0f, static_cast<float>(semitone) / 12.0f);
}

float panFromWorldX(float xPx) {
    if (xPx <= 0.0f) {
        return 0.0f;
    }
    float norm = (xPx / static_cast<float>(cfg::kBoardWidthPx)) * 2.0f - 1.0f;
    return std::max(-0.6f, std::min(0.6f, norm * 0.6f));
}

template <typename Fn>
bool allocSynthClip(int16_t*& outPcm, uint32_t& outCount, float durationSec, Fn&& sampleFn) {
    uint32_t count = static_cast<uint32_t>(std::max(1.0f, durationSec * SfxEngine::kSampleRateHz));
    size_t bytes = static_cast<size_t>(count) * sizeof(int16_t);
    int16_t* buf = static_cast<int16_t*>(linearAlloc(bytes));
    if (buf == nullptr) {
        outPcm = nullptr;
        outCount = 0;
        return false;
    }

    uint32_t rngState = 0x13572468u ^ count;
    float phaseA = 0.0f;
    float phaseB = 0.0f;
    for (uint32_t i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(SfxEngine::kSampleRateHz);
        float u = static_cast<float>(i) / static_cast<float>(count);
        float s = sampleFn(t, u, phaseA, phaseB, rngState);
        buf[i] = clampPcm16(s);
    }

    DSP_FlushDataCache(buf, bytes);
    outPcm = buf;
    outCount = count;
    return true;
}
} // namespace

SfxEngine::~SfxEngine() {
    shutdown();
}

bool SfxEngine::init() {
    if (ready_) {
        return true;
    }

    if (R_FAILED(ndspInit())) {
        ready_ = false;
        return false;
    }

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    for (int ch = 0; ch < kNumChannels; ++ch) {
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, static_cast<float>(kSampleRateHz));
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        float mix[12] = { 0.8f, 0.8f };
        ndspChnSetMix(ch, mix);
        std::memset(&chnBufs_[ch], 0, sizeof(ndspWaveBuf));
    }

    if (!buildAllClips()) {
        freeClips();
        ndspExit();
        ready_ = false;
        return false;
    }

    nextChannel_ = 0;
    ready_ = true;
    return true;
}

void SfxEngine::shutdown() {
    if (!ready_) {
        return;
    }
    for (int ch = 0; ch < kNumChannels; ++ch) {
        ndspChnWaveBufClear(ch);
        ndspChnReset(ch);
        std::memset(&chnBufs_[ch], 0, sizeof(ndspWaveBuf));
    }
    ndspExit();
    freeClips();
    ready_ = false;
}

void SfxEngine::freeClips() {
    for (size_t i = 0; i < static_cast<size_t>(SfxId::Count); ++i) {
        if (clips_[i].pcm != nullptr) {
            linearFree(clips_[i].pcm);
            clips_[i].pcm = nullptr;
        }
        clips_[i].sampleCount = 0;
    }
}

bool SfxEngine::buildAllClips() {
    const float dt = 1.0f / static_cast<float>(kSampleRateHz);
    bool ok = true;

    auto synth = [&](SfxId id, float dur, auto&& fn) {
        SfxClip& c = clips_[static_cast<size_t>(id)];
        ok = ok && allocSynthClip(c.pcm, c.sampleCount, dur, fn);
    };

    synth(SfxId::FlipperUp, 0.055f, [&](float t, float u, float& pa, float&, uint32_t& rng) {
        float freq = 185.0f - 95.0f * u;
        pa += kTwoPi * freq * dt;
        float thump = std::sin(pa) * std::exp(-t * 48.0f);
        float click = (t < 0.006f) ? nextNoise(rng) * (1.0f - t / 0.006f) * 0.55f : 0.0f;
        return (thump * 0.65f + click) * 0.85f;
    });

    synth(SfxId::FlipperDown, 0.045f, [&](float t, float u, float& pa, float&, uint32_t& rng) {
        float freq = 130.0f - 65.0f * u;
        pa += kTwoPi * freq * dt;
        float thud = std::sin(pa) * std::exp(-t * 58.0f);
        float click = (t < 0.004f) ? nextNoise(rng) * 0.25f : 0.0f;
        return (thud * 0.55f + click) * 0.72f;
    });

    synth(SfxId::BumperHit, 0.170f, [&](float t, float, float& pa, float& pb, uint32_t& rng) {
        pa += kTwoPi * 440.0f * dt;
        pb += kTwoPi * 880.0f * dt;
        float env = std::exp(-t * 19.0f);
        float chime = std::sin(pa) * 0.55f + std::sin(pb) * 0.30f + std::sin(pa * 3.0f) * 0.15f;
        float ping = (t < 0.004f) ? nextNoise(rng) * (1.0f - t / 0.004f) * 0.35f : 0.0f;
        return (chime * env + ping) * 0.78f;
    });

    synth(SfxId::SlingshotHit, 0.110f, [&](float t, float u, float& pa, float&, uint32_t& rng) {
        float freq = 260.0f + 260.0f * u;
        pa += kTwoPi * freq * dt;
        float env = std::exp(-t * 28.0f);
        float snap = (t < 0.012f) ? nextNoise(rng) * (1.0f - t / 0.012f) * 0.45f : 0.0f;
        return (std::sin(pa) * env * 0.65f + snap) * 0.80f;
    });

    synth(SfxId::SpinnerTick, 0.030f, [&](float t, float u, float& pa, float&, uint32_t&) {
        float freq = 1800.0f - 600.0f * u;
        pa += kTwoPi * freq * dt;
        return std::sin(pa) * std::exp(-t * 95.0f) * 0.55f;
    });

    synth(SfxId::BossDamaged, 0.220f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        float freq = 190.0f - 135.0f * u;
        pa += kTwoPi * freq * dt;
        pb += kTwoPi * 310.0f * dt;
        float punch = std::sin(pa) * std::exp(-t * 16.0f);
        float crunch = std::tanh(std::sin(pb) * 2.5f) * std::exp(-t * 24.0f) * 0.35f;
        float noise = nextNoise(rng) * std::exp(-t * 34.0f) * 0.42f;
        return (punch * 0.70f + crunch + noise) * 0.88f;
    });

    synth(SfxId::BarrierShattered, 0.300f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        pa += kTwoPi * (1120.0f - 420.0f * u) * dt;
        pb += kTwoPi * (1680.0f + 240.0f * u) * dt;
        float glass = (std::sin(pa) + std::sin(pb) * 0.7f) * std::exp(-t * 13.0f);
        float sparkle = nextNoise(rng) * std::exp(-t * 18.0f) * 0.45f;
        return (glass * 0.45f + sparkle) * 0.82f;
    });

    synth(SfxId::CardCast, 0.260f, [&](float t, float u, float& pa, float& pb, uint32_t&) {
        float root = 392.0f + 196.0f * u;
        pa += kTwoPi * root * dt;
        pb += kTwoPi * (root * 1.5f) * dt;
        float env = std::min(1.0f, t / 0.015f) * std::exp(-t * 9.5f);
        float triad = std::sin(pa) * 0.50f + std::sin(pb) * 0.35f + std::sin(pa * 2.0f) * 0.25f;
        return triad * env * 0.78f;
    });

    synth(SfxId::UiClick, 0.040f, [&](float t, float u, float& pa, float&, uint32_t&) {
        float freq = (u < 0.45f) ? 1046.5f : 1318.5f;
        pa += kTwoPi * freq * dt;
        return std::sin(pa) * std::exp(-t * 65.0f) * 0.60f;
    });

    synth(SfxId::NudgeWarn, 0.150f, [&](float t, float, float& pa, float& pb, uint32_t& rng) {
        pa += kTwoPi * 95.0f * dt;
        pb += kTwoPi * 220.0f * dt;
        float bump = std::sin(pa) * std::exp(-t * 20.0f) * 0.65f;
        float warn = std::sin(pb) * std::exp(-t * 16.0f) * 0.30f;
        float thud = nextNoise(rng) * std::exp(-t * 45.0f) * 0.30f;
        return (bump + warn + thud) * 0.80f;
    });

    synth(SfxId::TiltTriggered, 0.360f, [&](float t, float u, float& pa, float& pb, uint32_t&) {
        float f0 = 116.0f - 34.0f * u;
        float f1 = 110.0f - 32.0f * u;
        pa += kTwoPi * f0 * dt;
        pb += kTwoPi * f1 * dt;
        float triA = (std::sin(pa) > 0.0f) ? 0.5f : -0.5f;
        float triB = (std::sin(pb) > 0.0f) ? 0.5f : -0.5f;
        float env = std::min(1.0f, t / 0.01f) * std::exp(-t * 5.2f);
        return (triA + triB) * 0.42f * env;
    });

    return ok;
}

void SfxEngine::play(SfxId id, float pitchRatio, float gain, float pan) {
    if (!ready_) {
        return;
    }

    size_t idx = static_cast<size_t>(id);
    if (idx >= static_cast<size_t>(SfxId::Count)) {
        return;
    }
    const SfxClip& clip = clips_[idx];
    if (clip.pcm == nullptr || clip.sampleCount == 0) {
        return;
    }

    int chosen = -1;
    for (int i = 0; i < kNumChannels; ++i) {
        int ch = (nextChannel_ + i) % kNumChannels;
        if (!ndspChnIsPlaying(ch)) {
            chosen = ch;
            break;
        }
    }
    if (chosen < 0) {
        chosen = nextChannel_;
    }
    nextChannel_ = (chosen + 1) % kNumChannels;

    ndspChnWaveBufClear(chosen);
    float clampedPitch = std::max(0.4f, std::min(3.0f, pitchRatio));
    ndspChnSetRate(chosen, static_cast<float>(kSampleRateHz) * clampedPitch);

    float clampedGain = std::max(0.0f, std::min(1.0f, gain));
    float clampedPan = std::max(-1.0f, std::min(1.0f, pan));
    float mix[12]{};
    mix[0] = clampedGain * std::min(1.0f, 1.0f - clampedPan);
    mix[1] = clampedGain * std::min(1.0f, 1.0f + clampedPan);
    ndspChnSetMix(chosen, mix);

    ndspWaveBuf& buf = chnBufs_[chosen];
    std::memset(&buf, 0, sizeof(ndspWaveBuf));
    buf.data_vaddr = clip.pcm;
    buf.nsamples = clip.sampleCount;
    buf.looping = false;
    ndspChnWaveBufAdd(chosen, &buf);
}

void SfxEngine::consumeEvents(const core::EventBus& bus, bool sfxEnabled) {
    if (!ready_ || !sfxEnabled) {
        return;
    }

    bool hadBumperHit = false;
    for (int i = 0; i < bus.size(); ++i) {
        if (bus[i].type == core::EventType::BumperHit) {
            hadBumperHit = true;
            break;
        }
    }

    for (int i = 0; i < bus.size(); ++i) {
        const core::GameEvent& e = bus[i];
        float pan = panFromWorldX(e.xPx);
        float intensity = std::max(0.4f, std::min(1.25f, e.intensity));

        switch (e.type) {
            case core::EventType::FlipperUp:
                play(SfxId::FlipperUp, 1.0f, 0.72f * intensity, pan);
                break;
            case core::EventType::FlipperDown:
                play(SfxId::FlipperDown, 1.0f, 0.50f * intensity, pan);
                break;
            case core::EventType::BumperHit:
                play(SfxId::BumperHit, pentatonicRatio(e.valueInt), 0.78f * intensity, pan);
                break;
            case core::EventType::ComboStep:
                if (hadBumperHit) {
                    play(SfxId::BumperHit, pentatonicRatio(e.valueInt, 7), 0.38f * intensity, pan);
                } else {
                    play(SfxId::BumperHit, pentatonicRatio(e.valueInt), 0.78f * intensity, pan);
                }
                break;
            case core::EventType::SlingshotHit:
                play(SfxId::SlingshotHit, 1.0f, 0.72f * intensity, pan);
                break;
            case core::EventType::SpinnerTick:
                play(SfxId::SpinnerTick, 1.0f, 0.55f * intensity, pan);
                break;
            case core::EventType::BossDamaged: {
                const uint8_t ballKind = e.tag & 0x3u;
                const bool isCrit = (e.tag & 0x4u) != 0u;
                const bool isPowerup = (e.tag & 0x8u) != 0u;
                static constexpr float kBallPitch[4] = { 1.00f, 1.18f, 0.78f, 1.32f };
                const float rawInten = std::max(0.6f, std::min(2.2f, e.intensity));
                const float basePitch = kBallPitch[ballKind] * (0.88f + 0.24f * std::min(2.0f, rawInten));
                play(SfxId::BossDamaged, basePitch, std::min(1.0f, 0.76f * rawInten), pan);
                if (isCrit || rawInten >= 1.35f) {
                    play(SfxId::BumperHit, pentatonicRatio(e.valueInt / 12 + 4, isCrit ? 12 : 7), 0.45f, pan);
                }
                if (isPowerup || ballKind == 1u) {
                    play(SfxId::SlingshotHit, 1.35f + 0.15f * std::min(1.5f, rawInten), 0.36f, pan);
                }
                if (ballKind == 2u && rawInten >= 1.10f) {
                    play(SfxId::BossDamaged, 0.58f, 0.52f, pan);
                }
                break;
            }
            case core::EventType::MinionKilled:
                play(SfxId::BumperHit, 1.35f, 0.62f * intensity, pan);
                break;
            case core::EventType::PortalEntered:
                play(SfxId::CardCast, (e.tag == 2u) ? 1.25f : 0.90f, 0.88f, pan);
                break;
            case core::EventType::BarrierShattered:
                play(SfxId::BarrierShattered, 1.0f, 0.88f * intensity, pan);
                break;
            case core::EventType::CardCast: {
                float pitch = 1.0f;
                if (e.tag == 1) pitch = 1.15f;
                else if (e.tag == 2) pitch = 0.86f;
                else if (e.tag == 3) pitch = 1.24f;
                else if (e.tag == 4) pitch = 0.94f;
                else if (e.tag == 5) pitch = 1.32f;
                play(SfxId::CardCast, pitch, 0.82f * intensity, pan);
                break;
            }
            case core::EventType::UiClick:
                play(SfxId::UiClick, 1.0f, 0.65f, 0.0f);
                break;
            case core::EventType::NudgeWarn:
                play(SfxId::NudgeWarn, 1.0f, 0.78f * intensity, pan);
                break;
            case core::EventType::BallDrained:
                if (e.tag == 1) {
                    play(SfxId::TiltTriggered, 0.85f, 0.85f, 0.0f);
                }
                break;
            case core::EventType::TiltTriggered:
                play(SfxId::TiltTriggered, 1.0f, 0.88f * intensity, 0.0f);
                break;
            default:
                break;
        }
    }
}

} // namespace plat
