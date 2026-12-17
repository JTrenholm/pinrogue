#include <3ds.h>
#include <box2d/box2d.h>
#include <cmath>
#include <cstdio>

#include "core/tween.h"
#include "data/assets_dims.h"
#include "data/constants.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/ui_kit.h"
#include "sprites.h"
#include "font.h"

namespace {

bool runBox2DSmokeCheck() {
    b2World world(b2Vec2(0.0f, 19.5f));
    b2BodyDef bodyDef;
    bodyDef.type = b2_dynamicBody;
    bodyDef.position.Set(0.0f, 0.0f);
    bodyDef.bullet = true;

    b2Body* ball = world.CreateBody(&bodyDef);
    if (ball == nullptr) {
        return false;
    }

    b2CircleShape circle;
    circle.m_radius = cfg::pxToM(7.0f);

    b2FixtureDef fixtureDef;
    fixtureDef.shape = &circle;
    fixtureDef.density = 1.0f;
    fixtureDef.restitution = 0.6f;
    ball->CreateFixture(&fixtureDef);

    world.Step(cfg::kSubStepDtSec, cfg::kBox2DVelIters, cfg::kBox2DPosIters);
    return ball->GetPosition().y > 0.0f;
}

void renderTopScene(const plat::GfxEngine& gfx, const plat::PixelFont& font,
                    float elapsedSec, u32 kHeld, bool box2dOk, float fadeAlpha) {
    float cameraPhase = 0.5f - 0.5f * std::cos(elapsedSec * 0.7f);
    float cameraY = cameraPhase * static_cast<float>(cfg::kCameraMaxYPx);

    float boardX = static_cast<float>(cfg::kViewportXStartPx + cfg::kBoardOffsetInViewportPx);
    float boardY = -cameraY;

    // Layer 0: Baked playfield floor + wall AO
    gfx.drawSprite(sprites_bg_crypt_idx, boardX, boardY, 0.10f);

    // Layer 1: Animated LED table inserts
    int activeLed = static_cast<int>(elapsedSec * 3.0f) % 3;
    for (int i = 0; i < 3; ++i) {
        size_t ledSprite = sprites_led_off_idx;
        if (i == activeLed) {
            ledSprite = (i == 1) ? sprites_led_amber_idx : sprites_led_cyan_idx;
        }
        gfx.drawSpriteCentered(ledSprite, boardX + 119.0f, boardY + 230.0f + i * 24.0f, 0.20f);
    }

    // Layer 2: Offset (+3, +4) cast shadows
    float bossBob = std::sin(elapsedSec * 2.5f) * 3.0f;
    float bossCx = boardX + 119.0f;
    float bossCy = boardY + 92.0f + bossBob;
    gfx.drawSpriteCentered(sprites_shadow_circle_idx, bossCx + 3.0f, bossCy + 24.0f,
                           0.30f, 3.8f, 1.8f);

    const float bumperX[3] = { boardX + 74.0f, boardX + 164.0f, boardX + 119.0f };
    const float bumperY[3] = { boardY + 152.0f, boardY + 152.0f, boardY + 190.0f };
    for (int i = 0; i < 3; ++i) {
        gfx.drawSpriteCentered(sprites_shadow_circle_idx,
                               bumperX[i] + 3.0f, bumperY[i] + 4.0f,
                               0.30f, 1.4f, 1.4f);
    }

    // Layer 3: Gameplay entities (boss, pulsing bumpers, flippers)
    gfx.drawSpriteCentered(sprites_boss_clockwork_idx, bossCx, bossCy, 0.50f);

    for (int i = 0; i < 3; ++i) {
        float pulse = std::sin(elapsedSec * 4.5f + static_cast<float>(i) * 2.1f);
        bool lit = pulse > 0.2f;
        size_t sprite = (i == 2)
            ? (lit ? sprites_bumper_amber_on_idx : sprites_bumper_amber_off_idx)
            : (lit ? sprites_bumper_cyan_on_idx : sprites_bumper_cyan_off_idx);
        float popScale = lit ? (1.0f + 0.10f * pulse) : 1.0f;
        gfx.drawSpriteCentered(sprite, bumperX[i], bumperY[i], 0.50f, popScale, popScale);
    }

    bool leftUp = (kHeld & (KEY_L | KEY_ZL)) != 0;
    bool rightUp = (kHeld & (KEY_R | KEY_ZR)) != 0;
    float leftAng = leftUp ? -0.45f : 0.35f;
    float rightAng = rightUp ? 0.45f : -0.35f;
    gfx.drawSpriteCentered(sprites_flipper_l_idx, boardX + 86.0f, boardY + 324.0f,
                           0.50f, 1.0f, 1.0f, leftAng);
    gfx.drawSpriteCentered(sprites_flipper_r_idx, boardX + 152.0f, boardY + 324.0f,
                           0.50f, 1.0f, 1.0f, rightAng);

    // Layer 5: Locked 60px Left & Right metallic cabinet bezels + PixelFont HUD
    float rightBezelX = static_cast<float>(cfg::kTopScreenWidthPx - cfg::kBezelWidthPx);
    gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f);
    gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f);

    font.draw("FL 01", 29.0f, 32.0f, 1, plat::pal::kCyanHi, plat::TextAlign::Center, 0.95f);
    font.draw("XP 420", 29.0f, 99.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.95f);
    font.draw("4.5X", 29.0f, 180.0f, 1, plat::pal::kAmber, plat::TextAlign::Center, 0.95f);

    float rightCenterX = rightBezelX + 31.0f;
    font.draw("BOX2D", rightCenterX, 24.0f, 1, plat::pal::kWhiteHi, plat::TextAlign::Center, 0.95f);
    font.draw(box2dOk ? "OK" : "ERR", rightCenterX, 38.0f, 1,
              box2dOk ? plat::pal::kCyanBright : plat::pal::kCrimsonHi,
              plat::TextAlign::Center, 0.95f);
    font.draw("SLICE", rightCenterX, 92.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.draw("1.5", rightCenterX, 106.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.95f);
    font.draw("START", rightCenterX, 174.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.95f);
    font.draw("EXIT", rightCenterX, 188.0f, 1, plat::pal::kWhiteHi, plat::TextAlign::Center, 0.95f);

    plat::drawFadeCurtain(gfx, fadeAlpha,
                          static_cast<float>(cfg::kTopScreenWidthPx),
                          static_cast<float>(cfg::kTopScreenHeightPx));
}

