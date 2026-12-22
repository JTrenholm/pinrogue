#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>

#include "core/tween.h"
#include "data/balls_data.h"
#include "data/constants.h"
#include "data/cosmetics_data.h"
#include "biomes2.h"
#include "sprites.h"

namespace plat {
namespace {

size_t ballSpriteForTypeBoard(core::BallType t) {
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

u32 rainbowColorAt(float h01) {
    float h = h01 - std::floor(h01);
    const float sector = h * 6.0f;
    const int i = static_cast<int>(sector) % 6;
    const float f = sector - std::floor(sector);
    constexpr float v = 0.98f;
    constexpr float p = 0.18f;
    const float q = v * (1.0f - 0.82f * f);
    const float t = v * (1.0f - 0.82f * (1.0f - f));
    float r = v, g = t, b = p;
    switch (i) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
    }
    return C2D_Color32(static_cast<u8>(r * 255.0f), static_cast<u8>(g * 255.0f), static_cast<u8>(b * 255.0f), 255);
}

u32 withAlphaBoard(u32 rgb, float a01) {
    const u8 a = static_cast<u8>(std::lround(core::clamp01(a01) * 255.0f));
    return (rgb & 0x00FFFFFFu) | (static_cast<u32>(a) << 24);
}

void drawMetallicRail(const GfxEngine& gfx, float x0, float y0, float x1, float y1,
                      float depth, u32 hiCol, float s) {
    const bool fullCam = (s < 0.78f);
    const u32 edgeHi = (fullCam && hiCol == pal::kSteelLight) ? pal::kGoldHi : hiCol;
    gfx.drawLine(x0, y0, x1, y1, std::max(fullCam ? 2.4f : 1.5f, 5.2f * s), depth, pal::kOutline);
    gfx.drawLine(x0, y0, x1, y1, std::max(fullCam ? 1.6f : 1.0f, 3.2f * s), depth + 0.01f, pal::kSteelMid);
    gfx.drawLine(x0 - 0.6f * s, y0 - 0.6f * s, x1 - 0.6f * s, y1 - 0.6f * s,
                 fullCam ? 1.25f : 1.0f, depth + 0.02f, edgeHi);
}

void drawMetallicRailAlpha(const GfxEngine& gfx, float x0, float y0, float x1, float y1,
                           float depth, u32 hiCol, float alpha, float s) {
    gfx.drawLine(x0, y0, x1, y1, std::max(1.5f, 5.0f * s), depth, withAlphaBoard(pal::kOutline, alpha));
    gfx.drawLine(x0, y0, x1, y1, std::max(1.0f, 3.0f * s), depth + 0.01f, withAlphaBoard(pal::kSteelMid, alpha));
    gfx.drawLine(x0 - 0.6f * s, y0 - 0.6f * s, x1 - 0.6f * s, y1 - 0.6f * s,
                 1.0f, depth + 0.02f, withAlphaBoard(hiCol, alpha));
}

void drawRetractHatchBoard(const GfxEngine& gfx, float cx, float cy, float radiusPx, float r, float s) {
    const float rs = (radiusPx + 1.5f) * s;
    const float a = core::clamp01(0.25f + 0.75f * r);
    gfx.drawCircleSolid(cx, cy, 0.20f, rs + 1.0f * s, withAlphaBoard(pal::kOutline, a));
    gfx.drawCircleSolid(cx, cy, 0.202f, rs, withAlphaBoard(pal::kBgDeep, a));
    gfx.drawCircleOutline(cx, cy, rs - 0.6f * s, std::max(1.0f, s), 0.204f, withAlphaBoard(pal::kSteelDark, a), 16);
    const u32 seamCol = withAlphaBoard(pal::kSteelMid, core::clamp01(r * 0.75f));
    const float inner = rs * 0.70f;
    gfx.drawLine(cx - inner, cy, cx + inner, cy, std::max(1.0f, s), 0.206f, seamCol);
    gfx.drawLine(cx, cy - inner, cx, cy + inner, std::max(1.0f, s), 0.206f, seamCol);
}

void drawPost(const GfxEngine& gfx, float cx, float cy, float r, float depth, bool isBrass, float s, float alpha = 1.0f) {
    const float rs = r * s;
    const u32 outCol = withAlphaBoard(pal::kOutline, alpha);
    const u32 bodyCol = withAlphaBoard(isBrass ? pal::kBrassMid : pal::kSteelMid, alpha);
    const u32 hiCol = withAlphaBoard(isBrass ? pal::kGoldHi : pal::kSteelLight, alpha);
    if (rs <= 3.2f) {
        const float ro = rs + 1.2f * s;
        const float hi = std::max(1.2f, rs * 0.75f);
        gfx.drawRectSolid(cx - ro, cy - ro, ro * 2.0f, ro * 2.0f, depth, outCol);
        gfx.drawRectSolid(cx - rs, cy - rs, rs * 2.0f, rs * 2.0f, depth + 0.01f, bodyCol);
        gfx.drawRectSolid(cx - rs * 0.65f, cy - rs * 0.65f, hi, hi, depth + 0.02f, hiCol);
        return;
    }
    gfx.drawCircleSolid(cx, cy, depth, rs + 1.5f * s, outCol);
    gfx.drawCircleSolid(cx, cy, depth + 0.01f, rs, bodyCol);
    const float hi = std::max(1.4f, rs * 0.70f);
    gfx.drawRectSolid(cx - rs * 0.55f, cy - rs * 0.55f, hi, hi, depth + 0.02f, hiCol);
}

}

void GameRenderer::drawBiomeFloor(const GfxEngine& gfx, data::BiomeId b, int boardH,
                                  float boardX, float boardY, float s) const {
    static constexpr size_t kSprites1[5] = {
        sprites_bg_crypt_idx, sprites_bg_foundry_idx, sprites_bg_casino_idx,
        sprites_bg_void_idx, sprites_bg_cosmic_idx
    };
    static constexpr size_t kSprites2[5] = {
        biomes2_bg_reactor_idx, biomes2_bg_vault_idx, biomes2_bg_warren_idx,
        biomes2_bg_frost_idx, biomes2_bg_furnace_idx
    };
    const float sy = s * (static_cast<float>(boardH) / 380.0f);
    const int idx = static_cast<int>(b);
    if (idx >= 5 && idx < data::kBiomeCount) {
        gfx.drawBiome2Sprite(kSprites2[idx - 5], boardX, boardY, 0.10f, s, sy);
    } else {
        const size_t spr = (idx >= 0 && idx < 5) ? kSprites1[idx] : sprites_bg_crypt_idx;
        gfx.drawSprite(spr, boardX, boardY, 0.10f, s, sy);
    }
}

void GameRenderer::drawTableHardware(const GfxEngine& gfx, const core::PinballWorld& world,
                                     core::ColorblindMode cb, float boardX, float boardY, float s,
                                     bool overdriveBoardActive, uint8_t equippedBumperId) const {
    const data::TableDef& table = world.table();
    const float arenaR = world.arenaRetract01();
    const float lowerGoldY = table.funnelTopYPx - 71.0f;
    if (overdriveBoardActive) {
        const float op = 0.5f + 0.5f * std::sin(animTimeSec_ * 14.0f);
        const u32 railCol = withAlphaBoard((std::sin(animTimeSec_ * 7.0f) > 0.0f) ? pal::kGoldHi : pal::kCyanBright,
                                           0.40f + 0.35f * op);
        gfx.drawLine(boardX + table.leftWallXPx * s, boardY + 56.0f * s,
                     boardX + table.leftWallXPx * s, boardY + table.funnelTopYPx * s,
                     std::max(2.0f, 4.5f * s), 0.195f, railCol);
        gfx.drawLine(boardX + table.rightPlayfieldXPx * s, boardY + 56.0f * s,
                     boardX + table.rightPlayfieldXPx * s, boardY + table.funnelTopYPx * s,
                     std::max(2.0f, 4.5f * s), 0.195f, railCol);
        for (int b = 0; b < world.bumperCount(); ++b) {
            if (world.isBumperRetracting(b) && arenaR > 0.45f) continue;
            const auto& bm = world.bumper(b);
            gfx.drawCircleOutline(boardX + bm.xPx * s, boardY + bm.yPx * s,
                                  (bm.radiusPx + 4.5f + 2.0f * op) * s,
                                  std::max(1.2f, 2.0f * s), 0.475f,
                                  withAlphaBoard(pal::kGoldHi, 0.55f + 0.40f * op), 16);
        }
    }
    for (const auto& seg : world.wallSegments()) {
        const auto wk = static_cast<core::WireKind>(seg.kind);
        if (wk != core::WireKind::Wall && wk != core::WireKind::RetractWall) continue;
        const float x0 = boardX + seg.x1 * s, y0 = boardY + seg.y1 * s;
        const float x1 = boardX + seg.x2 * s, y1 = boardY + seg.y2 * s;
        const bool hiGold = (seg.y1 < 57.0f && seg.y2 < 57.0f) || (seg.y1 > lowerGoldY && seg.y2 > lowerGoldY);
        if (wk == core::WireKind::RetractWall) {
            if (arenaR > 0.01f) {
                gfx.drawLine(x0, y0, x1, y1, std::max(1.0f, 1.8f * s), 0.20f, withAlphaBoard(pal::kSteelMid, 0.22f));
            }
            if (arenaR < 0.95f) {
                drawMetallicRailAlpha(gfx, x0, y0, x1, y1, 0.36f,
                                      hiGold ? pal::kGoldHi : pal::kSteelLight, 1.0f - arenaR, s);
            }
        } else {
            drawMetallicRail(gfx, x0, y0, x1, y1, 0.36f,
                             hiGold ? pal::kGoldHi : pal::kSteelLight, s);
        }
    }

    gfx.drawLine(boardX + table.oneWayGate.a.x * s, boardY + table.oneWayGate.a.y * s,
                 boardX + table.oneWayGate.b.x * s, boardY + table.oneWayGate.b.y * s,
                 std::max(1.2f, 4.0f * s), 0.37f, pal::kOutline);
    gfx.drawLine(boardX + table.oneWayGate.a.x * s, boardY + table.oneWayGate.a.y * s,
                 boardX + table.oneWayGate.b.x * s, boardY + table.oneWayGate.b.y * s,
                 std::max(1.0f, 2.0f * s), 0.38f, pal::kBrassMid);
    drawPost(gfx, boardX + table.oneWayGate.b.x * s, boardY + table.oneWayGate.b.y * s, 2.5f, 0.40f, true, s);

    for (int i = 0; i < table.postCount; ++i) {
        drawPost(gfx, boardX + table.posts[i].posPx.x * s, boardY + table.posts[i].posPx.y * s,
                 table.posts[i].radiusPx, 0.40f, table.posts[i].isBrass, s);
    }
    for (int w = 0; w < table.wallCount; ++w) {
        const bool retrWall = table.walls[w].retractInBoss;
        if (retrWall && arenaR >= 0.95f) continue;
        const float pr = retrWall ? (2.0f * (1.0f - 0.85f * arenaR)) : 2.0f;
        const float pa = retrWall ? (1.0f - arenaR) : 1.0f;
        for (int p = 0; p < table.walls[w].count; ++p) {
            drawPost(gfx, boardX + table.walls[w].pts[p].x * s, boardY + table.walls[w].pts[p].y * s,
                     pr, 0.39f, false, s, pa);
        }
    }
    drawPost(gfx, boardX + table.leftWallXPx * s, boardY + table.funnelTopYPx * s, 2.5f, 0.40f, true, s);
    drawPost(gfx, boardX + table.rightPlayfieldXPx * s, boardY + table.funnelTopYPx * s, 2.5f, 0.40f, true, s);

    {
        const float px = boardX + table.centerPostPosPx.x * s, py = boardY + table.centerPostPosPx.y * s;
        const float pr = table.centerPostRadiusPx;
        gfx.drawCircleSolid(px, py, 0.37f, (pr + 2.0f) * s, pal::kOutline);
        gfx.drawCircleSolid(px, py, 0.38f, (pr + 0.6f) * s, pal::kBgDeep);
        if (world.isCenterPostRaised()) {
            const float rem = world.centerPostTimer();
            const bool blinkOn = (rem >= 3.0f) || (std::sin(animTimeSec_ * 22.0f) > 0.0f);
            drawPost(gfx, px, py, pr, 0.41f, true, s);
            if (blinkOn) {
                const float p = 0.5f + 0.5f * std::sin(animTimeSec_ * 8.0f);
                gfx.drawCircleOutline(px, py, (pr + 2.4f) * s, std::max(1.0f, 1.5f * s), 0.42f,
                                      withAlphaBoard(pal::kCyanHi, 0.55f + 0.45f * p), 16);
            }
        }
    }

    {
        const float ky = boardY + table.kickbackCenterPx.y * s;
        const float lx = boardX + 6.5f * s, rx = boardX + (table.kickbackCenterPx.x + table.kickbackHalfW - 0.5f) * s;
        gfx.drawLine(lx, ky, lx + 3.0f * s, ky, std::max(1.5f, 5.0f * s), 0.39f, pal::kOutline);
        gfx.drawLine(rx - 3.0f * s, ky, rx, ky, std::max(1.5f, 5.0f * s), 0.39f, pal::kOutline);
        gfx.drawLine(lx, ky, lx + 2.5f * s, ky, std::max(1.0f, 3.0f * s), 0.40f, pal::kSteelMid);
        gfx.drawLine(rx - 2.5f * s, ky, rx, ky, std::max(1.0f, 3.0f * s), 0.40f, pal::kSteelMid);
        if (world.isKickbackArmed()) {
            const float p = 0.5f + 0.5f * std::sin(animTimeSec_ * 9.0f);
            gfx.drawLine(lx + 2.0f * s, ky, rx - 2.0f * s, ky, std::max(1.2f, 4.2f * s), 0.41f,
                         withAlphaBoard(pal::kCyanBright, 0.35f + 0.30f * p));
            gfx.drawLine(lx + 2.0f * s, ky, rx - 2.0f * s, ky, std::max(1.0f, 1.6f * s), 0.42f, pal::kCyanHi);
        }
        if (world.kickbackCharges() > 1) {
            const int charges = std::min(3, world.kickbackCharges());
            for (int c = 0; c < charges; ++c) {
                const float py = ky + (static_cast<float>(c - 1) * 5.0f + 1.0f) * s;
                gfx.drawRectSolid(rx + 1.0f * s, py - 1.5f * s, 3.0f * s, 3.0f * s, 0.42f, pal::kCyanHi);
            }
        }
        if (world.kickbackFlashTimer() > 0.0f) {
            const float a = core::clamp01(world.kickbackFlashTimer() / 0.35f);
            const float cx = boardX + table.kickbackCenterPx.x * s;
            const float kbTopY = table.kickbackCenterPx.y - 46.0f;
            gfx.drawLine(cx, ky, cx, boardY + kbTopY * s, std::max(1.0f, (5.0f * a + 1.0f) * s), 0.43f,
                         withAlphaBoard(pal::kCyanHi, a * 0.85f));
        }
    }

    for (int i = 0; i < world.movingObstacleCount(); ++i) {
        const auto& moDef = table.movingObstacles[i];
        const auto& mo = world.movingObstacle(i);
        const bool retr = world.isMovingObstacleRetracting(i) && arenaR > 0.01f;
        const float grooveA = retr ? core::lerp(1.0f, 0.25f, arenaR) : 1.0f;
        const float sx0 = boardX + moDef.startPx.x * s, sy0 = boardY + moDef.startPx.y * s;
        const float sx1 = boardX + moDef.endPx.x * s, sy1 = boardY + moDef.endPx.y * s;
        gfx.drawLine(sx0, sy0, sx1, sy1, std::max(1.5f, 6.0f * s), 0.18f, withAlphaBoard(pal::kOutline, grooveA));
        gfx.drawLine(sx0, sy0, sx1, sy1, std::max(1.0f, 3.0f * s), 0.19f, withAlphaBoard(pal::kBgDeep, grooveA));
        drawPost(gfx, sx0, sy0, 2.5f, 0.21f, false, s, grooveA);
        drawPost(gfx, sx1, sy1, 2.5f, 0.21f, false, s, grooveA);

        const float mx = boardX + mo.xPx * s, my = boardY + mo.yPx * s;
        if (retr) drawRetractHatchBoard(gfx, mx, my, mo.radiusPx, arenaR, s);
        if (retr && arenaR >= 0.95f) continue;
        const float shrink = retr ? (1.0f - 0.85f * arenaR) : 1.0f;
        const float flash = core::clamp01(mo.flashTimer / 0.20f);
        const float ringA = (0.55f + 0.40f * flash) * (retr ? (1.0f - arenaR) : 1.0f);
        gfx.drawCircleOutline(mx, my, (mo.radiusPx + 1.5f) * shrink * s, std::max(1.0f, 1.2f * s), 0.49f,
                              withAlphaBoard(mo.isAmber ? pal::kGoldHi : pal::kCyanHi, ringA), 12);
    }

    for (int i = 0; i < table.dropTargetCount; ++i) {
        const auto& dt = table.dropTargets[i];
        const float tx = -std::sin(dt.angleRad) * dt.halfH, ty = std::cos(dt.angleRad) * dt.halfH;
        const float x0 = boardX + (dt.centerPx.x - tx) * s, y0 = boardY + (dt.centerPx.y - ty) * s;
        const float x1 = boardX + (dt.centerPx.x + tx) * s, y1 = boardY + (dt.centerPx.y + ty) * s;
        if (!world.dropTargetDown(i)) {
            gfx.drawLine(x0, y0, x1, y1, std::max(1.5f, 7.0f * s), 0.39f, pal::kOutline);
            gfx.drawLine(x0, y0, x1, y1, std::max(1.2f, 5.0f * s), 0.40f, pal::kBrassMid);
            gfx.drawLine(x0 + dt.normal.x * 1.2f * s, y0 + dt.normal.y * 1.2f * s,
                         x1 + dt.normal.x * 1.2f * s, y1 + dt.normal.y * 1.2f * s,
                         std::max(1.0f, 2.0f * s), 0.41f, pal::kGoldHi);
        } else {
            gfx.drawLine(x0, y0, x1, y1, std::max(1.2f, 5.0f * s), 0.38f, pal::kOutline);
            gfx.drawLine(x0, y0, x1, y1, std::max(1.0f, 3.0f * s), 0.39f, pal::kBgDeep);
        }
    }

    const u32 lockHi = cbColor((std::sin(animTimeSec_ * 6.0f) > 0.0f) ? pal::kCrimsonHi : pal::kCrimson, cb);
    const u32 lockDark = cbColor(pal::kCrimsonDark, cb);
    for (int i = 0; i < table.holeCount; ++i) {
        if (world.alcoveUnlocked(i)) continue;
        const auto& h = table.holes[i];
        if (std::hypot(h.gateB.x - h.gateA.x, h.gateB.y - h.gateA.y) <= 1.0f) continue;
        const float ax = boardX + h.gateA.x * s, ay = boardY + h.gateA.y * s;
        const float bx = boardX + h.gateB.x * s, by = boardY + h.gateB.y * s;
        gfx.drawLine(ax, ay, bx, by, std::max(1.5f, 6.0f * s), 0.39f, pal::kOutline);
        gfx.drawLine(ax, ay, bx, by, std::max(1.2f, 4.0f * s), 0.40f, lockDark);
        gfx.drawLine(ax, ay, bx, by, std::max(1.0f, 2.0f * s), 0.41f, lockHi);
    }

    const bool useCosBumper = (equippedBumperId > 0 && equippedBumperId < data::kCosmeticsPerCategory && gfx.hasCosmeticsSheet());
    const auto& cosBumper = data::getBumperCosmetic(equippedBumperId);
    for (int i = 0; i < world.movingObstacleCount(); ++i) {
        const auto& mo = world.movingObstacle(i);
        const bool retr = world.isMovingObstacleRetracting(i) && arenaR > 0.01f;
        if (retr && arenaR >= 0.95f) continue;
        const float mx = boardX + mo.xPx * s, my = boardY + mo.yPx * s;
        const float shrink = retr ? (1.0f - 0.85f * arenaR) : 1.0f;
        const float flash = core::clamp01(mo.flashTimer / 0.20f);
        const float msc = (mo.radiusPx / 13.0f) * (1.0f + 0.22f * core::clamp01(mo.recoil01)) * shrink * s;
        const bool lit = mo.flashTimer > 0.0f;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, mx + 3.0f * shrink * s, my + 4.0f * shrink * s,
                               0.30f, 1.35f * msc, 1.35f * msc);
        if (useCosBumper && cosBumper.offSpriteIdx >= 0 && cosBumper.onSpriteIdx >= 0) {
            gfx.drawCosmeticSpriteCentered(static_cast<size_t>(lit ? cosBumper.onSpriteIdx : cosBumper.offSpriteIdx),
                                           mx, my, 0.48f, msc, msc, 0.0f, mo.isAmber ? pal::kGoldHi : pal::kCyanHi, flash * 0.65f);
        } else {
            const size_t spr = mo.isAmber ? (lit ? sprites_bumper_amber_on_idx : sprites_bumper_amber_off_idx)
                                          : (lit ? sprites_bumper_cyan_on_idx : sprites_bumper_cyan_off_idx);
            gfx.drawSpriteCentered(spr, mx, my, 0.48f, msc, msc, 0.0f, mo.isAmber ? pal::kGoldHi : pal::kCyanHi, flash * 0.65f);
        }
    }
}

