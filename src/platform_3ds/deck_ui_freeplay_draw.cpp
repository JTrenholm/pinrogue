#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kFpRowStepY = 36.0f;
constexpr float kFpTopY = 54.0f;
constexpr float kFpBotY = 182.0f;
constexpr float kFpViewH = kFpBotY - kFpTopY;

float maxFreePlayScrollFor(int count) {
    return std::max(0.0f, static_cast<float>(count) * kFpRowStepY - kFpViewH);
}

void drawFpBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
               const char* lbl, size_t panelIdx, u32 col, float depth = 0.72f) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 5, depth);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 8.0f, 1, col, TextAlign::Center, depth + 0.04f);
}

}

void DeckUi::drawFreePlayScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];

    gfx.drawRectSolid(6.0f, 4.0f, 308.0f, 50.0f, 0.65f, pal::kBgDeep);
    gfx.drawRectSolid(6.0f, kFpBotY, 308.0f, 54.0f, 0.65f, pal::kBgDeep);

    char custLbl[20]{}, qrLbl[24]{};
    std::snprintf(custLbl, sizeof(custLbl), "CUSTOM (%d)", customListCount_);
    std::snprintf(qrLbl, sizeof(qrLbl), "SAVED QR (%d)", savedSeedCount_ + customListCount_);
    drawFpBox(gfx, font, 12.0f,  6.0f, 86.0f, 18.0f, "BOARDS 10",
              (freePlayTab_ == 0) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
              (freePlayTab_ == 0) ? pal::kGoldHi : pal::kSteelLight, 0.74f);
    drawFpBox(gfx, font, 101.0f, 6.0f, 92.0f, 18.0f, custLbl,
              (freePlayTab_ == 1) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
              (freePlayTab_ == 1) ? pal::kGoldHi : pal::kSteelLight, 0.74f);
    drawFpBox(gfx, font, 196.0f, 6.0f, 112.0f, 18.0f, qrLbl,
              sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.74f);

    const auto& bdef = data::getStarterBallDef(selectedBall_);
    drawFpBox(gfx, font, 14.0f, 28.0f, 24.0f, 22.0f, "<", sprites_panel_9slice_idx, pal::kCyanHi, 0.74f);
    drawFpBox(gfx, font, 282.0f, 28.0f, 24.0f, 22.0f, ">", sprites_panel_9slice_idx, pal::kCyanHi, 0.74f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 42.0f, 28.0f, 236.0f, 22.0f, 4, 0.72f);
    drawStarterBallIcon(gfx, bdef, 58.0f, 39.0f, 1.0f, 0.78f);
    font.drawf(168.0f, 35.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.78f,
               "BALL:%s  LEG:%d", bdef.name, static_cast<int>(s.legendaryTokens));

    if (freePlayTab_ == 0) {
        for (int i = 0; i < data::kBiomeCount; ++i) {
            const float ry = kFpTopY + static_cast<float>(i) * kFpRowStepY - freePlayScrollY_;
            if (ry + 32.0f < kFpTopY || ry > kFpBotY) continue;
            const auto bid = static_cast<data::BiomeId>(i);
            const bool unl = core::isFreePlayBoardUnlocked(s, bid);
            const int best = static_cast<int>(s.freePlayHighScores[i]);
            const int cost = core::freePlayBoardCost(bid);
            drawNineSlice(gfx, unl ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                          14.0f, ry, 284.0f, 32.0f, 5, 0.44f);
            if (menuCursor_ == i) drawFocusOutline(gfx, 14.0f, ry, 284.0f, 32.0f, 0.60f);
            drawFittedText(font, data::biomeName(bid), 22.0f, ry + 6.0f, 178.0f, 1,
                           unl ? pal::kWhiteHi : pal::kSteelLight, TextAlign::Left, 0.50f);
            font.drawf(22.0f, ry + 18.0f, 1, pal::kCyanHi, TextAlign::Left, 0.50f, "BEST: %d", best);
            if (unl) {
                drawFpBox(gfx, font, 204.0f, ry + 4.0f, 90.0f, 24.0f, "PLAY",
                          sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.50f);
            } else {
                char costLbl[24]{};
                std::snprintf(costLbl, sizeof(costLbl), "LOCK %dL", cost);
                drawFpBox(gfx, font, 204.0f, ry + 4.0f, 90.0f, 24.0f, costLbl,
                          sprites_panel_9slice_idx, (s.legendaryTokens >= cost) ? pal::kAmber : pal::kCrimsonHi, 0.50f);
            }
        }
    } else if (customListCount_ == 0) {
        drawNineSlice(gfx, sprites_panel_9slice_idx, 18.0f, 64.0f, 284.0f, 102.0f, 6, 0.46f);
        font.draw("NO CUSTOM TABLES ON SD", 160.0f, 78.0f, 1, pal::kGoldHi, TextAlign::Center, 0.54f);
        font.draw("BUILD & SHARE VIA VERSION 6 QR", 160.0f, 94.0f, 1, pal::kSteelLight, TextAlign::Center, 0.54f);
        drawFpBox(gfx, font, 56.0f, 112.0f, 208.0f, 34.0f, "OPEN TABLE BUILDER",
                  sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.56f);
    } else {
        for (int i = 0; i < customListCount_; ++i) {
            const float ry = kFpTopY + static_cast<float>(i) * kFpRowStepY - freePlayScrollY_;
            if (ry + 32.0f < kFpTopY || ry > kFpBotY) continue;
            const auto& e = customList_[i];
            drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, ry, 284.0f, 32.0f, 5, 0.44f);
            if (menuCursor_ == i) drawFocusOutline(gfx, 14.0f, ry, 284.0f, 32.0f, 0.60f);
            drawFittedText(font, e.name, 22.0f, ry + 6.0f, 130.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.50f);
            char meta[32]{};
            std::snprintf(meta, sizeof(meta), "%s %dPX",
                          data::biomeShortName(static_cast<data::BiomeId>(e.biomeId)),
                          data::customBoardHeightPx(e.heightMode));
            drawFittedText(font, meta, 22.0f, ry + 18.0f, 130.0f, 1, pal::kCyanHi, TextAlign::Left, 0.50f);
            drawFpBox(gfx, font, 156.0f, ry + 4.0f, 52.0f, 24.0f, "PLAY", sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.50f);
            drawFpBox(gfx, font, 211.0f, ry + 4.0f, 46.0f, 24.0f, "EDIT", sprites_panel_9slice_idx, pal::kCyanHi, 0.50f);
            drawFpBox(gfx, font, 260.0f, ry + 4.0f, 34.0f, 24.0f, "QR",   sprites_panel_9slice_idx, pal::kAmber, 0.50f);
        }
    }

    const int rowCount = (freePlayTab_ == 0) ? data::kBiomeCount : customListCount_;
    const float maxSc = maxFreePlayScrollFor(rowCount);
    const float frac = (maxSc > 0.0f) ? (freePlayScrollY_ / maxSc) : 0.0f;
    gfx.drawRectSolid(301.0f, kFpTopY + 2.0f, 4.0f, kFpViewH - 4.0f, 0.55f, pal::kBgSlate);
    gfx.drawRectSolid(301.0f, kFpTopY + 2.0f + frac * (kFpViewH - 22.0f), 4.0f, 18.0f, 0.58f, pal::kGoldHi);

    if (freePlayTab_ == 1) {
        drawFpBox(gfx, font, 12.0f,  188.0f, 36.0f, 34.0f, "UP",      sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
        drawFpBox(gfx, font, 51.0f,  188.0f, 36.0f, 34.0f, "DN",      sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
        drawFpBox(gfx, font, 90.0f,  188.0f, 72.0f, 34.0f, "+ BUILD", sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.72f);
        drawFpBox(gfx, font, 165.0f, 188.0f, 74.0f, 34.0f, "SCAN QR", sprites_panel_9slice_idx, pal::kAmber, 0.72f);
        drawFpBox(gfx, font, 242.0f, 188.0f, 66.0f, 34.0f, "B:BACK",  sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
    } else {
        drawFpBox(gfx, font, 12.0f,  188.0f, 54.0f, 34.0f, "UP",      sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
        drawFpBox(gfx, font, 70.0f,  188.0f, 54.0f, 34.0f, "DN",      sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
        drawFpBox(gfx, font, 128.0f, 188.0f, 90.0f, 34.0f, "+ BUILD", sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.72f);
        drawFpBox(gfx, font, 222.0f, 188.0f, 86.0f, 34.0f, "B: BACK", sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
    }
}

void DeckUi::drawFreePlayDeck(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState& state) const {
    const auto& r = state.run();
    const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const int best = (!state.isCustomFreePlay() && state.slot() && r.currentBiomeId < core::kMaxFreePlayBoards)
        ? static_cast<int>(state.slot()->freePlayHighScores[r.currentBiomeId]) : 0;

    drawFittedText(font, state.freePlayBoardTitle(), 160.0f, 12.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.65f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 18.0f, 32.0f, 284.0f, 134.0f, 8, 0.45f);
    drawStarterBallIcon(gfx, bdef, 160.0f, 60.0f, 2.0f, 0.56f);

    if (state.isFreePlayGameOver()) {
        font.draw(state.freePlayNewRecord() ? "NEW HIGH SCORE!" : "GAME OVER",
                  160.0f, 84.0f, 1, state.freePlayNewRecord() ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.65f);
        font.drawf(160.0f, 108.0f, 2, pal::kCyanHi, TextAlign::Center, 0.65f, "%d", static_cast<int>(state.freePlayScore()));
        font.draw(builderTestMode_ ? "START: RETURN TO BUILDER" : "FREE PLAY COMPLETE",
                  160.0f, 138.0f, 1, pal::kGoldHi, TextAlign::Center, 0.65f);
        drawFpBox(gfx, font, 14.0f,  184.0f, 142.0f, 36.0f, "BOARDS", sprites_panel_9slice_idx, pal::kCyanHi, 0.70f);
        drawFpBox(gfx, font, 164.0f, 184.0f, 142.0f, 36.0f, "RETRY",  sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.70f);
        if (menuCursor_ == 1) drawFocusOutline(gfx, 14.0f, 184.0f, 142.0f, 36.0f, 0.80f);
        else drawFocusOutline(gfx, 164.0f, 184.0f, 142.0f, 36.0f, 0.80f);
    } else {
        font.draw(builderTestMode_ ? "BUILDER TEST PLAY" : "ARCADE HIGH SCORE",
                  160.0f, 82.0f, 1, pal::kSteelLight, TextAlign::Center, 0.60f);
        font.drawf(160.0f, 102.0f, 2, pal::kCyanBright, TextAlign::Center, 0.65f, "%d", static_cast<int>(state.freePlayScore()));
        if (builderTestMode_) font.draw("START: BACK TO EDITOR", 160.0f, 130.0f, 1, pal::kGoldHi, TextAlign::Center, 0.60f);
        else font.drawf(160.0f, 130.0f, 1, pal::kGoldHi, TextAlign::Center, 0.60f, "BEST: %d", best);
        font.drawf(160.0f, 148.0f, 1, pal::kAmber, TextAlign::Center, 0.60f, "BALLS: %d  (%s)",
                   static_cast<int>(r.prepBallsLeft), bdef.name);
        drawFpBox(gfx, font, 14.0f,  186.0f, 92.0f, 34.0f, "CAM VIEW", sprites_panel_9slice_idx, pal::kCyanHi, 0.70f);
        drawFpBox(gfx, font, 114.0f, 186.0f, 92.0f, 34.0f, "PAUSE",    sprites_panel_9slice_idx, pal::kWhiteHi, 0.70f);
        drawFpBox(gfx, font, 214.0f, 186.0f, 92.0f, 34.0f, "BOARDS",   sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.70f);
    }
}

}
