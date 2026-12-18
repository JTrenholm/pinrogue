#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>

#include "core/boss_system.h"
#include "core/game_state.h"
#include "core/tween.h"
#include "data/constants.h"
#include "platform_3ds/ui_kit.h"
#include "sprites.h"

namespace plat {
namespace {

u32 alphaColor(u32 rgb, float a01) {
    const u8 a = static_cast<u8>(std::lround(core::clamp01(a01) * 255.0f));
    return (rgb & 0x00FFFFFFu) | (static_cast<u32>(a) << 24);
}

} // namespace

void GameRenderer::drawMountedPieces(const GfxEngine& gfx, const core::PinballWorld& world,
                                     const core::GameState* state, float boardX, float boardY, float s) const {
    if (!state) return;
    const auto& table = world.table();
    for (int i = 0; i < table.socketCount && i < cfg::kMaxSockets; ++i) {
        const auto kind = state->socketPiece(i);
        if (kind == data::TablePieceKind::None) continue;

        const float sx = boardX + table.sockets[i].x * s, sy = boardY + table.sockets[i].y * s;
        const float flash = core::clamp01(state->socketFlashTimer(i) / 0.25f);
        const float sc = (1.0f + 0.22f * flash) * s;

        size_t spriteIdx = sprites_piece_tesla_idx;
        float angle = 0.0f;
        u32 glowCol = pal::kCyanBright;
        if (kind == data::TablePieceKind::RailBooster) {
            spriteIdx = sprites_piece_booster_idx;
            glowCol = pal::kGoldHi;
        } else if (kind == data::TablePieceKind::ChainSpinner) {
            spriteIdx = sprites_piece_spinner_idx;
            angle = animTimeSec_ * 3.5f;
            glowCol = pal::kVioletBright;
        } else if (kind == data::TablePieceKind::Sawblade) {
            spriteIdx = sprites_piece_sawblade_idx;
            angle = animTimeSec_ * 8.0f;
            glowCol = pal::kCrimsonHi;
        } else if (kind == data::TablePieceKind::GravWell) {
            spriteIdx = sprites_piece_grav_well_idx;
            angle = -animTimeSec_ * 2.5f;
            glowCol = pal::kCyanBright;
            const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 6.0f);
            gfx.drawCircleOutline(sx, sy, (21.0f + 3.0f * pulse) * s, std::max(1.0f, s), 0.24f,
                                  alphaColor(pal::kCyanBright, 0.28f + 0.20f * pulse), 18);
        } else if (kind == data::TablePieceKind::CoinMint) {
            spriteIdx = sprites_piece_coin_mint_idx;
            glowCol = pal::kGoldHi;
        }

        gfx.drawSpriteCentered(sprites_shadow_circle_idx, sx + 2.0f * s, sy + 3.0f * s, 0.25f, 1.1f * s, 1.1f * s);
        gfx.drawSpriteCentered(spriteIdx, sx, sy, 0.32f, sc, sc, angle, pal::kWhiteHi, flash * 0.65f);
        if (flash > 0.01f) {
            gfx.drawCircleOutline(sx, sy, (12.0f + 4.0f * (1.0f - flash)) * s, std::max(1.0f, 1.5f * s), 0.33f,
                                  alphaColor(glowCol, flash * 0.85f), 16);
        }
    }
}

