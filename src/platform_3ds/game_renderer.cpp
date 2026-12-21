#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/game_state.h"
#include "core/tween.h"
#include "data/assets_dims.h"
#include "data/balls_data.h"
#include "data/constants.h"
#include "platform_3ds/ui_kit.h"
#include "sprites.h"

namespace plat {

void drawBonusRoomHudBanner(const GfxEngine& gfx, const PixelFont& font,
                            const core::GameState* state, const TopHudInfo& hud);

namespace {

constexpr float kFlipperPivotLocalX = static_cast<float>(asset_dims::kFlipperLW) * 0.5f - 7.5f;
constexpr float kFlipperPivotLocalY = static_cast<float>(asset_dims::kFlipperLH) * 0.5f - 7.5f;

size_t ledSpriteForColor(core::LedColor c, core::ColorblindMode cb) {
    if (cb == core::ColorblindMode::Deuteranopia && c == core::LedColor::Crimson) return sprites_led_amber_idx;
    static constexpr size_t kTable[5] = { sprites_led_off_idx, sprites_led_cyan_idx, sprites_led_amber_idx,
                                          sprites_led_violet_idx, sprites_led_crimson_idx };
    const int idx = static_cast<int>(c); return (idx >= 0 && idx < 5) ? kTable[idx] : sprites_led_off_idx;
}

size_t holeSpriteForKind(data::HoleKind k) {
    static constexpr size_t kTable[5] = { sprites_hole_shop_idx, sprites_hole_battle_idx, sprites_hole_multiball_idx,
                                          sprites_hole_secret_idx, sprites_hole_dive_idx };
    const int idx = static_cast<int>(k); return (idx >= 0 && idx < 5) ? kTable[idx] : sprites_hole_dive_idx;
}

size_t ballSpriteForType(core::BallType t) {
    static constexpr size_t kTable[4] = { sprites_ball_silver_idx, sprites_ball_volt_idx, sprites_ball_iron_idx, sprites_ball_mini_idx };
    const int idx = static_cast<int>(t); return (idx >= 0 && idx < 4) ? kTable[idx] : sprites_ball_silver_idx;
}

u32 withAlpha(u32 rgb, float a01) { return (rgb & 0x00FFFFFFu) | (static_cast<u32>(std::lround(core::clamp01(a01) * 255.0f)) << 24); }

core::LedState evalPurposefulLed(const core::PinballWorld& world, const core::LightShow& lightShow,
                                 int idx, float animTimeSec, bool attractMode, bool inFreePlay) {
    if (attractMode) return lightShow.sample(idx, world.table().ledCount);
    if (world.isTilted()) {
        return ((static_cast<int>(animTimeSec * 10.0f) & 1) == 0)
            ? core::LedState{core::LedColor::Crimson, 1.0f} : core::LedState{core::LedColor::Off, 0.0f};
    }
    if (inFreePlay && world.ballSaveTimer() > 0.0f) {
        const float bs = world.ballSaveTimer();
        if (bs >= 2.0f || std::sin(animTimeSec * 16.0f) > -0.2f) {
            return {core::LedColor::Cyan, 1.0f};
        }
        return {core::LedColor::Off, 0.0f};
    }
    if (lightShow.isFlashing()) return {lightShow.flashColor(), 1.0f};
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
            return world.dropTargetsDownCount() > 0 ? core::LedState{core::LedColor::Amber, 0.35f} : core::LedState{core::LedColor::Off, 0.0f};
        case data::LedRole::MultiballAlcove:
            return world.alcoveUnlocked(1) ? core::LedState{core::LedColor::Violet, 0.6f + 0.4f * slowPulse} : core::LedState{core::LedColor::Off, 0.0f};
        case data::LedRole::RampEntry:   return {core::LedColor::Cyan, 0.5f + 0.5f * slowPulse};
        case data::LedRole::SpinnerLane: return {core::LedColor::Cyan, 0.35f};
        case data::LedRole::BallSaveShield: {
            const float bs = world.ballSaveTimer();
            if (bs <= 0.0f) return {core::LedColor::Off, 0.0f};
            return (std::sin(animTimeSec * ((bs < 2.0f) ? 16.0f : 6.0f)) > -0.2f)
                ? core::LedState{core::LedColor::Cyan, 1.0f} : core::LedState{core::LedColor::Off, 0.0f};
        }
        case data::LedRole::DropProgress:
            return world.dropTargetDown(t.ledArgs[idx]) ? core::LedState{core::LedColor::Amber, 0.9f} : core::LedState{core::LedColor::Off, 0.0f};
    }
    return {core::LedColor::Off, 0.0f};
}

void drawModSocketBayGeom(const GfxEngine& gfx, float cx, float cy, float pulse01, bool buildPhaseActive, float s) {
    C2D_DrawCircleSolid(cx, cy, 0.20f, 11.2f * s, pal::kOutline);
    C2D_DrawCircleSolid(cx, cy, 0.205f, 10.0f * s, pal::kBgDeep);
    gfx.drawCircleOutline(cx, cy, 9.2f * s, std::max(1.0f, s), 0.21f, pal::kSteelDark, 12);
    const float rv = std::max(1.4f, 1.8f * s);
    const float rh = rv * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sy = -1; sy <= 1; sy += 2) {
            gfx.drawRectSolid(cx + sx * 6.5f * s - rh, cy + sy * 6.5f * s - rh, rv, rv, 0.22f, pal::kSteelMid);
        }
    }
    if (!buildPhaseActive) return;
    gfx.drawCircleOutline(cx, cy, (12.8f + 1.4f * pulse01) * s, std::max(1.0f, 1.4f * s), 0.225f,
                          withAlpha(pal::kCyanBright, 0.55f + 0.35f * pulse01), 16);
    gfx.drawCircleOutline(cx, cy, 10.8f * s, std::max(1.0f, 1.2f * s), 0.23f,
                          withAlpha(pal::kGoldHi, 0.65f + 0.35f * pulse01), 14);
}

