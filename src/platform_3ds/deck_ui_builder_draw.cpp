#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kCanvBoxX = 8.0f;
constexpr float kCanvBoxY = 24.0f;
constexpr float kCanvBoxW = 132.0f;
constexpr float kCanvBoxH = 206.0f;
constexpr const char kNameKeys[37] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

struct CanvasMap { float ox = 0.0f, oy = 0.0f, s = 0.45f; int boardH = 380; };

CanvasMap makeCanvasMap(uint8_t heightMode) {
    CanvasMap m{};
    m.boardH = data::customBoardHeightPx(heightMode);
    m.s = std::min((kCanvBoxW - 6.0f) / 260.0f, (kCanvBoxH - 6.0f) / static_cast<float>(m.boardH));
    m.ox = kCanvBoxX + (kCanvBoxW - 260.0f * m.s) * 0.5f;
    m.oy = kCanvBoxY + (kCanvBoxH - static_cast<float>(m.boardH) * m.s) * 0.5f;
    return m;
}

void drawBldBtn(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                const char* lbl, size_t panelIdx, u32 col, float depth = 0.52f) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 4, depth);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 6.0f, 1, col, TextAlign::Center, depth + 0.04f);
}

struct RectBtn { int id; float x, y, w, h; };

constexpr RectBtn kToolBtns[19] = {
    { 0, 146.0f,  24.0f, 80.0f, 21.0f }, { 1, 230.0f,  24.0f, 80.0f, 21.0f },
    { 2, 146.0f,  48.0f, 80.0f, 21.0f }, { 3, 230.0f,  48.0f, 80.0f, 21.0f },
    { 4, 146.0f,  72.0f, 80.0f, 21.0f }, { 5, 230.0f,  72.0f, 80.0f, 21.0f },
    { 6, 146.0f,  96.0f, 80.0f, 21.0f }, { 7, 230.0f,  96.0f, 80.0f, 21.0f },
    { 8,  146.0f, 123.0f, 80.0f, 20.0f }, { 9,  230.0f, 123.0f, 80.0f, 20.0f },
    { 10, 146.0f, 146.0f, 52.0f, 20.0f }, { 11, 202.0f, 146.0f, 52.0f, 20.0f }, { 18, 258.0f, 146.0f, 52.0f, 20.0f },
    { 12, 146.0f, 173.0f, 52.0f, 26.0f }, { 13, 202.0f, 173.0f, 52.0f, 26.0f }, { 14, 258.0f, 173.0f, 52.0f, 26.0f },
    { 15, 146.0f, 204.0f, 52.0f, 26.0f }, { 16, 202.0f, 204.0f, 52.0f, 26.0f }, { 17, 258.0f, 204.0f, 52.0f, 26.0f }
};

const char* builderHoleLabel(uint8_t kind) {
    switch (static_cast<data::HoleKind>(kind)) {
        case data::HoleKind::Shop:       return "LOOT";
        case data::HoleKind::Multiball:  return "LOCK";
        case data::HoleKind::Overcharge: return "BOOST";
        case data::HoleKind::Bounty:     return "BOUNTY";
        case data::HoleKind::Warp:       return "WARP";
        case data::HoleKind::Secret:     return "VAULT";
        default:                         return "LOOT";
    }
}

u32 builderHoleColor(uint8_t kind) {
    switch (static_cast<data::HoleKind>(kind)) {
        case data::HoleKind::Shop:       return pal::kGoldHi;
        case data::HoleKind::Multiball:  return pal::kVioletBright;
        case data::HoleKind::Overcharge: return pal::kCyanBright;
        case data::HoleKind::Bounty:     return pal::kAmber;
        case data::HoleKind::Warp:       return pal::kCyanHi;
        case data::HoleKind::Secret:     return pal::kVioletHi;
        default:                         return pal::kGoldHi;
    }
}

}