void GameRenderer::drawBossLayer(const GfxEngine& gfx, const PixelFont& font,
                                 const core::BossSystem* boss, const TopHudInfo& hud,
                                 float boardX, float boardY, float s) const {
    if (!boss || !boss->isActive()) return;
    const auto cb = hud.colorblind;

    if (boss->isPortalOpen()) {
        const float px = boardX + boss->portalXPx() * s, py = boardY + boss->portalYPx() * s;
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 9.0f);
        gfx.drawCircleOutline(px, py, (20.0f + 5.0f * pulse) * s, std::max(1.0f, 2.0f * s), 0.51f,
                              alphaColor(cbColor(pal::kVioletBright, cb), 0.65f + 0.35f * pulse), 24);
        gfx.drawCircleOutline(px, py, (14.0f + 3.0f * (1.0f - pulse)) * s, std::max(1.0f, 1.6f * s), 0.52f, pal::kCyanHi, 20);
        gfx.drawSpriteCentered(sprites_portal_void_idx, px, py, 0.53f,
                               (1.05f + 0.12f * pulse) * s, (1.05f + 0.12f * pulse) * s, boss->portalAnimRad());
        font.draw("PORTAL!", px, py - 27.0f * s, 1, cbColor(pal::kVioletHi, cb), TextAlign::Center, 0.84f);
        return;
    }

    for (int i = 0; i < cfg::kMaxBarriers; ++i) {
        const auto& bar = boss->barrier(i);
        if (!bar.active) continue;
        const float bx = boardX + bar.xPx * s, by = boardY + bar.yPx * s;
        const float fb = core::clamp01(bar.flashTimer / 0.16f) * 0.80f;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, bx + 2.0f * s, by + 4.0f * s, 0.30f, 2.2f * s, 0.65f * s);
        gfx.drawSpriteCentered(sprites_boss_barrier_idx, bx, by, 0.49f, s, s, 0.0f, pal::kWhiteHi, fb);
        if (bar.ageSec >= 3.5f) {
            const float p = 0.5f + 0.5f * std::sin(animTimeSec_ * 18.0f);
            gfx.drawCircleOutline(bx, by, (24.0f + 2.0f * p) * s, std::max(1.0f, 1.5f * s), 0.505f,
                                  alphaColor(cbColor(pal::kCrimsonHi, cb), 0.55f + 0.45f * p), 20);
        }
        for (int p = 0; p < bar.hp; ++p) {
            const float px = bx + (static_cast<float>(p) - 0.5f * static_cast<float>(bar.hp - 1)) * 9.0f * s;
            C2D_DrawCircleSolid(px, by - 8.0f * s, 0.51f, 2.4f * s, pal::kOutline);
            C2D_DrawCircleSolid(px, by - 8.0f * s, 0.52f, 1.6f * s, pal::kCyanHi);
        }
    }

    if (boss->isIronGateActive()) {
        const float gx = boardX + boss->ironGateXPx() * s, gy = boardY + boss->ironGateYPx() * s;
        gfx.drawLine(gx - 22.0f * s, gy, gx + 22.0f * s, gy, std::max(2.0f, 7.0f * s), 0.48f, pal::kOutline);
        gfx.drawLine(gx - 21.0f * s, gy, gx + 21.0f * s, gy, std::max(1.5f, 4.5f * s), 0.49f, pal::kSteelMid);
        gfx.drawLine(gx - 20.0f * s, gy - 1.0f * s, gx + 20.0f * s, gy - 1.0f * s,
                     std::max(1.0f, 1.6f * s), 0.50f, cbColor(pal::kCrimsonHi, cb));
    }

    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        const auto& mn = boss->minion(i);
        if (!mn.active) continue;
        const float mx = boardX + mn.xPx * s, my = boardY + mn.yPx * s;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, mx + 2.5f * s, my + 3.5f * s, 0.30f, 0.95f * s, 0.95f * s);
        gfx.drawSpriteCentered(sprites_minion_gear_idx, mx, my, 0.50f, s, s, mn.spinRad);
    }

    const float bx = boardX + boss->xPx() * s, by = boardY + boss->yPx() * s;
    const auto& bdef = boss->def();
    const float baseScale = (bdef.isFinalBoss ? 1.30f : (bdef.isMegaBoss ? 1.22f : 1.0f)) * s;
    const float hitFlash = core::clamp01(boss->hitFlashTimer() / 0.14f);
    const float sc = baseScale * (1.0f + 0.10f * hitFlash);

    gfx.drawSpriteCentered(sprites_shadow_circle_idx, bx + 4.0f * s, by + 6.0f * s, 0.30f,
                           2.6f * baseScale, 2.0f * baseScale);

    if (boss->isTelegraphing()) {
        const float t01 = boss->telegraphProgress01();
        const float ringR = (boss->radiusPx() + 14.0f - 8.0f * t01) * s;
        const u32 warnCol = cbColor((boss->telegraphKind() == data::BossAttackKind::FlipperJamPulse)
            ? pal::kVioletBright : pal::kCrimsonHi, cb);
        gfx.drawCircleOutline(bx, by, ringR, std::max(1.0f, 2.0f * s), 0.51f, alphaColor(warnCol, 0.55f + 0.45f * t01), 24);
    }
    if (boss->stunTimer() > 0.0f) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 16.0f);
        gfx.drawCircleOutline(bx, by, (boss->radiusPx() + 7.0f) * s, std::max(1.0f, 2.0f * s), 0.51f,
                              alphaColor(pal::kGoldHi, 0.45f + 0.55f * pulse), 20);
    }
    if (boss->isSpawning()) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f);
        gfx.drawCircleOutline(bx, by, (boss->radiusPx() + 6.0f) * s, std::max(1.0f, 2.0f * s), 0.515f,
                              alphaColor(pal::kCyanBright, 0.65f + 0.35f * pulse), 24);
        gfx.drawCircleOutline(bx, by, (boss->radiusPx() + 10.0f + 2.0f * pulse) * s, std::max(1.0f, 1.5f * s), 0.515f,
                              alphaColor(pal::kGoldHi, 0.45f + 0.45f * pulse), 24);
    }

    static constexpr size_t kBossSprites[7] = {
        sprites_boss_clockwork_idx, sprites_boss_sentinel_idx, sprites_boss_tin_warden_idx,
        sprites_boss_brass_leviathan_idx, sprites_boss_croupier_idx, sprites_boss_astral_weaver_idx,
        sprites_boss_cosmic_core_idx
    };
    const size_t bossSprite = (bdef.spriteKind < 7) ? kBossSprites[bdef.spriteKind] : sprites_boss_clockwork_idx;
    const float spawnPulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f);
    const bool wave3Overdrive = boss->isMultiWave() && boss->wave() >= 3;
    const u32 tint = (hitFlash > 0.01f) ? pal::kWhiteHi
                   : (boss->isSpawning() ? pal::kCyanBright
                   : (wave3Overdrive ? pal::kCrimson : 0xFFFFFFFFu));
    const float tintBlend = (hitFlash > 0.01f) ? (hitFlash * 0.85f)
                          : (boss->isSpawning() ? (0.30f * spawnPulse)
                          : (wave3Overdrive ? (0.28f + 0.16f * spawnPulse) : 0.0f));
    gfx.drawSpriteCentered(bossSprite, bx, by, 0.52f, sc, sc, 0.0f, tint, tintBlend);

    drawNineSlice(gfx, sprites_panel_9slice_idx, 76.0f, 6.0f, 248.0f, 22.0f, 6, 0.86f);
    if (boss->isMultiWave()) {
        font.draw(boss->waveTitle(), 84.0f, 10.0f, 1, wave3Overdrive ? pal::kCrimsonHi : pal::kGoldHi,
                  TextAlign::Left, 0.87f);
        font.drawf(316.0f, 10.0f, 1, boss->isWaveTransition() ? pal::kCyanBright : pal::kGoldHi,
                   TextAlign::Right, 0.87f, "WAVE %d/%d", boss->wave(), boss->maxWaves());
    } else {
        font.draw(bdef.name, 84.0f, 10.0f, 1, bdef.isMegaBoss ? pal::kGoldHi : cbColor(pal::kCrimsonHi, cb),
                  TextAlign::Left, 0.87f);
        const char* tag = boss->isSpawning() ? "ENTRY"
                        : ((boss->stunTimer() > 0.0f) ? "STUN!"
                        : (boss->isTelegraphing() ? "WARN!"
                        : (bdef.isFinalBoss ? ((boss->stage() >= 3) ? "MELTDOWN!" : ((boss->stage() == 2) ? "STG 2" : "STG 1"))
                        : (boss->isEnraged() ? "RAGE!" : (bdef.isMegaBoss ? "MEGA" : "BOSS")))));
        const u32 tagCol = boss->isSpawning() ? pal::kCyanBright
                         : ((boss->stunTimer() > 0.0f) ? pal::kGoldHi : pal::kCyanHi);
        font.draw(tag, 316.0f, 10.0f, 1, tagCol, TextAlign::Right, 0.87f);
    }
    drawChargeBar(gfx, 84.0f, 19.0f, 232.0f, 6.0f, boss->hp01(),
                  cbColor(wave3Overdrive ? pal::kCrimsonHi : (bdef.isMegaBoss ? pal::kAmber : pal::kCrimson), cb),
                  pal::kBgDeep, 0.87f);
}

