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

float midiHz(int midi) {
    return (midi <= 0) ? 0.0f : (440.0f * std::pow(2.0f, static_cast<float>(midi - 69) / 12.0f));
}

float pulseWave(float phase, float duty = 0.5f) {
    float frac = phase / kTwoPi;
    frac -= std::floor(frac);
    return (frac < duty) ? 1.0f : -1.0f;
}

float triWave(float phase) {
    float frac = phase / kTwoPi;
    frac -= std::floor(frac);
    return (frac < 0.5f) ? (4.0f * frac - 1.0f) : (3.0f - 4.0f * frac);
}

float pentatonicRatio(int valueInt, int semitoneOffset = 0) {
    int idx = (valueInt <= 0) ? 0 : ((valueInt - 1) % 12);
    int semitone = kPentatonicSemitones[idx] + semitoneOffset;
    return std::pow(2.0f, static_cast<float>(semitone) / 12.0f);
}

float panFromWorldX(float xPx) {
    if (xPx <= 0.0f) return 0.0f;
    float norm = (xPx / static_cast<float>(cfg::kBoardWidthPx)) * 2.0f - 1.0f;
    return std::max(-0.6f, std::min(0.6f, norm * 0.6f));
}

template <typename Fn>
bool allocSynthClip(int16_t*& outPcm, uint32_t& outCount, float durationSec, Fn&& sampleFn) {
    uint32_t count = static_cast<uint32_t>(std::max(1.0f, durationSec * SfxEngine::kSampleRateHz));
    size_t bytes = static_cast<size_t>(count) * sizeof(int16_t);
    int16_t* buf = static_cast<int16_t*>(linearAlloc(bytes));
    if (buf == nullptr) { outPcm = nullptr; outCount = 0; return false; }

    uint32_t rngState = 0x13572468u ^ count;
    float phaseA = 0.0f, phaseB = 0.0f;
    for (uint32_t i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(SfxEngine::kSampleRateHz);
        float u = static_cast<float>(i) / static_cast<float>(count);
        buf[i] = clampPcm16(sampleFn(t, u, phaseA, phaseB, rngState));
    }

    DSP_FlushDataCache(buf, bytes);
    outPcm = buf;
    outCount = count;
    return true;
}

