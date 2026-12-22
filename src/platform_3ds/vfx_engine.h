#pragma once

#include <3ds.h>
#include "core/event_bus.h"
#include "core/rng.h"
#include "data/constants.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"

namespace plat {

enum class BeamKind : uint8_t {
    Lightning = 0,
    Laser,
    FlameCone,
    Mortar
};

struct BeamFx {
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
    float age = 0.0f;
    float life = 0.0f;
    float thickness = 2.0f;
    u32 color = pal::kCyanBright;
    u32 coreColor = pal::kWhiteHi;
    uint32_t seed = 0u;
    BeamKind kind = BeamKind::Lightning;
    bool active = false;
};

struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float age = 0.0f;
    float life = 0.0f;
    float startScale = 1.0f;
    float endScale = 0.0f;
    float rotRad = 0.0f;
    float rotVel = 0.0f;
    float drag = 4.0f;
    float gravity = 0.0f;
    u32 color = pal::kWhiteHi;
    bool active = false;
};

struct Shockwave {
    float x = 0.0f;
    float y = 0.0f;
    float age = 0.0f;
    float life = 0.0f;
    float startScale = 0.4f;
    float endScale = 1.6f;
    u32 color = pal::kWhiteHi;
    bool active = false;
};

struct FloatingText {
    float x = 0.0f;
    float y = 0.0f;
    float vy = -36.0f;
    float age = 0.0f;
    float life = 0.0f;
    u32 color = pal::kWhiteHi;
    int scale = 1;
    char text[16]{};
    bool active = false;
};

class VfxEngine {
public:
    static constexpr int kMaxBeams = 16;

    void reset();

    void consumeEvents(const core::EventBus& bus, core::Rng& rng,
                       int hitStopFrames, float shakeScale);

    void update(float dtSec);

    bool isHitStopped() const { return hitStopFrames_ > 0; }
    void getShakeOffset(float& outX, float& outY) const { outX = shakeX_; outY = shakeY_; }

    void drawWorld(const GfxEngine& gfx, const PixelFont& font,
                   float camOffsetX, float camOffsetY, float scale = 1.0f) const;

private:
    struct BossDeathSeq {
        bool active = false;
        float elapsed = 0.0f;
        int stage = 0;
        float x = 119.0f;
        float y = 128.0f;
        uint8_t profile = 0u;
    };

    void spawnBossDeathStage(int stage, float x, float y, uint8_t profile);
    void spawnBeam(float x0, float y0, float x1, float y1, float life,
                   float thickness, u32 color, u32 coreColor, BeamKind kind, uint32_t seed);
    void spawnParticle(float x, float y, float vx, float vy, float life,
                       float startScale, float endScale, float rotVel,
                       float drag, float gravity, u32 color);
    void spawnBurst(core::Rng& rng, float x, float y, int count,
                    float minSpeed, float maxSpeed, float minAngle, float maxAngle,
                    float lifeMin, float lifeMax, float startScale,
                    u32 primaryColor, u32 secondaryColor, float gravity = 80.0f);
    void spawnShockwave(float x, float y, float startScale, float endScale,
                        float life, u32 color);
    void spawnText(float x, float y, float vy, float life, int scale,
                   u32 color, const char* fmt, ...);
    void addTrauma(float amount);

    BeamFx beams_[kMaxBeams]{};
    Particle particles_[cfg::kMaxParticles]{};
    Shockwave shockwaves_[cfg::kMaxShockwaves]{};
    FloatingText floatTexts_[cfg::kMaxFloatingTexts]{};
    int nextBeam_ = 0;
    int nextParticle_ = 0;
    int nextShockwave_ = 0;
    int nextFloatText_ = 0;

    int hitStopFrames_ = 0;
    float trauma_ = 0.0f;
    float shakeScale_ = 1.0f;
    float shakeTime_ = 0.0f;
    float shakeX_ = 0.0f;
    float shakeY_ = 0.0f;

    BossDeathSeq bossDeathSeq_{};
};

void setVfxFeedbackContext(bool freePlay, int bumperXp, int freePlayBumperPts);

}
