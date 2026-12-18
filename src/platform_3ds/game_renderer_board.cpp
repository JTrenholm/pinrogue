#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>

#include "core/tween.h"
#include "data/constants.h"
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

u32 withAlphaBoard(u32 rgb, float a01) {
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

} // namespace

void GameRenderer::drawTableHardware(const GfxEngine& gfx, const core::PinballWorld& world,
                                     core::ColorblindMode cb, float boardX, float boardY) const {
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

    {
        const float px = boardX + table.centerPostPosPx.x, py = boardY + table.centerPostPosPx.y;
        const float pr = table.centerPostRadiusPx;
        C2D_DrawCircleSolid(px, py, 0.37f, pr + 2.0f, pal::kOutline);
        C2D_DrawCircleSolid(px, py, 0.38f, pr + 0.6f, pal::kBgDeep);
        if (world.isCenterPostRaised()) {
            const float rem = world.centerPostTimer();
            const bool blinkOn = (rem >= 3.0f) || (std::sin(animTimeSec_ * 22.0f) > 0.0f);
            drawPost(px, py, pr, 0.41f, true);
            if (blinkOn) {
                const float p = 0.5f + 0.5f * std::sin(animTimeSec_ * 8.0f);
                gfx.drawCircleOutline(px, py, pr + 2.4f, 1.5f, 0.42f,
                                      withAlphaBoard(pal::kCyanHi, 0.55f + 0.45f * p), 16);
            }
        }
    }

    {
        const float ky = boardY + table.kickbackCenterPx.y;
        const float lx = boardX + 6.5f, rx = boardX + 28.5f;
        gfx.drawLine(lx, ky, lx + 3.0f, ky, 5.0f, 0.39f, pal::kOutline);
        gfx.drawLine(rx - 3.0f, ky, rx, ky, 5.0f, 0.39f, pal::kOutline);
        gfx.drawLine(lx, ky, lx + 2.5f, ky, 3.0f, 0.40f, pal::kSteelMid);
        gfx.drawLine(rx - 2.5f, ky, rx, ky, 3.0f, 0.40f, pal::kSteelMid);
        if (world.isKickbackArmed()) {
            const float p = 0.5f + 0.5f * std::sin(animTimeSec_ * 9.0f);
            gfx.drawLine(lx + 2.0f, ky, rx - 2.0f, ky, 4.2f, 0.41f,
                         withAlphaBoard(pal::kCyanBright, 0.35f + 0.30f * p));
            gfx.drawLine(lx + 2.0f, ky, rx - 2.0f, ky, 1.6f, 0.42f, pal::kCyanHi);
        }
        if (world.kickbackFlashTimer() > 0.0f) {
            const float a = core::clamp01(world.kickbackFlashTimer() / 0.35f);
            const float cx = boardX + table.kickbackCenterPx.x;
            gfx.drawLine(cx, ky, cx, boardY + 256.0f, 5.0f * a + 1.0f, 0.43f,
                         withAlphaBoard(pal::kCyanHi, a * 0.85f));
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

    const u32 lockHi = cbColor((std::sin(animTimeSec_ * 6.0f) > 0.0f) ? pal::kCrimsonHi : pal::kCrimson, cb);
    const u32 lockDark = cbColor(pal::kCrimsonDark, cb);
    for (int i = 0; i < table.holeCount; ++i) {
        if (world.alcoveUnlocked(i)) continue;
        const auto& h = table.holes[i];
        const float ax = boardX + h.gateA.x, ay = boardY + h.gateA.y;
        const float bx = boardX + h.gateB.x, by = boardY + h.gateB.y;
        gfx.drawLine(ax, ay, bx, by, 6.0f, 0.39f, pal::kOutline);
        gfx.drawLine(ax, ay, bx, by, 4.0f, 0.40f, lockDark);
        gfx.drawLine(ax, ay, bx, by, 2.0f, 0.41f, lockHi);
    }
}

void GameRenderer::drawOverheadWireformAndBalls(const GfxEngine& gfx, const core::PinballWorld& world,
                                                float boardX, float boardY) const {
    const auto& ramp = world.table().ramp;
    if (ramp.enabled && ramp.ptCount >= 2) {
        constexpr float kHalfW = 5.4f;
        const float rampLen = data::wireformRampLengthPx(ramp);
        float activeRailU = -1.0f;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const core::BallSnapshot& b = world.ball(i);
            if (b.active && b.onRail) { activeRailU = b.railProgress; break; }
        }

        const float ex = boardX + ramp.entryCenterPx.x, ey = boardY + ramp.entryCenterPx.y;
        gfx.drawLine(ex - 9.0f, ey + 6.0f, ex - 8.0f, ey - 5.0f, 4.0f, 0.60f, pal::kOutline);
        gfx.drawLine(ex + 9.0f, ey + 6.0f, ex + 8.0f, ey - 5.0f, 4.0f, 0.60f, pal::kOutline);
        gfx.drawLine(ex - 8.0f, ey - 5.0f, ex + 8.0f, ey - 5.0f, 5.0f, 0.61f, pal::kOutline);
        gfx.drawLine(ex - 8.0f, ey - 5.0f, ex + 8.0f, ey - 5.0f, 3.0f, 0.62f, pal::kSteelMid);
        gfx.drawLine(ex - 7.0f, ey - 6.0f, ex + 7.0f, ey - 6.0f, 1.4f, 0.63f, pal::kGoldHi);

        const u32 shadowCol = withAlphaBoard(pal::kOutline, 0.42f);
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

            if (activeRailU >= 0.0f && u1 >= activeRailU - 0.28f && u0 <= activeRailU + 0.06f) {
                const float glow = 0.65f + 0.35f * std::sin(animTimeSec_ * 24.0f + u0 * 12.0f);
                const u32 streakCol = withAlphaBoard(pal::kCyanBright, glow * 0.90f);
                gfx.drawLine(x0 + nx, y0 + ny, x1 + nx, y1 + ny, 2.4f, 0.635f, streakCol);
                gfx.drawLine(x0 - nx, y0 - ny, x1 - nx, y1 - ny, 2.4f, 0.635f, streakCol);
            }
        }
    }

    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (!b.active || !b.onRail) continue;
        gfx.drawSpriteCentered(sprites_shadow_circle_idx, boardX + b.xPx + 6.0f, boardY + b.yPx + 8.0f, 0.58f, 1.0f, 1.0f);
        gfx.drawSpriteCentered(ballSpriteForTypeBoard(b.type), boardX + b.xPx, boardY + b.yPx, 0.68f, 1.18f, 1.18f);
    }
}

void GameRenderer::drawTrailsAndWireframes(const GfxEngine& gfx, const core::PinballWorld& world,
                                           bool showWireframes, core::ColorblindMode cb,
                                           float boardX, float boardY) const {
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
                         std::max(1.0f, b.radiusPx * 0.95f * t), z, withAlphaBoard(baseCol, t * t * 0.72f));
        }
    }
    if (!showWireframes) return;

    int alcoveIdx = 0;
    for (const auto& seg : world.wallSegments()) {
        const auto k = static_cast<core::WireKind>(seg.kind);
        if (k == core::WireKind::AlcoveGate) {
            if (!world.alcoveUnlocked(alcoveIdx++)) {
                gfx.drawLine(boardX + seg.x1, boardY + seg.y1, boardX + seg.x2, boardY + seg.y2,
                             2.0f, 0.83f, cbColor(pal::kCrimsonHi, cb));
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
        const u32 col = (k == core::WireKind::Flipper) ? cbColor(pal::kCrimsonHi, cb)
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

} // namespace plat