void drawRetractHatch(const GfxEngine& gfx, float cx, float cy, float radiusPx, float r, float s) {
    const float rs = (radiusPx + 1.5f) * s;
    const float a = core::clamp01(0.25f + 0.75f * r);
    C2D_DrawCircleSolid(cx, cy, 0.20f, rs + 1.0f * s, withAlpha(pal::kOutline, a));
    C2D_DrawCircleSolid(cx, cy, 0.202f, rs, withAlpha(pal::kBgDeep, a));
    gfx.drawCircleOutline(cx, cy, rs - 0.6f * s, std::max(1.0f, s), 0.204f, withAlpha(pal::kSteelDark, a), 16);
    const u32 seamCol = withAlpha(pal::kSteelMid, core::clamp01(r * 0.75f));
    const float inner = rs * 0.70f;
    gfx.drawLine(cx - inner, cy, cx + inner, cy, std::max(1.0f, s), 0.206f, seamCol);
    gfx.drawLine(cx, cy - inner, cx, cy + inner, std::max(1.0f, s), 0.206f, seamCol);
}

void drawChevronArrow(const GfxEngine& gfx, float cx, float cy, float dirX, float dirY,
                      float sz, float thick, float depth, u32 col) {
    const float px = -dirY, py = dirX;
    const float tipX = cx + dirX * sz * 0.55f, tipY = cy + dirY * sz * 0.55f;
    const float backX = cx - dirX * sz * 0.45f, backY = cy - dirY * sz * 0.45f;
    gfx.drawLine(backX + px * sz * 0.70f, backY + py * sz * 0.70f, tipX, tipY, thick, depth, col);
    gfx.drawLine(backX - px * sz * 0.70f, backY - py * sz * 0.70f, tipX, tipY, thick, depth, col);
}

