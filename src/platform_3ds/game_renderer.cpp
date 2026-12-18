#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/boss_system.h"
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
    static constexpr u32 kTable[4] = { pal::kCyanHi, pal::kCyanBright, pal::kAmber, pal::kVioletBright };
    const int idx = static_cast<int>(t);
    return (idx >= 0 && idx < 4) ? kTable[idx] : pal::kCyanHi;
}

u32 withAlpha(u32 rgb, float a01) {
    const u8 a = static_cast<u8>(std::lround(core::clamp01(a01) * 255.0f));
    return (rgb & 0x00FFFFFFu) | (static_cast<u32>(a) << 24);
}

void drawMetallicRail(const GfxEngine& gfx, float x0, float y0, float x1, float y1, float depth, u32 hiCol) {
    gfx.drawLine(x0, y0, x1, y1, 5.0f, depth, pal::kOutline);
    gfx.drawLine(x0, y0, x1, y1, 3.0f, depth + 0.01f, pal::kSteelMid);
    gfx.drawLine(x0 - 0.6f, y0 - 0.6f, x1 - 0.6f, y1 - 0.6f, 1.0f, depth + 0.02f, hiCol);
}

void drawPost(float cx, float cy, float r, float depth, bool isBrass) {
    C2D_DrawCircleSolid(cx, cy, depth, r + 1.5f, pal::kOutline);
    C2D_DrawCircleSolid(cx, cy, depth + 0.01f, r, isBrass ? pal::kBrassMid : pal::kSteelMid);
    C2D_DrawCircleSolid(cx - r * 0.25f, cy - r * 0.25f, depth + 0.02f,
                        std::max(1.0f, r * 0.45f), isBrass ? pal::kGoldHi : pal::kSteelLight);
}

core::LedState evalPurposefulLed(const core::PinballWorld& world, const core::LightShow& lightShow,
                                 int idx, float animTimeSec) {
    if (world.isTilted()) {
        const bool blink = (static_cast<int>(animTimeSec * 10.0f) & 1) == 0;
        return blink ? core::LedState{core::LedColor::Crimson, 1.0f} : core::LedState{core::LedColor::Off, 0.0f};
    }
    if (lightShow.isFlashing()) {
        return {lightShow.flashColor(), 1.0f};
    }
    const data::TableDef& t = world.table();
    const float slowPulse = 0.5f + 0.5f * std::sin(animTimeSec * 5.0f);
    switch (t.ledRoles[idx]) {
        case data::LedRole::ComboLadder:
            if (world.comboCount() >= static_cast<int>(t.ledArgs[idx])) {
                return {(t.ledArgs[idx] >= 6) ? core::LedColor::Amber : core::LedColor::Cyan, 0.85f};
            }
            return {core::LedColor::Off, 0.0f};
        case data::LedRole::ShopAlcove:
            if (world.alcoveUnlocked(0)) return {core::LedColor::Amber, 0.6f + 0.4f * slowPulse};
            if (world.dropTargetsDownCount() > 0) return {core::LedColor::Amber, 0.35f};
            return {core::LedColor::Off, 0.0f};
        case data::LedRole::MultiballAlcove:
            if (world.alcoveUnlocked(1)) return {core::LedColor::Violet, 0.6f + 0.4f * slowPulse};
            return {core::LedColor::Off, 0.0f};
        case data::LedRole::RampEntry:
            return {core::LedColor::Cyan, 0.5f + 0.5f * slowPulse};
        case data::LedRole::SpinnerLane:
            return {core::LedColor::Cyan, 0.35f};
        case data::LedRole::BallSaveShield: {
            const float bs = world.ballSaveTimer();
            if (bs <= 0.0f) return {core::LedColor::Off, 0.0f};
            const float freq = (bs < 2.0f) ? 16.0f : 6.0f;
            return (std::sin(animTimeSec * freq) > -0.2f)
                ? core::LedState{core::LedColor::Cyan, 1.0f} : core::LedState{core::LedColor::Off, 0.0f};
        }
        case data::LedRole::DropProgress:
            return world.dropTargetDown(t.ledArgs[idx])
                ? core::LedState{core::LedColor::Amber, 0.9f} : core::LedState{core::LedColor::Off, 0.0f};
    }
    return {core::LedColor::Off, 0.0f};
}

void drawModSocketBay(const GfxEngine& gfx, float cx, float cy, float pulse01, bool buildPhaseActive) {
    C2D_DrawCircleSolid(cx, cy, 0.20f, 11.2f, pal::kOutline);
    C2D_DrawCircleSolid(cx, cy, 0.205f, 10.0f, pal::kBgDeep);
    gfx.drawCircleOutline(cx, cy, 9.2f, 1.0f, 0.21f, pal::kSteelDark, 16);
    gfx.drawSpriteCentered(sprites_socket_empty_idx, cx, cy, 0.215f);
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sy = -1; sy <= 1; sy += 2) {
            C2D_DrawCircleSolid(cx + sx * 6.5f, cy + sy * 6.5f, 0.22f, 1.0f, pal::kSteelMid);
        }
    }
    if (buildPhaseActive) {
        gfx.drawCircleOutline(cx, cy, 12.8f + 1.4f * pulse01, 1.4f, 0.225f,
                              withAlpha(pal::kCyanBright, 0.55f + 0.35f * pulse01), 20);
        gfx.drawCircleOutline(cx, cy, 10.8f, 1.2f, 0.23f,
                              withAlpha(pal::kGoldHi, 0.65f + 0.35f * pulse01), 20);
    }
}

