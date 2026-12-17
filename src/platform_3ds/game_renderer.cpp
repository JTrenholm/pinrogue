#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/tween.h"
#include "data/assets_dims.h"
#include "data/constants.h"
#include "platform_3ds/ui_kit.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kFlipperPivotLocalX = static_cast<float>(asset_dims::kFlipperLW) * 0.5f - 7.5f;
constexpr float kFlipperPivotLocalY = static_cast<float>(asset_dims::kFlipperLH) * 0.5f - 7.5f;

size_t ledSpriteForColor(core::LedColor c) {
    static constexpr size_t kTable[5] = {
        sprites_led_off_idx, sprites_led_cyan_idx, sprites_led_amber_idx,
        sprites_led_violet_idx, sprites_led_crimson_idx
    };
    const int idx = static_cast<int>(c);
    return (idx >= 0 && idx < 5) ? kTable[idx] : sprites_led_off_idx;
}

size_t holeSpriteForKind(data::HoleKind k) {
    static constexpr size_t kTable[5] = {
        sprites_hole_shop_idx, sprites_hole_battle_idx, sprites_hole_multiball_idx,
        sprites_hole_secret_idx, sprites_hole_dive_idx
    };
    const int idx = static_cast<int>(k);
    return (idx >= 0 && idx < 5) ? kTable[idx] : sprites_hole_dive_idx;
}

size_t ballSpriteForType(core::BallType t) {
    static constexpr size_t kTable[4] = {
        sprites_ball_silver_idx, sprites_ball_volt_idx, sprites_ball_iron_idx, sprites_ball_mini_idx
    };
    const int idx = static_cast<int>(t);
    return (idx >= 0 && idx < 4) ? kTable[idx] : sprites_ball_silver_idx;
}

u32 trailColorForType(core::BallType t) {
    static constexpr u32 kTable[4] = {
        pal::kCyanHi, pal::kCyanBright, pal::kAmber, pal::kVioletBright
    };
    const int idx = static_cast<int>(t);
    return (idx >= 0 && idx < 4) ? kTable[idx] : pal::kCyanHi;
}

void drawTableInserts(const GfxEngine& gfx, const core::PinballWorld& world,
                      const core::LightShow& lightShow, const TopHudInfo& hud,
                      float animTimeSec, float boardX, float boardY) {
    const data::TableDef& table = world.table();
    for (int i = 0; i < table.ledCount; ++i) {
        const core::LedState st = lightShow.sample(i, table.ledCount);
        const float sc = (st.color == core::LedColor::Off) ? 1.0f : (1.0f + 0.12f * st.pulse);
        gfx.drawSpriteCentered(ledSpriteForColor(st.color),
                               boardX + table.leds[i].x, boardY + table.leds[i].y, 0.20f, sc, sc);
    }
    for (int i = 0; i < table.holeCount; ++i) {
        const data::HoleDef& h = table.holes[i];
        gfx.drawSpriteCentered(holeSpriteForKind(h.kind), boardX + h.posPx.x, boardY + h.posPx.y, 0.22f);
    }
    for (int i = 0; i < table.socketCount; ++i) {
        gfx.drawSpriteCentered(sprites_socket_empty_idx,
                               boardX + table.sockets[i].x, boardY + table.sockets[i].y, 0.22f);
    }

    const data::Vec2 arrowPos[3] = { {19.0f, 174.0f}, {219.0f, 174.0f}, {119.0f, 271.0f} };
    for (int i = 0; i < 3; ++i) {
        const float wave = 0.5f + 0.5f * std::sin(animTimeSec * 4.2f - static_cast<float>(i) * 1.1f);
        const u8 alpha = static_cast<u8>(std::lround((0.35f + 0.35f * wave) * 255.0f));
        gfx.drawSpriteCentered(sprites_ramp_arrow_idx, boardX + arrowPos[i].x, boardY + arrowPos[i].y,
                               0.23f, 1.0f, 1.0f, 0.0f, C2D_Color32(158, 240, 255, alpha), 0.0f);
    }

    const float spinScaleY = 0.25f + 0.75f * std::fabs(std::cos(world.spinnerAngleRad()));
    gfx.drawSpriteCentered(sprites_spinner_gate_idx,
                           boardX + table.spinner.centerPx.x, boardY + table.spinner.centerPx.y,
                           0.24f, 1.0f, spinScaleY);

    if (hud.magnetActive) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 10.0f);
        const u8 alpha = static_cast<u8>(std::lround((0.45f + 0.45f * pulse) * 255.0f));
        const u32 ringCol = (pal::kAmber & 0x00FFFFFFu) | (static_cast<u32>(alpha) << 24);
        gfx.drawCircleOutline(boardX + table.centerlineX, boardY + 120.0f,
                              18.0f + 4.0f * pulse, 1.5f, 0.25f, ringCol, 20);
    }
}