bool allocChiptuneLoop(int16_t*& outPcm, uint32_t& outCount, float bpm,
                       const int lead[32], const int bass[32], const int arp[32],
                       float duty, bool heavyDrums) {
    const float stepSec = 60.0f / (bpm * 2.0f); // 8th-note steps (32 steps = 4 bars)
    const uint32_t stepSamples = std::max<uint32_t>(1u, static_cast<uint32_t>(std::lround(stepSec * SfxEngine::kSampleRateHz)));
    const uint32_t total = stepSamples * 32u;
    const size_t bytes = static_cast<size_t>(total) * sizeof(int16_t);
    int16_t* buf = static_cast<int16_t*>(linearAlloc(bytes));
    if (!buf) { outPcm = nullptr; outCount = 0; return false; }

    const float dt = 1.0f / static_cast<float>(SfxEngine::kSampleRateHz);
    float pLead = 0.0f, pBass = 0.0f, pArp = 0.0f, pKick = 0.0f;
    uint32_t rng = 0xB0551234u ^ total;

    for (uint32_t s = 0; s < 32u; ++s) {
        const float fLead = midiHz(lead[s]);
        const float fBass = midiHz(bass[s]);
        const float fArp  = midiHz(arp[s]);
        const bool isKick = heavyDrums ? ((s % 4) == 0 || (s % 8) == 6) : ((s % 4) == 0);
        const bool isSnare = ((s % 4) == 2);
        const bool isHat = ((s & 1u) == 1u);
        pKick = 0.0f;

        for (uint32_t k = 0; k < stepSamples; ++k) {
            const float lt = static_cast<float>(k) * dt;
            const float u = static_cast<float>(k) / static_cast<float>(stepSamples);
            float mix = 0.0f;

            if (fLead > 0.0f) {
                pLead += kTwoPi * fLead * dt;
                const float env = std::min(1.0f, lt / 0.006f) * std::exp(-lt * 5.2f);
                mix += pulseWave(pLead, duty) * 0.24f * env;
            }
            if (fBass > 0.0f) {
                pBass += kTwoPi * fBass * dt;
                const float env = std::min(1.0f, lt / 0.005f) * (1.0f - 0.35f * u);
                mix += triWave(pBass) * 0.32f * env;
            }
            if (fArp > 0.0f) {
                pArp += kTwoPi * fArp * dt;
                const float env = std::exp(-lt * 8.5f);
                mix += pulseWave(pArp, 0.25f) * 0.14f * env;
            }
            if (isKick && lt < 0.085f) {
                const float fk = 135.0f * std::exp(-lt * 26.0f) + 42.0f;
                pKick += kTwoPi * fk * dt;
                mix += std::sin(pKick) * std::exp(-lt * 24.0f) * (heavyDrums ? 0.34f : 0.22f);
            }
            if (isSnare && lt < 0.070f) {
                mix += nextNoise(rng) * std::exp(-lt * 36.0f) * (heavyDrums ? 0.24f : 0.14f);
            } else if (isHat && lt < 0.025f) {
                mix += nextNoise(rng) * std::exp(-lt * 85.0f) * 0.08f;
            }

            // Tiny crossfade window at loop edges prevents loop-click pops
            const uint32_t idx = s * stepSamples + k;
            float edge = 1.0f;
            if (idx < 64u) edge = static_cast<float>(idx) / 64.0f;
            else if (idx + 64u > total) edge = static_cast<float>(total - idx) / 64.0f;
            buf[idx] = clampPcm16(mix * 0.72f * edge);
        }
    }

    DSP_FlushDataCache(buf, bytes);
    outPcm = buf;
    outCount = total;
    return true;
}

} // namespace

SfxEngine::~SfxEngine() { shutdown(); }

bool SfxEngine::init() {
    if (ready_) return true;
    if (R_FAILED(ndspInit())) { ready_ = false; return false; }

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    for (int ch = 0; ch <= kBgmChannel; ++ch) {
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, static_cast<float>(kSampleRateHz));
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        float mix[12] = { 0.8f, 0.8f };
        ndspChnSetMix(ch, mix);
        if (ch < kNumChannels) std::memset(&chnBufs_[ch], 0, sizeof(ndspWaveBuf));
    }
    std::memset(&bgmBuf_, 0, sizeof(ndspWaveBuf));

    if (!buildAllClips() || !buildAllBgmTracks()) {
        freeClips();
        ndspExit();
        ready_ = false;
        return false;
    }

    nextChannel_ = 0;
    activeBgm_ = BgmTrack::None;
    ready_ = true;
    return true;
}

void SfxEngine::shutdown() {
    if (!ready_) return;
    for (int ch = 0; ch <= kBgmChannel; ++ch) {
        ndspChnWaveBufClear(ch);
        ndspChnReset(ch);
        if (ch < kNumChannels) std::memset(&chnBufs_[ch], 0, sizeof(ndspWaveBuf));
    }
    std::memset(&bgmBuf_, 0, sizeof(ndspWaveBuf));
    ndspExit();
    freeClips();
    activeBgm_ = BgmTrack::None;
    ready_ = false;
}

void SfxEngine::setMasterVolume(float vol01) {
    masterVolume_ = std::max(0.0f, std::min(1.0f, vol01));
    if (ready_) applyBgmMix();
}

void SfxEngine::applyBgmMix() {
    const float bgmBase = bgmDucked_ ? 0.14f : 0.30f;
    const float g = bgmEnabled_ ? (bgmBase * masterVolume_) : 0.0f;
    float mix[12]{};
    mix[0] = g;
    mix[1] = g;
    ndspChnSetMix(kBgmChannel, mix);
}