void drawTableInserts(const GfxEngine& gfx, const PixelFont& font, const core::PinballWorld& world,
                      const core::LightShow& lightShow, const TopHudInfo& hud,
                      float animTimeSec, float boardX, float boardY, float s) {
    const data::TableDef& table = world.table();
    const float arenaR = world.arenaRetract01();
    const float sockPulse = 0.5f + 0.5f * std::sin(animTimeSec * 3.2f);
    const float warpPulse = 0.5f + 0.5f * std::sin(animTimeSec * 6.0f);

    if (arenaR > 0.05f) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 3.8f);
        const float ax = boardX + 119.0f * s;
        const float ay = boardY + 148.0f * s;
        const float baseRad = (62.0f + 16.0f * arenaR) * s;
        const u32 outerCol = cbColor(pal::kCrimson, hud.colorblind);
        const u32 innerCol = cbColor(pal::kVioletBright, hud.colorblind);
        gfx.drawCircleOutline(ax, ay, baseRad + 2.5f * pulse * s, std::max(1.0f, 1.8f * s), 0.19f,
                              withAlpha(outerCol, arenaR * (0.28f + 0.20f * pulse)), 8);
        gfx.drawCircleOutline(ax, ay, baseRad - 7.0f * s, std::max(1.0f, 1.2f * s), 0.192f,
                              withAlpha(innerCol, arenaR * (0.22f + 0.18f * pulse)), 8);
    }
    for (int i = 0; i < table.socketCount; ++i) {
        drawModSocketBayGeom(gfx, boardX + table.sockets[i].x * s, boardY + table.sockets[i].y * s,
                             sockPulse, hud.buildPhaseActive, s);
    }
    if (table.hasWarpPair) {
        const data::Vec2 warps[2] = { table.warpA, table.warpB };
        for (int w = 0; w < 2; ++w) {
            const float wx = boardX + warps[w].x * s, wy = boardY + warps[w].y * s;
            const u32 ringCol = cbColor((w == 0) ? pal::kCyanBright : pal::kVioletBright, hud.colorblind);
            gfx.drawCircleOutline(wx, wy, (table.warpRadiusPx + 2.0f + 2.0f * warpPulse) * s,
                                  std::max(1.0f, 1.5f * s), 0.22f, withAlpha(ringCol, 0.45f + 0.45f * warpPulse), 14);
        }
    }
    for (int i = 0; i < table.rolloverCount; ++i) {
        const auto& r = table.rollovers[i];
        const bool lit = world.rolloverLit(i);
        gfx.drawLine(boardX + r.centerPx.x * s, boardY + (r.centerPx.y - 5.0f) * s,
                     boardX + r.centerPx.x * s, boardY + (r.centerPx.y + 5.0f) * s,
                     std::max(1.0f, 3.0f * s), 0.23f, lit ? pal::kCyanBright : pal::kBgEdge);
    }
    for (int i = 0; i < table.holeCount; ++i) {
        if (!world.alcoveUnlocked(i)) continue;
        const auto& h = table.holes[i];
        const float hx = boardX + h.posPx.x * s, hy = boardY + h.posPx.y * s;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 7.5f + static_cast<float>(i));
        const u32 baseCol = cbColor((i == 0) ? pal::kGoldHi : pal::kVioletBright, hud.colorblind);
        const u32 ringCol = withAlpha(baseCol, 0.55f + 0.45f * pulse);
        gfx.drawCircleOutline(hx, hy, (h.radiusPx + 2.5f + 1.5f * pulse) * s, std::max(1.0f, 1.5f * s), 0.25f, ringCol, 12);

        if (!hud.attractMode && !(h.kind == data::HoleKind::Multiball && world.activeBallCount() > 1)) {
            const float gx = 0.5f * (h.gateA.x + h.gateB.x);
            const float gy = 0.5f * (h.gateA.y + h.gateB.y);
            float dx = h.posPx.x - gx, dy = h.posPx.y - gy;
            const float len = std::hypot(dx, dy);
            if (len > 1.0f) {
                dx /= len; dy /= len;
                const float phase = std::fmod(animTimeSec * 2.6f, 1.0f);
                for (int c = 0; c < 2; ++c) {
                    const float u = std::fmod(phase + static_cast<float>(c) * 0.5f, 1.0f);
                    const float dist = (15.0f - 10.0f * u);
                    const float ax = boardX + (gx - dx * dist) * s;
                    const float ay = boardY + (gy - dy * dist) * s;
                    const float ca = std::sin(u * 3.14159f) * 0.85f;
                    drawChevronArrow(gfx, ax, ay, dx, dy, 6.0f * s, std::max(1.2f, 1.8f * s), 0.255f, withAlpha(baseCol, ca));
                }
            }
        }
    }

    if (!hud.attractMode && hud.wantPortalRamp) {
        const float phase = std::fmod(animTimeSec * 2.4f, 1.0f);
        const u32 col = cbColor(pal::kGoldHi, hud.colorblind);
        for (int r = 0; r < table.rampCount && r < data::kMaxRamps; ++r) {
            if (!table.ramps[r].enabled) continue;
            const float rx = table.ramps[r].entryCenterPx.x;
            const float ry = table.ramps[r].entryCenterPx.y;
            for (int c = 0; c < 2; ++c) {
                const float u = std::fmod(phase + static_cast<float>(c) * 0.5f, 1.0f);
                const float ay = boardY + (ry + 28.0f - 14.0f * u) * s;
                const float ca = std::sin(u * 3.14159f) * 0.90f;
                drawChevronArrow(gfx, boardX + rx * s, ay, 0.0f, -1.0f, 6.5f * s, std::max(1.2f, 1.8f * s), 0.255f, withAlpha(col, ca));
            }
        }
    }
    if (!hud.attractMode && hud.wantPortalDrop) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 7.0f);
        const u32 col = withAlpha(cbColor(pal::kGoldHi, hud.colorblind), 0.40f + 0.55f * pulse);
        for (int i = 0; i < table.dropTargetCount; ++i) {
            if (world.dropTargetDown(i)) continue;
            const auto& dt = table.dropTargets[i];
            const float dist = 11.0f + 3.0f * (1.0f - pulse);
            const float ax = boardX + (dt.centerPx.x + dt.normal.x * dist) * s;
            const float ay = boardY + (dt.centerPx.y + dt.normal.y * dist) * s;
            drawChevronArrow(gfx, ax, ay, -dt.normal.x, -dt.normal.y, 5.5f * s, std::max(1.1f, 1.6f * s), 0.255f, col);
        }
    }

    int multiHoleIdx = 1;
    for (int i = 0; i < table.holeCount; ++i) {
        if (table.holes[i].kind == data::HoleKind::Multiball) { multiHoleIdx = i; break; }
    }
    const float pipPulse = 0.5f + 0.5f * std::sin(animTimeSec * 8.0f);
    const bool lockOpen = world.alcoveUnlocked(multiHoleIdx);
    const int locked = world.lockedBalls();
    const data::Vec2 mh = (multiHoleIdx < table.holeCount) ? table.holes[multiHoleIdx].posPx : data::Vec2{194.0f, 77.0f};
    const float pipBaseX = std::max(26.0f, std::min(212.0f, mh.x));
    const float pipY = boardY + std::min(static_cast<float>(table.boardH) - 60.0f, mh.y + 30.0f) * s;
    const float pipXs[2] = { boardX + (pipBaseX - 11.0f) * s, boardX + (pipBaseX + 11.0f) * s };
    for (int p = 0; p < 2; ++p) {
        const bool lit = (p == 0 && locked >= 1) || (world.activeBallCount() > 1 && pipPulse > 0.4f);
        const bool ready = lockOpen && !lit;
        C2D_DrawCircleSolid(pipXs[p], pipY, 0.24f, 4.0f * s, pal::kOutline);
        C2D_DrawCircleSolid(pipXs[p], pipY, 0.25f, 2.8f * s,
                            lit ? cbColor(pal::kVioletBright, hud.colorblind) : (ready ? pal::kVioletDark : pal::kBgDeep));
        if (lit) {
            const float gl = std::max(1.5f, 2.0f * s);
            gfx.drawRectSolid(pipXs[p] - 1.2f * s, pipY - 1.2f * s, gl, gl, 0.26f, pal::kWhiteHi);
        } else if (ready) {
            gfx.drawCircleOutline(pipXs[p], pipY, 3.4f * s, std::max(1.0f, s), 0.26f,
                                  withAlpha(cbColor(pal::kVioletHi, hud.colorblind), 0.45f + 0.55f * pipPulse), 10);
        }
    }

    if (hud.magnetActive) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 10.0f);
        gfx.drawCircleOutline(boardX + table.centerlineX * s, boardY + 122.0f * s,
                              (18.0f + 4.0f * pulse) * s, std::max(1.0f, 1.5f * s), 0.26f,
                              withAlpha(pal::kAmber, 0.45f + 0.45f * pulse), 16);
    }
    if (world.ballSaveTimer() > 0.0f) {
        const float bs = world.ballSaveTimer();
        if (bs >= 2.0f || std::sin(animTimeSec * 16.0f) > -0.2f) {
            const float sy = boardY + (table.drainYPx - 14.0f) * s;
            const float lx = boardX + (table.drainLeftXPx + 2.0f) * s;
            const float rx = boardX + (table.drainRightXPx - 2.0f) * s;
            gfx.drawLine(lx, sy, rx, sy, std::max(2.0f, 5.0f * s), 0.25f, withAlpha(pal::kCyanBright, 0.50f));
            gfx.drawLine(lx, sy, rx, sy, std::max(1.2f, 2.0f * s), 0.26f, pal::kCyanHi);
        }
    }
    if (world.isBallSaveRescuing()) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 14.0f);
        gfx.drawCircleOutline(boardX + table.plungerSpawnPx.x * s, boardY + table.plungerSpawnPx.y * s,
                              (8.0f + 4.0f * pulse) * s, std::max(1.0f, 1.5f * s), 0.26f,
                              withAlpha(pal::kCyanBright, 0.6f + 0.4f * pulse), 12);
    }

    const float hcBoost = (hud.colorblind == core::ColorblindMode::HighContrast) ? 0.12f : 0.0f;
    for (int i = 0; i < table.ledCount; ++i) {
        const core::LedState st = evalPurposefulLed(world, lightShow, i, animTimeSec, hud.attractMode, hud.inFreePlay);
        const float sc = ((st.color == core::LedColor::Off) ? 0.90f : (1.0f + hcBoost + 0.14f * st.pulse)) * s;
        gfx.drawSpriteCentered(ledSpriteForColor(st.color, hud.colorblind),
                               boardX + table.leds[i].x * s, boardY + table.leds[i].y * s, 0.20f, sc, sc);
    }
    for (int i = 0; i < table.socketCount; ++i) {
        gfx.drawSpriteCentered(sprites_socket_empty_idx, boardX + table.sockets[i].x * s,
                               boardY + table.sockets[i].y * s, 0.215f, s, s);
    }
    for (int r = 0; r < table.rampCount && r < data::kMaxRamps; ++r) {
        if (!table.ramps[r].enabled) continue;
        const float wave = 0.5f + 0.5f * std::sin(animTimeSec * (hud.wantPortalRamp ? 8.5f : 5.0f) + static_cast<float>(r));
        const u32 arrowCol = hud.wantPortalRamp ? cbColor(pal::kGoldHi, hud.colorblind) : cbColor(pal::kCyanBright, hud.colorblind);
        gfx.drawSpriteCentered(sprites_ramp_arrow_idx, boardX + table.ramps[r].entryCenterPx.x * s,
                               boardY + (table.ramps[r].entryCenterPx.y + 12.0f) * s, 0.22f, s, s, 0.0f,
                               withAlpha(arrowCol, 0.55f + 0.45f * wave), hud.wantPortalRamp ? 0.45f : 0.0f);
    }
    if (table.hasWarpPair) {
        const data::Vec2 warps[2] = { table.warpA, table.warpB };
        for (int w = 0; w < 2; ++w) {
            const float wx = boardX + warps[w].x * s, wy = boardY + warps[w].y * s;
            const float flash = core::clamp01(world.warpFlashTimer(w) / 0.35f);
            const float wsc = (0.95f + 0.12f * warpPulse + 0.25f * flash) * s;
            gfx.drawSpriteCentered(sprites_hazard_warp_idx, wx, wy, 0.23f, wsc, wsc,
                                   animTimeSec * ((w == 0) ? 2.4f : -2.4f), pal::kWhiteHi, flash * 0.75f);
        }
    }
    const float rollPulse = 0.5f + 0.5f * std::sin(animTimeSec * 8.0f);
    for (int i = 0; i < table.rolloverCount; ++i) {
        const auto& r = table.rollovers[i];
        const bool lit = world.rolloverLit(i);
        const float sc = (lit ? (1.05f + 0.12f * rollPulse) : 1.0f) * s;
        gfx.drawSpriteCentered(lit ? sprites_led_cyan_idx : sprites_led_off_idx,
                               boardX + r.ledPosPx.x * s, boardY + r.ledPosPx.y * s, 0.23f, sc, sc);
    }
    for (int i = 0; i < table.holeCount; ++i) {
        const auto& h = table.holes[i];
        gfx.drawSpriteCentered(holeSpriteForKind(h.kind), boardX + h.posPx.x * s, boardY + h.posPx.y * s, 0.24f, s, s);
    }
    const float spinScaleY = 0.25f + 0.75f * std::fabs(std::cos(world.spinnerAngleRad()));
    gfx.drawSpriteCentered(sprites_spinner_gate_idx, boardX + table.spinner.centerPx.x * s,
                           boardY + table.spinner.centerPx.y * s, 0.26f, s, spinScaleY * s);

    if (hud.buildPhaseActive) {
        for (int i = 0; i < table.socketCount; ++i) {
            font.drawf(boardX + table.sockets[i].x * s, boardY + (table.sockets[i].y - 16.0f) * s,
                       1, pal::kGoldHi, TextAlign::Center, 0.35f, "%d", i + 1);
        }
    }
}