void drawTableInserts(const GfxEngine& gfx, const PixelFont& font, const core::PinballWorld& world,
                      const core::LightShow& lightShow, const TopHudInfo& hud,
                      float animTimeSec, float boardX, float boardY) {
    const data::TableDef& table = world.table();
    for (int i = 0; i < table.ledCount; ++i) {
        const core::LedState st = evalPurposefulLed(world, lightShow, i, animTimeSec);
        const float sc = (st.color == core::LedColor::Off) ? 0.90f : (1.0f + 0.14f * st.pulse);
        gfx.drawSpriteCentered(ledSpriteForColor(st.color),
                               boardX + table.leds[i].x, boardY + table.leds[i].y, 0.20f, sc, sc);
    }

    const float sockPulse = 0.5f + 0.5f * std::sin(animTimeSec * 3.2f);
    for (int i = 0; i < table.socketCount; ++i) {
        const float sx = boardX + table.sockets[i].x;
        const float sy = boardY + table.sockets[i].y;
        drawModSocketBay(gfx, sx, sy, sockPulse, hud.buildPhaseActive);
        if (hud.buildPhaseActive) {
            font.drawf(sx, sy - 16.0f, 1, pal::kGoldHi, TextAlign::Center, 0.35f, "%d", i + 1);
        }
    }

    if (table.ramp.enabled) {
        const float wave = 0.5f + 0.5f * std::sin(animTimeSec * 5.0f);
        gfx.drawSpriteCentered(sprites_ramp_arrow_idx,
                               boardX + table.ramp.entryCenterPx.x,
                               boardY + table.ramp.entryCenterPx.y + 12.0f,
                               0.22f, 1.0f, 1.0f, 0.0f, withAlpha(pal::kCyanBright, 0.50f + 0.45f * wave), 0.0f);
    }

    const float rollPulse = 0.5f + 0.5f * std::sin(animTimeSec * 8.0f);
    for (int i = 0; i < table.rolloverCount; ++i) {
        const auto& r = table.rollovers[i];
        const bool lit = world.rolloverLit(i);
        const float sc = lit ? (1.05f + 0.12f * rollPulse) : 1.0f;
        gfx.drawSpriteCentered(lit ? sprites_led_cyan_idx : sprites_led_off_idx,
                               boardX + r.ledPosPx.x, boardY + r.ledPosPx.y, 0.23f, sc, sc);
        gfx.drawLine(boardX + r.centerPx.x, boardY + r.centerPx.y - 5.0f,
                     boardX + r.centerPx.x, boardY + r.centerPx.y + 5.0f,
                     3.0f, 0.23f, lit ? pal::kCyanBright : pal::kBgEdge);
    }

    for (int i = 0; i < table.holeCount; ++i) {
        const auto& h = table.holes[i];
        const float hx = boardX + h.posPx.x, hy = boardY + h.posPx.y;
        gfx.drawSpriteCentered(holeSpriteForKind(h.kind), hx, hy, 0.24f);
        if (world.alcoveUnlocked(i)) {
            const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 7.5f + static_cast<float>(i));
            const u32 ringCol = withAlpha((i == 0) ? pal::kGoldHi : pal::kVioletBright, 0.55f + 0.45f * pulse);
            gfx.drawCircleOutline(hx, hy, h.radiusPx + 2.5f + 1.5f * pulse, 1.5f, 0.25f, ringCol, 16);
        }
    }
    // 2-Ball Multiball Lock pips near Right Alcove
    {
        const float pipPulse = 0.5f + 0.5f * std::sin(animTimeSec * 8.0f);
        const bool lockOpen = world.alcoveUnlocked(1);
        const int locked = world.lockedBalls();
        const float pipXs[2] = { boardX + 183.0f, boardX + 205.0f };
        const float pipY = boardY + 110.0f;
        for (int p = 0; p < 2; ++p) {
            const bool lit = (p == 0 && locked >= 1) || (world.activeBallCount() > 1 && pipPulse > 0.4f);
            const bool ready = lockOpen && !lit;
            C2D_DrawCircleSolid(pipXs[p], pipY, 0.24f, 4.0f, pal::kOutline);
            C2D_DrawCircleSolid(pipXs[p], pipY, 0.25f, 2.8f,
                                lit ? pal::kVioletBright : (ready ? pal::kVioletDark : pal::kBgDeep));
            if (lit) {
                C2D_DrawCircleSolid(pipXs[p] - 0.6f, pipY - 0.6f, 0.26f, 1.1f, pal::kWhiteHi);
            } else if (ready) {
                gfx.drawCircleOutline(pipXs[p], pipY, 3.4f, 1.0f, 0.26f,
                                      withAlpha(pal::kVioletHi, 0.45f + 0.55f * pipPulse), 12);
            }
        }
    }

    const float spinScaleY = 0.25f + 0.75f * std::fabs(std::cos(world.spinnerAngleRad()));
    gfx.drawSpriteCentered(sprites_spinner_gate_idx,
                           boardX + table.spinner.centerPx.x, boardY + table.spinner.centerPx.y,
                           0.26f, 1.0f, spinScaleY);

    if (hud.magnetActive) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 10.0f);
        gfx.drawCircleOutline(boardX + table.centerlineX, boardY + 122.0f,
                              18.0f + 4.0f * pulse, 1.5f, 0.26f, withAlpha(pal::kAmber, 0.45f + 0.45f * pulse), 20);
    }
    if (world.isBallSaveRescuing()) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 14.0f);
        gfx.drawCircleOutline(boardX + table.plungerSpawnPx.x, boardY + table.plungerSpawnPx.y,
                              8.0f + 4.0f * pulse, 1.5f, 0.26f, withAlpha(pal::kCyanBright, 0.6f + 0.4f * pulse), 16);
    }
}

