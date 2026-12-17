#include <3ds.h>
#include <box2d/box2d.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

#include "core/event_bus.h"
#include "core/rng.h"
#include "core/tween.h"
#include "data/assets_dims.h"
#include "data/constants.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/sfx_engine.h"
#include "platform_3ds/ui_kit.h"
#include "platform_3ds/vfx_engine.h"
#include "sprites.h"

namespace {

bool runBox2DSmokeCheck() {
    auto world = std::make_unique<b2World>(b2Vec2(0.0f, 19.5f));
    b2BodyDef bodyDef;
    bodyDef.type = b2_dynamicBody;
    bodyDef.bullet = true;
    b2Body* ball = world->CreateBody(&bodyDef);
    if (ball == nullptr) return false;

    b2CircleShape circle;
    circle.m_radius = cfg::pxToM(7.0f);
    b2FixtureDef fixtureDef;
    fixtureDef.shape = &circle;
    fixtureDef.density = 1.0f;
    fixtureDef.restitution = 0.6f;
    ball->CreateFixture(&fixtureDef);

    world->Step(cfg::kSubStepDtSec, cfg::kBox2DVelIters, cfg::kBox2DPosIters);
    return ball->GetPosition().y > 0.0f;
}

struct TouchCard {
    float x = 0.0f, y = 30.0f;
    float w = static_cast<float>(asset_dims::kCardVoltW);
    float h = static_cast<float>(asset_dims::kCardVoltH);
    size_t spriteIdx = 0;
    const char* label = "";
    u32 barColor = plat::pal::kCyanBright;
    float charge01 = 1.0f;
    core::SpringFloat scaleSpring{1.0f, 1.0f, 0.0f, 360.0f, 18.0f};
    bool pressed = false, hovered = false, prevTouchDown = false;

    bool contains(int tx, int ty) const {
        float fx = static_cast<float>(tx), fy = static_cast<float>(ty);
        return fx >= x && fx < (x + w) && fy >= y && fy < (y + h);
    }