void drawShadowsAndEntities(const GfxEngine& gfx, const core::PinballWorld& world,
                            float animTimeSec, float boardX, float boardY, float scale,
                            int16_t primaryBallContentIdx, bool isGildedBall) {
    const data::TableDef& table = world.table();
    const float arenaR = world.arenaRetract01();

    if (arenaR > 0.01f) {
        for (int i = 0; i < world.bumperCount(); ++i) {
            if (!world.isBumperRetracting(i)) continue;
            const core::BumperSnapshot& b = world.bumper(i);
            drawRetractHatch(gfx, boardX + b.xPx * scale, boardY + b.yPx * scale, b.radiusPx, arenaR, scale);
        }
        for (int i = 0; i < world.gearCount(); ++i) {
            if (!world.isGearRetracting(i)) continue;
            const core::GearSnapshot& g = world.gear(i);
            drawRetractHatch(gfx, boardX + g.xPx * scale, boardY + g.yPx * scale, g.radiusPx, arenaR, scale);
        }
    }
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured || b.onRail || !b.rescuing) continue;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 18.0f);
        gfx.drawCircleOutline(boardX + b.xPx * scale, boardY + b.yPx * scale, (10.0f + 3.0f * pulse) * scale,
                              std::max(1.0f, 2.0f * scale), 0.66f, pal::kCyanBright, 12);
    }

    for (int i = 0; i < world.bumperCount(); ++i) {
        const core::BumperSnapshot& b = world.bumper(i);
        const bool retr = world.isBumperRetracting(i) && arenaR > 0.01f;
        if (retr && arenaR >= 0.95f) continue;
        const float shrink = retr ? (1.0f - 0.85f * arenaR) : 1.0f;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + (b.xPx + 3.0f * shrink) * scale,
                               boardY + (b.yPx + 4.0f * shrink) * scale, 0.30f, 1.45f * shrink * scale, 1.45f * shrink * scale);
        const bool lit = b.flashTimer > 0.0f;
        const size_t sprite = b.isAmber ? (lit ? sprites_bumper_amber_on_idx : sprites_bumper_amber_off_idx)
                                        : (lit ? sprites_bumper_cyan_on_idx : sprites_bumper_cyan_off_idx);
        const float sc = (1.0f + 0.24f * core::clamp01(b.recoil01)) * shrink * scale;
        gfx.drawSpriteCentered(sprite, boardX + b.xPx * scale, boardY + b.yPx * scale, 0.48f, sc, sc);
    }

    const float ch = core::clamp01(world.plungerCharge01());
    gfx.drawSprite(sprites_plunger_idx,
                   boardX + (table.plungerSpawnPx.x - static_cast<float>(asset_dims::kPlungerW) * 0.5f) * scale,
                   boardY + (table.shooterFloorYPx - 2.0f + ch * 14.0f) * scale,
                   0.42f, scale, core::lerp(0.65f, 0.36f, ch) * scale, 0.0f, pal::kGoldHi, ch * 0.35f);

    for (int i = 0; i < world.slingshotCount(); ++i) {
        const core::SlingshotSnapshot& s = world.slingshot(i);
        const float sxScale = std::max(0.75f, std::min(1.45f, std::fabs(s.vertsPx[2].x - s.vertsPx[0].x) / 21.0f));
        const float syScale = std::max(0.70f, std::min(1.35f, std::fabs(s.vertsPx[2].y - s.vertsPx[0].y) / 39.0f));
        const float topLeftX = s.isRight ? (s.vertsPx[0].x - static_cast<float>(asset_dims::kSlingshotRW - 4) * sxScale)
                                         : (s.vertsPx[0].x - 3.0f * sxScale);
        const float flashBlend = (s.flashTimer > 0.0f) ? core::clamp01(s.flashTimer / 0.16f) * 0.85f : 0.0f;
        gfx.drawSprite(s.isRight ? sprites_slingshot_r_idx : sprites_slingshot_l_idx,
                       boardX + topLeftX * scale, boardY + (s.vertsPx[0].y - 3.0f * syScale) * scale,
                       0.45f, sxScale * scale, syScale * scale, 0.0f, s.isRight ? pal::kWhiteHi : pal::kCyanHi, flashBlend);
    }

    for (int i = 0; i < world.gearCount(); ++i) {
        const core::GearSnapshot& g = world.gear(i);
        const bool retr = world.isGearRetracting(i) && arenaR > 0.01f;
        if (retr && arenaR >= 0.95f) continue;
        const float shrink = retr ? (1.0f - 0.85f * arenaR) : 1.0f;
        const float flash = core::clamp01(g.flashTimer / 0.18f);
        const float gsc = (g.radiusPx / 13.0f) * (1.0f + 0.12f * flash) * shrink * scale;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + (g.xPx + 3.0f * shrink) * scale,
                               boardY + (g.yPx + 4.0f * shrink) * scale, 0.30f, 1.45f * shrink * scale, 1.45f * shrink * scale);
        gfx.drawSpriteCentered(sprites_hazard_gear_idx, boardX + g.xPx * scale, boardY + g.yPx * scale,
                               0.47f, gsc, gsc, g.angleRad, pal::kGoldHi, flash * 0.70f);
    }

    for (int i = 0; i < world.flipperCount(); ++i) {
        const core::FlipperSnapshot& fl = world.flipper(i);
        const float lenRatio = fl.lengthPx / 40.0f, yRatio = (i < 2) ? 1.0f : 0.86f;
        const float localDx = (fl.isRight ? -kFlipperPivotLocalX : kFlipperPivotLocalX) * lenRatio;
        const float localDy = kFlipperPivotLocalY * yRatio;
        const float c = std::cos(fl.angleRad), sn = std::sin(fl.angleRad);
        gfx.drawSpriteCentered(fl.isRight ? sprites_flipper_r_idx : sprites_flipper_l_idx,
                               boardX + (fl.pivotXPx + localDx * c - localDy * sn) * scale,
                               boardY + (fl.pivotYPx + localDx * sn + localDy * c) * scale,
                               0.50f, lenRatio * scale, yRatio * scale, fl.angleRad);
    }

    bool anyContentBall = false;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured || b.onRail) continue;
        const float sc = ((b.type == core::BallType::Mini) ? 0.65f : 0.88f) * scale;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + (b.xPx + 3.0f) * scale, boardY + (b.yPx + 4.0f) * scale, 0.30f, sc, sc);
        if (b.type != core::BallType::Mini && primaryBallContentIdx >= 0) {
            anyContentBall = true;
            continue;
        }
        const size_t spr = (b.type != core::BallType::Mini && isGildedBall) ? sprites_ball_gold_idx : ballSpriteForType(b.type);
        if (b.rescuing) {
            gfx.drawSpriteCentered(spr, boardX + b.xPx * scale, boardY + b.yPx * scale,
                                   0.67f, 1.15f * scale, 1.15f * scale, 0.0f, pal::kCyanBright, 0.45f);
        } else {
            gfx.drawSpriteCentered(spr, boardX + b.xPx * scale, boardY + b.yPx * scale, 0.54f, scale, scale);
        }
    }

    if (anyContentBall) {
        for (int i = 0; i < world.maxBalls(); ++i) {
            const core::BallSnapshot& b = world.ball(i);
            if (!b.active || b.captured || b.onRail || b.type == core::BallType::Mini) continue;
            if (b.rescuing) {
                gfx.drawContentSpriteCentered(static_cast<size_t>(primaryBallContentIdx),
                                              boardX + b.xPx * scale, boardY + b.yPx * scale,
                                              0.67f, 1.15f * scale, 1.15f * scale, 0.0f, pal::kCyanBright, 0.45f);
            } else {
                gfx.drawContentSpriteCentered(static_cast<size_t>(primaryBallContentIdx),
                                              boardX + b.xPx * scale, boardY + b.yPx * scale, 0.54f, scale, scale);
            }
        }
    }
}