void drawTableHardware(const GfxEngine& gfx, const core::PinballWorld& world,
                       float animTimeSec, float boardX, float boardY) {
    const data::TableDef& table = world.table();
    for (const auto& seg : world.wallSegments()) {
        if (seg.kind != static_cast<uint8_t>(core::WireKind::Wall)) continue;
        const bool hiGold = (seg.y1 < 57.0f && seg.y2 < 57.0f) || (seg.y1 > 255.0f && seg.y2 > 255.0f);
        drawMetallicRail(gfx, boardX + seg.x1, boardY + seg.y1,
                         boardX + seg.x2, boardY + seg.y2, 0.36f,
                         hiGold ? pal::kGoldHi : pal::kSteelLight);
    }

    gfx.drawLine(boardX + table.oneWayGate.a.x, boardY + table.oneWayGate.a.y,
                 boardX + table.oneWayGate.b.x, boardY + table.oneWayGate.b.y, 4.0f, 0.37f, pal::kOutline);
    gfx.drawLine(boardX + table.oneWayGate.a.x, boardY + table.oneWayGate.a.y,
                 boardX + table.oneWayGate.b.x, boardY + table.oneWayGate.b.y, 2.0f, 0.38f, pal::kBrassMid);
    drawPost(boardX + table.oneWayGate.b.x, boardY + table.oneWayGate.b.y, 2.5f, 0.40f, true);

    for (int i = 0; i < table.postCount; ++i) {
        drawPost(boardX + table.posts[i].posPx.x, boardY + table.posts[i].posPx.y,
                 table.posts[i].radiusPx, 0.40f, table.posts[i].isBrass);
    }
    for (int w = 0; w < table.wallCount; ++w) {
        for (int p = 0; p < table.walls[w].count; ++p) {
            drawPost(boardX + table.walls[w].pts[p].x, boardY + table.walls[w].pts[p].y, 2.0f, 0.39f, false);
        }
    }
    drawPost(boardX + table.leftWallXPx, boardY + table.funnelTopYPx, 2.5f, 0.40f, true);
    drawPost(boardX + table.rightPlayfieldXPx, boardY + table.funnelTopYPx, 2.5f, 0.40f, true);

    // Pop-up center save post
    {
        const float px = boardX + table.centerPostPosPx.x, py = boardY + table.centerPostPosPx.y;
        const float pr = table.centerPostRadiusPx;
        C2D_DrawCircleSolid(px, py, 0.37f, pr + 2.0f, pal::kOutline);
        C2D_DrawCircleSolid(px, py, 0.38f, pr + 0.6f, pal::kBgDeep);
        if (world.isCenterPostRaised()) {
            const float rem = world.centerPostTimer();
            const bool blinkOn = (rem >= 3.0f) || (std::sin(animTimeSec * 22.0f) > 0.0f);
            drawPost(px, py, pr, 0.41f, true);
            if (blinkOn) {
                const float p = 0.5f + 0.5f * std::sin(animTimeSec * 8.0f);
                gfx.drawCircleOutline(px, py, pr + 2.4f, 1.5f, 0.42f,
                                      withAlpha(pal::kCyanHi, 0.55f + 0.45f * p), 16);
            }
        }
    }

    // Left outlane dynamic energy kickback gate
    {
        const float ky = boardY + table.kickbackCenterPx.y;
        const float lx = boardX + 6.5f, rx = boardX + 28.5f;
        gfx.drawLine(lx, ky, lx + 3.0f, ky, 5.0f, 0.39f, pal::kOutline);
        gfx.drawLine(rx - 3.0f, ky, rx, ky, 5.0f, 0.39f, pal::kOutline);
        gfx.drawLine(lx, ky, lx + 2.5f, ky, 3.0f, 0.40f, pal::kSteelMid);
        gfx.drawLine(rx - 2.5f, ky, rx, ky, 3.0f, 0.40f, pal::kSteelMid);
        if (world.isKickbackArmed()) {
            const float p = 0.5f + 0.5f * std::sin(animTimeSec * 9.0f);
            gfx.drawLine(lx + 2.0f, ky, rx - 2.0f, ky, 4.2f, 0.41f,
                         withAlpha(pal::kCyanBright, 0.35f + 0.30f * p));
            gfx.drawLine(lx + 2.0f, ky, rx - 2.0f, ky, 1.6f, 0.42f, pal::kCyanHi);
        }
        if (world.kickbackFlashTimer() > 0.0f) {
            const float a = core::clamp01(world.kickbackFlashTimer() / 0.35f);
            const float cx = boardX + table.kickbackCenterPx.x;
            gfx.drawLine(cx, ky, cx, boardY + 256.0f, 5.0f * a + 1.0f, 0.43f, withAlpha(pal::kCyanHi, a * 0.85f));
        }
    }

    for (int i = 0; i < table.dropTargetCount; ++i) {
        const auto& dt = table.dropTargets[i];
        const float tx = -std::sin(dt.angleRad) * dt.halfH, ty = std::cos(dt.angleRad) * dt.halfH;
        const float x0 = boardX + dt.centerPx.x - tx, y0 = boardY + dt.centerPx.y - ty;
        const float x1 = boardX + dt.centerPx.x + tx, y1 = boardY + dt.centerPx.y + ty;
        if (!world.dropTargetDown(i)) {
            gfx.drawLine(x0, y0, x1, y1, 7.0f, 0.39f, pal::kOutline);
            gfx.drawLine(x0, y0, x1, y1, 5.0f, 0.40f, pal::kBrassMid);
            gfx.drawLine(x0 + dt.normal.x * 1.2f, y0 + dt.normal.y * 1.2f,
                         x1 + dt.normal.x * 1.2f, y1 + dt.normal.y * 1.2f, 2.0f, 0.41f, pal::kGoldHi);
        } else {
            gfx.drawLine(x0, y0, x1, y1, 5.0f, 0.38f, pal::kOutline);
            gfx.drawLine(x0, y0, x1, y1, 3.0f, 0.39f, pal::kBgDeep);
        }
    }

    const u32 lockHi = (std::sin(animTimeSec * 6.0f) > 0.0f) ? pal::kCrimsonHi : pal::kCrimson;
    for (int i = 0; i < table.holeCount; ++i) {
        if (world.alcoveUnlocked(i)) continue;
        const auto& h = table.holes[i];
        const float ax = boardX + h.gateA.x, ay = boardY + h.gateA.y;
        const float bx = boardX + h.gateB.x, by = boardY + h.gateB.y;
        gfx.drawLine(ax, ay, bx, by, 6.0f, 0.39f, pal::kOutline);
        gfx.drawLine(ax, ay, bx, by, 4.0f, 0.40f, pal::kCrimsonDark);
        gfx.drawLine(ax, ay, bx, by, 2.0f, 0.41f, lockHi);
    }
}