void SfxEngine::setBgmState(BgmTrack track, bool enabled, bool ducked) {
    if (!ready_) return;
    const BgmTrack wanted = enabled ? track : BgmTrack::None;
    const bool mixDirty = (enabled != bgmEnabled_) || (ducked != bgmDucked_);
    bgmEnabled_ = enabled;
    bgmDucked_ = ducked;

    if (wanted != activeBgm_) {
        ndspChnWaveBufClear(kBgmChannel);
        std::memset(&bgmBuf_, 0, sizeof(ndspWaveBuf));
        activeBgm_ = wanted;
        if (wanted != BgmTrack::None && wanted < BgmTrack::Count) {
            const SfxClip& clip = bgmClips_[static_cast<size_t>(wanted)];
            if (clip.pcm && clip.sampleCount > 0) {
                ndspChnSetRate(kBgmChannel, static_cast<float>(kSampleRateHz));
                applyBgmMix();
                bgmBuf_.data_vaddr = clip.pcm;
                bgmBuf_.nsamples = clip.sampleCount;
                bgmBuf_.looping = true;
                ndspChnWaveBufAdd(kBgmChannel, &bgmBuf_);
            }
        }
    } else if (mixDirty) {
        applyBgmMix();
    }
}

void SfxEngine::freeClips() {
    for (size_t i = 0; i < static_cast<size_t>(SfxId::Count); ++i) {
        if (clips_[i].pcm) { linearFree(clips_[i].pcm); clips_[i].pcm = nullptr; }
        clips_[i].sampleCount = 0;
    }
    for (size_t i = 0; i < static_cast<size_t>(BgmTrack::Count); ++i) {
        if (bgmClips_[i].pcm) { linearFree(bgmClips_[i].pcm); bgmClips_[i].pcm = nullptr; }
        bgmClips_[i].sampleCount = 0;
    }
}