void drawPrepDrones(const GfxEngine& gfx, const core::GameState* state, core::ColorblindMode cb,
                    float animTimeSec, float boardX, float boardY, float scale) {
    if (!state) return;
    const bool blinkHide = (std::sin(animTimeSec * 22.0f) < -0.15f);

    for (int i = 0; i < core::GameState::kMaxPrepDrones; ++i) {
        const core::PrepLootDrone& d = state->prepDrone(i);
        if (!d.active || (d.lifeSec < 2.5f && blinkHide)) continue;
        const float dx = boardX + d.xPx * scale;
        const float dy = boardY + d.yPx * scale;
        const u32 ringCol = cbColor(
            (d.kind == 0u) ? pal::kGoldHi : ((d.kind == 1u) ? pal::kCyanBright : pal::kVioletBright), cb);
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, dx + 2.5f * scale, dy + 3.5f * scale,
                               0.30f, 0.95f * scale, 0.95f * scale);
        gfx.drawSpriteCentered(sprites_minion_gear_idx, dx, dy, 0.50f, scale, scale,
                               d.spinRad, ringCol, 0.48f);
    }

    const float dotSz = std::max(2.0f, 4.0f * scale);
    const float dotHalf = dotSz * 0.5f;
    for (int i = 0; i < core::GameState::kMaxPrepDrones; ++i) {
        const core::PrepLootDrone& d = state->prepDrone(i);
        if (!d.active || (d.lifeSec < 2.5f && blinkHide)) continue;
        const float dx = boardX + d.xPx * scale;
        const float dy = boardY + d.yPx * scale;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 10.0f + static_cast<float>(i) * 2.0f);
        const u32 ringCol = cbColor(
            (d.kind == 0u) ? pal::kGoldHi : ((d.kind == 1u) ? pal::kCyanBright : pal::kVioletBright), cb);
        gfx.drawCircleOutline(dx, dy, (d.radiusPx + 1.5f + 1.4f * pulse) * scale,
                              std::max(1.0f, 1.4f * scale), 0.49f, withAlpha(ringCol, 0.55f + 0.40f * pulse), 12);
        gfx.drawRectSolid(dx - dotHalf, dy - dotHalf, dotSz, dotSz, 0.51f, pal::kWhiteHi);
    }
}