void renderBottomDeck(const plat::GfxEngine& gfx, const plat::PixelFont& font,
                      float elapsedSec, const char* statusLine,
                      const plat::TouchButton& modsBtn, const plat::TouchButton& diveBtn,
                      float fadeAlpha) {
    plat::drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);

    font.draw(statusLine, 160.0f, 14.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.85f);

    const size_t cardSprites[3] = {
        sprites_card_volt_idx,
        sprites_card_split_idx,
        sprites_card_magnet_idx
    };
    const char* cardLabels[3] = { "VOLT", "SPLIT", "MAGNET" };
    const u32 barColors[3] = {
        plat::pal::kCyanBright,
        plat::pal::kVioletBright,
        plat::pal::kAmber
    };
    const float cardXs[3] = { 14.0f, 116.0f, 218.0f };
    const float cardW = static_cast<float>(asset_dims::kCardVoltW);

    for (int i = 0; i < 3; ++i) {
        gfx.drawSprite(cardSprites[i], cardXs[i], 30.0f, 0.45f);
        font.draw(cardLabels[i], cardXs[i] + cardW * 0.5f, 145.0f, 1,
                  plat::pal::kWhiteHi, plat::TextAlign::Center, 0.85f);
        float charge = 0.5f + 0.45f * std::sin(elapsedSec * 1.4f + static_cast<float>(i) * 1.3f);
        plat::drawChargeBar(gfx, cardXs[i] + 4.0f, 156.0f, cardW - 8.0f, 10.0f,
                            charge, barColors[i], plat::pal::kBgDeep, 0.65f);
    }

    modsBtn.draw(gfx, font, 0.60f);
    diveBtn.draw(gfx, font, 0.60f);

    plat::drawFadeCurtain(gfx, fadeAlpha,
                          static_cast<float>(cfg::kBottomScreenWidthPx),
                          static_cast<float>(cfg::kBottomScreenHeightPx));
}

} // namespace
extern "C" u32 __stacksize__ = 256 * 1024;


int main() {
    bool box2dOk = runBox2DSmokeCheck();

    plat::GfxEngine gfx;
    if (!gfx.init()) {
        return 1;
    }

    plat::PixelFont font(&gfx);

    plat::TouchButton modsBtn;
    modsBtn.init(20.0f, 178.0f, 132.0f, 42.0f, "MODS",
                 sprites_panel_9slice_idx, 1, plat::pal::kCyanHi);

    plat::TouchButton diveBtn;
    diveBtn.init(168.0f, 178.0f, 132.0f, 42.0f, "DIVE",
                 sprites_panel_gold_9slice_idx, 1, plat::pal::kGoldHi);
    diveBtn.pressedTint = plat::pal::kAmber;

    int modsTapCount = 0;
    int diveTapCount = 0;
    char statusLine[40] = "SLICE 1.5 - TAP MODS OR DIVE";
    float elapsedSec = 0.0f;

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_START) {
            break;
        }

        touchPosition touch{};
        bool touchDown = (kHeld & KEY_TOUCH) != 0;
        if (touchDown) {
            hidTouchRead(&touch);
        }

        elapsedSec += cfg::kFixedDtSec;

        if (modsBtn.update(touchDown, touch.px, touch.py, cfg::kFixedDtSec)) {
            ++modsTapCount;
            std::snprintf(statusLine, sizeof(statusLine), "MODS TAPPED #%d", modsTapCount);
        }
        if (diveBtn.update(touchDown, touch.px, touch.py, cfg::kFixedDtSec)) {
            ++diveTapCount;
            std::snprintf(statusLine, sizeof(statusLine), "DIVE TAPPED #%d", diveTapCount);
        }

        float fadeAlpha = 1.0f - core::easeOutCubic(elapsedSec / 0.35f);

        gfx.beginFrame();

        gfx.beginTop(plat::pal::kBgDeep);
        renderTopScene(gfx, font, elapsedSec, kHeld, box2dOk, fadeAlpha);

        gfx.beginBottom(plat::pal::kBgDeep);
        renderBottomDeck(gfx, font, elapsedSec, statusLine, modsBtn, diveBtn, fadeAlpha);

        gfx.endFrame();
    }

    gfx.shutdown();
    return 0;
}

