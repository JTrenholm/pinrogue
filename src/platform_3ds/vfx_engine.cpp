#include "platform_3ds/vfx_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include "core/tween.h"
#include "data/items_types.h"
#include "data/tables_data.h"
#include "sprites.h"

namespace plat {

namespace {
constexpr float kTwoPi = 6.28318530718f;
bool gVfxFreePlay = false;
int gVfxBumperXp = 1;
int gVfxFreePlayPts = 25;

u32 withAlpha(u32 rgbColor, float alpha01) {
    u8 alpha = static_cast<u8>(std::lround(core::clamp01(alpha01) * 255.0f));
    return (rgbColor & 0x00FFFFFFu) | (static_cast<u32>(alpha) << 24);
}

float hashSigned(uint32_t s) {
    s ^= s >> 16;
    s *= 0x7feb352du;
    s ^= s >> 15;
    return (static_cast<float>(s & 0xFFFFu) / 32767.5f) - 1.0f;
}
}

void setVfxFeedbackContext(bool freePlay, int bumperXp, int freePlayBumperPts) {
    gVfxFreePlay = freePlay;
    gVfxBumperXp = std::max(1, bumperXp);
    gVfxFreePlayPts = std::max(10, freePlayBumperPts);
}

void VfxEngine::reset() {
    for (int i = 0; i < kMaxBeams; ++i) beams_[i].active = false;
    for (int i = 0; i < cfg::kMaxParticles; ++i) particles_[i].active = false;
    for (int i = 0; i < cfg::kMaxShockwaves; ++i) shockwaves_[i].active = false;
    for (int i = 0; i < cfg::kMaxFloatingTexts; ++i) floatTexts_[i].active = false;
    nextBeam_ = nextParticle_ = nextShockwave_ = nextFloatText_ = hitStopFrames_ = 0;
    trauma_ = shakeTime_ = shakeX_ = shakeY_ = 0.0f;
    bossDeathSeq_ = {};
}

void VfxEngine::spawnBeam(float x0, float y0, float x1, float y1, float life,
                          float thickness, u32 color, u32 coreColor, BeamKind kind, uint32_t seed) {
    BeamFx& b = beams_[nextBeam_];
    nextBeam_ = (nextBeam_ + 1) % kMaxBeams;
    b.x0 = x0; b.y0 = y0; b.x1 = x1; b.y1 = y1;
    b.age = 0.0f; b.life = std::max(0.06f, life);
    b.thickness = thickness; b.color = color; b.coreColor = coreColor;
    b.seed = seed; b.kind = kind; b.active = true;
}

void VfxEngine::spawnParticle(float x, float y, float vx, float vy, float life,
                              float startScale, float endScale, float rotVel,
                              float drag, float gravity, u32 color) {
    Particle& p = particles_[nextParticle_];
    nextParticle_ = (nextParticle_ + 1) % cfg::kMaxParticles;
    p.x = x; p.y = y; p.vx = vx; p.vy = vy;
    p.age = 0.0f; p.life = std::max(0.05f, life);
    p.startScale = startScale; p.endScale = endScale;
    p.rotRad = 0.0f; p.rotVel = rotVel; p.drag = drag; p.gravity = gravity;
    p.color = color; p.active = true;
}

void VfxEngine::spawnBurst(core::Rng& rng, float x, float y, int count,
                           float minSpeed, float maxSpeed, float minAngle, float maxAngle,
                           float lifeMin, float lifeMax, float startScale,
                           u32 primaryColor, u32 secondaryColor, float gravity) {
    for (int i = 0; i < count; ++i) {
        float ang = rng.rangeFloat(minAngle, maxAngle);
        float spd = rng.rangeFloat(minSpeed, maxSpeed);
        float life = rng.rangeFloat(lifeMin, lifeMax);
        float rotVel = rng.rangeFloat(-10.0f, 10.0f);
        u32 col = (i & 1) ? secondaryColor : primaryColor;
        spawnParticle(x, y, std::cos(ang) * spd, std::sin(ang) * spd, life,
                      startScale * rng.rangeFloat(0.85f, 1.25f), 0.1f,
                      rotVel, 4.5f, gravity, col);
    }
}

void VfxEngine::spawnShockwave(float x, float y, float startScale, float endScale,
                               float life, u32 color) {
    Shockwave& s = shockwaves_[nextShockwave_];
    nextShockwave_ = (nextShockwave_ + 1) % cfg::kMaxShockwaves;
    s.x = x; s.y = y; s.age = 0.0f; s.life = std::max(0.05f, life);
    s.startScale = startScale; s.endScale = endScale; s.color = color; s.active = true;
}

void VfxEngine::spawnText(float x, float y, float vy, float life, int scale,
                          u32 color, const char* fmt, ...) {
    FloatingText& t = floatTexts_[nextFloatText_];
    nextFloatText_ = (nextFloatText_ + 1) % cfg::kMaxFloatingTexts;
    t.x = x; t.y = y; t.vy = vy; t.age = 0.0f;
    t.life = std::max(0.1f, life); t.color = color; t.scale = (scale < 1) ? 1 : scale;
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(t.text, sizeof(t.text), fmt, args);
    va_end(args);
    t.active = true;
}

void VfxEngine::addTrauma(float amount) {
    trauma_ = core::clamp01(trauma_ + std::max(0.0f, amount));
}

void VfxEngine::spawnBossDeathStage(int stage, float x, float y, uint8_t profile) {
    static constexpr float kStageOffX[5] = { 0.0f, -18.0f, 18.0f, -10.0f, 0.0f };
    static constexpr float kStageOffY[5] = { 0.0f, -14.0f, 12.0f,  14.0f, 0.0f };
    static constexpr const char* kCallouts[5] = {
        "SHATTERED!", "COLLAPSED!", "PURGED!", "FRACTURED!", "MELTDOWN!"
    };
    const int sIdx = std::max(0, std::min(4, stage));
    const int pIdx = (profile < 5u) ? static_cast<int>(profile) : 0;
    const float bx = x + kStageOffX[sIdx];
    const float by = y + kStageOffY[sIdx];
    const bool isFinal = (sIdx == 4);
    const bool isCore = (sIdx == 0);
    const int count = isFinal ? 24 : (isCore ? 18 : 12);

    u32 c0 = pal::kAmber;
    u32 c1 = pal::kGoldHi;
    u32 c2 = pal::kWhiteHi;
    float drag = 3.8f;
    float gravBase = 165.0f;
    if (pIdx == 1) {
        c0 = pal::kVioletBright; c1 = pal::kCyanHi; c2 = pal::kWhiteHi;
        drag = 2.6f; gravBase = 12.0f;
    } else if (pIdx == 2) {
        c0 = pal::kCrimsonHi; c1 = pal::kVioletBright; c2 = pal::kCrimson;
        drag = 3.2f; gravBase = 210.0f;
    } else if (pIdx == 3) {
        c0 = pal::kCyanBright; c1 = pal::kCyanHi; c2 = pal::kWhiteHi;
        drag = 2.0f; gravBase = 65.0f;
    } else if (pIdx == 4) {
        c0 = pal::kCrimsonHi; c1 = pal::kAmber; c2 = pal::kGoldHi;
        drag = 2.8f; gravBase = 160.0f;
    }

    for (int k = 0; k < count; ++k) {
        const float ang = (kTwoPi / static_cast<float>(count)) * static_cast<float>(k) +
                          static_cast<float>(sIdx) * 0.42f + static_cast<float>(pIdx) * 0.19f;
        const float baseSpd = isFinal ? 120.0f : (isCore ? 95.0f : 72.0f);
        const float spd = baseSpd + static_cast<float>((k * 41 + sIdx * 17) % (isFinal ? 130 : 95));
        const u32 col = (k % 3 == 0) ? c0 : ((k % 3 == 1) ? c1 : c2);
        const float grav = (pIdx == 4 && (k & 1) == 0) ? -45.0f : gravBase;
        const float life = (pIdx == 1 ? 0.46f : 0.34f) + static_cast<float>(k % 4) * 0.06f;
        const float sc = isFinal ? 1.45f : (isCore ? 1.25f : 1.05f);
        spawnParticle(bx, by, std::cos(ang) * spd, std::sin(ang) * spd,
                      life, sc, 0.1f, (k & 1) ? 9.5f : -9.5f, drag, grav, col);
    }

    if (pIdx == 1 && (isCore || isFinal)) {
        spawnShockwave(bx, by, 2.20f, 0.25f, 0.26f, pal::kVioletBright);
        spawnShockwave(bx, by, 0.35f, isFinal ? 3.55f : 2.60f, isFinal ? 0.46f : 0.34f, pal::kCyanHi);
    } else if (pIdx == 0 && (isCore || isFinal)) {
        spawnShockwave(bx, by, 0.35f, isFinal ? 3.40f : 2.45f, isFinal ? 0.42f : 0.30f, pal::kGoldHi);
        spawnShockwave(bx, by, 0.28f, isFinal ? 2.70f : 1.95f, isFinal ? 0.32f : 0.24f, pal::kWhiteHi);
    } else if (isFinal) {
        spawnShockwave(bx, by, 0.40f, 3.45f, 0.44f, c0);
        spawnShockwave(bx, by, 0.30f, 2.75f, 0.32f, c2);
    } else {
        spawnShockwave(bx, by, 0.32f, isCore ? 2.35f : 1.85f, isCore ? 0.30f : 0.24f, c0);
    }

    if (isFinal) {
        spawnText(bx, by - 16.0f, -38.0f, 1.20f, 2, (pIdx == 2) ? pal::kCrimsonHi : c1, "%s", kCallouts[pIdx]);
        addTrauma(0.90f);
    } else {
        addTrauma(isCore ? 0.75f : 0.45f);
    }
}

void VfxEngine::consumeEvents(const core::EventBus& bus, core::Rng& rng,
                              int hitStopFrames, float shakeScale) {
    shakeScale_ = std::max(0.0f, shakeScale);

    for (int i = 0; i < bus.size(); ++i) {
        const core::GameEvent& e = bus[i];
        float intensity = std::max(0.25f, e.intensity);

        switch (e.type) {
            case core::EventType::BumperHit: {
                bool isAmber = (e.tag != 0);
                u32 c0 = isAmber ? pal::kAmber : pal::kCyanBright;
                u32 c1 = isAmber ? pal::kGoldHi : pal::kCyanHi;
                spawnBurst(rng, e.xPx, e.yPx, 12, 70.0f, 175.0f, 0.0f, kTwoPi,
                           0.20f, 0.42f, 1.0f, c0, c1, 60.0f);
                spawnShockwave(e.xPx, e.yPx, 0.35f, 1.45f, 0.24f, c1);
                addTrauma(0.22f * intensity);
                if (gVfxFreePlay) {
                    spawnText(e.xPx, e.yPx - 10.0f, -38.0f, 0.65f, 1, pal::kCyanHi, "+%d", gVfxFreePlayPts);
                } else {
                    spawnText(e.xPx, e.yPx - 10.0f, -38.0f, 0.65f, 1, pal::kGoldHi, "+%d XP", gVfxBumperXp);
                }
                break;
            }
            case core::EventType::ComboStep: {
                spawnBurst(rng, e.xPx, e.yPx, 7, 50.0f, 130.0f, 0.0f, kTwoPi,
                           0.18f, 0.36f, 0.85f, pal::kGoldHi, pal::kAmber, 40.0f);
                addTrauma(0.10f * intensity);
                int mult = (e.valueInt > 0) ? e.valueInt : 1;
                spawnText(e.xPx, e.yPx - 22.0f, -44.0f, 0.72f, 1, pal::kAmber, "%dX", mult);
                break;
            }
            case core::EventType::BossDamaged: {
                const int dmg = (e.valueInt > 0) ? e.valueInt : 25;
                const bool isCrit = (e.tag & 0x4u) != 0u;
                const bool isExternal = (e.tag & 0x8u) != 0u;
                const bool isVolt = (e.tag & 0x3u) == 1u;
                if (dmg >= 120) {
                    spawnBurst(rng, e.xPx, e.yPx, 30, 105.0f, 265.0f, 0.0f, kTwoPi,
                               0.26f, 0.58f, 1.45f, pal::kGoldHi, pal::kCrimsonHi, 110.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.35f, 2.25f, 0.24f, pal::kWhiteHi);
                    spawnShockwave(e.xPx, e.yPx, 0.55f, 3.15f, 0.38f, pal::kGoldHi);
                    addTrauma(0.82f * intensity);
                    if (hitStopFrames > 0) hitStopFrames_ = std::max(hitStopFrames_, std::min(4, hitStopFrames + 2));
                    spawnText(e.xPx, e.yPx - 16.0f, -52.0f, 0.92f, 2, pal::kGoldHi, "-%d!!", dmg);
                } else if (dmg >= 45 || isCrit) {
                    const u32 c0 = isCrit ? pal::kGoldHi : pal::kCrimson;
                    spawnBurst(rng, e.xPx, e.yPx, 18, 90.0f, 225.0f, 0.0f, kTwoPi,
                               0.22f, 0.48f, 1.25f, c0, pal::kWhiteHi, 105.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.35f, 1.85f, 0.22f, pal::kWhiteHi);
                    spawnShockwave(e.xPx, e.yPx, 0.45f, 2.50f, 0.32f, c0);
                    addTrauma(0.50f * intensity);
                    if (hitStopFrames > 0 && !isExternal) {
                        hitStopFrames_ = std::max(hitStopFrames_, std::min(3, hitStopFrames));
                    }
                    spawnText(e.xPx, e.yPx - 14.0f, -46.0f, 0.80f, 2, isCrit ? pal::kGoldHi : pal::kCrimsonHi,
                              isCrit ? "-%d!" : "-%d", dmg);
                } else {
                    const u32 c0 = isVolt ? pal::kCyanBright : pal::kCrimson;
                    spawnBurst(rng, e.xPx, e.yPx, 9, 70.0f, 165.0f, 0.0f, kTwoPi,
                               0.16f, 0.34f, 0.95f, c0, pal::kWhiteHi, 85.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.30f, 1.35f, 0.20f, c0);
                    addTrauma(0.22f * intensity);
                    spawnText(e.xPx, e.yPx - 10.0f, -38.0f, 0.65f, 1, isVolt ? pal::kCyanHi : pal::kCrimsonHi, "-%d", dmg);
                }
                break;
            }
            case core::EventType::BossDefeated: {
                bossDeathSeq_ = { true, 0.0f, 1, e.xPx, e.yPx, e.tag };
                if (hitStopFrames > 0) hitStopFrames_ = std::max(hitStopFrames_, 4);
                spawnBossDeathStage(0, e.xPx, e.yPx, e.tag);
                break;
            }
            case core::EventType::SocketProc: {
                const auto pk = static_cast<data::TablePieceKind>(e.tag);
                const uint32_t sd = static_cast<uint32_t>(rng.nextU32());
                const bool hasLine = std::hypot(e.txPx - e.xPx, e.tyPx - e.yPx) > 8.0f;
                switch (pk) {
                    case data::TablePieceKind::TeslaCoil:
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.22f, 2.6f, pal::kCyanBright, pal::kWhiteHi, BeamKind::Lightning, sd);
                        spawnBurst(rng, e.xPx, e.yPx, 8, 55.0f, 130.0f, 0.0f, kTwoPi, 0.14f, 0.28f, 0.85f, pal::kCyanBright, pal::kCyanHi, 30.0f);
                        addTrauma(0.14f);
                        break;
                    case data::TablePieceKind::Flamethrower:
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.24f, 3.2f, pal::kAmber, pal::kGoldHi, BeamKind::FlameCone, sd);
                        spawnBurst(rng, e.xPx, e.yPx, 12, 65.0f, 155.0f, -2.35f, -0.78f, 0.18f, 0.36f, 1.0f, pal::kCrimsonHi, pal::kGoldHi, -20.0f);
                        addTrauma(0.18f);
                        break;
                    case data::TablePieceKind::LaserPrism:
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.22f, 3.4f, pal::kCyanBright, pal::kWhiteHi, BeamKind::Laser, sd);
                        spawnShockwave(e.xPx, e.yPx, 0.25f, 1.15f, 0.18f, pal::kCyanHi);
                        addTrauma(0.20f);
                        break;
                    case data::TablePieceKind::PlasmaTurret:
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.18f, 2.4f, pal::kVioletBright, pal::kCyanHi, BeamKind::Laser, sd);
                        spawnBurst(rng, e.xPx, e.yPx, 6, 45.0f, 110.0f, 0.0f, kTwoPi, 0.12f, 0.24f, 0.8f, pal::kVioletHi, pal::kCyanBright, 20.0f);
                        break;
                    case data::TablePieceKind::MortarPad:
                        if (e.intensity >= 1.5f) {
                            if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.28f, 3.0f, pal::kAmber, pal::kCrimsonHi, BeamKind::Mortar, sd);
                            spawnShockwave(e.txPx, e.tyPx, 0.35f, 2.25f, 0.28f, pal::kAmber);
                            spawnBurst(rng, e.txPx, e.tyPx, 16, 80.0f, 195.0f, 0.0f, kTwoPi, 0.20f, 0.42f, 1.15f, pal::kGoldHi, pal::kCrimsonHi, 90.0f);
                            addTrauma(0.38f);
                        } else {
                            spawnBurst(rng, e.xPx, e.yPx, 5, 40.0f, 95.0f, 0.0f, kTwoPi, 0.12f, 0.22f, 0.7f, pal::kAmber, pal::kGoldHi, 40.0f);
                        }
                        break;
                    case data::TablePieceKind::VaultPress:
                    case data::TablePieceKind::BloodAltar:
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.26f, 3.2f, pal::kCrimsonHi, pal::kGoldHi, BeamKind::Laser, sd);
                        spawnShockwave(e.xPx, e.yPx, 0.30f, 1.55f, 0.22f, pal::kGoldHi);
                        addTrauma(0.26f);
                        break;
                    case data::TablePieceKind::Singularity:
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.30f, 3.6f, pal::kVioletBright, pal::kCrimsonHi, BeamKind::Lightning, sd);
                        spawnShockwave(e.xPx, e.yPx, 1.85f, 0.30f, 0.30f, pal::kVioletBright);
                        spawnBurst(rng, e.xPx, e.yPx, 16, 70.0f, 170.0f, 0.0f, kTwoPi, 0.20f, 0.42f, 1.1f, pal::kVioletHi, pal::kCrimsonHi, 20.0f);
                        addTrauma(0.36f);
                        break;
                    case data::TablePieceKind::EmpEmitter:
                        spawnShockwave(e.xPx, e.yPx, 0.35f, 2.30f, 0.28f, pal::kCyanBright);
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.20f, 2.2f, pal::kCyanBright, pal::kVioletHi, BeamKind::Lightning, sd);
                        addTrauma(0.22f);
                        break;
                    case data::TablePieceKind::Sawblade:
                        spawnBurst(rng, e.xPx, e.yPx, 10, 75.0f, 175.0f, 0.0f, kTwoPi, 0.14f, 0.30f, 0.95f, pal::kGoldHi, pal::kWhiteHi, 80.0f);
                        if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.16f, 2.2f, pal::kGoldHi, pal::kWhiteHi, BeamKind::Laser, sd);
                        break;
                    case data::TablePieceKind::SovereignCore:
                        spawnShockwave(e.xPx, e.yPx, 0.30f, 2.20f, 0.30f, pal::kGoldHi);
                        spawnBurst(rng, e.xPx, e.yPx, 12, 65.0f, 150.0f, 0.0f, kTwoPi, 0.18f, 0.36f, 1.0f, pal::kGoldHi, pal::kCyanHi, 30.0f);
                        break;
                    case data::TablePieceKind::GravWell:
                        spawnShockwave(e.xPx, e.yPx, 1.65f, 0.25f, 0.28f, pal::kVioletBright);
                        spawnShockwave(e.xPx, e.yPx, 0.30f, 1.40f, 0.22f, pal::kCyanBright);
                        spawnBurst(rng, e.xPx, e.yPx, 12, 65.0f, 155.0f, -2.35f, -0.78f, 0.18f, 0.36f, 0.95f, pal::kVioletHi, pal::kCyanHi, 20.0f);
                        spawnText(e.xPx, e.yPx - 12.0f, -42.0f, 0.65f, 1, pal::kVioletHi, "GRAV!");
                        addTrauma(0.18f);
                        break;
                    case data::TablePieceKind::CoinMint:
                    case data::TablePieceKind::GoldAnvil:
                        spawnBurst(rng, e.xPx, e.yPx, 6, 40.0f, 105.0f, 0.0f, kTwoPi, 0.16f, 0.30f, 0.8f, pal::kGoldHi, pal::kAmber, 70.0f);
                        break;
                    default:
                        spawnBurst(rng, e.xPx, e.yPx, 6, 45.0f, 110.0f, 0.0f, kTwoPi, 0.14f, 0.26f, 0.8f, pal::kCyanBright, pal::kWhiteHi, 40.0f);
                        break;
                }
                break;
            }
            case core::EventType::RelicProc: {
                if (e.tag == 0u) break;
                const uint32_t sd = static_cast<uint32_t>(rng.nextU32());
                const bool hasLine = std::hypot(e.txPx - e.xPx, e.tyPx - e.yPx) > 8.0f;
                if (e.tag == 1u) {
                    if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.19f, 2.2f, pal::kCyanBright, pal::kWhiteHi, BeamKind::Lightning, sd);
                } else if (e.tag == 2u) {
                    if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.17f, 2.2f, pal::kAmber, pal::kGoldHi, BeamKind::Laser, sd);
                } else if (e.tag == 3u) {
                    spawnShockwave(e.xPx, e.yPx, 0.30f, 1.80f, 0.24f, pal::kCrimsonHi);
                    if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.22f, 2.6f, pal::kCrimsonHi, pal::kVioletHi, BeamKind::Lightning, sd);
                } else if (e.tag == 4u) {
                    spawnBurst(rng, e.xPx, e.yPx, 10, 55.0f, 135.0f, 0.0f, kTwoPi,
                               0.18f, 0.36f, 0.90f, pal::kGoldHi, pal::kAmber, 95.0f);
                    spawnText(e.xPx, e.yPx - 14.0f, -38.0f, 0.58f, 1, pal::kGoldHi, "+C!");
                } else if (e.tag == 5u) {
                    spawnBurst(rng, e.xPx, e.yPx, 14, 70.0f, 165.0f, 0.0f, kTwoPi,
                               0.18f, 0.38f, 1.05f, pal::kCrimsonHi, pal::kGoldHi, -20.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.28f, 1.35f, 0.22f, pal::kAmber);
                } else if (e.tag == 6u) {
                    spawnShockwave(e.xPx, e.yPx, 0.30f, 1.75f, 0.28f, pal::kVioletBright);
                    spawnBurst(rng, e.xPx, e.yPx, 10, 45.0f, 115.0f, 0.0f, kTwoPi,
                               0.20f, 0.42f, 0.90f, pal::kVioletHi, pal::kCyanHi, -15.0f);
                } else if (e.tag == 7u) {
                    spawnShockwave(e.xPx, e.yPx, 0.40f, 2.85f, 0.36f, pal::kCyanBright);
                    spawnShockwave(e.xPx, e.yPx, 0.30f, 2.15f, 0.28f, pal::kVioletBright);
                    spawnBurst(rng, e.xPx, e.yPx, 20, 85.0f, 210.0f, 0.0f, kTwoPi,
                               0.22f, 0.48f, 1.20f, pal::kCyanHi, pal::kVioletHi, 20.0f);
                    if (hasLine) spawnBeam(e.xPx, e.yPx, e.txPx, e.tyPx, 0.26f, 3.4f, pal::kCyanBright, pal::kWhiteHi, BeamKind::Lightning, sd);
                    spawnText(e.xPx + 20.0f, e.yPx - 18.0f, -46.0f, 0.85f, 1, pal::kCyanHi, "PLASMA!");
                    addTrauma(0.45f * intensity);
                }
                break;
            }
            case core::EventType::BarrierShattered: {
                if (e.tag == 14u) {
                    spawnBurst(rng, e.xPx, e.yPx, 18, 80.0f, 200.0f, 0.0f, kTwoPi,
                               0.24f, 0.50f, 1.15f, pal::kGoldHi, pal::kCyanHi, 80.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.35f, 2.15f, 0.28f, pal::kGoldHi);
                    addTrauma(0.36f * intensity);
                    spawnText(e.xPx, e.yPx - 16.0f, -44.0f, 0.90f, 1, pal::kGoldHi, "PIN %d LOCKED!", e.valueInt);
                    break;
                }
                if (e.tag == 15u) {
                    spawnBurst(rng, e.xPx, e.yPx, 28, 95.0f, 250.0f, 0.0f, kTwoPi,
                               0.30f, 0.62f, 1.35f, pal::kGoldHi, pal::kAmber, 120.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.40f, 2.50f, 0.28f, pal::kWhiteHi);
                    spawnShockwave(e.xPx, e.yPx, 0.55f, 3.40f, 0.42f, pal::kGoldHi);
                    addTrauma(0.75f * intensity);
                    if (hitStopFrames > 0) hitStopFrames_ = std::max(hitStopFrames_, std::min(4, hitStopFrames + 2));
                    spawnText(e.xPx, e.yPx - 18.0f, -46.0f, 1.15f, 2, pal::kGoldHi, "VAULT CRACKED!");
                    break;
                }
                spawnBurst(rng, e.xPx, e.yPx, 24, 100.0f, 250.0f, 0.0f, kTwoPi,
                           0.26f, 0.58f, 1.3f, pal::kVioletHi, pal::kCrimsonHi, 120.0f);
                spawnShockwave(e.xPx, e.yPx, 0.40f, 2.10f, 0.24f, pal::kWhiteHi);
                spawnShockwave(e.xPx, e.yPx, 0.55f, 2.90f, 0.36f, pal::kVioletBright);
                addTrauma(0.68f * intensity);
                if (hitStopFrames > 0 && e.tag >= 10u) hitStopFrames_ = std::max(hitStopFrames_, std::min(4, hitStopFrames + 1));
                const char* brkTxt = (e.tag == 10u) ? "BREAK!"
                                   : ((e.tag == 11u) ? "DEFLECT!"
                                   : ((e.tag == 12u) ? "PHASE!"
                                   : ((e.tag == 13u) ? "CLEAR!" : "OPEN!")));
                spawnText(e.xPx, e.yPx - 12.0f, -44.0f, 0.85f, 1, pal::kVioletHi, "%s", brkTxt);
                break;
            }
            case core::EventType::CardCast: {
                if (e.tag == 10u) {
                    spawnShockwave(e.xPx, e.yPx, 0.40f, 3.00f, 0.38f, pal::kGoldHi);
                    for (int k = 0; k < 16; ++k) {
                        float ang = (kTwoPi / 16.0f) * static_cast<float>(k);
                        spawnParticle(e.xPx, e.yPx, std::cos(ang) * 155.0f, std::sin(ang) * 155.0f,
                                      0.38f, 1.15f, 0.1f, 8.0f, 3.5f, 0.0f, (k & 1) ? pal::kGoldHi : pal::kAmber);
                    }
                    addTrauma(0.35f * intensity);
                    spawnText(e.xPx, e.yPx - 16.0f, -40.0f, 0.78f, 2, pal::kGoldHi, "EXPOSED!");
                    break;
                }
                if (e.tag == 11u) {
                    spawnShockwave(e.xPx, e.yPx, 0.40f, 3.00f, 0.38f, pal::kGoldHi);
                    for (int k = 0; k < 16; ++k) {
                        float ang = (kTwoPi / 16.0f) * static_cast<float>(k);
                        spawnParticle(e.xPx, e.yPx, std::cos(ang) * 155.0f, std::sin(ang) * 155.0f,
                                      0.38f, 1.15f, 0.1f, 8.0f, 3.5f, 0.0f, (k & 1) ? pal::kGoldHi : pal::kAmber);
                    }
                    addTrauma(0.35f * intensity);
                    break;
                }
                if (e.tag == 12u) {
                    spawnShockwave(e.xPx, e.yPx, 0.40f, 3.25f, 0.40f, pal::kGoldHi);
                    spawnShockwave(e.xPx, e.yPx, 0.30f, 2.50f, 0.30f, pal::kCyanBright);
                    for (int k = 0; k < 18; ++k) {
                        float ang = (kTwoPi / 18.0f) * static_cast<float>(k);
                        spawnParticle(e.xPx, e.yPx, std::cos(ang) * 170.0f, std::sin(ang) * 170.0f,
                                      0.40f, 1.20f, 0.1f, 9.0f, 3.5f, 0.0f, (k & 1) ? pal::kGoldHi : pal::kCyanHi);
                    }
                    addTrauma(0.42f * intensity);
                    spawnText(e.xPx, e.yPx - 18.0f, -42.0f, 0.90f, 2, pal::kGoldHi, "OVERDRIVE!");
                    break;
                }
                if (e.tag == 13u || e.tag == 14u) {
                    const bool isRing = (e.tag == 13u);
                    const u32 c0 = isRing ? pal::kGoldHi : pal::kCyanBright;
                    const u32 c1 = isRing ? pal::kAmber : pal::kGoldHi;
                    spawnShockwave(e.xPx, e.yPx, 0.35f, 2.15f, 0.28f, c0);
                    spawnBurst(rng, e.xPx, e.yPx, 14, 70.0f, 165.0f, 0.0f, kTwoPi,
                               0.20f, 0.40f, 1.0f, c0, c1, 60.0f);
                    addTrauma(0.26f * intensity);
                    spawnText(e.xPx, e.yPx - 14.0f, -44.0f, 0.85f, 1, c0, isRing ? "-4S!" : "BOUNTY!");
                    break;
                }
                struct CastFx { u32 c0; u32 c1; const char* lbl; };
                static constexpr CastFx kFx[9] = {
                    { pal::kCyanBright,   pal::kCyanHi,   "VOLT!" },
                    { pal::kVioletBright, pal::kVioletHi, "SPLIT!" },
                    { pal::kAmber,        pal::kGoldHi,   "MAGNET!" },
                    { pal::kCyanBright,   pal::kGoldHi,   "OVERCLOCK!" },
                    { pal::kCyanBright,   pal::kWhiteHi,  "AEGIS!" },
                    { pal::kGoldHi,       pal::kAmber,    "GOLD!" },
                    { pal::kCyanBright,   pal::kGoldHi,   "NOVA!" },
                    { pal::kVioletBright, pal::kCyanHi,   "TURRET!" },
                    { pal::kCrimsonHi,    pal::kGoldHi,   "PACT!" }
                };
                const CastFx& fx = kFx[(e.tag < 9) ? e.tag : 2];
                spawnShockwave(e.xPx, e.yPx, 0.40f, 3.00f, 0.38f, fx.c1);
                for (int k = 0; k < 16; ++k) {
                    float ang = (kTwoPi / 16.0f) * static_cast<float>(k);
                    spawnParticle(e.xPx, e.yPx, std::cos(ang) * 155.0f, std::sin(ang) * 155.0f,
                                  0.38f, 1.15f, 0.1f, 8.0f, 3.5f, 0.0f, (k & 1) ? fx.c1 : fx.c0);
                }
                addTrauma(0.35f * intensity);
                spawnText(e.xPx, e.yPx - 16.0f, -40.0f, 0.78f, 2, fx.c1, "%s", fx.lbl);
                break;
            }
            case core::EventType::FlipperUp: {
                bool isRight = (e.tag != 0);
                float baseAng = isRight ? -2.25f : -0.90f;
                u32 c0 = isRight ? pal::kAmber : pal::kCyanBright;
                u32 c1 = isRight ? pal::kGoldHi : pal::kCyanHi;
                spawnBurst(rng, e.xPx, e.yPx, 5, 60.0f, 135.0f,
                           baseAng - 0.55f, baseAng + 0.55f,
                           0.14f, 0.26f, 0.75f, c0, c1, 90.0f);
                addTrauma(0.08f * intensity);
                break;
            }
            case core::EventType::SlingshotHit: {
                if (e.tag == 2) {
                    spawnBurst(rng, e.xPx, e.yPx, 16, 85.0f, 195.0f, 0.0f, kTwoPi,
                               0.22f, 0.44f, 1.05f, pal::kCyanBright, pal::kCyanHi, 60.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.35f, 1.85f, 0.28f, pal::kCyanBright);
                    spawnText(e.xPx + 22.0f, e.yPx - 14.0f, -44.0f, 0.78f, 1, pal::kCyanHi, "KICKBACK!");
                    addTrauma(0.32f * intensity);
                } else {
                    spawnBurst(rng, e.xPx, e.yPx, 10, 75.0f, 165.0f, 0.0f, kTwoPi,
                               0.18f, 0.35f, 0.95f, pal::kAmber, pal::kCyanBright, 70.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.30f, 1.30f, 0.22f, pal::kGoldHi);
                    addTrauma(0.24f * intensity);
                }
                break;
            }
            case core::EventType::HoleCaptured: {
                const auto hk = static_cast<data::HoleKind>(e.tag);
                u32 c0 = pal::kAmber;
                u32 c1 = pal::kWhiteHi;
                const char* txt = "LOOT!";
                if (hk == data::HoleKind::Multiball) {
                    c0 = pal::kVioletBright; c1 = pal::kCyanHi; txt = "BALL LOCK!";
                } else if (hk == data::HoleKind::Secret) {
                    c0 = pal::kVioletHi; c1 = pal::kGoldHi; txt = "VAULT!";
                } else if (hk == data::HoleKind::Battle) {
                    c0 = pal::kCrimson; c1 = pal::kCrimsonHi; txt = "FIGHT!";
                } else if (hk == data::HoleKind::Overcharge) {
                    c0 = pal::kCyanBright; c1 = pal::kGoldHi; txt = "OVERCHARGE!";
                } else if (hk == data::HoleKind::Bounty) {
                    c0 = pal::kAmber; c1 = pal::kCrimsonHi; txt = "BOUNTY!";
                } else if (hk == data::HoleKind::Warp) {
                    c0 = pal::kVioletBright; c1 = pal::kCyanHi; txt = "WARP!";
                }
                spawnBurst(rng, e.xPx, e.yPx, 14, 65.0f, 155.0f, 0.0f, kTwoPi,
                           0.22f, 0.44f, 1.0f, c0, c1, 50.0f);
                spawnShockwave(e.xPx, e.yPx, 0.30f, 1.65f, 0.26f, c0);
                addTrauma(0.24f * intensity);
                spawnText(e.xPx, e.yPx - 12.0f, -36.0f, 0.85f, 1, c1, "%s", txt);
                break;
            }
            case core::EventType::HoleEjected: {
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball)) {
                    const bool unleash = (e.valueInt >= 2);
                    spawnBurst(rng, e.xPx, e.yPx, unleash ? 26 : 16, 85.0f, 210.0f, 0.0f, kTwoPi,
                               0.25f, 0.55f, unleash ? 1.25f : 1.0f, pal::kVioletBright, pal::kCyanHi, 60.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.35f, unleash ? 2.8f : 1.9f, 0.34f, pal::kVioletHi);
                    if (unleash) spawnShockwave(e.xPx, e.yPx, 0.45f, 2.3f, 0.28f, pal::kCyanBright);
                    addTrauma(unleash ? 0.55f : 0.28f);
                    spawnText(e.xPx, e.yPx - 16.0f, -42.0f, 1.05f, unleash ? 2 : 1,
                              unleash ? pal::kCyanHi : pal::kVioletHi,
                              unleash ? "MULTIBALL!!" : "LOCK 1/2!");
                }
                break;
            }
            case core::EventType::PortalEntered: {
                spawnBurst(rng, e.xPx, e.yPx, (e.tag == 3u) ? 14 : 24, 95.0f, 225.0f, 0.0f, kTwoPi,
                           0.24f, 0.50f, 1.15f, pal::kVioletBright, pal::kCyanHi, 50.0f);
                spawnShockwave(e.xPx, e.yPx, 0.35f, 2.10f, 0.26f, pal::kVioletBright);
                if (e.tag != 3u) spawnShockwave(e.xPx, e.yPx, 0.30f, 1.90f, 0.24f, pal::kCyanHi);
                addTrauma((e.tag == 3u) ? 0.26f : (0.48f * intensity));
                const char* txt = (e.tag == 3u) ? "WARP!"
                                : ((e.tag == 2u) ? "CLEAR!"
                                : ((e.tag == 4u) ? "SECRET PORTAL!"
                                : ((e.tag == 5u) ? "BONUS!"
                                : ((e.tag == 6u) ? "BONUS END!" : "DIVE!"))));
                const int sc = (e.tag == 3u || e.tag == 4u || e.tag == 6u) ? 1 : 2;
                spawnText(e.xPx, e.yPx - 14.0f, -44.0f, 0.82f, sc,
                          (e.tag == 3u) ? pal::kCyanBright : ((e.tag == 4u || e.tag == 5u || e.tag == 6u) ? pal::kGoldHi : pal::kVioletHi),
                          "%s", txt);
                break;
            }
            case core::EventType::NudgeWarn: {
                if (e.tag == 11) {
                    spawnBurst(rng, e.xPx, e.yPx, 16, 75.0f, 175.0f, 0.0f, kTwoPi,
                               0.22f, 0.45f, 1.1f, pal::kCrimsonHi, pal::kVioletBright, 60.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.35f, 2.20f, 0.32f, pal::kCrimsonHi);
                    addTrauma(0.45f * intensity);
                    spawnText(e.xPx, e.yPx - 12.0f, -38.0f, 0.90f, 1, pal::kCrimsonHi, "BARRIER PULSE!");
                } else if (e.tag == 10) {
                    spawnBurst(rng, e.xPx, e.yPx, 10, 60.0f, 145.0f, 0.0f, kTwoPi,
                               0.20f, 0.40f, 1.0f, pal::kVioletBright, pal::kVioletHi, 50.0f);
                    addTrauma(0.32f * intensity);
                    spawnText(e.xPx, e.yPx - 12.0f, -36.0f, 0.85f, 1, pal::kVioletHi, "FLIPPER JAM!");
                } else if (e.tag == 12) {
                    spawnBurst(rng, e.xPx, e.yPx, 10, 60.0f, 145.0f, 0.0f, kTwoPi,
                               0.20f, 0.40f, 1.0f, pal::kVioletBright, pal::kGoldHi, 50.0f);
                    addTrauma(0.28f * intensity);
                    spawnText(e.xPx, e.yPx - 12.0f, -36.0f, 0.85f, 1, pal::kVioletHi, "SIPHON!");
                } else if (e.tag == 13) {
                    spawnBurst(rng, e.xPx, e.yPx, 14, 70.0f, 165.0f, 0.0f, kTwoPi,
                               0.22f, 0.44f, 1.05f, pal::kCyanBright, pal::kGoldHi, 40.0f);
                    addTrauma(0.38f * intensity);
                    spawnText(e.xPx, e.yPx - 12.0f, -36.0f, 0.85f, 1, pal::kCyanBright, "ARENA SHIFT!");
                } else if (e.tag == 14) {
                    spawnBurst(rng, e.xPx, e.yPx, 14, 70.0f, 165.0f, 0.0f, kTwoPi,
                               0.22f, 0.44f, 1.05f, pal::kCrimsonHi, pal::kGoldHi, 40.0f);
                    addTrauma(0.34f * intensity);
                    spawnText(e.xPx, e.yPx - 12.0f, -36.0f, 0.90f, 1, pal::kGoldHi, "BOSS IN 5S!");
                } else {
                    spawnBurst(rng, e.xPx, e.yPx, 8, 55.0f, 130.0f, 0.0f, kTwoPi,
                               0.20f, 0.38f, 0.95f, pal::kAmber, pal::kGoldHi, 50.0f);
                    addTrauma(0.38f * intensity);
                    spawnText(e.xPx, e.yPx - 10.0f, -32.0f, 0.70f, 1, pal::kAmber, "NUDGE");
                }
                break;
            }
            case core::EventType::TiltTriggered: {
                spawnBurst(rng, e.xPx, e.yPx, 20, 80.0f, 220.0f, 0.0f, kTwoPi,
                           0.28f, 0.60f, 1.3f, pal::kCrimson, pal::kCrimsonHi, 120.0f);
                spawnShockwave(e.xPx, e.yPx, 0.50f, 3.20f, 0.42f, pal::kCrimson);
                addTrauma(0.85f * intensity);
                spawnText(e.xPx, e.yPx - 16.0f, -34.0f, 0.95f, 2, pal::kCrimson, "TILT!");
                break;
            }
            case core::EventType::BallDrained: {
                if (e.tag == 1 || e.tag == 2) {
                    spawnBurst(rng, e.xPx, e.yPx, 20, 90.0f, 220.0f, 0.0f, kTwoPi,
                               0.26f, 0.56f, 1.3f, pal::kCrimsonHi, pal::kWhiteHi, 90.0f);
                    spawnShockwave(e.xPx, e.yPx, 0.40f, 2.20f, 0.25f, pal::kWhiteHi);
                    spawnShockwave(e.xPx, e.yPx, 0.55f, 3.00f, 0.38f, pal::kCrimson);
                    addTrauma(0.75f * intensity);
                    const char* drainTxt = (e.valueInt > 0)
                        ? ((e.tag == 2) ? "BALL LOST!" : "HULL BREACHED!")
                        : "RUN OVER!";
                    spawnText(e.xPx, e.yPx - 24.0f, -40.0f, 0.95f, 2, pal::kCrimsonHi, "%s", drainTxt);
                } else {
                    spawnBurst(rng, e.xPx, e.yPx, 8, 50.0f, 120.0f, 0.0f, kTwoPi,
                               0.18f, 0.36f, 0.90f, pal::kCrimson, pal::kAmber, 80.0f);
                    addTrauma(0.24f * intensity);
                }
                break;
            }
            case core::EventType::BarrierHit: {
                if (e.tag == 16u) {
                    spawnBurst(rng, e.xPx, e.yPx, 8, 50.0f, 120.0f, 0.0f, kTwoPi,
                               0.16f, 0.30f, 0.90f, pal::kCrimsonHi, pal::kSteelLight, 70.0f);
                    addTrauma(0.16f * intensity);
                    spawnText(e.xPx, e.yPx - 16.0f, -38.0f, 0.80f, 1, pal::kCrimsonHi, "PIN %d FIRST!", e.valueInt);
                    break;
                }
                spawnBurst(rng, e.xPx, e.yPx, 6, 55.0f, 125.0f, 0.0f, kTwoPi,
                           0.16f, 0.30f, 0.85f, pal::kCyanHi, pal::kWhiteHi, 60.0f);
                addTrauma(0.12f * intensity);
                break;
            }
            case core::EventType::SpinnerTick:
            case core::EventType::MinionKilled: {
                spawnBurst(rng, e.xPx, e.yPx, 6, 55.0f, 125.0f, 0.0f, kTwoPi,
                           0.16f, 0.30f, 0.85f, pal::kCyanHi, pal::kWhiteHi, 60.0f);
                addTrauma(0.12f * intensity);
                break;
            }
            default:
                break;
        }
    }
}