void drawSecretPortalAndBonus(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState* state, core::ColorblindMode cb,
                              bool attractMode, float animTimeSec,
                              float boardX, float boardY, float scale) {
    if (!state || attractMode) return;

    if (state->isSecretPortalOpen()) {
        const float px = boardX + core::GameState::kSecretPortalXPx * scale;
        const float py = boardY + state->secretPortalYPx() * scale;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 8.5f);
        gfx.drawCircleOutline(px, py, (19.0f + 4.0f * pulse) * scale, std::max(1.0f, 2.0f * scale), 0.505f,
                              withAlpha(cbColor(pal::kVioletBright, cb), 0.65f + 0.35f * pulse), 24);
        gfx.drawCircleOutline(px, py, (14.0f + 2.5f * (1.0f - pulse)) * scale, std::max(1.0f, 1.5f * scale), 0.515f,
                              withAlpha(pal::kGoldHi, 0.70f + 0.30f * pulse), 20);
        gfx.drawSpriteCentered(sprites_portal_void_idx, px, py, 0.525f,
                               (0.90f + 0.12f * pulse) * scale, (0.90f + 0.12f * pulse) * scale,
                               animTimeSec * 3.8f, pal::kGoldHi, 0.22f * pulse);
        const int secLeft = std::max(1, static_cast<int>(std::ceil(state->secretPortalTimer())));
        font.drawf(px, py - 24.0f * scale, 1, pal::kGoldHi, TextAlign::Center, 0.84f,
                   "SECRET! %dS", secLeft);
        return;
    }

    if (!state->isInBonusRoom()) return;

    if (state->bonusRoomKind() == core::BonusRoomKind::CoinRush) {
        const float gl = std::max(1.6f, 2.4f * scale);
        for (int i = 0; i < core::GameState::kMaxBonusTargets; ++i) {
            const core::BonusTarget& t = state->bonusTarget(i);
            if (!t.active) continue;
            const float tx = boardX + t.xPx * scale;
            const float ty = boardY + t.yPx * scale;
            const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 9.0f + static_cast<float>(i) * 1.1f);
            gfx.drawCircleOutline(tx, ty, (t.radiusPx + 2.0f + 1.8f * pulse) * scale,
                                  std::max(1.0f, 1.5f * scale), 0.49f,
                                  withAlpha(pal::kGoldHi, 0.55f + 0.40f * pulse), 12);
            C2D_DrawCircleSolid(tx, ty, 0.495f, (t.radiusPx - 1.0f) * scale, pal::kOutline);
            C2D_DrawCircleSolid(tx, ty, 0.50f, (t.radiusPx - 2.4f) * scale, pal::kAmber);
            gfx.drawRectSolid(tx - 3.2f * scale, ty - 3.2f * scale, gl, gl, 0.515f, pal::kWhiteHi);
        }
        for (int i = 0; i < core::GameState::kMaxBonusTargets; ++i) {
            const core::BonusTarget& t = state->bonusTarget(i);
            if (!t.active) continue;
            const float tx = boardX + t.xPx * scale;
            const float ty = boardY + t.yPx * scale;
            gfx.drawSpriteCentered(sprites_shadow_circle_idx, tx + 3.0f * scale, ty + 4.0f * scale,
                                   0.30f, 1.10f * scale, 1.10f * scale);
            gfx.drawSpriteCentered(sprites_icon_coin_idx, tx, ty, 0.51f, 1.15f * scale, 1.15f * scale);
        }
    } else if (state->bonusRoomKind() == core::BonusRoomKind::ShadowMiniBoss) {
        const core::BonusTarget& t = state->bonusTarget(0);
        if (!t.active) return;
        const float tx = boardX + t.xPx * scale;
        const float ty = boardY + t.yPx * scale;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec * 12.0f);
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, tx + 3.0f * scale, ty + 5.0f * scale,
                               0.30f, 1.55f * scale, 1.55f * scale);
        gfx.drawCircleOutline(tx, ty, (t.radiusPx + 3.0f + 2.2f * pulse) * scale,
                              std::max(1.0f, 1.8f * scale), 0.495f,
                              withAlpha(cbColor(pal::kCrimsonHi, cb), 0.60f + 0.35f * pulse), 22);
        gfx.drawCircleOutline(tx, ty, (t.radiusPx - 1.0f + 1.4f * (1.0f - pulse)) * scale,
                              std::max(1.0f, 1.4f * scale), 0.505f,
                              withAlpha(cbColor(pal::kVioletBright, cb), 0.60f + 0.35f * pulse), 20);
        C2D_DrawCircleSolid(tx, ty, 0.508f, t.radiusPx * scale, pal::kOutline);
        C2D_DrawCircleSolid(tx, ty, 0.512f, (t.radiusPx - 2.0f) * scale, pal::kVioletDark);
        gfx.drawSpriteCentered(sprites_hazard_orb_idx, tx, ty, 0.52f,
                               1.55f * scale, 1.55f * scale, -animTimeSec * 5.0f,
                               cbColor(pal::kCrimsonHi, cb), 0.50f);
        C2D_DrawCircleSolid(tx - 2.0f * scale, ty - 2.0f * scale, 0.525f,
                            std::max(1.0f, 2.2f * scale), pal::kWhiteHi);

        const float pipY = ty - (t.radiusPx + 9.0f) * scale;
        const float spacing = 8.0f * scale;
        const float startX = tx - 0.5f * static_cast<float>(std::max(0, t.maxHp - 1)) * spacing;
        for (int p = 0; p < t.maxHp; ++p) {
            const float px = startX + static_cast<float>(p) * spacing;
            const bool alive = (p < t.hp);
            C2D_DrawCircleSolid(px, pipY, 0.53f, 3.0f * scale, pal::kOutline);
            C2D_DrawCircleSolid(px, pipY, 0.54f, 2.0f * scale,
                                alive ? cbColor(pal::kCrimsonHi, cb) : pal::kBgDeep);
        }
    }
}