void drawShadowsAndEntities(const GfxEngine& gfx, const core::PinballWorld& world,
                            float animTimeSec, float boardX, float boardY) {
    const data::TableDef& table = world.table();
    for (int i = 0; i < world.bumperCount(); ++i) {
        const core::BumperSnapshot& b = world.bumper(i);
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + b.xPx + 3.0f, boardY + b.yPx + 4.0f, 0.30f, 1.45f, 1.45f);
        const bool lit = b.flashTimer > 0.0f;
        const size_t sprite = b.isAmber
            ? (lit ? sprites_bumper_amber_on_idx : sprites_bumper_amber_off_idx)
            : (lit ? sprites_bumper_cyan_on_idx : sprites_bumper_cyan_off_idx);
        const float sc = 1.0f + 0.24f * core::clamp01(b.recoil01);
        gfx.drawSpriteCentered(sprite, boardX + b.xPx, boardY + b.yPx, 0.48f, sc, sc);
    }

    const float ch = core::clamp01(world.plungerCharge01());
    gfx.drawSprite(sprites_plunger_idx,
                   boardX + table.plungerSpawnPx.x - static_cast<float>(asset_dims::kPlungerW) * 0.5f,
                   boardY + table.shooterFloorYPx - 2.0f + ch * 14.0f,
                   0.42f, 1.0f, core::lerp(0.65f, 0.36f, ch), 0.0f, pal::kGoldHi, ch * 0.35f);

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

    for (int i = 0; i < 2; ++i) {
        const core::FlipperSnapshot& fl = world.flipper(i);
        const float localDx = fl.isRight ? -kFlipperPivotLocalX : kFlipperPivotLocalX;
        const float c = std::cos(fl.angleRad), s = std::sin(fl.angleRad);
        gfx.drawSpriteCentered(fl.isRight ? sprites_flipper_r_idx : sprites_flipper_l_idx,
                               boardX + fl.pivotXPx + localDx * c - kFlipperPivotLocalY * s,
                               boardY + fl.pivotYPx + localDx * s + kFlipperPivotLocalY * c,
                               0.50f, 1.0f, 1.0f, fl.angleRad);
    }

    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured || b.onRail) continue;
        const float sc = (b.type == core::BallType::Mini) ? 0.65f : 0.88f;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + b.xPx + 3.0f, boardY + b.yPx + 4.0f, 0.30f, sc, sc);
        if (b.rescuing) {
            const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 18.0f);
            gfx.drawCircleOutline(boardX + b.xPx, boardY + b.yPx, 10.0f + 3.0f * pulse,
                                  2.0f, 0.66f, pal::kCyanBright, 16);
            gfx.drawSpriteCentered(ballSpriteForType(b.type), boardX + b.xPx, boardY + b.yPx,
                                   0.67f, 1.15f, 1.15f, 0.0f, pal::kCyanBright, 0.45f);
        } else {
            gfx.drawSpriteCentered(ballSpriteForType(b.type), boardX + b.xPx, boardY + b.yPx, 0.54f);
        }
    }
}