bool SfxEngine::buildAllBgmTracks() {
    bool ok = true;
    // Menu: moody neon-crypt synthwave (D minor, 118 BPM)
    static constexpr int kMenuLead[32] = {
        62,0,65,0,69,0,67,65, 62,0,60,0,57,0,0,0,
        62,0,65,0,72,0,70,69, 67,0,65,0,62,0,0,0
    };
    static constexpr int kMenuBass[32] = {
        38,0,38,0,38,0,41,0, 43,0,43,0,45,0,43,0,
        38,0,38,0,46,0,46,0, 45,0,45,0,40,0,45,0
    };
    static constexpr int kMenuArp[32] = {
        50,57,62,57,50,57,65,57, 55,62,67,62,57,64,69,64,
        50,57,62,57,58,65,70,65, 57,64,69,64,50,57,62,57
    };
    ok = ok && allocChiptuneLoop(bgmClips_[static_cast<size_t>(BgmTrack::Menu)].pcm,
                                 bgmClips_[static_cast<size_t>(BgmTrack::Menu)].sampleCount,
                                 118.0f, kMenuLead, kMenuBass, kMenuArp, 0.35f, false);

    // Play: upbeat arcade pinball drive (A minor, 134 BPM)
    static constexpr int kPlayLead[32] = {
        69,0,72,76,74,0,72,69, 67,0,71,74,72,0,69,0,
        69,72,76,0,79,76,74,72, 71,0,74,71,69,0,64,0
    };
    static constexpr int kPlayBass[32] = {
        45,45,57,45,45,45,55,45, 43,43,55,43,48,48,55,48,
        41,41,53,41,43,43,55,43, 40,40,52,40,45,0,43,0
    };
    static constexpr int kPlayArp[32] = {
        57,60,64,69,57,60,64,69, 55,59,62,67,60,64,67,72,
        53,57,60,65,55,59,62,67, 52,56,59,64,57,60,64,69
    };
    ok = ok && allocChiptuneLoop(bgmClips_[static_cast<size_t>(BgmTrack::Play)].pcm,
                                 bgmClips_[static_cast<size_t>(BgmTrack::Play)].sampleCount,
                                 134.0f, kPlayLead, kPlayBass, kPlayArp, 0.50f, false);

    // Boss: high-stakes metal-chiptune assault (E minor / Phrygian, 152 BPM)
    static constexpr int kBossLead[32] = {
        64,64,71,72,71,67,64,0, 65,65,72,74,72,69,65,0,
        67,71,76,74,72,71,67,64, 66,69,72,71,64,0,63,0
    };
    static constexpr int kBossBass[32] = {
        40,40,40,47,40,40,43,45, 41,41,41,48,41,41,45,43,
        43,43,43,50,43,43,47,45, 42,42,47,47,40,40,39,40
    };
    static constexpr int kBossArp[32] = {
        52,59,64,59,52,59,67,59, 53,60,65,60,53,60,69,60,
        55,62,67,62,55,62,71,62, 54,59,66,59,52,59,63,59
    };
    ok = ok && allocChiptuneLoop(bgmClips_[static_cast<size_t>(BgmTrack::Boss)].pcm,
                                 bgmClips_[static_cast<size_t>(BgmTrack::Boss)].sampleCount,
                                 152.0f, kBossLead, kBossBass, kBossArp, 0.25f, true);

    // Shop: cheeky bouncy Flip & Flop ragtime-synth (C major, 124 BPM)
    static constexpr int kShopLead[32] = {
        72,0,76,79,76,0,74,72, 74,0,77,74,71,0,67,0,
        72,0,76,79,81,0,79,76, 74,76,74,71,72,0,0,0
    };
    static constexpr int kShopBass[32] = {
        48,0,55,0,48,0,55,0, 50,0,55,0,43,0,47,0,
        48,0,55,0,45,0,52,0, 41,0,43,0,48,0,43,0
    };
    static constexpr int kShopArp[32] = {
        60,64,67,64,60,64,67,64, 62,65,67,65,59,62,67,62,
        60,64,67,64,57,60,64,60, 53,57,59,62,60,64,67,72
    };
    ok = ok && allocChiptuneLoop(bgmClips_[static_cast<size_t>(BgmTrack::Shop)].pcm,
                                 bgmClips_[static_cast<size_t>(BgmTrack::Shop)].sampleCount,
                                 124.0f, kShopLead, kShopBass, kShopArp, 0.45f, false);
    return ok;
}