void drawArenaShiftBanner(const GfxEngine& gfx, const PixelFont& font,
                          const core::PinballWorld& world, const core::GameState* state,
                          const TopHudInfo& hud) {
    if (!state || hud.attractMode || !world.isBossArenaActive()) return;
    const float t = state->arenaBannerTimer();
    if (t <= 0.0f) return;
    const float slideIn = core::easeOutCubic(core::clamp01((2.8f - t) / 0.25f));
    const float slideOut = core::clamp01(t / 0.30f);
    const float vis = std::min(slideIn, slideOut);
    const float baseY = hud.hasToast ? 66.0f : 32.0f;
    const float by = baseY - (1.0f - vis) * 24.0f;

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 96.0f, by, 208.0f, 18.0f, 5, 0.85f);
    font.drawf(200.0f, by + 5.0f, 1, pal::kGoldHi, TextAlign::Center, 0.86f,
               "ARENA: %s", core::GameState::bossArenaStyleLabel(world.table().bossArenaStyle));
}

}

void GameRenderer::reset() { cameraY_ = static_cast<float>(cfg::kCameraMaxYPx); animTimeSec_ = 0.0f; cinemaTimer_ = 0.0f; arenaRetract01_ = 0.0f; mode_ = CameraMode::Follow; }
void GameRenderer::clearTransientState() { cinemaTimer_ = 0.0f; arenaRetract01_ = 0.0f; }
void GameRenderer::toggleCameraMode() { mode_ = (mode_ == CameraMode::Follow) ? CameraMode::LowerLock : CameraMode::Follow; }

void GameRenderer::triggerCinematicPan(float worldYPx, float durationSec, bool cancelOnLaunch) {
    if (durationSec <= 0.0f) return;
    cinemaTargetY_ = worldYPx;
    cinemaTimer_ = std::max(cinemaTimer_, durationSec);
    cinemaCancelOnLaunch_ = cancelOnLaunch;
}

void GameRenderer::consumeEvents(const core::EventBus& bus) {
    for (int i = 0; i < bus.size(); ++i) {
        const core::GameEvent& e = bus[i];
        if (e.type == core::EventType::NudgeWarn && e.tag == 13u) {
            triggerCinematicPan(124.0f, 1.85f, true);
        } else if (e.type == core::EventType::BossDefeated) {
            triggerCinematicPan((e.yPx > 10.0f) ? e.yPx : 128.0f, 1.45f, false);
        }
    }
}

