#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>

#include "core/boss_system.h"
#include "core/game_state.h"
#include "core/tween.h"
#include "data/constants.h"
#include "data/cosmetics_data.h"
#include "data/items_data.h"
#include "platform_3ds/ui_kit.h"
#include "content.h"
#include "sprites.h"

namespace plat {
namespace {

u32 alphaColor(u32 rgb, float a01) {
    const u8 a = static_cast<u8>(std::lround(core::clamp01(a01) * 255.0f));
    return (rgb & 0x00FFFFFFu) | (static_cast<u32>(a) << 24);
}

u32 glowForPieceArch(data::TablePieceKind kind) {
    if (const auto* d = data::findItemByPieceKind(kind)) {
        if (d->rarity == data::ItemRarity::Cursed) return pal::kCrimsonHi;
        switch (d->archetype) {
            case data::Archetype::Volt:    return pal::kCyanBright;
            case data::Archetype::Swarm:   return pal::kVioletBright;
            case data::Archetype::Kinetic: return pal::kAmber;
            case data::Archetype::Greed:   return pal::kGoldHi;
            default: break;
        }
    }
    return pal::kCyanBright;
}

void drawBossSpriteIdx(const GfxEngine& gfx, uint8_t spriteKind, float cx, float cy,
                       float depth, float sc, float angle, u32 tint, float tintBlend) {
    static constexpr size_t kBossSprites[7] = {
        sprites_boss_clockwork_idx, sprites_boss_sentinel_idx, sprites_boss_tin_warden_idx,
        sprites_boss_brass_leviathan_idx, sprites_boss_croupier_idx, sprites_boss_astral_weaver_idx,
        sprites_boss_cosmic_core_idx
    };
    if (spriteKind < 7) {
        gfx.drawSpriteCentered(kBossSprites[spriteKind], cx, cy, depth, sc, sc, angle, tint, tintBlend);
    } else if (spriteKind < 18) {
        gfx.drawContentSpriteCentered(static_cast<size_t>(spriteKind - 7), cx, cy, depth, sc, sc, angle, tint, tintBlend);
    } else {
        gfx.drawSpriteCentered(sprites_boss_clockwork_idx, cx, cy, depth, sc, sc, angle, tint, tintBlend);
    }
}

}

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
        const u32 glowCol = glowForPieceArch(kind);

        float angle = 0.0f;
        if (kind == data::TablePieceKind::ChainSpinner) angle = animTimeSec_ * 3.5f;
        else if (kind == data::TablePieceKind::Sawblade) angle = animTimeSec_ * 8.0f;
        else if (kind == data::TablePieceKind::GravWell) {
            angle = -animTimeSec_ * 2.5f;
            const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 6.0f);
            gfx.drawCircleOutline(sx, sy, (21.0f + 3.0f * pulse) * s, std::max(1.0f, s), 0.24f,
                                  alphaColor(pal::kCyanBright, 0.28f + 0.20f * pulse), 18);
        } else if (kind == data::TablePieceKind::WarpNode || kind == data::TablePieceKind::ChronoDial) {
            angle = animTimeSec_ * 2.2f;
        } else if (kind == data::TablePieceKind::Singularity) {
            angle = -animTimeSec_ * 4.0f;
            const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 8.0f);
            gfx.drawCircleOutline(sx, sy, (20.0f + 3.0f * pulse) * s, std::max(1.0f, 1.4f * s), 0.24f,
                                  alphaColor(pal::kVioletBright, 0.35f + 0.25f * pulse), 18);
        } else if (kind == data::TablePieceKind::SovereignCore) {
            angle = animTimeSec_ * 1.8f;
        }

        gfx.drawSpriteCentered(sprites_shadow_circle_idx, sx + 2.0f * s, sy + 3.0f * s, 0.25f, 1.1f * s, 1.1f * s);
        const int16_t cIdx = data::pieceContentSpriteIdx(kind);
        if (cIdx >= 0) {
            gfx.drawContentSpriteCentered(static_cast<size_t>(cIdx), sx, sy, 0.32f, sc, sc, angle, pal::kWhiteHi, flash * 0.65f);
        } else {
            size_t spriteIdx = sprites_piece_tesla_idx;
            if (kind == data::TablePieceKind::RailBooster) spriteIdx = sprites_piece_booster_idx;
            else if (kind == data::TablePieceKind::ChainSpinner) spriteIdx = sprites_piece_spinner_idx;
            else if (kind == data::TablePieceKind::Sawblade) spriteIdx = sprites_piece_sawblade_idx;
            else if (kind == data::TablePieceKind::GravWell) spriteIdx = sprites_piece_grav_well_idx;
            else if (kind == data::TablePieceKind::CoinMint) spriteIdx = sprites_piece_coin_mint_idx;
            gfx.drawSpriteCentered(spriteIdx, sx, sy, 0.32f, sc, sc, angle, pal::kWhiteHi, flash * 0.65f);
        }
        if (flash > 0.01f) {
            gfx.drawCircleOutline(sx, sy, (12.0f + 4.0f * (1.0f - flash)) * s, std::max(1.0f, 1.5f * s), 0.33f,
                                  alphaColor(glowCol, flash * 0.85f), 16);
        }
    }
}