    bool update(bool touchDown, int tx, int ty, float dtSec) {
        bool triggered = false;
        charge01 = std::min(1.0f, charge01 + dtSec / 1.3f);
        if (touchDown) {
            if (!prevTouchDown && contains(tx, ty)) {
                pressed = true;
                hovered = true;
            } else if (pressed) {
                hovered = contains(tx, ty);
            }
            scaleSpring.target = (pressed && hovered) ? 0.93f : 1.0f;
        } else {
            if (prevTouchDown && pressed && hovered) {
                triggered = true;
                charge01 = 0.0f;
                scaleSpring.impulse(3.2f);
            }
            pressed = false;
            hovered = false;
            scaleSpring.target = 1.0f;
        }
        prevTouchDown = touchDown;
        scaleSpring.step(dtSec);
        return triggered;
    }
};

struct ShowcaseState {
    float elapsedSec = 0.0f, worldAnimSec = 0.0f;
    float cameraY = 40.0f, targetCameraY = 40.0f;
    int combo = 0, nextBumper = 0;
    core::SmoothCounter xpCounter{};
    float bumperLitSec[3]{};
    core::SpringFloat bumperScales[3]{
        {1.0f, 1.0f, 0.0f, 380.0f, 14.0f},
        {1.0f, 1.0f, 0.0f, 380.0f, 14.0f},
        {1.0f, 1.0f, 0.0f, 380.0f, 14.0f}
    };
    core::SpringFloat leftFlipperAng{0.35f, 0.35f, 0.0f, 650.0f, 22.0f};
    core::SpringFloat rightFlipperAng{-0.35f, -0.35f, 0.0f, 650.0f, 22.0f};
    bool prevLeftHeld = false, prevRightHeld = false;
    float bossFlashSec = 0.0f, tiltAlertSec = 0.0f;
    core::SpringFloat bossRecoilY{0.0f, 0.0f, 0.0f, 320.0f, 14.0f};
    core::SpringFloat bossScale{1.0f, 1.0f, 0.0f, 340.0f, 14.0f};
    int modsTapCount = 0, diveTapCount = 0;
    char statusLine[48] = "L/R FLIP  A BUMP  B BOSS  Y TILT";
};

constexpr float kBumperX[3] = { 74.0f, 164.0f, 119.0f };
constexpr float kBumperY[3] = { 152.0f, 152.0f, 190.0f };

void renderTopScene(const plat::GfxEngine& gfx, const plat::PixelFont& font,
                    const plat::VfxEngine& vfx, const ShowcaseState& st,
                    bool box2dOk, bool sfxOk, float fadeAlpha) {
    float shakeX = 0.0f, shakeY = 0.0f;
    vfx.getShakeOffset(shakeX, shakeY);
    float boardX = static_cast<float>(cfg::kViewportXStartPx + cfg::kBoardOffsetInViewportPx) + shakeX;
    float boardY = -st.cameraY + shakeY;

    // Layer 0: Baked playfield floor + wall AO
    gfx.drawSprite(sprites_bg_crypt_idx, boardX, boardY, 0.10f);

    // Layer 1: Animated LED table inserts (crimson flash on TILT)
    bool tiltFlash = (st.tiltAlertSec > 0.0f) && (std::fmod(st.tiltAlertSec, 0.16f) > 0.06f);
    int activeLed = static_cast<int>(st.worldAnimSec * 3.0f) % 3;
    for (int i = 0; i < 3; ++i) {
        size_t ledSprite = tiltFlash ? sprites_led_crimson_idx
            : (i == activeLed ? (i == 1 ? sprites_led_amber_idx : sprites_led_cyan_idx) : sprites_led_off_idx);
        gfx.drawSpriteCentered(ledSprite, boardX + 119.0f, boardY + 230.0f + i * 24.0f, 0.20f);
    }

    // Layer 2: Offset (+3, +4) cast shadows
    float bossBob = std::sin(st.worldAnimSec * 2.5f) * 3.0f;
    float bossWorldY = 92.0f + bossBob + st.bossRecoilY.value;
    gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + 122.0f, boardY + bossWorldY + 24.0f, 0.30f, 3.8f, 1.8f);
    for (int i = 0; i < 3; ++i) {
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + kBumperX[i] + 3.0f,
                               boardY + kBumperY[i] + 4.0f, 0.30f, 1.4f, 1.4f);
    }

    // Layer 3: Gameplay entities (boss, bumpers, flippers)
    float bossFlashBlend = (st.bossFlashSec > 0.0f) ? 0.85f : 0.0f;
    float bScale = std::max(0.75f, std::min(1.35f, st.bossScale.value));
    gfx.drawSpriteCentered(sprites_boss_clockwork_idx, boardX + 119.0f, boardY + bossWorldY,
                           0.50f, bScale, bScale, 0.0f, plat::pal::kWhiteHi, bossFlashBlend);
    for (int i = 0; i < 3; ++i) {
        bool lit = st.bumperLitSec[i] > 0.0f;
        size_t sprite = (i == 2)
            ? (lit ? sprites_bumper_amber_on_idx : sprites_bumper_amber_off_idx)
            : (lit ? sprites_bumper_cyan_on_idx : sprites_bumper_cyan_off_idx);
        float pop = std::max(0.85f, std::min(1.40f, st.bumperScales[i].value));
        gfx.drawSpriteCentered(sprite, boardX + kBumperX[i], boardY + kBumperY[i], 0.50f, pop, pop);
    }
    gfx.drawSpriteCentered(sprites_flipper_l_idx, boardX + 86.0f, boardY + 324.0f, 0.50f, 1.0f, 1.0f, st.leftFlipperAng.value);
    gfx.drawSpriteCentered(sprites_flipper_r_idx, boardX + 152.0f, boardY + 324.0f, 0.50f, 1.0f, 1.0f, st.rightFlipperAng.value);

    // Layer 4: World VFX (shockwaves, sparks, floating pixel numbers)
    vfx.drawWorld(gfx, font, boardX, boardY);

    // Layer 5: Locked 60px Left & Right metallic cabinet bezels + <=5-char PixelFont HUD
    float rightBezelX = static_cast<float>(cfg::kTopScreenWidthPx - cfg::kBezelWidthPx);
    gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f);
    gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f);

    font.draw("FLR", 29.0f, 22.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.draw("01", 29.0f, 36.0f, 1, plat::pal::kCyanHi, plat::TextAlign::Center, 0.95f);
    font.draw("XP", 29.0f, 88.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.drawf(29.0f, 102.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.95f, "%d", std::min(99999, st.xpCounter.displayed()));
    font.draw("CMBO", 29.0f, 162.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.drawf(29.0f, 176.0f, 1, plat::pal::kAmber, plat::TextAlign::Center, 0.95f, "%dX", std::max(1, st.combo));

    float rightCenterX = rightBezelX + 31.0f;
    font.draw("B2D", rightCenterX, 22.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.draw(box2dOk ? "OK" : "ERR", rightCenterX, 36.0f, 1,
              box2dOk ? plat::pal::kCyanBright : plat::pal::kCrimsonHi, plat::TextAlign::Center, 0.95f);
    font.draw("SFX", rightCenterX, 88.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.draw(sfxOk ? "ON" : "OFF", rightCenterX, 102.0f, 1,
              sfxOk ? plat::pal::kCyanHi : plat::pal::kAmber, plat::TextAlign::Center, 0.95f);
    font.draw("V1.6", rightCenterX, 158.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.95f);
    font.draw("START", rightCenterX, 178.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.draw("EXIT", rightCenterX, 192.0f, 1, plat::pal::kWhiteHi, plat::TextAlign::Center, 0.95f);

    plat::drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kTopScreenWidthPx), static_cast<float>(cfg::kTopScreenHeightPx));
}

void renderBottomDeck(const plat::GfxEngine& gfx, const plat::PixelFont& font,
                      const char* statusLine, const TouchCard cards[3],
                      const plat::TouchButton& modsBtn, const plat::TouchButton& diveBtn,
                      float fadeAlpha) {
    plat::drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);
    font.draw(statusLine, 160.0f, 14.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.85f);

    for (int i = 0; i < 3; ++i) {
        const TouchCard& c = cards[i];
        float sc = std::max(0.85f, std::min(1.12f, c.scaleSpring.value));
        float cx = c.x + c.w * 0.5f, cy = c.y + c.h * 0.5f;
        bool active = c.pressed && c.hovered;
        gfx.drawSpriteCentered(c.spriteIdx, cx, cy, 0.45f, sc, sc, 0.0f,
                               active ? c.barColor : 0xFFFFFFFFu, active ? 0.20f : 0.0f);
        font.draw(c.label, cx, 145.0f, 1, plat::pal::kWhiteHi, plat::TextAlign::Center, 0.85f);
        plat::drawChargeBar(gfx, c.x + 4.0f, 156.0f, c.w - 8.0f, 10.0f, c.charge01, c.barColor, plat::pal::kBgDeep, 0.65f);
    }

    modsBtn.draw(gfx, font, 0.60f);
    diveBtn.draw(gfx, font, 0.60f);
    plat::drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx), static_cast<float>(cfg::kBottomScreenHeightPx));
}

} // namespace