void DeckUi::drawTableBuilderScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (builderMode_ == 1) {
        font.draw("RENAME CUSTOM TABLE", 160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 20.0f, 24.0f, 280.0f, 24.0f, 5, 0.50f);
        char nameDisp[20]{};
        std::snprintf(nameDisp, sizeof(nameDisp), "%s_", builderSpec_.name);
        font.draw(nameDisp, 160.0f, 32.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        for (int k = 0; k < 36; ++k) {
            const float kx = 8.0f + static_cast<float>(k % 9) * 34.0f;
            const float ky = 56.0f + static_cast<float>(k / 9) * 26.0f;
            const bool pr = (builderNameKey_ == k);
            drawNineSlice(gfx, pr ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, kx, ky, 31.0f, 23.0f, 4, 0.50f);
            char lbl[2] = { kNameKeys[k], '\0' };
            font.draw(lbl, kx + 15.5f, ky + 7.5f, 1, pr ? pal::kGoldHi : pal::kWhiteHi, TextAlign::Center, 0.85f);
        }
        drawBldBtn(gfx, font, 14.0f,  166.0f, 68.0f, 26.0f, "SPACE", sprites_panel_9slice_idx, pal::kCyanHi);
        drawBldBtn(gfx, font, 88.0f,  166.0f, 68.0f, 26.0f, "BKSP",  sprites_panel_9slice_idx, pal::kAmber);
        drawBldBtn(gfx, font, 162.0f, 166.0f, 68.0f, 26.0f, "CLEAR", sprites_panel_9slice_idx, pal::kCrimsonHi);
        drawBldBtn(gfx, font, 236.0f, 166.0f, 70.0f, 26.0f, "DONE",  sprites_panel_gold_9slice_idx, pal::kGoldHi);
        font.draw("MAX 12 CHARS  (B: DONE)", 160.0f, 206.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);
        return;
    }

    if (builderMode_ == 2) {
        char hdr[44]{};
        std::snprintf(hdr, sizeof(hdr), "QR STUDIO: %s", builderSpec_.name);
        drawFittedText(font, hdr, 160.0f, 10.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        drawFittedText(font, builderMsg_[0] ? builderMsg_
                       : (builderVal_.ok() ? "CLEARANCE OK - READY TO SHARE" : builderVal_.firstIssue),
                       160.0f, 24.0f, 296.0f, 1, builderVal_.ok() ? pal::kCyanBright : pal::kCrimsonHi, TextAlign::Center, 0.85f);
        drawNineSlice(gfx, sprites_panel_9slice_idx, 12.0f, 40.0f, 156.0f, 184.0f, 5, 0.45f);
        if (builderQrReady_) drawQrCode(gfx, builderQr_, 90.0f, 118.0f, 144.0f, 0.56f);
        char meta[32]{};
        std::snprintf(meta, sizeof(meta), "%u BYTES  %dX%d QR",
                      static_cast<unsigned>(builderBinBytes_), builderQr_.size, builderQr_.size);
        drawFittedText(font, meta, 90.0f, 202.0f, 146.0f, 1, pal::kGoldHi, TextAlign::Center, 0.72f);
        drawBldBtn(gfx, font, 176.0f, 44.0f,  130.0f, 30.0f, "SAVE .PNTBL", sprites_panel_gold_9slice_idx, pal::kGoldHi);
        drawBldBtn(gfx, font, 176.0f, 80.0f,  130.0f, 30.0f, builderBmpSaved_ ? "BMP SAVED!" : "EXPORT .BMP",
                   builderBmpSaved_ ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                   builderBmpSaved_ ? pal::kCyanBright : pal::kAmber);
        drawBldBtn(gfx, font, 176.0f, 116.0f, 130.0f, 30.0f, "START: TEST", sprites_panel_9slice_idx, pal::kCyanBright);
        drawBldBtn(gfx, font, 176.0f, 152.0f, 130.0f, 30.0f, "DELETE FILE",
                   sprites_panel_9slice_idx, (builderFilePath_[0] != '\0') ? pal::kCrimsonHi : pal::kSteelMid);
        drawBldBtn(gfx, font, 176.0f, 188.0f, 130.0f, 32.0f, "B: EDITOR", sprites_panel_9slice_idx, pal::kWhiteHi);
        return;
    }

    char topBar[80]{};
    if (builderMsg_[0] != '\0') std::snprintf(topBar, sizeof(topBar), "%s | %s", builderSpec_.name, builderMsg_);
    else if (!builderVal_.ok()) std::snprintf(topBar, sizeof(topBar), "PINCH(%d): %s", builderVal_.issueCount, builderVal_.firstIssue);
    else std::snprintf(topBar, sizeof(topBar), "%s  OK (%uB)", builderSpec_.name, static_cast<unsigned>(builderBinBytes_));
    drawFittedText(font, topBar, 160.0f, 8.0f, 304.0f, 1, builderVal_.ok() ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);

    drawNineSlice(gfx, sprites_panel_9slice_idx, kCanvBoxX, kCanvBoxY, kCanvBoxW, kCanvBoxH, 4, 0.44f);
    const CanvasMap cm = makeCanvasMap(builderSpec_.heightMode);
    auto sx = [&](float x) { return cm.ox + x * cm.s; };
    auto sy = [&](float y) { return cm.oy + y * cm.s; };
    const float bh = static_cast<float>(cm.boardH), dy = bh - 380.0f;

    gfx.drawRectSolid(sx(6.0f), sy(56.0f), 226.0f * cm.s, (bh - 56.0f) * cm.s, 0.46f, pal::kBgDeep);
    gfx.drawLine(sx(6.0f), sy(56.0f), sx(6.0f), sy(326.0f + dy), 1.5f, 0.49f, pal::kSteelLight);
    gfx.drawLine(sx(6.0f), sy(326.0f + dy), sx(92.0f), sy(378.0f + dy), 1.5f, 0.49f, pal::kSteelLight);
    gfx.drawLine(sx(232.0f), sy(56.0f), sx(232.0f), sy(326.0f + dy), 1.5f, 0.49f, pal::kSteelLight);
    gfx.drawLine(sx(232.0f), sy(326.0f + dy), sx(146.0f), sy(378.0f + dy), 1.5f, 0.49f, pal::kSteelLight);
    gfx.drawLine(sx(254.0f), sy(56.0f), sx(254.0f), sy(354.0f + dy), 1.0f, 0.48f, pal::kSteelMid);
    const data::CubicBezier dome{ {6.0f, 56.0f}, {6.0f, -12.0f}, {254.0f, -12.0f}, {254.0f, 56.0f}, 12 };
    for (int i = 0; i < 12; ++i) {
        const auto a = data::evalCubicBezier(dome, static_cast<float>(i) / 12.0f);
        const auto b = data::evalCubicBezier(dome, static_cast<float>(i + 1) / 12.0f);
        gfx.drawLine(sx(a.x), sy(a.y), sx(b.x), sy(b.y), 1.2f, 0.49f, pal::kSteelLight);
    }
    gfx.drawLine(sx(70.0f), sy(336.0f + dy), sx(108.0f), sy(354.0f + dy), 2.2f, 0.50f, pal::kCyanBright);
    gfx.drawLine(sx(168.0f), sy(336.0f + dy), sx(130.0f), sy(354.0f + dy), 2.2f, 0.50f, pal::kAmber);
    if ((builderSpec_.flags & data::kCustomFlagLeftPkt) != 0u) gfx.drawCircleOutline(sx(44.0f), sy(79.0f), 8.5f * cm.s, 1.4f, 0.52f, builderHoleColor(builderSpec_.leftPocketKind), 12);
    if ((builderSpec_.flags & data::kCustomFlagRightPkt) != 0u) gfx.drawCircleOutline(sx(194.0f), sy(79.0f), 8.5f * cm.s, 1.4f, 0.52f, builderHoleColor(builderSpec_.rightPocketKind), 12);

    for (int i = 0; i < builderSpec_.socketCount; ++i)
        gfx.drawCircleOutline(sx(builderSpec_.sockets[i].x), sy(builderSpec_.sockets[i].yHalf * 2.0f), 8.0f * cm.s, 1.2f, 0.52f, pal::kVioletHi, 12);
    for (int i = 0; i < builderSpec_.wallCount; ++i)
        gfx.drawLine(sx(builderSpec_.walls[i].x0), sy(builderSpec_.walls[i].y0Half * 2.0f), sx(builderSpec_.walls[i].x1), sy(builderSpec_.walls[i].y1Half * 2.0f), 2.0f, 0.54f, pal::kWhiteHi);
    for (int i = 0; i < builderSpec_.dropCount; ++i) {
        const float cx = sx(builderSpec_.drops[i].x), cy = sy(builderSpec_.drops[i].yHalf * 2.0f);
        if (builderSpec_.drops[i].orient == 2u) gfx.drawLine(cx - 4.0f, cy, cx + 4.0f, cy, 2.2f, 0.55f, pal::kGoldHi);
        else gfx.drawLine(cx, cy - 4.0f, cx, cy + 4.0f, 2.2f, 0.55f, pal::kGoldHi);
    }
    for (int i = 0; i < builderSpec_.bumperCount; ++i)
        gfx.drawCircleOutline(sx(builderSpec_.bumpers[i].x), sy(builderSpec_.bumpers[i].yHalf * 2.0f), 13.0f * cm.s, 1.6f, 0.56f, builderSpec_.bumpers[i].isAmber ? pal::kAmber : pal::kCyanBright, 14);
    for (int i = 0; i < builderSpec_.gearCount; ++i)
        gfx.drawCircleOutline(sx(builderSpec_.gears[i].x), sy(builderSpec_.gears[i].yHalf * 2.0f), 13.0f * cm.s, 1.6f, 0.56f, builderSpec_.gears[i].cw ? pal::kGoldHi : pal::kCrimsonHi, 14);
    for (int i = 0; i < builderSpec_.moverCount; ++i) {
        const auto& mv = builderSpec_.movers[i];
        gfx.drawLine(sx(mv.x0), sy(mv.y0Half * 2.0f), sx(mv.x1), sy(mv.y1Half * 2.0f), 1.8f, 0.56f, pal::kCrimsonHi);
        gfx.drawCircleOutline(sx(mv.x0), sy(mv.y0Half * 2.0f), 9.0f * cm.s, 1.0f, 0.56f, pal::kAmber, 10);
        gfx.drawCircleOutline(sx(mv.x1), sy(mv.y1Half * 2.0f), 9.0f * cm.s, 1.0f, 0.56f, pal::kAmber, 10);
    }
    if ((builderSpec_.flags & data::kCustomFlagWarpPair) != 0u) {
        const float ax = sx(builderSpec_.warpAX), ay = sy(builderSpec_.warpAYHalf * 2.0f);
        const float bx = sx(builderSpec_.warpBX), by = sy(builderSpec_.warpBYHalf * 2.0f);
        gfx.drawLine(ax, ay, bx, by, 1.0f, 0.53f, pal::kVioletBright);
        gfx.drawCircleOutline(ax, ay, 11.0f * cm.s, 1.5f, 0.57f, pal::kVioletBright, 12);
        gfx.drawCircleOutline(bx, by, 11.0f * cm.s, 1.5f, 0.57f, pal::kCyanBright, 12);
    }
    if (builderHasAnchor_) gfx.drawCircleOutline(sx(builderAnchorX_), sy(builderAnchorYHalf_ * 2.0f), 5.0f, 1.5f, 0.62f, pal::kCyanBright, 12);

    const float pulse = 0.5f + 0.5f * std::sin(builderAnimSec_ * 8.0f);
    for (int i = 0; i < builderVal_.warnCount; ++i)
        gfx.drawCircleOutline(sx(builderVal_.warnPts[i].x), sy(builderVal_.warnPts[i].y), (10.0f + 3.0f * pulse) * cm.s, 1.8f, 0.65f, pal::kCrimsonHi, 14);

    char lbls[19][18]{};
    std::snprintf(lbls[0], 18, "BUMP %d/5", static_cast<int>(builderSpec_.bumperCount));
    std::snprintf(lbls[1], 18, "GEAR %d/3", static_cast<int>(builderSpec_.gearCount));
    std::snprintf(lbls[2], 18, "MOVE %d/2", static_cast<int>(builderSpec_.moverCount));
    std::snprintf(lbls[3], 18, "DROP %d/3", static_cast<int>(builderSpec_.dropCount));
    std::snprintf(lbls[4], 18, "WALL %d/6", static_cast<int>(builderSpec_.wallCount));
    std::snprintf(lbls[5], 18, "SOCK %d/6", static_cast<int>(builderSpec_.socketCount));
    std::snprintf(lbls[6], 18, (builderSpec_.flags & data::kCustomFlagWarpPair) ? "WARP: ON" : "WARP:OFF");
    std::snprintf(lbls[7], 18, "ERASE");
    std::snprintf(lbls[8], 18, "%s", data::biomeShortName(static_cast<data::BiomeId>(builderSpec_.biomeId)));
    std::snprintf(lbls[9], 18, "H:%dPX", data::customBoardHeightPx(builderSpec_.heightMode));
    const uint8_t rMask = builderSpec_.flags & static_cast<uint8_t>(data::kCustomFlagLeftRamp | data::kCustomFlagRightRamp);
    std::snprintf(lbls[10], 18, "RMP:%s", (rMask == (data::kCustomFlagLeftRamp | data::kCustomFlagRightRamp)) ? "L+R" : ((rMask == data::kCustomFlagLeftRamp) ? "L" : ((rMask == data::kCustomFlagRightRamp) ? "R" : "NO")));
    const bool lpOn = (builderSpec_.flags & data::kCustomFlagLeftPkt) != 0u;
    const bool rpOn = (builderSpec_.flags & data::kCustomFlagRightPkt) != 0u;
    std::snprintf(lbls[11], 18, "L:%s", lpOn ? builderHoleLabel(builderSpec_.leftPocketKind) : "OFF");
    std::snprintf(lbls[18], 18, "R:%s", rpOn ? builderHoleLabel(builderSpec_.rightPocketKind) : "OFF");
    std::snprintf(lbls[12], 18, "NAME"); std::snprintf(lbls[13], 18, "CLEAR"); std::snprintf(lbls[14], 18, "QR");
    std::snprintf(lbls[15], 18, "SAVE"); std::snprintf(lbls[16], 18, "TEST");  std::snprintf(lbls[17], 18, "EXIT");

    for (const auto& b : kToolBtns) {
        const bool selTool = (b.id < 8 && b.id == builderTool_);
        const size_t pan = (selTool || b.id == 16) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
        u32 col = pal::kWhiteHi;
        if (b.id == 7) col = pal::kCrimsonHi;
        else if (selTool || b.id == 15 || b.id == 16) col = pal::kGoldHi;
        else if (b.id == 11) col = lpOn ? builderHoleColor(builderSpec_.leftPocketKind) : pal::kSteelMid;
        else if (b.id == 18) col = rpOn ? builderHoleColor(builderSpec_.rightPocketKind) : pal::kSteelMid;
        else if (b.id >= 8 && b.id <= 10) col = pal::kCyanHi;
        else if (b.id == 14) col = pal::kAmber;
        else if (b.id == 17) col = pal::kSteelLight;
        drawBldBtn(gfx, font, b.x, b.y, b.w, b.h, lbls[b.id], pan, col, 0.52f);
        if (selTool) drawFocusOutline(gfx, b.x, b.y, b.w, b.h, 0.78f);
    }
}

void DeckUi::drawBuilderTopOverlay(const GfxEngine& gfx, const PixelFont& font,
                                   const core::PinballWorld& world) const {
    const float s = static_cast<float>(cfg::kViewportHeightPx) / static_cast<float>(world.table().boardH);
    const float boardX = static_cast<float>(cfg::kViewportXStartPx) +
                         (static_cast<float>(cfg::kViewportWidthPx) - static_cast<float>(cfg::kBoardWidthPx) * s) * 0.5f;
    const float pulse = 0.5f + 0.5f * std::sin(builderAnimSec_ * 8.0f);

    for (int i = 0; i < builderVal_.warnCount; ++i) {
        const float px = boardX + builderVal_.warnPts[i].x * s;
        const float py = builderVal_.warnPts[i].y * s;
        gfx.drawCircleOutline(px, py, (13.0f + 4.0f * pulse) * s, 2.0f, 0.86f, pal::kCrimsonHi, 20);
        gfx.drawCircleOutline(px, py, (8.0f + 2.0f * (1.0f - pulse)) * s, 1.2f, 0.87f, pal::kGoldHi, 14);
    }
    if (builderHasAnchor_) {
        gfx.drawCircleOutline(boardX + static_cast<float>(builderAnchorX_) * s,
                              static_cast<float>(builderAnchorYHalf_) * 2.0f * s,
                              (10.0f + 3.0f * pulse) * s, 1.8f, 0.87f, pal::kCyanBright, 16);
    }

    drawNineSlice(gfx, builderVal_.ok() ? sprites_panel_9slice_idx : sprites_panel_gold_9slice_idx, 64.0f, 4.0f, 272.0f, 18.0f, 4, 0.90f);
    char banner[80]{};
    if (builderVal_.ok()) std::snprintf(banner, sizeof(banner), "BUILDER: %s (START:TEST)", builderSpec_.name);
    else std::snprintf(banner, sizeof(banner), "PINCH (%d): %s", builderVal_.issueCount, builderVal_.firstIssue);
    drawFittedText(font, banner, 200.0f, 9.0f, 260.0f, 1, builderVal_.ok() ? pal::kCyanBright : pal::kCrimsonHi, TextAlign::Center, 0.94f);
}

}