void GameRenderer::updateCamera(const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                                float dtSec, bool focusSockets, bool attractMode) {
    animTimeSec_ += dtSec;
    const float retractGoal = world.isBossArenaActive() ? 1.0f : 0.0f;
    const float retractStep = dtSec / 0.85f;
    if (arenaRetract01_ < retractGoal) arenaRetract01_ = std::min(retractGoal, arenaRetract01_ + retractStep);
    else if (arenaRetract01_ > retractGoal) arenaRetract01_ = std::max(retractGoal, arenaRetract01_ - retractStep);

    const float maxCamY = std::max(0.0f, static_cast<float>(world.table().boardH - cfg::kViewportHeightPx));
    float targetY = maxCamY;
    if (attractMode) {
        cinemaTimer_ = 0.0f;
        targetY = (0.5f - 0.5f * std::cos(animTimeSec_ * 0.55f)) * maxCamY;
        cameraY_ = std::max(0.0f, std::min(maxCamY, cameraY_ + (targetY - cameraY_) * core::clamp01(3.5f * dtSec)));
        return;
    }

    if (cinemaTimer_ > 0.0f) {
        if (cinemaCancelOnLaunch_ && (world.plungerCharge01() > 0.05f || world.inPlayfieldBallCount() > 0)) {
            cinemaTimer_ = 0.0f;
        } else {
            cinemaTimer_ = std::max(0.0f, cinemaTimer_ - dtSec);
            const float cTarget = std::max(0.0f, std::min(maxCamY, cinemaTargetY_ - static_cast<float>(cfg::kViewportHeightPx) * 0.46f));
            cameraY_ += (cTarget - cameraY_) * core::clamp01(5.2f * dtSec);
            cameraY_ = std::max(0.0f, std::min(maxCamY, cameraY_));
            return;
        }
    }

    if (focusSockets) targetY = maxCamY * 0.55f;
    else if (mode_ == CameraMode::Follow) {
        const core::BallSnapshot *lowestPlayfield = nullptr, *lowestShooter = nullptr;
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
                ? std::min(44.0f, lowestPlayfield->vyPx * 0.16f) : std::max(-10.0f, lowestPlayfield->vyPx * 0.06f);
            targetY = std::max(0.0f, std::min(maxCamY, lowestPlayfield->yPx + lookAhead - static_cast<float>(cfg::kViewportHeightPx) * 0.50f));
        } else if (lowestShooter) {
            targetY = (!lowestShooter->rescuing && lowestShooter->yPx < (world.table().plungerZoneMinYPx - 40.0f))
                ? std::max(0.0f, std::min(maxCamY, lowestShooter->yPx - static_cast<float>(cfg::kViewportHeightPx) * 0.50f)) : maxCamY;
        } else if (anyCaptured) targetY = cameraY_;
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
    const bool fullView = (mode_ == CameraMode::LowerLock) && !hud.attractMode;
    const float s = fullView ? (static_cast<float>(cfg::kViewportHeightPx) / static_cast<float>(world.table().boardH)) : 1.0f;
    const float boardX = fullView
        ? (static_cast<float>(cfg::kViewportXStartPx) + (static_cast<float>(cfg::kViewportWidthPx) - static_cast<float>(cfg::kBoardWidthPx) * s) * 0.5f + shakeX * s)
        : (static_cast<float>(cfg::kViewportXStartPx + cfg::kBoardOffsetInViewportPx) + shakeX);
    const float boardY = fullView ? (shakeY * s) : (-cameraY_ + shakeY);

    int16_t ballContentIdx = -1;
    bool isGildedBall = false;
    if (state) {
        const auto bid = static_cast<data::StarterBallId>(state->run().starterBallId);
        const auto& bdef = data::getStarterBallDef(bid);
        ballContentIdx = bdef.contentSpriteIdx;
        isGildedBall = (bid == data::StarterBallId::Gilded);
    }

    drawBiomeFloor(gfx, world.table().biomeId, boardX, boardY, s);
    drawTableInserts(gfx, font, world, lightShow, hud, animTimeSec_, boardX, boardY, s);
    drawMountedPieces(gfx, world, state, boardX, boardY, s);
    drawTableHardware(gfx, world, hud.colorblind, boardX, boardY, s);
    drawShadowsAndEntities(gfx, world, animTimeSec_, boardX, boardY, s, ballContentIdx, isGildedBall);
    drawPrepDrones(gfx, state, hud.colorblind, animTimeSec_, boardX, boardY, s);
    drawSecretPortalAndBonus(gfx, font, state, hud.colorblind, hud.attractMode, animTimeSec_, boardX, boardY, s);

    if (!hud.attractMode && arenaRetract01_ > 0.02f && arenaRetract01_ < 0.98f) {
        const float sinkVis = 1.0f - arenaRetract01_;
        const auto& tbl = world.table();
        const u32 seamCol = withAlpha(cbColor(pal::kCyanBright, hud.colorblind), sinkVis * 0.90f);
        const u32 glowCol = withAlpha(cbColor(pal::kAmber, hud.colorblind), sinkVis * 0.65f);
        for (int i = 0; i < tbl.wallCount; ++i) {
            if (!tbl.walls[i].retractInBoss) continue;
            const auto& w = tbl.walls[i];
            for (int k = 0; k + 1 < w.count; ++k) {
                const float x0 = boardX + w.pts[k].x * s, y0 = boardY + w.pts[k].y * s;
                const float x1 = boardX + w.pts[k + 1].x * s, y1 = boardY + w.pts[k + 1].y * s;
                gfx.drawLine(x0, y0, x1, y1, std::max(1.2f, 4.5f * sinkVis * s), 0.36f, glowCol);
                gfx.drawLine(x0, y0, x1, y1, std::max(1.0f, 2.0f * sinkVis * s), 0.37f, seamCol);
            }
        }
    }
    if (!hud.attractMode && boss && boss->isActive() && boss->isSpawning()) {
        const float bx = boardX + boss->xPx() * s, by = boardY + boss->yPx() * s;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 18.0f);
        gfx.drawCircleOutline(bx, by, (28.0f + 16.0f * (1.0f - pulse)) * s, std::max(1.5f, 2.5f * s), 0.535f,
                              withAlpha(cbColor(pal::kCrimsonHi, hud.colorblind), 0.45f + 0.50f * pulse), 24);
        gfx.drawCircleOutline(bx, by, (18.0f + 10.0f * pulse) * s, std::max(1.0f, 1.8f * s), 0.536f,
                              withAlpha(pal::kGoldHi, 0.55f + 0.40f * pulse), 20);
    }
    drawBossLayer(gfx, font, boss, hud, boardX, boardY, s);
    drawEncounterOverlay(gfx, font, hud);
    drawBonusRoomHudBanner(gfx, font, state, hud);
    drawArenaShiftBanner(gfx, font, world, state, hud);
    drawTrailsAndWireframes(gfx, world, tuning.showWireframes, hud.colorblind, boardX, boardY, s);
    drawOverheadWireformAndBalls(gfx, world, boardX, boardY, s, ballContentIdx, isGildedBall);
    vfx.drawWorld(gfx, font, boardX, boardY, s);
    drawBezelsAndHud(gfx, font, world, tuning, hud, boss);
    if (hud.attractMode) drawAttractOverlay(gfx, font, hud);
    drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kTopScreenWidthPx), static_cast<float>(cfg::kTopScreenHeightPx));
}
}