void drawShadows(const GfxEngine& gfx, const core::PinballWorld& world, float boardX, float boardY) {
    for (int i = 0; i < world.bumperCount(); ++i) {
        const core::BumperSnapshot& b = world.bumper(i);
        gfx.drawSpriteCentered(sprites_shadow_circle_idx,
                               boardX + b.xPx + 3.0f, boardY + b.yPx + 4.0f, 0.30f, 1.45f, 1.45f);
    }
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured) continue;
        const float sc = (b.type == core::BallType::Mini) ? 0.65f : 0.88f;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx,
                               boardX + b.xPx + 3.0f, boardY + b.yPx + 4.0f, 0.30f, sc, sc);
    }
}

void drawEntities(const GfxEngine& gfx, const core::PinballWorld& world, float boardX, float boardY) {
    const data::TableDef& table = world.table();
    const float ch = core::clamp01(world.plungerCharge01());
    const float plungerScaleY = core::lerp(0.65f, 0.36f, ch);
    const float plungerTopY = table.shooterFloorYPx - 2.0f + ch * 14.0f;
    const float plungerLeftX = table.plungerSpawnPx.x - static_cast<float>(asset_dims::kPlungerW) * 0.5f;
    gfx.drawSprite(sprites_plunger_idx, boardX + plungerLeftX, boardY + plungerTopY,
                   0.42f, 1.0f, plungerScaleY, 0.0f, pal::kGoldHi, ch * 0.35f);

    for (int i = 0; i < world.slingshotCount(); ++i) {
        const core::SlingshotSnapshot& s = world.slingshot(i);
        const float topLeftX = s.isRight
            ? (s.vertsPx[0].x - static_cast<float>(asset_dims::kSlingshotRW - 4))
            : (s.vertsPx[0].x - 3.0f);
        const float flashBlend = (s.flashTimer > 0.0f) ? core::clamp01(s.flashTimer / 0.16f) * 0.85f : 0.0f;
        gfx.drawSprite(s.isRight ? sprites_slingshot_r_idx : sprites_slingshot_l_idx,
                       boardX + topLeftX, boardY + s.vertsPx[0].y - 3.0f, 0.45f, 1.0f, 1.0f, 0.0f,
                       s.isRight ? pal::kWhiteHi : pal::kCyanHi, flashBlend);
    }

    for (int i = 0; i < world.bumperCount(); ++i) {
        const core::BumperSnapshot& b = world.bumper(i);
        const bool lit = b.flashTimer > 0.0f;
        const size_t sprite = b.isAmber
            ? (lit ? sprites_bumper_amber_on_idx : sprites_bumper_amber_off_idx)
            : (lit ? sprites_bumper_cyan_on_idx : sprites_bumper_cyan_off_idx);
        const float sc = 1.0f + 0.24f * core::clamp01(b.recoil01);
        gfx.drawSpriteCentered(sprite, boardX + b.xPx, boardY + b.yPx, 0.48f, sc, sc);
    }

    // End-pivoted flippers: offset rotated sprite center from Box2D pivot rivet
    for (int i = 0; i < 2; ++i) {
        const core::FlipperSnapshot& fl = world.flipper(i);
        const float localDx = fl.isRight ? -kFlipperPivotLocalX : kFlipperPivotLocalX;
        const float c = std::cos(fl.angleRad);
        const float s = std::sin(fl.angleRad);
        const float cx = fl.pivotXPx + localDx * c - kFlipperPivotLocalY * s;
        const float cy = fl.pivotYPx + localDx * s + kFlipperPivotLocalY * c;
        gfx.drawSpriteCentered(fl.isRight ? sprites_flipper_r_idx : sprites_flipper_l_idx,
                               boardX + cx, boardY + cy, 0.50f, 1.0f, 1.0f, fl.angleRad);
    }

    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured) continue;
        gfx.drawSpriteCentered(ballSpriteForType(b.type), boardX + b.xPx, boardY + b.yPx, 0.54f);
    }
}