bool SfxEngine::buildAllClips() {
    const float dt = 1.0f / static_cast<float>(kSampleRateHz);
    bool ok = true;

    auto synth = [&](SfxId id, float dur, auto&& fn) {
        SfxClip& c = clips_[static_cast<size_t>(id)];
        ok = ok && allocSynthClip(c.pcm, c.sampleCount, dur, fn);
    };

    synth(SfxId::FlipperUp, 0.055f, [&](float t, float u, float& pa, float&, uint32_t& rng) {
        pa += kTwoPi * (185.0f - 95.0f * u) * dt;
        float thump = std::sin(pa) * std::exp(-t * 48.0f);
        float click = (t < 0.006f) ? nextNoise(rng) * (1.0f - t / 0.006f) * 0.55f : 0.0f;
        return (thump * 0.65f + click) * 0.85f;
    });

    synth(SfxId::FlipperDown, 0.045f, [&](float t, float u, float& pa, float&, uint32_t& rng) {
        pa += kTwoPi * (130.0f - 65.0f * u) * dt;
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
        pa += kTwoPi * (260.0f + 260.0f * u) * dt;
        float env = std::exp(-t * 28.0f);
        float snap = (t < 0.012f) ? nextNoise(rng) * (1.0f - t / 0.012f) * 0.45f : 0.0f;
        return (std::sin(pa) * env * 0.65f + snap) * 0.80f;
    });

    synth(SfxId::SpinnerTick, 0.030f, [&](float t, float u, float& pa, float&, uint32_t&) {
        pa += kTwoPi * (1800.0f - 600.0f * u) * dt;
        return std::sin(pa) * std::exp(-t * 95.0f) * 0.55f;
    });

    synth(SfxId::BossDamaged, 0.220f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        pa += kTwoPi * (190.0f - 135.0f * u) * dt;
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
        return (std::sin(pa) * 0.50f + std::sin(pb) * 0.35f + std::sin(pa * 2.0f) * 0.25f) * env * 0.78f;
    });

    // Class-specific Card Cast SFX
    synth(SfxId::CardVolt, 0.240f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        float f = 680.0f + 920.0f * u + std::sin(t * 190.0f) * 140.0f;
        pa += kTwoPi * f * dt;
        pb += kTwoPi * (f * 0.5f) * dt;
        float env = std::exp(-t * 11.0f);
        float crack = nextNoise(rng) * std::exp(-t * 22.0f) * 0.38f;
        return (pulseWave(pa, 0.25f) * 0.45f + std::sin(pb) * 0.25f + crack) * env * 0.85f;
    });

    synth(SfxId::CardSwarm, 0.250f, [&](float t, float u, float& pa, float& pb, uint32_t&) {
        static constexpr float kNotes[4] = { 523.25f, 659.25f, 783.99f, 1046.5f };
        int step = std::min(3, static_cast<int>(u * 4.0f));
        pa += kTwoPi * kNotes[step] * dt;
        pb += kTwoPi * (kNotes[step] * 1.25f) * dt;
        float localU = (u * 4.0f) - static_cast<float>(step);
        float env = std::exp(-localU * 4.5f);
        return (pulseWave(pa, 0.35f) * 0.48f + triWave(pb) * 0.32f) * env * 0.78f;
    });

    synth(SfxId::CardKinetic, 0.280f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        pa += kTwoPi * (165.0f - 110.0f * u) * dt;
        pb += kTwoPi * (540.0f - 280.0f * u) * dt;
        float slam = std::sin(pa) * std::exp(-t * 12.0f) * 0.75f;
        float clang = pulseWave(pb, 0.5f) * std::exp(-t * 26.0f) * 0.30f;
        float burst = nextNoise(rng) * std::exp(-t * 42.0f) * 0.45f;
        return (slam + clang + burst) * 0.88f;
    });

    synth(SfxId::CardGreed, 0.280f, [&](float t, float u, float& pa, float& pb, uint32_t&) {
        static constexpr float kCoins[3] = { 987.77f, 1318.5f, 1760.0f };
        int step = std::min(2, static_cast<int>(u * 3.0f));
        pa += kTwoPi * kCoins[step] * dt;
        pb += kTwoPi * (kCoins[step] * 2.0f) * dt;
        float env = std::exp(-t * 8.5f);
        return (std::sin(pa) * 0.55f + std::sin(pb) * 0.25f) * env * 0.80f;
    });

    synth(SfxId::CardCursed, 0.340f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        float f0 = 233.0f - 95.0f * u;
        float f1 = f0 * 1.414f; // tritone dissonance
        pa += kTwoPi * f0 * dt;
        pb += kTwoPi * f1 * dt;
        float env = std::min(1.0f, t / 0.015f) * std::exp(-t * 5.8f);
        float grit = nextNoise(rng) * std::exp(-t * 18.0f) * 0.22f;
        return (pulseWave(pa, 0.22f) * 0.42f + pulseWave(pb, 0.30f) * 0.36f + grit) * env * 0.82f;
    });

    // Boss Attack & Minion Spawn SFX
    synth(SfxId::BossAttack, 0.300f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        float f = (u < 0.45f) ? (310.0f - 90.0f * u) : (220.0f - 110.0f * (u - 0.45f));
        pa += kTwoPi * f * dt;
        pb += kTwoPi * (f * 0.5f) * dt;
        float env = std::min(1.0f, t / 0.01f) * std::exp(-t * 6.5f);
        float roar = nextNoise(rng) * std::exp(-t * 14.0f) * 0.28f;
        return (pulseWave(pa, 0.35f) * 0.46f + std::sin(pb) * 0.40f + roar) * env * 0.86f;
    });

    synth(SfxId::BossMinion, 0.190f, [&](float t, float u, float& pa, float& pb, uint32_t&) {
        float warble = 460.0f + 280.0f * std::sin(u * kTwoPi * 3.0f) + 180.0f * u;
        pa += kTwoPi * warble * dt;
        pb += kTwoPi * (warble * 0.75f) * dt;
        float env = std::exp(-t * 12.0f);
        return (pulseWave(pa, 0.30f) * 0.45f + triWave(pb) * 0.30f) * env * 0.76f;
    });

    // Mechanical hydraulic retract grind + heavy steel hatch lock clunk
    synth(SfxId::ArenaShift, 0.620f, [&](float t, float u, float& pa, float& pb, uint32_t& rng) {
        float rumbleHz = 62.0f - 24.0f * u;
        float servoHz  = 255.0f - 115.0f * u + 14.0f * std::sin(t * 70.0f);
        pa += kTwoPi * rumbleHz * dt;
        pb += kTwoPi * servoHz * dt;
        float bodyEnv = std::min(1.0f, t / 0.04f) * (u < 0.80f ? 1.0f : std::max(0.0f, 1.0f - (u - 0.80f) / 0.20f));
        float grind = (pulseWave(pa, 0.32f) * 0.36f + triWave(pb) * 0.24f + nextNoise(rng) * 0.18f) * bodyEnv;
        float clunk = 0.0f;
        if (t >= 0.49f) {
            float ct = t - 0.49f;
            float thump = std::sin(kTwoPi * (98.0f - 45.0f * std::min(1.0f, ct / 0.12f)) * ct) * std::exp(-ct * 26.0f);
            float snap = nextNoise(rng) * std::exp(-ct * 55.0f) * 0.42f;
            clunk = (thump * 0.65f + snap);
        }
        return std::max(-0.92f, std::min(0.92f, (grind * 0.72f + clunk * 0.85f)));
    });

    // Shimmering cosmic portal vortex sweep (distinct from CardCast)
    synth(SfxId::PortalWarp, 0.420f, [&](float t, float u, float& pa, float& pb, uint32_t&) {
        float shimmer = std::sin(t * 92.0f) * 65.0f;
        float fA = 260.0f + 720.0f * (u * u) + shimmer;
        float fB = fA * 1.505f;
        pa += kTwoPi * fA * dt;
        pb += kTwoPi * fB * dt;
        float env = std::min(1.0f, t / 0.025f) * std::exp(-t * 4.4f);
        float harmonic = std::sin(pa) * 0.48f + triWave(pb) * 0.30f + pulseWave(pa * 2.0f, 0.25f) * 0.16f;
        return harmonic * env * 0.86f;
    });

    synth(SfxId::UiClick, 0.040f, [&](float t, float u, float& pa, float&, uint32_t&) {
        pa += kTwoPi * ((u < 0.45f) ? 1046.5f : 1318.5f) * dt;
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
        pa += kTwoPi * (116.0f - 34.0f * u) * dt;
        pb += kTwoPi * (110.0f - 32.0f * u) * dt;
        float triA = (std::sin(pa) > 0.0f) ? 0.5f : -0.5f;
        float triB = (std::sin(pb) > 0.0f) ? 0.5f : -0.5f;
        float env = std::min(1.0f, t / 0.01f) * std::exp(-t * 5.2f);
        return (triA + triB) * 0.42f * env;
    });

    return ok;
}