extern "C" u32 __stacksize__ = 256 * 1024;

int main() {
    bool box2dOk = runBox2DSmokeCheck();
    plat::GfxEngine gfx;
    if (!gfx.init()) return 1;

    plat::PixelFont font(&gfx);
    plat::SfxEngine sfx;
    bool sfxOk = sfx.init();
    plat::VfxEngine vfx;
    vfx.reset();

    core::EventBus bus;
    core::Rng rng;
    rng.seed(0xC0DE1600u);
    cfg::TuningConfig tuning = cfg::defaultTuning();

    const size_t cardSprites[3] = { sprites_card_volt_idx, sprites_card_split_idx, sprites_card_magnet_idx };
    const char* cardLabels[3] = { "VOLT", "SPLIT", "MAGNET" };
    const u32 barColors[3] = { plat::pal::kCyanBright, plat::pal::kVioletBright, plat::pal::kAmber };
    const float cardXs[3] = { 14.0f, 116.0f, 218.0f };
    TouchCard cards[3];
    for (int i = 0; i < 3; ++i) {
        cards[i].x = cardXs[i];
        cards[i].spriteIdx = cardSprites[i];
        cards[i].label = cardLabels[i];
        cards[i].barColor = barColors[i];
    }

    plat::TouchButton modsBtn, diveBtn;
    modsBtn.init(20.0f, 178.0f, 132.0f, 42.0f, "MODS", sprites_panel_9slice_idx, 1, plat::pal::kCyanHi);
    diveBtn.init(168.0f, 178.0f, 132.0f, 42.0f, "DIVE", sprites_panel_gold_9slice_idx, 1, plat::pal::kGoldHi);
    diveBtn.pressedTint = plat::pal::kAmber;

    ShowcaseState st;
    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown(), kHeld = hidKeysHeld();
        if (kDown & KEY_START) break;

        touchPosition touch{};
        bool touchDown = (kHeld & KEY_TOUCH) != 0;
        if (touchDown) hidTouchRead(&touch);

        const float dt = cfg::kFixedDtSec;
        st.elapsedSec += dt;
        bus.clear();

        bool leftHeld = (kHeld & (KEY_L | KEY_ZL)) != 0;
        if (leftHeld != st.prevLeftHeld) {
            st.leftFlipperAng.target = leftHeld ? -0.48f : 0.35f;
            st.targetCameraY = 140.0f;
            bus.push({ leftHeld ? core::EventType::FlipperUp : core::EventType::FlipperDown, 86.0f, 324.0f, 1.0f, 0, 0 });
            st.prevLeftHeld = leftHeld;
        }
        bool rightHeld = (kHeld & (KEY_R | KEY_ZR)) != 0;
        if (rightHeld != st.prevRightHeld) {
            st.rightFlipperAng.target = rightHeld ? 0.48f : -0.35f;
            st.targetCameraY = 140.0f;
            bus.push({ rightHeld ? core::EventType::FlipperUp : core::EventType::FlipperDown, 152.0f, 324.0f, 1.0f, 0, 1 });
            st.prevRightHeld = rightHeld;
        }

        if (kDown & KEY_A) {
            st.combo = (st.combo % 12) + 1;
            int idx = st.nextBumper;
            st.nextBumper = (st.nextBumper + 1) % 3;
            st.bumperLitSec[idx] = 0.30f;
            st.bumperScales[idx].impulse(5.5f);
            st.xpCounter.target += 25 * st.combo;
            st.targetCameraY = 55.0f;
            uint8_t tag = (idx == 2) ? 1 : 0;
            bus.push({ core::EventType::BumperHit, kBumperX[idx], kBumperY[idx], 1.0f, st.combo, tag });
            bus.push({ core::EventType::ComboStep, kBumperX[idx], kBumperY[idx], 1.0f, st.combo, tag });
            std::snprintf(st.statusLine, sizeof(st.statusLine), "BUMPER COMBO %dX!", st.combo);
        }
        if (kDown & KEY_B) {
            float bossY = 92.0f + std::sin(st.worldAnimSec * 2.5f) * 3.0f;
            st.bossFlashSec = 0.16f;
            st.bossRecoilY.impulse(-120.0f);
            st.bossScale.impulse(4.2f);
            st.targetCameraY = 0.0f;
            bus.push({ core::EventType::BossDamaged, 119.0f, bossY, 1.0f, 120, 0 });
            std::snprintf(st.statusLine, sizeof(st.statusLine), "CLOCKWORK BOSS HIT -120!");
        }
        if (kDown & KEY_Y) {
            st.tiltAlertSec = 0.85f;
            bus.push({ core::EventType::TiltTriggered, 119.0f, st.cameraY + 120.0f, 1.0f, 0, 0 });
            std::snprintf(st.statusLine, sizeof(st.statusLine), "TILT WARNING TRIGGERED!");
        }

        for (int i = 0; i < 3; ++i) {
            if (cards[i].update(touchDown, touch.px, touch.py, dt)) {
                bus.push({ core::EventType::CardCast, 119.0f, st.cameraY + 120.0f, 1.0f, i, static_cast<uint8_t>(i) });
                std::snprintf(st.statusLine, sizeof(st.statusLine), "CAST %s CARD!", cardLabels[i]);
            }
        }
        if (modsBtn.update(touchDown, touch.px, touch.py, dt)) {
            ++st.modsTapCount;
            bus.push({ core::EventType::UiClick, 0.0f, 0.0f, 1.0f, st.modsTapCount, 0 });
            std::snprintf(st.statusLine, sizeof(st.statusLine), "MODS TAPPED #%d", st.modsTapCount);
        }
        if (diveBtn.update(touchDown, touch.px, touch.py, dt)) {
            ++st.diveTapCount;
            bus.push({ core::EventType::UiClick, 0.0f, 0.0f, 1.0f, st.diveTapCount, 1 });
            std::snprintf(st.statusLine, sizeof(st.statusLine), "DIVE TAPPED #%d", st.diveTapCount);
        }

        vfx.consumeEvents(bus, rng, tuning.hitStopFrames, tuning.shakeScale);
        sfx.consumeEvents(bus, tuning.sfxEnabled);
        vfx.update(dt);
        st.xpCounter.step(dt);
        st.cameraY += (st.targetCameraY - st.cameraY) * core::clamp01(tuning.cameraLerpPerSec * dt);

        if (!vfx.isHitStopped()) {
            st.worldAnimSec += dt;
            st.bossFlashSec = std::max(0.0f, st.bossFlashSec - dt);
            st.tiltAlertSec = std::max(0.0f, st.tiltAlertSec - dt);
            st.leftFlipperAng.step(dt);
            st.rightFlipperAng.step(dt);
            st.bossRecoilY.step(dt);
            st.bossScale.step(dt);
            for (int i = 0; i < 3; ++i) {
                st.bumperLitSec[i] = std::max(0.0f, st.bumperLitSec[i] - dt);
                st.bumperScales[i].step(dt);
            }
        }

        float fadeAlpha = 1.0f - core::easeOutCubic(st.elapsedSec / 0.35f);
        gfx.beginFrame();
        gfx.beginTop(plat::pal::kBgDeep);
        renderTopScene(gfx, font, vfx, st, box2dOk, sfxOk, fadeAlpha);
        gfx.beginBottom(plat::pal::kBgDeep);
        renderBottomDeck(gfx, font, st.statusLine, cards, modsBtn, diveBtn, fadeAlpha);
        gfx.endFrame();
    }

    sfx.shutdown();
    gfx.shutdown();
    return 0;
}
