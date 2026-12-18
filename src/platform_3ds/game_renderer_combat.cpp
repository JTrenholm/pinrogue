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
                                     const core::GameState* state, float boardX, float boardY) const {
    if (!state) return;
    const auto& table = world.table();
    for (int i = 0; i < table.socketCount && i < cfg::kMaxSockets; ++i) {
        const auto kind = state->socketPiece(i);
        if (kind == data::TablePieceKind::None) continue;

        const float sx = boardX + table.sockets[i].x;
        const float sy = boardY + table.sockets[i].y;
        const float flash = core::clamp01(state->socketFlashTimer(i) / 0.25f);
        const float sc = 1.0f + 0.22f * flash;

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
        }

        gfx.drawSpriteCentered(sprites_shadow_circle_idx, sx + 2.0f, sy + 3.0f, 0.25f, 1.1f, 1.1f);
        gfx.drawSpriteCentered(spriteIdx, sx, sy, 0.32f, sc, sc, angle, pal::kWhiteHi, flash * 0.65f);
        if (flash > 0.01f) {
            gfx.drawCircleOutline(sx, sy, 12.0f + 4.0f * (1.0f - flash), 1.5f, 0.33f,
                                  alphaColor(glowCol, flash * 0.85f), 16);
        }
    }
}

void GameRenderer::drawBossLayer(const GfxEngine& gfx, const PixelFont& font,
                                 const core::BossSystem* boss, float boardX, float boardY) const {
    if (!boss || !boss->isActive()) return;

    if (boss->isPortalOpen()) {
        const float px = boardX + boss->portalXPx();
        const float py = boardY + boss->portalYPx();
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 9.0f);
        gfx.drawCircleOutline(px, py, 20.0f + 5.0f * pulse, 2.0f, 0.51f,
                              alphaColor(pal::kVioletBright, 0.65f + 0.35f * pulse), 24);
        gfx.drawCircleOutline(px, py, 14.0f + 3.0f * (1.0f - pulse), 1.6f, 0.52f, pal::kCyanHi, 20);
        gfx.drawSpriteCentered(sprites_portal_void_idx, px, py, 0.53f,
                               1.05f + 0.12f * pulse, 1.05f + 0.12f * pulse, boss->portalAnimRad());
        font.draw("PORTAL!", px, py - 27.0f, 1, pal::kVioletHi, TextAlign::Center, 0.84f);
        return;
    }

    // Charged Barriers
    for (int i = 0; i < cfg::kMaxBarriers; ++i) {
        const auto& bar = boss->barrier(i);
        if (!bar.active) continue;
        const float bx = boardX + bar.xPx;
        const float by = boardY + bar.yPx;
        const float fb = core::clamp01(bar.flashTimer / 0.16f) * 0.80f;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, bx + 2.0f, by + 4.0f, 0.30f, 2.2f, 0.65f);
        gfx.drawSpriteCentered(sprites_boss_barrier_idx, bx, by, 0.49f, 1.0f, 1.0f, 0.0f, pal::kWhiteHi, fb);
        for (int p = 0; p < bar.hp; ++p) {
            const float px = bx + (static_cast<float>(p) - 0.5f * static_cast<float>(bar.hp - 1)) * 9.0f;
            C2D_DrawCircleSolid(px, by - 8.0f, 0.51f, 2.4f, pal::kOutline);
            C2D_DrawCircleSolid(px, by - 8.0f, 0.52f, 1.6f, pal::kCyanHi);
        }
    }

    // Iron Gate Sweep
    if (boss->isIronGateActive()) {
        const float gx = boardX + boss->ironGateXPx();
        const float gy = boardY + boss->ironGateYPx();
        gfx.drawLine(gx - 22.0f, gy, gx + 22.0f, gy, 7.0f, 0.48f, pal::kOutline);
        gfx.drawLine(gx - 21.0f, gy, gx + 21.0f, gy, 4.5f, 0.49f, pal::kSteelMid);
        gfx.drawLine(gx - 20.0f, gy - 1.0f, gx + 20.0f, gy - 1.0f, 1.6f, 0.50f, pal::kCrimsonHi);
    }

    // Roaming Minions
    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        const auto& mn = boss->minion(i);
        if (!mn.active) continue;
        const float mx = boardX + mn.xPx;
        const float my = boardY + mn.yPx;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, mx + 2.5f, my + 3.5f, 0.30f, 0.95f, 0.95f);
        gfx.drawSpriteCentered(sprites_minion_gear_idx, mx, my, 0.50f, 1.0f, 1.0f, mn.spinRad);
    }

    // Boss Hull
    const float bx = boardX + boss->xPx();
    const float by = boardY + boss->yPx();
    const auto& bdef = boss->def();
    const float baseScale = bdef.isMegaBoss ? 1.14f : 1.0f;
    const float hitFlash = core::clamp01(boss->hitFlashTimer() / 0.14f);
    const float sc = baseScale * (1.0f + 0.10f * hitFlash);

    gfx.drawSpriteCentered(sprites_shadow_circle_idx, bx + 4.0f, by + 6.0f, 0.30f,
                           2.6f * baseScale, 2.0f * baseScale);

    if (boss->isTelegraphing()) {
        const float t01 = boss->telegraphProgress01();
        const float ringR = boss->radiusPx() + 14.0f - 8.0f * t01;
        const u32 warnCol = (boss->telegraphKind() == data::BossAttackKind::FlipperJamPulse)
            ? pal::kVioletBright : pal::kCrimsonHi;
        gfx.drawCircleOutline(bx, by, ringR, 2.0f, 0.51f, alphaColor(warnCol, 0.55f + 0.45f * t01), 24);
    }
    if (boss->stunTimer() > 0.0f) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 16.0f);
        gfx.drawCircleOutline(bx, by, boss->radiusPx() + 7.0f, 2.0f, 0.51f,
                              alphaColor(pal::kGoldHi, 0.45f + 0.55f * pulse), 20);
    }

    if (boss->isSpawning()) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f);
        gfx.drawCircleOutline(bx, by, boss->radiusPx() + 6.0f, 2.0f, 0.515f,
                              alphaColor(pal::kCyanBright, 0.65f + 0.35f * pulse), 24);
        gfx.drawCircleOutline(bx, by, boss->radiusPx() + 10.0f + 2.0f * pulse, 1.5f, 0.515f,
                              alphaColor(pal::kGoldHi, 0.45f + 0.45f * pulse), 24);
    }

    const size_t bossSprite = (bdef.spriteKind == 1) ? sprites_boss_sentinel_idx : sprites_boss_clockwork_idx;
    const float spawnPulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f);
    const u32 tint = (hitFlash > 0.01f) ? pal::kWhiteHi
                   : (boss->isSpawning() ? pal::kCyanBright
                   : (bdef.isMegaBoss ? pal::kAmber : 0xFFFFFFFFu));
    const float tintBlend = (hitFlash > 0.01f) ? (hitFlash * 0.85f)
                          : (boss->isSpawning() ? (0.30f * spawnPulse)
                          : (bdef.isMegaBoss ? 0.25f : 0.0f));
    gfx.drawSpriteCentered(bossSprite, bx, by, 0.52f, sc, sc, 0.0f, tint, tintBlend);

    // Top-of-Playfield Boss HP Bar (inside 280x240 viewport X: 60..340)
    drawNineSlice(gfx, sprites_panel_9slice_idx, 76.0f, 6.0f, 248.0f, 22.0f, 6, 0.86f);
    font.draw(bdef.name, 84.0f, 10.0f, 1, bdef.isMegaBoss ? pal::kGoldHi : pal::kCrimsonHi,
              TextAlign::Left, 0.87f);
    const char* tag = boss->isSpawning() ? "ENTRY"
                    : ((boss->stunTimer() > 0.0f) ? "STUN!"
                    : (boss->isTelegraphing() ? "WARN!"
                    : (boss->isEnraged() ? "RAGE!" : (bdef.isMegaBoss ? "MEGA" : "BOSS"))));
    const u32 tagCol = boss->isSpawning() ? pal::kCyanBright
                     : ((boss->stunTimer() > 0.0f) ? pal::kGoldHi : pal::kCyanHi);
    font.draw(tag, 316.0f, 10.0f, 1, tagCol, TextAlign::Right, 0.87f);
    drawChargeBar(gfx, 84.0f, 19.0f, 232.0f, 6.0f, boss->hp01(),
                  bdef.isMegaBoss ? pal::kAmber : pal::kCrimson, pal::kBgDeep, 0.87f);
}

} // namespace plat