void drawTrailsAndWireframes(const GfxEngine& gfx, const core::PinballWorld& world,
                             bool showWireframes, float boardX, float boardY) {
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured || b.trailCount < 2) continue;
        const u32 baseCol = trailColorForType(b.type);
        for (int s = 0; s < b.trailCount - 1; ++s) {
            const data::Vec2 p0 = b.trailPointNewestFirst(s);
            const data::Vec2 p1 = b.trailPointNewestFirst(s + 1);
            const float dx = p1.x - p0.x, dy = p1.y - p0.y;
            if (dx * dx + dy * dy > 48.0f * 48.0f) break;
            const float t = 1.0f - static_cast<float>(s) / static_cast<float>(b.trailCount);
            const u8 alpha = static_cast<u8>(std::lround(t * t * 185.0f));
            const u32 col = (baseCol & 0x00FFFFFFu) | (static_cast<u32>(alpha) << 24);
            gfx.drawLine(boardX + p0.x, boardY + p0.y, boardX + p1.x, boardY + p1.y,
                         std::max(1.0f, b.radiusPx * 0.95f * t), 0.52f, col);
        }
    }

    if (!showWireframes) return;

    for (const auto& seg : world.wallSegments()) {
        const bool isGate = (seg.kind == static_cast<uint8_t>(core::WireKind::OneWayGate));
        gfx.drawLine(boardX + seg.x1, boardY + seg.y1, boardX + seg.x2, boardY + seg.y2,
                     isGate ? 1.5f : 1.0f, 0.82f, isGate ? pal::kAmber : pal::kCyanHi);
    }
    for (const auto& c : world.circleFixtures()) {
        const auto k = static_cast<core::WireKind>(c.kind);
        u32 col = pal::kCyanHi;
        if (k == core::WireKind::Bumper) col = pal::kGoldHi;
        else if (k == core::WireKind::Ball) col = pal::kWhiteHi;
        else if (k == core::WireKind::Hole) col = pal::kVioletHi;
        gfx.drawCircleOutline(boardX + c.x, boardY + c.y, c.radius, 1.0f, 0.82f, col, 18);
    }
    for (const auto& poly : world.polygonFixtures()) {
        if (poly.count < 2) continue;
        const auto k = static_cast<core::WireKind>(poly.kind);
        const u32 col = (k == core::WireKind::Flipper) ? pal::kCrimsonHi
                      : ((k == core::WireKind::Spinner) ? pal::kVioletBright : pal::kAmber);
        const float thick = (k == core::WireKind::Flipper) ? 1.5f : 1.0f;
        for (int v = 0; v < poly.count; ++v) {
            const data::Vec2& a = poly.verts[v];
            const data::Vec2& b = poly.verts[(v + 1) % poly.count];
            gfx.drawLine(boardX + a.x, boardY + a.y, boardX + b.x, boardY + b.y, thick, 0.83f, col);
        }
    }
    for (int i = 0; i < 2; ++i) {
        const core::FlipperSnapshot& fl = world.flipper(i);
        const float px = boardX + fl.pivotXPx, py = boardY + fl.pivotYPx;
        gfx.drawLine(px - 4.0f, py, px + 4.0f, py, 1.0f, 0.84f, pal::kWhiteHi);
        gfx.drawLine(px, py - 4.0f, px, py + 4.0f, 1.0f, 0.84f, pal::kWhiteHi);
    }
}