void drawOverheadWireformAndBalls(const GfxEngine& gfx, const core::PinballWorld& world,
                                  float animTimeSec, float boardX, float boardY) {
    const auto& ramp = world.table().ramp;
    if (ramp.enabled && ramp.ptCount >= 2) {
        constexpr float kHalfW = 5.4f;
        const float rampLen = data::wireformRampLengthPx(ramp);
        float activeRailU = -1.0f;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const core::BallSnapshot& b = world.ball(i);
            if (b.active && b.onRail) { activeRailU = b.railProgress; break; }
        }

        // Entrance hood/arch framing ramp mouth
        const float ex = boardX + ramp.entryCenterPx.x, ey = boardY + ramp.entryCenterPx.y;
        gfx.drawLine(ex - 9.0f, ey + 6.0f, ex - 8.0f, ey - 5.0f, 4.0f, 0.60f, pal::kOutline);
        gfx.drawLine(ex + 9.0f, ey + 6.0f, ex + 8.0f, ey - 5.0f, 4.0f, 0.60f, pal::kOutline);
        gfx.drawLine(ex - 8.0f, ey - 5.0f, ex + 8.0f, ey - 5.0f, 5.0f, 0.61f, pal::kOutline);
        gfx.drawLine(ex - 8.0f, ey - 5.0f, ex + 8.0f, ey - 5.0f, 3.0f, 0.62f, pal::kSteelMid);
        gfx.drawLine(ex - 7.0f, ey - 6.0f, ex + 7.0f, ey - 6.0f, 1.4f, 0.63f, pal::kGoldHi);

        const u32 shadowCol = withAlpha(pal::kOutline, 0.42f);
        float accumLen = 0.0f;
        for (int i = 0; i + 1 < ramp.ptCount; ++i) {
            const float x0 = boardX + ramp.pts[i].x, y0 = boardY + ramp.pts[i].y;
            const float x1 = boardX + ramp.pts[i + 1].x, y1 = boardY + ramp.pts[i + 1].y;
            const float dx = x1 - x0, dy = y1 - y0;
            const float segLen = std::max(0.001f, std::hypot(dx, dy));
            const float nx = (-dy / segLen) * kHalfW, ny = (dx / segLen) * kHalfW;
            const float u0 = accumLen / rampLen;
            accumLen += segLen;
            const float u1 = accumLen / rampLen;

            // Vertical support stanchions at key bends down to floor anchor rivets
            if (i == 1 || i == 3 || i == 5 || i == 7 || i == 8) {
                const float ax = x0 + 5.5f, ay = y0 + 9.5f;
                C2D_DrawCircleSolid(ax, ay, 0.54f, 2.5f, pal::kOutline);
                C2D_DrawCircleSolid(ax, ay, 0.55f, 1.5f, pal::kBrassDark);
                gfx.drawLine(x0, y0, ax, ay, 2.6f, 0.57f, pal::kOutline);
                gfx.drawLine(x0, y0, ax, ay, 1.4f, 0.58f, pal::kSteelDark);
            }

            gfx.drawLine(x0 + 7.0f, y0 + 10.0f, x1 + 7.0f, y1 + 10.0f, 10.0f, 0.56f, shadowCol);
            gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, 3.4f, 0.61f, pal::kOutline);
            gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, 3.4f, 0.61f, pal::kOutline);
            gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, 2.0f, 0.615f, pal::kSteelDark);
            gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, 2.0f, 0.615f, pal::kSteelDark);
            gfx.drawLine(x0 + nx - 0.7f, y0 + ny - 0.7f, x1 + nx - 0.7f, y1 + ny - 0.7f, 1.3f, 0.625f, pal::kGoldHi);
            gfx.drawLine(x0 - nx - 0.7f, y0 - ny - 0.7f, x1 - nx - 0.7f, y1 - ny - 0.7f, 1.3f, 0.625f, pal::kSteelLight);
            if (i > 0) {
                gfx.drawLine(x0 - nx, y0 - ny, x0 + nx, y0 + ny, 2.2f, 0.605f, pal::kOutline);
                gfx.drawLine(x0 - nx, y0 - ny, x0 + nx, y0 + ny, 1.3f, 0.61f, pal::kBrassMid);
            }
            const float mx = 0.5f * (x0 + x1), my = 0.5f * (y0 + y1);
            gfx.drawLine(mx - nx, my - ny, mx + nx, my + ny, 1.2f, 0.605f, pal::kBrassDark);

            // Animated cyan/gold energy streak behind riding ball
            if (activeRailU >= 0.0f && u1 >= activeRailU - 0.28f && u0 <= activeRailU + 0.06f) {
                const float glow = 0.65f + 0.35f * std::sin(animTimeSec * 24.0f + u0 * 12.0f);
                const u32 streakCol = withAlpha(pal::kCyanBright, glow * 0.90f);
                gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, 2.4f, 0.635f, streakCol);
                gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, 2.4f, 0.635f, streakCol);
            }
        }
    }

    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || !b.onRail) continue;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + b.xPx + 6.0f, boardY + b.yPx + 8.0f, 0.58f, 1.0f, 1.0f);
        gfx.drawSpriteCentered(ballSpriteForType(b.type), boardX + b.xPx, boardY + b.yPx, 0.68f, 1.18f, 1.18f);
    }
}