void SfxEngine::play(SfxId id, float pitchRatio, float gain, float pan) {
    if (!ready_) return;
    float clampedGain = std::max(0.0f, std::min(1.0f, gain * masterVolume_));
    if (clampedGain <= 0.001f) return;

    size_t idx = static_cast<size_t>(id);
    if (idx >= static_cast<size_t>(SfxId::Count)) return;
    const SfxClip& clip = clips_[idx];
    if (!clip.pcm || clip.sampleCount == 0) return;

    int chosen = -1;
    for (int i = 0; i < kNumChannels; ++i) {
        int ch = (nextChannel_ + i) % kNumChannels;
        if (!ndspChnIsPlaying(ch)) { chosen = ch; break; }
    }
    if (chosen < 0) chosen = nextChannel_;
    nextChannel_ = (chosen + 1) % kNumChannels;

    ndspChnWaveBufClear(chosen);
    float clampedPitch = std::max(0.4f, std::min(3.0f, pitchRatio));
    ndspChnSetRate(chosen, static_cast<float>(kSampleRateHz) * clampedPitch);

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
    if (!ready_ || !sfxEnabled || masterVolume_ <= 0.001f) return;

    bool hadBumperHit = false;
    for (int i = 0; i < bus.size(); ++i) {
        if (bus[i].type == core::EventType::BumperHit) { hadBumperHit = true; break; }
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
                if (hadBumperHit) play(SfxId::BumperHit, pentatonicRatio(e.valueInt, 7), 0.38f * intensity, pan);
                else play(SfxId::BumperHit, pentatonicRatio(e.valueInt), 0.78f * intensity, pan);
                break;
            case core::EventType::SlingshotHit:
                play(SfxId::SlingshotHit, 1.0f, 0.72f * intensity, pan);
                break;
            case core::EventType::SpinnerTick:
                play(SfxId::SpinnerTick, 1.0f, 0.55f * intensity, pan);
                break;
            case core::EventType::RampCleared:
                play(SfxId::CardGreed, 1.12f, 0.70f * intensity, pan);
                break;
            case core::EventType::BarrierHit:
                if (e.tag >= 10u) play(SfxId::BossAttack, (e.tag == 11u) ? 1.15f : 0.96f, 0.82f * intensity, pan);
                else play(SfxId::SlingshotHit, 1.25f, 0.58f * intensity, pan);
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
                play(SfxId::PortalWarp, (e.tag == 2u || e.tag == 5u) ? 1.24f : 0.86f, 0.90f, pan);
                break;
            case core::EventType::BarrierShattered:
                play(SfxId::BarrierShattered, 1.0f, 0.88f * intensity, pan);
                break;
            case core::EventType::CardCast:
                if (e.tag == 0u)      play(SfxId::CardVolt,    1.0f, 0.84f * intensity, pan);
                else if (e.tag == 1u) play(SfxId::CardSwarm,   1.0f, 0.82f * intensity, pan);
                else if (e.tag == 2u) play(SfxId::CardKinetic, 1.0f, 0.86f * intensity, pan);
                else if (e.tag == 5u) play(SfxId::CardGreed,   1.0f, 0.82f * intensity, pan);
                else if (e.tag == 8u) play(SfxId::CardCursed,  1.0f, 0.86f * intensity, pan);
                else                  play(SfxId::CardCast, (e.tag == 3u) ? 1.22f : 1.0f, 0.80f * intensity, pan);
                break;
            case core::EventType::UiClick:
                if (e.tag == 10u) play(SfxId::BossMinion, 1.0f, 0.78f * intensity, pan);
                else play(SfxId::UiClick, 1.0f, 0.65f, 0.0f);
                break;
            case core::EventType::NudgeWarn:
                if (e.tag == 13u) play(SfxId::ArenaShift, 1.0f, 0.90f * intensity, 0.0f);
                else if (e.tag >= 10u) play(SfxId::BossAttack, (e.tag == 12u) ? 0.82f : 1.05f, 0.82f * intensity, pan);
                else play(SfxId::NudgeWarn, 1.0f, 0.78f * intensity, pan);
                break;
            case core::EventType::BallDrained:
                if (e.tag == 1u) play(SfxId::TiltTriggered, 0.85f, 0.85f, 0.0f);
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