void drawBezelsAndHud(const GfxEngine& gfx, const PixelFont& font,
                      const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                      const TopHudInfo& hud, CameraMode mode) {
    const float rightBezelX = static_cast<float>(cfg::kTopScreenWidthPx - cfg::kBezelWidthPx);
    gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f);
    gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f);

    const float leftCx = 29.0f;
    font.draw("FLR", leftCx, 20.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 36.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f, "%02d", hud.floorNum);
    font.draw("XP", leftCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.displayedXp));
    font.draw("CMBO", leftCx, 164.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 180.0f, 1, pal::kAmber, TextAlign::Center, 0.95f, "%dX", std::max(1, world.comboCount()));

    const float rightCx = rightBezelX + 31.0f;
    const int activeBalls = world.activeBallCount();
    font.draw("BALLS", rightCx, 20.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(rightCx, 36.0f, 1, (activeBalls > 0) ? pal::kCyanBright : pal::kCrimsonHi,
               TextAlign::Center, 0.95f, "%d", activeBalls);

    if (world.isTilted()) {
        font.draw("STATE", rightCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw("TILT", rightCx, 102.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.95f);
    } else if (tuning.godModeNoDrain) {
        font.draw("STATE", rightCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw("GOD", rightCx, 102.0f, 1, pal::kVioletHi, TextAlign::Center, 0.95f);
    } else if (world.ballSaveTimer() > 0.0f) {
        font.draw("SAVE", rightCx, 86.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%.1fS", world.ballSaveTimer());
    } else {
        font.draw("STATE", rightCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw("LIVE", rightCx, 102.0f, 1, pal::kCyanBright, TextAlign::Center, 0.95f);
    }

    font.draw("CAM", rightCx, 152.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.draw((mode == CameraMode::Follow) ? "FLLW" : "LOCK", rightCx, 164.0f, 1,
              (mode == CameraMode::Follow) ? pal::kCyanHi : pal::kAmber, TextAlign::Center, 0.95f);

    const bool sfxOn = hud.sfxReady && tuning.sfxEnabled;
    font.draw("SFX", rightCx, 186.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.draw(sfxOn ? "ON" : "OFF", rightCx, 198.0f, 1,
              sfxOn ? pal::kCyanHi : pal::kAmber, TextAlign::Center, 0.95f);
}

} // namespace

void GameRenderer::reset() {
    cameraY_ = static_cast<float>(cfg::kCameraMaxYPx);
    animTimeSec_ = 0.0f;
    mode_ = CameraMode::Follow;
}

void GameRenderer::toggleCameraMode() {
    mode_ = (mode_ == CameraMode::Follow) ? CameraMode::LowerLock : CameraMode::Follow;
}

void GameRenderer::updateCamera(const core::PinballWorld& world, const cfg::TuningConfig& tuning, float dtSec) {
    animTimeSec_ += dtSec;
    const float maxCamY = static_cast<float>(cfg::kCameraMaxYPx);
    float targetY = maxCamY;

    if (mode_ == CameraMode::Follow) {
        const core::BallSnapshot* lowest = nullptr;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const core::BallSnapshot& b = world.ball(i);
            if (b.active && (!lowest || b.yPx > lowest->yPx)) lowest = &b;
        }
        if (lowest) {
            const float lookAhead = (lowest->vyPx > 0.0f)
                ? std::min(30.0f, lowest->vyPx * 0.14f)
                : std::max(-10.0f, lowest->vyPx * 0.06f);
            targetY = std::max(0.0f, std::min(maxCamY,
                lowest->yPx + lookAhead - static_cast<float>(cfg::kViewportHeightPx) * 0.52f));
        }
    }

    cameraY_ += (targetY - cameraY_) * core::clamp01(tuning.cameraLerpPerSec * dtSec);
    cameraY_ = std::max(0.0f, std::min(maxCamY, cameraY_));
}

void GameRenderer::renderTop(const GfxEngine& gfx, const PixelFont& font, const VfxEngine& vfx,
                             const core::PinballWorld& world, const core::LightShow& lightShow,
                             const cfg::TuningConfig& tuning, const TopHudInfo& hud, float fadeAlpha) const {
    float shakeX = 0.0f, shakeY = 0.0f;
    vfx.getShakeOffset(shakeX, shakeY);
    const float boardX = static_cast<float>(cfg::kViewportXStartPx + cfg::kBoardOffsetInViewportPx) + shakeX;
    const float boardY = -cameraY_ + shakeY;

    gfx.drawSprite(sprites_bg_crypt_idx, boardX, boardY, 0.10f);
    drawTableInserts(gfx, world, lightShow, hud, animTimeSec_, boardX, boardY);
    drawShadows(gfx, world, boardX, boardY);
    drawEntities(gfx, world, boardX, boardY);
    drawTrailsAndWireframes(gfx, world, tuning.showWireframes, boardX, boardY);
    vfx.drawWorld(gfx, font, boardX, boardY);
    drawBezelsAndHud(gfx, font, world, tuning, hud, mode_);
    drawFadeCurtain(gfx, fadeAlpha,
                    static_cast<float>(cfg::kTopScreenWidthPx),
                    static_cast<float>(cfg::kTopScreenHeightPx));
}

} // namespace plat