void drawTrailsAndWireframes(const GfxEngine& gfx, const core::PinballWorld& world,
                             bool showWireframes, float boardX, float boardY) {
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured || b.trailCount < 2) continue;
        const u32 baseCol = b.rescuing ? pal::kCyanBright : trailColorForType(b.type);
        const float z = b.onRail ? 0.65f : 0.52f;
        for (int s = 0; s < b.trailCount - 1; ++s) {
            const data::Vec2 p0 = b.trailPointNewestFirst(s), p1 = b.trailPointNewestFirst(s + 1);
            const float dx = p1.x - p0.x, dy = p1.y - p0.y;
            if (dx * dx + dy * dy > 48.0f * 48.0f) break;
            const float t = 1.0f - static_cast<float>(s) / static_cast<float>(b.trailCount);
            gfx.drawLine(boardX + p0.x, boardY + p0.y, boardX + p1.x, boardY + p1.y,
                         std::max(1.0f, b.radiusPx * 0.95f * t), z, withAlpha(baseCol, t * t * 0.72f));
        }
    }
    if (!showWireframes) return;

    int alcoveIdx = 0;
    for (const auto& seg : world.wallSegments()) {
        const auto k = static_cast<core::WireKind>(seg.kind);
        if (k == core::WireKind::AlcoveGate) {
            if (!world.alcoveUnlocked(alcoveIdx++)) {
                gfx.drawLine(boardX + seg.x1, boardY + seg.y1, boardX + seg.x2, boardY + seg.y2, 2.0f, 0.83f, pal::kCrimsonHi);
            }
            continue;
        }
        const bool isGate = (k == core::WireKind::OneWayGate);
        gfx.drawLine(boardX + seg.x1, boardY + seg.y1, boardX + seg.x2, boardY + seg.y2,
                     isGate ? 1.5f : 1.0f, 0.82f, isGate ? pal::kAmber : pal::kCyanHi);
    }
    for (const auto& c : world.circleFixtures()) {
        const auto k = static_cast<core::WireKind>(c.kind);
        const u32 col = (k == core::WireKind::Bumper) ? pal::kGoldHi
                      : ((k == core::WireKind::Ball) ? pal::kWhiteHi
                      : ((k == core::WireKind::Hole) ? pal::kVioletHi : pal::kAmber));
        gfx.drawCircleOutline(boardX + c.x, boardY + c.y, c.radius, 1.0f, 0.82f, col, 16);
    }
    int dropIdx = 0;
    for (const auto& poly : world.polygonFixtures()) {
        if (poly.count < 2) continue;
        const auto k = static_cast<core::WireKind>(poly.kind);
        if (k == core::WireKind::DropTarget && world.dropTargetDown(dropIdx++)) continue;
        const u32 col = (k == core::WireKind::Flipper) ? pal::kCrimsonHi
                      : ((k == core::WireKind::Spinner) ? pal::kVioletBright
                      : ((k == core::WireKind::RampEntry) ? pal::kCyanBright
                      : ((k == core::WireKind::Rollover) ? pal::kCyanHi : pal::kGoldHi)));
        for (int v = 0; v < poly.count; ++v) {
            const data::Vec2& a = poly.verts[v], &b = poly.verts[(v + 1) % poly.count];
            gfx.drawLine(boardX + a.x, boardY + a.y, boardX + b.x, boardY + b.y, 1.2f, 0.83f, col);
        }
    }
    const data::TableDef& tbl = world.table();
    if (world.isCenterPostRaised()) {
        gfx.drawCircleOutline(boardX + tbl.centerPostPosPx.x, boardY + tbl.centerPostPosPx.y,
                              tbl.centerPostRadiusPx, 1.2f, 0.83f, pal::kGoldHi, 16);
    }
    if (world.isKickbackArmed()) {
        const float x0 = boardX + tbl.kickbackCenterPx.x - tbl.kickbackHalfW;
        const float x1 = boardX + tbl.kickbackCenterPx.x + tbl.kickbackHalfW;
        const float y0 = boardY + tbl.kickbackCenterPx.y - tbl.kickbackHalfH;
        const float y1 = boardY + tbl.kickbackCenterPx.y + tbl.kickbackHalfH;
        gfx.drawLine(x0, y0, x1, y0, 1.2f, 0.83f, pal::kCyanBright);
        gfx.drawLine(x1, y0, x1, y1, 1.2f, 0.83f, pal::kCyanBright);
        gfx.drawLine(x1, y1, x0, y1, 1.2f, 0.83f, pal::kCyanBright);
        gfx.drawLine(x0, y1, x0, y0, 1.2f, 0.83f, pal::kCyanBright);
    }
}