void GameRenderer::drawBossLayer(const GfxEngine& gfx, const PixelFont& font,
                                 const core::BossSystem* boss, const TopHudInfo& hud,
                                 float boardX, float boardY, float s, float stereoBase) const {
    if (!boss || !boss->isActive()) return;
    const auto cb = hud.colorblind;
    gfx.setStereoOffsetPx(stereoBase * 1.8f);

    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        const auto& mn = boss->minion(i);
        if (!mn.active) continue;
        const float mx = boardX + mn.xPx * s, my = boardY + mn.yPx * s;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, mx + 2.5f * s, my + 3.5f * s, 0.30f, 0.95f * s, 0.95f * s);
        gfx.drawSpriteCentered(sprites_minion_gear_idx, mx, my, 0.50f, s, s, mn.spinRad);
    }

    for (int i = 0; i < core::BossSystem::kMaxHazardOrbs; ++i) {
        const auto& orb = boss->hazardOrb(i);
        if (!orb.active) continue;
        const float ox = boardX + orb.xPx * s, oy = boardY + orb.yPx * s;
        const float p = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f + static_cast<float>(i));
        gfx.drawCircleOutline(ox, oy, (orb.radiusPx + 2.0f + 1.5f * p) * s, std::max(1.0f, 1.4f * s), 0.49f,
                              alphaColor(cbColor(pal::kCrimsonHi, cb), 0.55f + 0.40f * p), 14);
        gfx.drawSpriteCentered(sprites_hazard_orb_idx, ox, oy, 0.50f, s, s, animTimeSec_ * 4.0f);
    }

    if (!boss->hasActiveBossHull()) return;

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
            gfx.drawCircleSolid(px, by - 8.0f * s, 0.51f, 2.4f * s, pal::kOutline);
            gfx.drawCircleSolid(px, by - 8.0f * s, 0.52f, 1.6f * s, pal::kCyanHi);
        }
    }

    if (boss->isIronGateActive()) {
        const float gx = boardX + boss->ironGateXPx() * s, gy = boardY + boss->ironGateYPx() * s;
        gfx.drawLine(gx - 22.0f * s, gy, gx + 22.0f * s, gy, std::max(2.0f, 7.0f * s), 0.48f, pal::kOutline);
        gfx.drawLine(gx - 21.0f * s, gy, gx + 21.0f * s, gy, std::max(1.5f, 4.5f * s), 0.49f, pal::kSteelMid);
        gfx.drawLine(gx - 20.0f * s, gy - 1.0f * s, gx + 20.0f * s, gy - 1.0f * s,
                     std::max(1.0f, 1.6f * s), 0.50f, cbColor(pal::kCrimsonHi, cb));
    }

    const float bx = boardX + boss->xPx() * s, by = boardY + boss->yPx() * s;
    const auto& bdef = boss->def();
    const float baseScale = (bdef.isFinalBoss ? 1.30f : (bdef.isMegaBoss ? 1.22f : 1.0f)) * s;
    const float hitFlash = core::clamp01(boss->hitFlashTimer() / 0.14f);
    const float sc = baseScale * (1.0f + 0.10f * hitFlash);

    if (boss->hasMirrorTwin()) {
        const float mx = boardX + boss->mirrorTwinXPx() * s, my = boardY + boss->mirrorTwinYPx() * s;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, mx + 3.0f * s, my + 5.0f * s, 0.30f, 2.2f * baseScale, 1.8f * baseScale);
        drawBossSpriteIdx(gfx, bdef.spriteKind, mx, my, 0.51f, sc, 0.0f, alphaColor(pal::kCyanHi, 0.72f), 0.38f);
    }

    gfx.drawSpriteCentered(sprites_shadow_circle_idx, bx + 4.0f * s, by + 6.0f * s, 0.30f, 2.6f * baseScale, 2.0f * baseScale);
    if (boss->isSiphoning()) {
        const float p = std::fmod(animTimeSec_ * 2.2f, 1.0f);
        gfx.drawCircleOutline(bx, by, (boss->radiusPx() + 40.0f * (1.0f - p)) * s, std::max(1.0f, 1.8f * s), 0.505f,
                              alphaColor(cbColor(pal::kVioletBright, cb), 0.70f * (1.0f - p)), 24);
    }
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
    if (boss->shieldCritWindowTimer() > 0.0f) {
        const float pulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 18.0f);
        gfx.drawCircleOutline(bx, by, (boss->radiusPx() + 11.0f + 2.0f * pulse) * s, std::max(1.0f, 2.0f * s), 0.515f,
                              alphaColor(pal::kGoldHi, 0.65f + 0.35f * pulse), 20);
        font.draw("CRIT!", bx, by - (boss->radiusPx() + 20.0f) * s, 1, pal::kGoldHi, TextAlign::Center, 0.80f);
    }
    if (boss->shieldPlatesMask() != 0u) {
        const float orbitR = (boss->radiusPx() + 13.0f) * s;
        for (int p = 0; p < 3; ++p) {
            if ((boss->shieldPlatesMask() & (1u << p)) == 0u) continue;
            const float ang = boss->shieldPlateAngle() + static_cast<float>(p) * 2.0943951f;
            const float px = bx + std::cos(ang) * orbitR, py = by + std::sin(ang) * orbitR;
            gfx.drawCircleSolid(px, py, 0.53f, 8.2f * s, pal::kOutline);
            gfx.drawCircleSolid(px, py, 0.54f, 6.4f * s, pal::kGoldHi);
            gfx.drawCircleSolid(px, py, 0.55f, 3.6f * s, pal::kCyanHi);
        }
    }

    const float spawnPulse = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f);
    const bool wave3Overdrive = boss->isMultiWave() && boss->wave() >= 3;
    const u32 tint = (hitFlash > 0.01f) ? pal::kWhiteHi
                   : (boss->isSpawning() ? pal::kCyanBright
                   : (wave3Overdrive ? pal::kCrimson : 0xFFFFFFFFu));
    const float tintBlend = (hitFlash > 0.01f) ? (hitFlash * 0.85f)
                          : (boss->isSpawning() ? (0.30f * spawnPulse)
                          : (wave3Overdrive ? (0.28f + 0.16f * spawnPulse) : 0.0f));
    drawBossSpriteIdx(gfx, bdef.spriteKind, bx, by, 0.52f, sc, 0.0f, tint, tintBlend);

    gfx.setStereoOffsetPx(stereoBase * 3.4f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 76.0f, 6.0f, 248.0f, 22.0f, 6, 0.86f);
    if (hud.equippedPaletteId > 0) {
        const auto& th = data::getThemeCosmetic(hud.equippedPaletteId);
        gfx.drawRectSolid(77.0f, 7.0f, 246.0f, 1.0f, 0.865f, th.primaryAccent);
        gfx.drawRectSolid(77.0f, 26.0f, 246.0f, 1.0f, 0.865f, th.secondaryAccent);
    }
    if (boss->isMultiWave()) {
        font.draw(boss->waveTitle(), 84.0f, 10.0f, 1, wave3Overdrive ? pal::kCrimsonHi : pal::kGoldHi, TextAlign::Left, 0.87f);
        font.drawf(316.0f, 10.0f, 1, boss->isWaveTransition() ? pal::kCyanBright : pal::kGoldHi,
                   TextAlign::Right, 0.87f, "WAVE %d/%d", boss->wave(), boss->maxWaves());
    } else {
        font.draw(bdef.name, 84.0f, 10.0f, 1, bdef.isMegaBoss ? pal::kGoldHi : cbColor(pal::kCrimsonHi, cb), TextAlign::Left, 0.87f);
        const char* tag = boss->isSpawning() ? "ENTRY"
                        : ((boss->stunTimer() > 0.0f) ? "STUN!"
                        : (boss->isTelegraphing() ? "WARN!"
                        : ((boss->shieldCritWindowTimer() > 0.0f) ? "CRIT!"
                        : (bdef.isFinalBoss ? ((boss->stage() >= 3) ? "MELTDOWN!" : ((boss->stage() == 2) ? "STG 2" : "STG 1"))
                        : (boss->isEnraged() ? "RAGE!" : (bdef.isMegaBoss ? "MEGA" : "BOSS"))))));
        font.draw(tag, 316.0f, 10.0f, 1,
                  boss->isSpawning() ? pal::kCyanBright : ((boss->stunTimer() > 0.0f || boss->shieldCritWindowTimer() > 0.0f) ? pal::kGoldHi : pal::kCyanHi),
                  TextAlign::Right, 0.87f);
    }
    drawChargeBar(gfx, 84.0f, 19.0f, 232.0f, 6.0f, boss->hp01(),
                  cbColor(wave3Overdrive ? pal::kCrimsonHi : (bdef.isMegaBoss ? pal::kAmber : pal::kCrimson), cb),
                  pal::kBgDeep, 0.87f);
}

}