void GameRenderer::drawOverheadWireformAndBalls(const GfxEngine& gfx, const core::PinballWorld& world,
                                                float boardX, float boardY, float s,
                                                int16_t primaryBallContentIdx, bool isGildedBall,
                                                float stereoBase) const {
    gfx.setStereoOffsetPx(0.0f);
    const auto& table = world.table();
    for (int r = 0; r < table.rampCount && r < data::kMaxRamps; ++r) {
        const auto& ramp = table.ramps[r];
        if (!ramp.enabled || ramp.ptCount < 2) continue;
        const float halfW = 5.4f * s;
        const float rampLen = data::wireformRampLengthPx(ramp);
        float activeRailU = -1.0f;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const core::BallSnapshot& b = world.ball(i);
            if (b.active && b.onRail && b.activeRampIdx == r) { activeRailU = b.railProgress; break; }
        }

        const float ex = boardX + ramp.entryCenterPx.x * s, ey = boardY + ramp.entryCenterPx.y * s;
        gfx.drawLine(ex - 9.0f * s, ey + 6.0f * s, ex - 8.0f * s, ey - 5.0f * s, std::max(1.2f, 4.0f * s), 0.60f, pal::kOutline);
        gfx.drawLine(ex + 9.0f * s, ey + 6.0f * s, ex + 8.0f * s, ey - 5.0f * s, std::max(1.2f, 4.0f * s), 0.60f, pal::kOutline);
        gfx.drawLine(ex - 8.0f * s, ey - 5.0f * s, ex + 8.0f * s, ey - 5.0f * s, std::max(1.5f, 5.0f * s), 0.61f, pal::kOutline);
        gfx.drawLine(ex - 8.0f * s, ey - 5.0f * s, ex + 8.0f * s, ey - 5.0f * s, std::max(1.0f, 3.0f * s), 0.62f, pal::kSteelMid);
        gfx.drawLine(ex - 7.0f * s, ey - 6.0f * s, ex + 7.0f * s, ey - 6.0f * s, std::max(1.0f, 1.4f * s), 0.63f, pal::kGoldHi);

        const u32 shadowCol = withAlphaBoard(pal::kOutline, 0.42f);
        float accumLen = 0.0f;
        for (int i = 0; i + 1 < ramp.ptCount; ++i) {
            const float x0 = boardX + ramp.pts[i].x * s, y0 = boardY + ramp.pts[i].y * s;
            const float x1 = boardX + ramp.pts[i + 1].x * s, y1 = boardY + ramp.pts[i + 1].y * s;
            const float worldSegLen = std::max(0.001f, std::hypot(ramp.pts[i + 1].x - ramp.pts[i].x,
                                                                  ramp.pts[i + 1].y - ramp.pts[i].y));
            const float dx = x1 - x0, dy = y1 - y0;
            const float segLen = std::max(0.001f, std::hypot(dx, dy));
            const float nx = (-dy / segLen) * halfW, ny = (dx / segLen) * halfW;
            const float u0 = accumLen / rampLen;
            accumLen += worldSegLen;
            const float u1 = accumLen / rampLen;

            if (i == 1 || i == 3 || i == 5 || i == 7 || i == 8) {
                const float ax = x0 + 5.5f * s, ay = y0 + 9.5f * s;
                const float ro = 2.4f * s, ri = 1.4f * s;
                gfx.drawRectSolid(ax - ro, ay - ro, ro * 2.0f, ro * 2.0f, 0.54f, pal::kOutline);
                gfx.drawRectSolid(ax - ri, ay - ri, ri * 2.0f, ri * 2.0f, 0.55f, pal::kBrassDark);
                gfx.drawLine(x0, y0, ax, ay, std::max(1.0f, 2.6f * s), 0.57f, pal::kOutline);
                gfx.drawLine(x0, y0, ax, ay, std::max(1.0f, 1.4f * s), 0.58f, pal::kSteelDark);
            }

            gfx.drawLine(x0 + 7.0f * s, y0 + 10.0f * s, x1 + 7.0f * s, y1 + 10.0f * s,
                         std::max(2.0f, 10.0f * s), 0.56f, shadowCol);
            gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, std::max(1.2f, 3.4f * s), 0.61f, pal::kOutline);
            gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, std::max(1.2f, 3.4f * s), 0.61f, pal::kOutline);
            gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, std::max(1.0f, 2.0f * s), 0.615f, pal::kSteelDark);
            gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, std::max(1.0f, 2.0f * s), 0.615f, pal::kSteelDark);
            gfx.drawLine(x0 + nx - 0.7f * s, y0 + ny - 0.7f * s, x1 + nx - 0.7f * s, y1 + ny - 0.7f * s,
                         std::max(1.0f, 1.3f * s), 0.625f, pal::kGoldHi);
            gfx.drawLine(x0 - nx - 0.7f * s, y0 - ny - 0.7f * s, x1 - nx - 0.7f * s, y1 - ny - 0.7f * s,
                         std::max(1.0f, 1.3f * s), 0.625f, pal::kSteelLight);
            if (i > 0) {
                gfx.drawLine(x0 - nx, y0 - ny, x0 + nx, y0 + ny, std::max(1.0f, 2.2f * s), 0.605f, pal::kOutline);
                gfx.drawLine(x0 - nx, y0 - ny, x0 + nx, y0 + ny, std::max(1.0f, 1.3f * s), 0.61f, pal::kBrassMid);
            }
            const float mx = 0.5f * (x0 + x1), my = 0.5f * (y0 + y1);
            gfx.drawLine(mx - nx, my - ny, mx + nx, my + ny, std::max(1.0f, 1.2f * s), 0.605f, pal::kBrassDark);

            if (activeRailU >= 0.0f && u1 >= activeRailU - 0.28f && u0 <= activeRailU + 0.06f) {
                const float glow = 0.65f + 0.35f * std::sin(animTimeSec_ * 24.0f + u0 * 12.0f);
                const u32 streakCol = withAlphaBoard(pal::kCyanBright, glow * 0.90f);
                gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, std::max(1.0f, 2.4f * s), 0.635f, streakCol);
                gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, std::max(1.0f, 2.4f * s), 0.635f, streakCol);
            }
        }
    }

    gfx.setStereoOffsetPx(stereoBase * 1.8f);
    const float railBallSc = (s < 0.78f) ? (1.28f * s) : (1.18f * s);
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || !b.onRail) continue;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + (b.xPx + 6.0f) * s,
                               boardY + (b.yPx + 8.0f) * s, 0.58f, s, s);
        const bool hasOverride = (b.visualStarterBallId != 0xFFu);
        const int16_t useContentIdx = hasOverride ? b.visualContentSpriteIdx : primaryBallContentIdx;
        const bool useGilded = hasOverride
            ? (b.visualStarterBallId == static_cast<uint8_t>(data::StarterBallId::Gilded))
            : isGildedBall;
        const core::BallType useType = hasOverride
            ? static_cast<core::BallType>(data::getStarterBallDef(static_cast<data::StarterBallId>(b.visualStarterBallId)).visualBallType)
            : b.type;
        if (b.type != core::BallType::Mini && useContentIdx >= 0) {
            gfx.drawContentSpriteCentered(static_cast<size_t>(useContentIdx), boardX + b.xPx * s,
                                          boardY + b.yPx * s, 0.68f, railBallSc, railBallSc);
        } else {
            const size_t spr = (b.type != core::BallType::Mini && useGilded) ? sprites_ball_gold_idx : ballSpriteForTypeBoard(useType);
            gfx.drawSpriteCentered(spr, boardX + b.xPx * s, boardY + b.yPx * s, 0.68f, railBallSc, railBallSc);
        }
    }
}