void drawBezelsAndHud(const GfxEngine& gfx, const PixelFont& font,
                      const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                      const TopHudInfo& hud, CameraMode mode, float animTimeSec,
                      const core::BossSystem* boss) {
    const float rightBezelX = static_cast<float>(cfg::kTopScreenWidthPx - cfg::kBezelWidthPx);
    gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f);
    gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f);

    const float leftCx = 29.0f, rightCx = rightBezelX + 31.0f;
    font.draw("FLR", leftCx, 20.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 36.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f, "%02d", hud.floorNum);
    font.draw("XP", leftCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.displayedXp));
    font.draw("CMBO", leftCx, 164.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 180.0f, 1, pal::kAmber, TextAlign::Center, 0.95f, "%dX", std::max(1, world.comboCount()));

    if (hud.inBossBattle || hud.isRunSummary) {
        font.draw("HULL", rightCx, 18.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        for (int h = 0; h < 3; ++h) {
            const bool full = (h < hud.bossHullHearts);
            gfx.drawSpriteCentered(full ? sprites_heart_full_idx : sprites_heart_empty_idx,
                                   rightCx + static_cast<float>(h - 1) * 12.0f, 38.0f, 0.95f, 0.78f, 0.78f);
        }
    } else if (hud.prepBallsLeft <= 0) {
        font.draw("FLOOR", rightCx, 20.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw("CLR", rightCx, 36.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f);
    } else {
        font.draw("BALLS", rightCx, 20.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 36.0f, 1, pal::kCyanBright,
                   TextAlign::Center, 0.95f, "%d", hud.prepBallsLeft);
    }

    if (world.isTilted()) {
        font.draw("STATE", rightCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw("TILT", rightCx, 102.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.95f);
    } else if (tuning.godModeNoDrain) {
        font.draw("STATE", rightCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw("GOD", rightCx, 102.0f, 1, pal::kVioletHi, TextAlign::Center, 0.95f);
    } else if (world.ballSaveTimer() > 0.0f) {
        font.draw("SAVE", rightCx, 86.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%.1fS", world.ballSaveTimer());
    } else if (hud.inBossBattle) {
        const bool jammed = (boss && boss->isFlipperJammed());
        font.draw("BOSS", rightCx, 86.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
        font.draw(jammed ? "JAM!" : "LIVE", rightCx, 102.0f, 1,
                  jammed ? pal::kCrimsonHi : pal::kCyanBright, TextAlign::Center, 0.95f);
    } else {
        const float d01 = core::clamp01(hud.dread01);
        const bool warn = (d01 >= 0.50f);
        const bool blink = warn && (std::sin(animTimeSec * 12.0f) > 0.0f);
        const u32 dreadCol = warn ? (blink ? pal::kCrimsonHi : pal::kCrimson) : pal::kAmber;
        font.draw("DREAD", rightCx, 83.0f, 1, warn ? dreadCol : pal::kSteelLight, TextAlign::Center, 0.95f);
        drawChargeBar(gfx, rightBezelX + 12.0f, 94.0f, 38.0f, 6.0f, d01, dreadCol, pal::kBgDeep, 0.95f);
        font.drawf(rightCx, 104.0f, 1, dreadCol, TextAlign::Center, 0.95f, "%d%%",
                   static_cast<int>(std::lround(d01 * 100.0f)));
    }

    font.draw("COINS", rightCx, 150.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.drawf(rightCx, 162.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.coins));
    font.draw("CAM", rightCx, 184.0f, 1, pal::kSteelLight, TextAlign::Center, 0.95f);
    font.draw((mode == CameraMode::Follow) ? "FLLW" : "LOCK", rightCx, 196.0f, 1,
              (mode == CameraMode::Follow) ? pal::kCyanHi : pal::kAmber, TextAlign::Center, 0.95f);

    if (hud.diveHold01 > 0.01f) {
        drawNineSlice(gfx, sprites_panel_9slice_idx, 84.0f, 202.0f, 232.0f, 32.0f, 8, 0.94f);
        auto drawSkull = [&](float sx, float sy) {
            gfx.drawRectSolid(sx + 1.0f, sy,        7.0f, 5.0f, 0.95f, pal::kWhiteHi);
            gfx.drawRectSolid(sx,        sy + 1.0f, 9.0f, 4.0f, 0.95f, pal::kWhiteHi);
            gfx.drawRectSolid(sx + 2.0f, sy + 5.0f, 5.0f, 3.0f, 0.95f, pal::kSteelLight);
            gfx.drawRectSolid(sx + 2.0f, sy + 2.0f, 2.0f, 2.0f, 0.96f, pal::kOutline);
            gfx.drawRectSolid(sx + 5.0f, sy + 2.0f, 2.0f, 2.0f, 0.96f, pal::kOutline);
            gfx.drawRectSolid(sx + 3.0f, sy + 6.0f, 1.0f, 2.0f, 0.96f, pal::kOutline);
            gfx.drawRectSolid(sx + 5.0f, sy + 6.0f, 1.0f, 2.0f, 0.96f, pal::kOutline);
        };
        drawSkull(95.0f, 207.0f);
        drawSkull(296.0f, 207.0f);
        font.draw("SACRIFICE", 200.0f, 208.0f, 1,
                  (hud.diveHold01 > 0.80f) ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.95f);
        drawChargeBar(gfx, 94.0f, 221.0f, 212.0f, 8.0f, hud.diveHold01,
                      (hud.diveHold01 > 0.80f) ? pal::kGoldHi : pal::kCrimsonHi, pal::kBgDeep, 0.95f);
    }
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

void GameRenderer::updateCamera(const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                                float dtSec, bool focusSockets) {
    animTimeSec_ += dtSec;
    const float maxCamY = static_cast<float>(cfg::kCameraMaxYPx);
    float targetY = maxCamY;

    if (focusSockets) {
        targetY = 92.0f;
    } else if (mode_ == CameraMode::Follow) {
        const core::BallSnapshot* lowestPlayfield = nullptr;
        const core::BallSnapshot* lowestShooter = nullptr;
        bool anyCaptured = false;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const core::BallSnapshot& b = world.ball(i);
            if (!b.active) continue;
            if (b.captured) { anyCaptured = true; continue; }
            if (b.inPlayfield) { if (!lowestPlayfield || b.yPx > lowestPlayfield->yPx) lowestPlayfield = &b; }
            else { if (!lowestShooter || b.yPx > lowestShooter->yPx) lowestShooter = &b; }
        }
        if (lowestPlayfield) {
            const float lookAhead = (lowestPlayfield->vyPx > 0.0f)
                ? std::min(44.0f, lowestPlayfield->vyPx * 0.16f)
                : std::max(-10.0f, lowestPlayfield->vyPx * 0.06f);
            targetY = std::max(0.0f, std::min(maxCamY,
                lowestPlayfield->yPx + lookAhead - static_cast<float>(cfg::kViewportHeightPx) * 0.50f));
        } else if (lowestShooter) {
            targetY = (!lowestShooter->rescuing && lowestShooter->yPx < 260.0f)
                ? std::max(0.0f, std::min(maxCamY, lowestShooter->yPx - static_cast<float>(cfg::kViewportHeightPx) * 0.50f))
                : maxCamY;
        } else if (anyCaptured) {
            targetY = cameraY_;
        }
    }

    cameraY_ += (targetY - cameraY_) * core::clamp01(tuning.cameraLerpPerSec * dtSec);
    cameraY_ = std::max(0.0f, std::min(maxCamY, cameraY_));
}

void GameRenderer::renderTop(const GfxEngine& gfx, const PixelFont& font, const VfxEngine& vfx,
                             const core::PinballWorld& world, const core::LightShow& lightShow,
                             const cfg::TuningConfig& tuning, const TopHudInfo& hud, float fadeAlpha,
                             const core::BossSystem* boss, const core::GameState* state) const {
    float shakeX = 0.0f, shakeY = 0.0f;
    vfx.getShakeOffset(shakeX, shakeY);
    const float boardX = static_cast<float>(cfg::kViewportXStartPx + cfg::kBoardOffsetInViewportPx) + shakeX;
    const float boardY = -cameraY_ + shakeY;

    gfx.drawSprite(sprites_bg_crypt_idx, boardX, boardY, 0.10f);
    drawTableInserts(gfx, font, world, lightShow, hud, animTimeSec_, boardX, boardY);
    drawMountedPieces(gfx, world, state, boardX, boardY);
    drawTableHardware(gfx, world, animTimeSec_, boardX, boardY);
    drawShadowsAndEntities(gfx, world, animTimeSec_, boardX, boardY);
    drawBossLayer(gfx, font, boss, boardX, boardY);
    drawTrailsAndWireframes(gfx, world, tuning.showWireframes, boardX, boardY);
    drawOverheadWireformAndBalls(gfx, world, animTimeSec_, boardX, boardY);
    vfx.drawWorld(gfx, font, boardX, boardY);
    drawBezelsAndHud(gfx, font, world, tuning, hud, mode_, animTimeSec_, boss);
    drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kTopScreenWidthPx),
                    static_cast<float>(cfg::kTopScreenHeightPx));
}

} // namespace plat