void VfxEngine::update(float dtSec) {
    if (hitStopFrames_ > 0) --hitStopFrames_;
    shakeTime_ += dtSec;
    trauma_ = std::max(0.0f, trauma_ - 2.4f * dtSec);
    float mag = trauma_ * trauma_ * 8.0f * shakeScale_;
    if (mag < 0.05f) {
        shakeX_ = shakeY_ = 0.0f;
    } else {
        shakeX_ = mag * (0.65f * std::sin(shakeTime_ * 61.0f) + 0.35f * std::cos(shakeTime_ * 113.0f));
        shakeY_ = mag * (0.65f * std::cos(shakeTime_ * 73.0f) + 0.35f * std::sin(shakeTime_ * 131.0f));
    }

    if (bossDeathSeq_.active) {
        static constexpr float kStageTimes[5] = { 0.00f, 0.18f, 0.38f, 0.58f, 0.78f };
        bossDeathSeq_.elapsed += dtSec;
        while (bossDeathSeq_.stage < 5 && bossDeathSeq_.elapsed >= kStageTimes[bossDeathSeq_.stage]) {
            spawnBossDeathStage(bossDeathSeq_.stage, bossDeathSeq_.x, bossDeathSeq_.y, bossDeathSeq_.profile);
            ++bossDeathSeq_.stage;
        }
        if (bossDeathSeq_.stage >= 5) bossDeathSeq_.active = false;
    }

    for (int i = 0; i < kMaxBeams; ++i) {
        BeamFx& b = beams_[i];
        if (!b.active) continue;
        b.age += dtSec;
        if (b.age >= b.life) b.active = false;
    }
    for (int i = 0; i < cfg::kMaxParticles; ++i) {
        Particle& p = particles_[i];
        if (!p.active) continue;
        p.age += dtSec;
        if (p.age >= p.life) { p.active = false; continue; }
        float damp = std::max(0.0f, 1.0f - p.drag * dtSec);
        p.vx *= damp;
        p.vy = p.vy * damp + p.gravity * dtSec;
        p.x += p.vx * dtSec;
        p.y += p.vy * dtSec;
        p.rotRad += p.rotVel * dtSec;
    }
    for (int i = 0; i < cfg::kMaxShockwaves; ++i) {
        Shockwave& s = shockwaves_[i];
        if (!s.active) continue;
        s.age += dtSec;
        if (s.age >= s.life) s.active = false;
    }
    for (int i = 0; i < cfg::kMaxFloatingTexts; ++i) {
        FloatingText& t = floatTexts_[i];
        if (!t.active) continue;
        t.age += dtSec;
        if (t.age >= t.life) { t.active = false; continue; }
        t.y += t.vy * dtSec;
        t.vy *= std::max(0.0f, 1.0f - 3.2f * dtSec);
    }
}