void GameRenderer::drawTrailsAndWireframes(const GfxEngine& gfx, const core::PinballWorld& world,
                                           bool showWireframes, core::ColorblindMode cb,
                                           float boardX, float boardY, float scale,
                                           bool ignitionActive, uint8_t equippedTrailId,
                                           float stereoBase) const {
    gfx.setStereoOffsetPx(stereoBase * 1.8f);
    const bool useCosTrail = (equippedTrailId > 0 && equippedTrailId < data::kCosmeticsPerCategory);
    const auto& cosTrail = data::getTrailCosmetic(equippedTrailId);
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || b.captured || b.trailCount < 2) continue;
        const u32 defaultCol = b.rescuing ? pal::kCyanBright
                             : (ignitionActive ? ((i & 1) ? pal::kGoldHi : pal::kCrimsonHi) : trailColorForType(b.type));
        const float z = b.onRail ? 0.65f : 0.52f;
        for (int s = 0; s < b.trailCount - 1; ++s) {
            const data::Vec2 p0 = b.trailPointNewestFirst(s), p1 = b.trailPointNewestFirst(s + 1);
            const float dx = p1.x - p0.x, dy = p1.y - p0.y;
            if (dx * dx + dy * dy > 48.0f * 48.0f) break;
            const float t = 1.0f - static_cast<float>(s) / static_cast<float>(b.trailCount);
            u32 segCol = defaultCol;
            if (!b.rescuing && useCosTrail) {
                if (cosTrail.rainbow) {
                    segCol = rainbowColorAt(animTimeSec_ * 1.4f + static_cast<float>(s) * 0.14f);
                } else {
                    segCol = (s < b.trailCount / 2) ? cosTrail.primaryColor : cosTrail.secondaryColor;
                }
            }
            gfx.drawLine(boardX + p0.x * scale, boardY + p0.y * scale,
                         boardX + p1.x * scale, boardY + p1.y * scale,
                         std::max(1.0f, b.radiusPx * 0.95f * t * scale), z, withAlphaBoard(segCol, t * t * 0.72f));
        }
        if (ignitionActive && b.inPlayfield && !b.onRail) {
            const float fp = 0.5f + 0.5f * std::sin(animTimeSec_ * 20.0f + static_cast<float>(i));
            gfx.drawCircleOutline(boardX + b.xPx * scale, boardY + b.yPx * scale,
                                  (b.radiusPx + 2.5f + 1.5f * fp) * scale,
                                  std::max(1.2f, 1.8f * scale), 0.534f,
                                  withAlphaBoard(pal::kAmber, 0.55f + 0.40f * fp), 12);
        }
    }
    gfx.setStereoOffsetPx(0.0f);
    if (!showWireframes) return;

    const bool arenaHidden = world.arenaRetract01() >= 0.45f;
    int alcoveIdx = 0;
    for (const auto& seg : world.wallSegments()) {
        const auto k = static_cast<core::WireKind>(seg.kind);
        if (k == core::WireKind::RetractWall && arenaHidden) continue;
        if (k == core::WireKind::AlcoveGate) {
            if (!world.alcoveUnlocked(alcoveIdx++)) {
                gfx.drawLine(boardX + seg.x1 * scale, boardY + seg.y1 * scale,
                             boardX + seg.x2 * scale, boardY + seg.y2 * scale,
                             std::max(1.0f, 2.0f * scale), 0.83f, cbColor(pal::kCrimsonHi, cb));
            }
            continue;
        }
        const bool isGate = (k == core::WireKind::OneWayGate);
        gfx.drawLine(boardX + seg.x1 * scale, boardY + seg.y1 * scale,
                     boardX + seg.x2 * scale, boardY + seg.y2 * scale,
                     isGate ? 1.5f : 1.0f, 0.82f, isGate ? pal::kAmber : pal::kCyanHi);
    }
    int bumperWireIdx = 0;
    int gearWireIdx = 0;
    int movingWireIdx = 0;
    for (const auto& c : world.circleFixtures()) {
        const auto k = static_cast<core::WireKind>(c.kind);
        if (k == core::WireKind::Bumper) {
            if (world.isBumperRetracting(bumperWireIdx++) && arenaHidden) continue;
        } else if (k == core::WireKind::GearHazard) {
            if (world.isGearRetracting(gearWireIdx++) && arenaHidden) continue;
        } else if (k == core::WireKind::MovingObstacle) {
            if (world.isMovingObstacleRetracting(movingWireIdx++) && arenaHidden) continue;
        }
        const bool isPost = (k == core::WireKind::Post);
        const u32 col = (k == core::WireKind::Bumper) ? pal::kGoldHi
                      : ((k == core::WireKind::Ball || isPost) ? pal::kWhiteHi
                      : ((k == core::WireKind::GearHazard) ? pal::kAmber
                      : ((k == core::WireKind::MovingObstacle) ? cbColor(pal::kCrimsonHi, cb)
                      : ((k == core::WireKind::Hole || k == core::WireKind::WarpPortal) ? pal::kVioletHi : pal::kAmber))));
        gfx.drawCircleOutline(boardX + c.x * scale, boardY + c.y * scale, c.radius * scale,
                              isPost ? 1.5f : 1.0f, 0.82f, col, 16);
    }
    const data::TableDef& tbl = world.table();
    for (int i = 0; i < world.movingObstacleCount(); ++i) {
        if (world.isMovingObstacleRetracting(i) && arenaHidden) continue;
        const auto& moDef = tbl.movingObstacles[i];
        const auto& mo = world.movingObstacle(i);
        gfx.drawLine(boardX + moDef.startPx.x * scale, boardY + moDef.startPx.y * scale,
                     boardX + moDef.endPx.x * scale, boardY + moDef.endPx.y * scale,
                     1.0f, 0.81f, cbColor(pal::kCrimson, cb));
        gfx.drawCircleOutline(boardX + mo.xPx * scale, boardY + mo.yPx * scale,
                              mo.radiusPx * scale, 1.4f, 0.83f, cbColor(pal::kCrimsonHi, cb), 16);
    }
    for (int i = 0; i < tbl.socketCount; ++i) {
        const float sx = boardX + tbl.sockets[i].x * scale;
        const float sy = boardY + tbl.sockets[i].y * scale;
        gfx.drawCircleOutline(sx, sy, 11.0f * scale, 1.2f, 0.82f, pal::kCyanBright, 16);
        gfx.drawLine(sx - 5.0f * scale, sy, sx + 5.0f * scale, sy, 1.0f, 0.82f, pal::kGoldHi);
        gfx.drawLine(sx, sy - 5.0f * scale, sx, sy + 5.0f * scale, 1.0f, 0.82f, pal::kGoldHi);
    }
    int dropIdx = 0;
    for (const auto& poly : world.polygonFixtures()) {
        if (poly.count < 2) continue;
        const auto k = static_cast<core::WireKind>(poly.kind);
        if (k == core::WireKind::DropTarget && world.dropTargetDown(dropIdx++)) continue;
        const u32 col = (k == core::WireKind::Flipper) ? cbColor(pal::kCrimsonHi, cb)
                      : ((k == core::WireKind::Spinner) ? pal::kVioletBright
                      : ((k == core::WireKind::RampEntry) ? pal::kCyanBright
                      : ((k == core::WireKind::Rollover) ? pal::kCyanHi : pal::kGoldHi)));
        for (int v = 0; v < poly.count; ++v) {
            const data::Vec2& a = poly.verts[v], &b = poly.verts[(v + 1) % poly.count];
            gfx.drawLine(boardX + a.x * scale, boardY + a.y * scale,
                         boardX + b.x * scale, boardY + b.y * scale, 1.2f, 0.83f, col);
        }
    }

    for (int i = 0; i < tbl.postCount; ++i) {
        const float px = boardX + tbl.posts[i].posPx.x * scale;
        const float py = boardY + tbl.posts[i].posPx.y * scale;
        const float pr = std::max(2.2f, tbl.posts[i].radiusPx) * scale;
        gfx.drawCircleSolid(px, py, 0.835f, pr, pal::kGoldHi);
        gfx.drawCircleOutline(px, py, pr + 0.8f * scale, 1.2f, 0.84f, pal::kWhiteHi, 12);
    }

    for (int w = 0; w < tbl.wallCount; ++w) {
        if (tbl.walls[w].retractInBoss && arenaHidden) continue;
        for (int p = 0; p < tbl.walls[w].count; ++p) {
            gfx.drawCircleSolid(boardX + tbl.walls[w].pts[p].x * scale,
                                boardY + tbl.walls[w].pts[p].y * scale,
                                0.832f, std::max(1.5f, 2.0f * scale), pal::kCyanHi);
        }
    }
    gfx.drawCircleSolid(boardX + tbl.leftWallXPx * scale, boardY + tbl.funnelTopYPx * scale, 0.835f, 2.4f * scale, pal::kGoldHi);
    gfx.drawCircleSolid(boardX + tbl.rightPlayfieldXPx * scale, boardY + tbl.funnelTopYPx * scale, 0.835f, 2.4f * scale, pal::kGoldHi);

    for (int r = 0; r < tbl.rampCount && r < data::kMaxRamps; ++r) {
        if (!tbl.ramps[r].enabled) continue;
        for (int p = 0; p + 1 < tbl.ramps[r].ptCount; ++p) {
            gfx.drawLine(boardX + tbl.ramps[r].pts[p].x * scale, boardY + tbl.ramps[r].pts[p].y * scale,
                         boardX + tbl.ramps[r].pts[p + 1].x * scale, boardY + tbl.ramps[r].pts[p + 1].y * scale,
                         1.0f, 0.815f, withAlphaBoard(pal::kAmber, 0.70f));
        }
    }

    for (int i = 0; i < world.flipperCount(); ++i) {
        const auto& fl = world.flipper(i);
        gfx.drawCircleSolid(boardX + fl.pivotXPx * scale, boardY + fl.pivotYPx * scale,
                            0.84f, 2.6f * scale, pal::kWhiteHi);
    }

    gfx.drawCircleOutline(boardX + tbl.centerPostPosPx.x * scale, boardY + tbl.centerPostPosPx.y * scale,
                          tbl.centerPostRadiusPx * scale, world.isCenterPostRaised() ? 1.6f : 1.0f,
                          0.835f, world.isCenterPostRaised() ? pal::kGoldHi : pal::kSteelLight, 16);

    {
        const u32 kbCol = world.isKickbackArmed() ? pal::kCyanBright : pal::kSteelLight;
        const float x0 = boardX + (tbl.kickbackCenterPx.x - tbl.kickbackHalfW) * scale;
        const float x1 = boardX + (tbl.kickbackCenterPx.x + tbl.kickbackHalfW) * scale;
        const float y0 = boardY + (tbl.kickbackCenterPx.y - tbl.kickbackHalfH) * scale;
        const float y1 = boardY + (tbl.kickbackCenterPx.y + tbl.kickbackHalfH) * scale;
        gfx.drawLine(x0, y0, x1, y0, 1.2f, 0.83f, kbCol);
        gfx.drawLine(x1, y0, x1, y1, 1.2f, 0.83f, kbCol);
        gfx.drawLine(x1, y1, x0, y1, 1.2f, 0.83f, kbCol);
        gfx.drawLine(x0, y1, x0, y0, 1.2f, 0.83f, kbCol);
    }

    gfx.drawLine(boardX + tbl.drainLeftXPx * scale, boardY + tbl.drainYPx * scale,
                 boardX + tbl.drainRightXPx * scale, boardY + tbl.drainYPx * scale,
                 1.5f, 0.83f, cbColor(pal::kCrimsonHi, cb));
}

}