void GameRenderer::drawBezelsAndHud(const GfxEngine& gfx, const PixelFont& font,
                                    const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                                    const TopHudInfo& hud, const core::BossSystem* boss) const {
    const float rightBezelX = static_cast<float>(cfg::kTopScreenWidthPx - cfg::kBezelWidthPx);
    const auto cb = hud.colorblind;
    gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f);
    gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f);

    const float leftCx = 29.0f, rightCx = rightBezelX + 31.0f;
    font.draw("FLR", leftCx, 20.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    font.drawf(leftCx, 36.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f, "%02d", hud.floorNum);
    font.draw("XP", leftCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    font.drawf(leftCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.displayedXp));
    font.draw("CMBO", leftCx, 164.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    font.drawf(leftCx, 180.0f, 1, cbColor(pal::kAmber, cb), TextAlign::Center, 0.95f, "%dX", std::max(1, world.comboCount()));

    if (hud.inBossBattle || hud.isRunSummary) {
        font.draw("HULL", rightCx, 18.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        for (int h = 0; h < 3; ++h) {
            const bool full = (h < hud.bossHullHearts);
            gfx.drawSpriteCentered(full ? sprites_heart_full_idx : sprites_heart_empty_idx,
                                   rightCx + static_cast<float>(h - 1) * 12.0f, 38.0f, 0.95f, 0.78f, 0.78f);
        }
    } else if (hud.prepBallsLeft <= 0) {
        font.draw("FLOOR", rightCx, 20.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw("CLR", rightCx, 36.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f);
    } else {
        font.draw("BALLS", rightCx, 20.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.drawf(rightCx, 36.0f, 1, cbColor(pal::kCyanBright, cb), TextAlign::Center, 0.95f, "%d", hud.prepBallsLeft);
    }

    if (world.isTilted()) {
        font.draw("STATE", rightCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw("TILT", rightCx, 102.0f, 1, cbColor(pal::kCrimsonHi, cb), TextAlign::Center, 0.95f);
    } else if (tuning.godModeNoDrain) {
        font.draw("STATE", rightCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw("GOD", rightCx, 102.0f, 1, cbColor(pal::kVioletHi, cb), TextAlign::Center, 0.95f);
    } else if (world.ballSaveTimer() > 0.0f) {
        font.draw("SAVE", rightCx, 86.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%.1fS", world.ballSaveTimer());
    } else if (hud.inBossBattle) {
        const bool jammed = (boss && boss->isFlipperJammed());
        font.draw("BOSS", rightCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw(jammed ? "JAM!" : "LIVE", rightCx, 102.0f, 1,
                  jammed ? cbColor(pal::kCrimsonHi, cb) : cbColor(pal::kCyanBright, cb), TextAlign::Center, 0.95f);
    } else {
        const float d01 = core::clamp01(hud.dread01);
        const bool warn = (d01 >= 0.50f);
        const bool blink = warn && (std::sin(animTimeSec_ * 12.0f) > 0.0f);
        const u32 dreadCol = cbColor(warn ? (blink ? pal::kCrimsonHi : pal::kCrimson) : pal::kAmber, cb);
        font.draw("DREAD", rightCx, 83.0f, 1, warn ? dreadCol : cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        drawChargeBar(gfx, rightBezelX + 12.0f, 94.0f, 38.0f, 6.0f, d01, dreadCol, pal::kBgDeep, 0.95f);
        font.drawf(rightCx, 104.0f, 1, dreadCol, TextAlign::Center, 0.95f, "%d%%",
                   static_cast<int>(std::lround(d01 * 100.0f)));
    }

    font.draw("COINS", rightCx, 150.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    font.drawf(rightCx, 162.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.coins));
    font.draw("CAM", rightCx, 184.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    const char* camTxt = hud.attractMode ? "AUTO" : ((mode_ == CameraMode::Follow) ? "FLLW" : "FULL");
    font.draw(camTxt, rightCx, 196.0f, 1,
              hud.attractMode ? pal::kGoldHi : ((mode_ == CameraMode::Follow) ? pal::kCyanHi : pal::kAmber),
              TextAlign::Center, 0.95f);

    if (hud.diveHold01 > 0.01f) {
        drawNineSlice(gfx, sprites_panel_9slice_idx, 84.0f, 202.0f, 232.0f, 32.0f, 8, 0.94f);
        font.draw("SACRIFICE", 200.0f, 208.0f, 1,
                  (hud.diveHold01 > 0.80f) ? pal::kGoldHi : cbColor(pal::kCrimsonHi, cb), TextAlign::Center, 0.95f);
        drawChargeBar(gfx, 94.0f, 221.0f, 212.0f, 8.0f, hud.diveHold01,
                      (hud.diveHold01 > 0.80f) ? pal::kGoldHi : cbColor(pal::kCrimsonHi, cb), pal::kBgDeep, 0.95f);
    }

    if (hud.hasToast && !hud.attractMode) {
        const float slideIn = core::easeOutCubic(core::clamp01((3.2f - hud.toastTimer) / 0.25f));
        const float slideOut = core::clamp01(hud.toastTimer / 0.25f);
        const float vis = std::min(slideIn, slideOut);
        const float baseY = hud.inBossBattle ? 32.0f : 8.0f;
        const float ty = baseY - (1.0f - vis) * 34.0f;
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 70.0f, ty, 260.0f, 28.0f, 6, 0.96f);
        font.draw(hud.toastTitle, 200.0f, ty + 5.0f, 1, pal::kGoldHi, TextAlign::Center, 0.97f);
        font.draw(hud.toastDetail, 200.0f, ty + 15.0f, 1, pal::kCyanHi, TextAlign::Center, 0.97f);
    }
}

void GameRenderer::drawAttractOverlay(const GfxEngine& gfx, const PixelFont& font,
                                      const TopHudInfo& hud) const {
    gfx.drawRectSolid(60.0f, 54.0f, 280.0f, 120.0f, 0.80f, C2D_Color32(11, 14, 22, 145));
    const float bobY = 94.0f + std::sin(animTimeSec_ * 2.4f) * 5.0f;
    gfx.drawSpriteCentered(sprites_logo_pinrogue_idx, 200.0f, bobY, 0.84f);

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 78.0f, 134.0f, 244.0f, 28.0f, 8, 0.85f);
    const bool blink = (std::sin(animTimeSec_ * 4.5f) > 0.0f);
    const u32 txtCol = blink ? pal::kCyanHi : pal::kGoldHi;
    font.draw(hud.attractBanner[0] ? hud.attractBanner : "TAP TO ENTER",
              200.0f, 144.0f, 1, txtCol, TextAlign::Center, 0.87f);
}

} // namespace plat