void VfxEngine::drawWorld(const GfxEngine& gfx, const PixelFont& font,
                          float camOffsetX, float camOffsetY, float scale) const {

    for (int i = 0; i < kMaxBeams; ++i) {
        const BeamFx& b = beams_[i];
        if (!b.active) continue;
        const float t = core::clamp01(b.age / b.life);
        const float a = 1.0f - t * t;
        const float sx0 = camOffsetX + b.x0 * scale, sy0 = camOffsetY + b.y0 * scale;
        const float sx1 = camOffsetX + b.x1 * scale, sy1 = camOffsetY + b.y1 * scale;
        const float dx = sx1 - sx0, dy = sy1 - sy0;
        const float len = std::max(1.0f, std::hypot(dx, dy));
        const float px = -dy / len, py = dx / len;
        const u32 colOut = withAlpha(b.color, a * 0.85f);
        const u32 colCore = withAlpha(b.coreColor, a);

        if (b.kind == BeamKind::Lightning) {
            const uint32_t frameSalt = static_cast<uint32_t>(b.age * 36.0f) * 2654435761u;
            float prevX = sx0, prevY = sy0;
            constexpr int kSegs = 4;
            for (int k = 1; k <= kSegs; ++k) {
                const float u = static_cast<float>(k) / static_cast<float>(kSegs);
                float nx = sx0 + dx * u, ny = sy0 + dy * u;
                if (k < kSegs) {
                    const float j = hashSigned(b.seed ^ frameSalt ^ static_cast<uint32_t>(k * 97)) * 8.5f * scale;
                    nx += px * j; ny += py * j;
                }
                gfx.drawLine(prevX, prevY, nx, ny, std::max(1.4f, b.thickness * 1.4f * scale * (1.0f - 0.4f * t)), 0.64f, colOut);
                gfx.drawLine(prevX, prevY, nx, ny, std::max(1.0f, b.thickness * 0.5f * scale), 0.645f, colCore);
                prevX = nx; prevY = ny;
            }
        } else if (b.kind == BeamKind::FlameCone) {
            const float spread = std::min(22.0f * scale, len * 0.28f);
            for (int r = -1; r <= 1; ++r) {
                const float ex = sx1 + px * (static_cast<float>(r) * spread);
                const float ey = sy1 + py * (static_cast<float>(r) * spread);
                const float w = (r == 0 ? 1.6f : 1.1f) * b.thickness * scale * (1.0f - 0.35f * t);
                gfx.drawLine(sx0, sy0, ex, ey, std::max(1.4f, w), 0.64f, colOut);
                if (r == 0) gfx.drawLine(sx0, sy0, ex, ey, std::max(1.0f, w * 0.45f), 0.645f, colCore);
            }
        } else if (b.kind == BeamKind::Mortar) {
            float prevX = sx0, prevY = sy0;
            constexpr int kArc = 4;
            for (int k = 1; k <= kArc; ++k) {
                const float u = static_cast<float>(k) / static_cast<float>(kArc);
                const float lift = -26.0f * scale * 4.0f * u * (1.0f - u);
                const float nx = sx0 + dx * u, ny = sy0 + dy * u + lift;
                gfx.drawLine(prevX, prevY, nx, ny, std::max(1.4f, b.thickness * 1.3f * scale * (1.0f - 0.4f * t)), 0.64f, colOut);
                gfx.drawLine(prevX, prevY, nx, ny, std::max(1.0f, b.thickness * 0.5f * scale), 0.645f, colCore);
                prevX = nx; prevY = ny;
            }
        } else {
            gfx.drawLine(sx0, sy0, sx1, sy1, std::max(1.8f, b.thickness * 1.8f * scale * (1.0f - 0.45f * t)), 0.64f, colOut);
            gfx.drawLine(sx0, sy0, sx1, sy1, std::max(1.0f, b.thickness * 0.65f * scale), 0.645f, colCore);
        }
    }

    for (int i = 0; i < cfg::kMaxShockwaves; ++i) {
        const Shockwave& s = shockwaves_[i];
        if (!s.active) continue;
        const float t = core::clamp01(s.age / s.life);
        const float sc = core::lerp(s.startScale, s.endScale, core::easeOutCubic(t)) * scale;
        const float alpha = std::pow(1.0f - t, 1.5f);
        gfx.drawSpriteCentered(sprites_ring_shockwave_idx, camOffsetX + s.x * scale, camOffsetY + s.y * scale,
                               0.65f, sc, sc, 0.0f, withAlpha(s.color, alpha), 1.0f);
    }
    for (int i = 0; i < cfg::kMaxParticles; ++i) {
        const Particle& p = particles_[i];
        if (!p.active) continue;
        const float t = core::clamp01(p.age / p.life);
        const float sc = core::lerp(p.startScale, p.endScale, t) * scale;
        gfx.drawSpriteCentered(sprites_spark_idx, camOffsetX + p.x * scale, camOffsetY + p.y * scale,
                               0.70f, sc, sc, p.rotRad, withAlpha(p.color, 1.0f - t * t), 1.0f);
    }

    for (int i = 0; i < cfg::kMaxFloatingTexts; ++i) {
        const FloatingText& t = floatTexts_[i];
        if (!t.active) continue;
        const float u = core::clamp01(t.age / t.life);
        const float alpha = (u < 0.65f) ? 1.0f : (1.0f - (u - 0.65f) / 0.35f);
        const int txtScale = (scale < 0.85f && t.scale > 1) ? 1 : t.scale;
        font.draw(t.text, camOffsetX + t.x * scale, camOffsetY + t.y * scale,
                  txtScale, withAlpha(t.color, alpha), TextAlign::Center, 0.78f, true);
    }
}

}
