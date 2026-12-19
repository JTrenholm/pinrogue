#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kFpRowStepY = 36.0f;
constexpr float kFpTopY = 52.0f;
constexpr float kFpBotY = 182.0f;
constexpr float kFpViewH = kFpBotY - kFpTopY;

float maxFreePlayScroll() {
    return std::max(0.0f, static_cast<float>(data::kBiomeCount) * kFpRowStepY - kFpViewH);
}

void drawFpBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
               const char* lbl, size_t panelIdx, u32 col, float depth = 0.72f) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 5, depth);
    font.draw(lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, 1, col, TextAlign::Center, depth + 0.04f);
}

void cycleUnlockedBall(const core::SaveSlot& slot, data::StarterBallId& ball, int dir) {
    const int start = static_cast<int>(ball);
    for (int step = 1; step <= data::kStarterBallCount; ++step) {
        const int idx = (start + dir * step + data::kStarterBallCount * 2) % data::kStarterBallCount;
        if (core::isBallIndexUnlocked(slot, idx)) {
            ball = static_cast<data::StarterBallId>(idx);
            return;
        }
    }
}

} // namespace

void DeckUi::startFreePlayFlow(data::BiomeId biome, core::GameState& state, core::PinballWorld& world,
                               core::BossSystem& boss, core::Rng& rng) {
    if (activeSlotIdx_ >= 0) state.bindSlot(&slots_[activeSlotIdx_], activeSlotIdx_);
    state.beginFreePlay(rng, biome, selectedBall_, world, boss);
    inspectingDeck_ = false;
    enterScreen(AppScreen::InRun);
}

void DeckUi::updateFreePlay(bool touchDown, int tx, int ty, float dtSec, u32 kDown, u32 kHeld,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    (void)kHeld;
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    core::SaveSlot& slot = slots_[activeSlotIdx_];

    if (kDown & KEY_B) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    prevBtn_.x = 14.0f;  prevBtn_.y = 24.0f; prevBtn_.w = 24.0f; prevBtn_.h = 22.0f;
    nextBtn_.x = 282.0f; nextBtn_.y = 24.0f; nextBtn_.w = 24.0f; nextBtn_.h = 22.0f;
    if (prevBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DLEFT)) {
        cycleUnlockedBall(slot, selectedBall_, -1);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DRIGHT)) {
        cycleUnlockedBall(slot, selectedBall_, 1);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    const float maxSc = maxFreePlayScroll();
    menuCursor_ = std::max(0, std::min(data::kBiomeCount - 1, menuCursor_));
    if (kDown & KEY_DUP) {
        menuCursor_ = (menuCursor_ + data::kBiomeCount - 1) % data::kBiomeCount;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        menuCursor_ = (menuCursor_ + 1) % data::kBiomeCount;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    }
    if (kDown & (KEY_DUP | KEY_DDOWN)) {
        const float rowTop = static_cast<float>(menuCursor_) * kFpRowStepY;
        if (rowTop < freePlayScrollY_) freePlayScrollY_ = rowTop;
        if (rowTop + 32.0f > freePlayScrollY_ + kFpViewH) {
            freePlayScrollY_ = std::min(maxSc, rowTop + 32.0f - kFpViewH);
        }
    }

    const bool inList = (tx >= 12 && tx < 304 && ty >= static_cast<int>(kFpTopY) && ty < static_cast<int>(kFpBotY));
    if (touchDown) {
        if (!draggingFreePlay_ && inList) {
            draggingFreePlay_ = true;
            freePlayLastY_ = ty;
        } else if (draggingFreePlay_) {
            const int dy = ty - freePlayLastY_;
            freePlayScrollY_ = std::max(0.0f, std::min(maxSc, freePlayScrollY_ - static_cast<float>(dy)));
            freePlayLastY_ = ty;
        }
    } else {
        draggingFreePlay_ = false;
    }

    auto activateBoard = [&](int i) {
        const auto bid = static_cast<data::BiomeId>(i);
        if (core::isFreePlayBoardUnlocked(slot, bid)) {
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
            startFreePlayFlow(bid, state, world, boss, rng);
        } else {
            const int cost = core::freePlayBoardCost(bid);
            if (slot.legendaryTokens >= cost) {
                slot.legendaryTokens -= cost;
                core::unlockFreePlayBoard(slot, bid);
                core::saveSaveSlot(activeSlotIdx_, slot);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, i, 5});
            }
        }
    };

    if (kDown & KEY_A) { activateBoard(menuCursor_); return; }

    for (int i = 0; i < data::kBiomeCount; ++i) {
        const float ry = kFpTopY + static_cast<float>(i) * kFpRowStepY - freePlayScrollY_;
        if (ry + 32.0f < kFpTopY || ry > kFpBotY) continue;
        TouchButton& btn = (i < 8) ? menuBtns_[i] : offerBtns_[i - 8];
        btn.x = 204.0f; btn.y = ry + 4.0f; btn.w = 90.0f; btn.h = 24.0f;
        if (btn.update(touchDown, tx, ty, dtSec)) {
            menuCursor_ = i;
            activateBoard(i);
            return;
        }
    }

    secondaryBtn_.x = 14.0f; secondaryBtn_.y = 188.0f; secondaryBtn_.w = 66.0f; secondaryBtn_.h = 34.0f;
    primaryBtn_.x = 86.0f; primaryBtn_.y = 188.0f; primaryBtn_.w = 66.0f; primaryBtn_.h = 34.0f;
    backBtn_.x = 160.0f; backBtn_.y = 188.0f; backBtn_.w = 146.0f; backBtn_.h = 34.0f;
    if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
        freePlayScrollY_ = std::max(0.0f, freePlayScrollY_ - kFpRowStepY * 3.0f);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
        freePlayScrollY_ = std::min(maxSc, freePlayScrollY_ + kFpRowStepY * 3.0f);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::drawFreePlayScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];

    gfx.drawRectSolid(6.0f, 6.0f, 308.0f, 46.0f, 0.65f, pal::kBgDeep);
    gfx.drawRectSolid(6.0f, kFpBotY, 308.0f, 52.0f, 0.65f, pal::kBgDeep);

    font.drawf(160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.78f,
               "FREE PLAY ARCADE   LEG:%d", static_cast<int>(s.legendaryTokens));

    const auto& bdef = data::getStarterBallDef(selectedBall_);
    drawFpBox(gfx, font, 14.0f, 24.0f, 24.0f, 22.0f, "<", sprites_panel_9slice_idx, pal::kCyanHi, 0.74f);
    drawFpBox(gfx, font, 282.0f, 24.0f, 24.0f, 22.0f, ">", sprites_panel_9slice_idx, pal::kCyanHi, 0.74f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 42.0f, 24.0f, 236.0f, 22.0f, 4, 0.72f);
    drawStarterBallIcon(gfx, bdef, 58.0f, 35.0f, 1.0f, 0.78f);
    font.drawf(168.0f, 31.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.78f, "BALL: %s", bdef.name);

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
        font.draw(data::biomeName(bid), 22.0f, ry + 6.0f, 1, unl ? pal::kWhiteHi : pal::kSteelLight,
                  TextAlign::Left, 0.50f);
        font.drawf(22.0f, ry + 18.0f, 1, pal::kCyanHi, TextAlign::Left, 0.50f, "BEST: %d", best);
        if (unl) {
            drawFpBox(gfx, font, 204.0f, ry + 4.0f, 90.0f, 24.0f, "PLAY",
                      sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.50f);
        } else {
            char costLbl[18]{};
            std::snprintf(costLbl, sizeof(costLbl), "LOCK %dL", cost);
            drawFpBox(gfx, font, 204.0f, ry + 4.0f, 90.0f, 24.0f, costLbl,
                      sprites_panel_9slice_idx, (s.legendaryTokens >= cost) ? pal::kAmber : pal::kCrimsonHi, 0.50f);
        }
    }

    const float maxSc = maxFreePlayScroll();
    const float frac = (maxSc > 0.0f) ? (freePlayScrollY_ / maxSc) : 0.0f;
    gfx.drawRectSolid(301.0f, kFpTopY + 2.0f, 4.0f, kFpViewH - 4.0f, 0.55f, pal::kBgSlate);
    gfx.drawRectSolid(301.0f, kFpTopY + 2.0f + frac * (kFpViewH - 22.0f), 4.0f, 18.0f, 0.58f, pal::kGoldHi);

    drawFpBox(gfx, font, 14.0f, 188.0f, 66.0f, 34.0f, "UP", sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
    drawFpBox(gfx, font, 86.0f, 188.0f, 66.0f, 34.0f, "DN", sprites_panel_9slice_idx, pal::kCyanHi, 0.72f);
    drawFpBox(gfx, font, 160.0f, 188.0f, 146.0f, 34.0f, "B: BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.72f);
}

void DeckUi::drawFreePlayDeck(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState& state) const {
    const auto& r = state.run();
    const auto bid = static_cast<data::BiomeId>(r.currentBiomeId);
    const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const int best = state.slot() ? static_cast<int>(state.slot()->freePlayHighScores[r.currentBiomeId]) : 0;

    font.draw(data::biomeName(bid), 160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.65f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 18.0f, 32.0f, 284.0f, 134.0f, 8, 0.45f);
    drawStarterBallIcon(gfx, bdef, 160.0f, 60.0f, 2.0f, 0.56f);

    if (state.isFreePlayGameOver()) {
        font.draw(state.freePlayNewRecord() ? "NEW HIGH SCORE!" : "GAME OVER",
                  160.0f, 84.0f, 1, state.freePlayNewRecord() ? pal::kGoldHi : pal::kCrimsonHi,
                  TextAlign::Center, 0.65f);
        font.drawf(160.0f, 108.0f, 2, pal::kCyanHi, TextAlign::Center, 0.65f, "%d", static_cast<int>(state.freePlayScore()));
        font.drawf(160.0f, 138.0f, 1, pal::kGoldHi, TextAlign::Center, 0.65f, "BEST: %d", best);
        drawFpBox(gfx, font, 14.0f, 184.0f, 142.0f, 36.0f, "BOARDS", sprites_panel_9slice_idx, pal::kCyanHi, 0.70f);
        drawFpBox(gfx, font, 164.0f, 184.0f, 142.0f, 36.0f, "RETRY", sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.70f);
        if (menuCursor_ == 1) drawFocusOutline(gfx, 14.0f, 184.0f, 142.0f, 36.0f, 0.80f);
        else drawFocusOutline(gfx, 164.0f, 184.0f, 142.0f, 36.0f, 0.80f);
    } else {
        font.draw("ARCADE HIGH SCORE", 160.0f, 82.0f, 1, pal::kSteelLight, TextAlign::Center, 0.60f);
        font.drawf(160.0f, 102.0f, 2, pal::kCyanBright, TextAlign::Center, 0.65f, "%d", static_cast<int>(state.freePlayScore()));
        font.drawf(160.0f, 130.0f, 1, pal::kGoldHi, TextAlign::Center, 0.60f, "BEST: %d", best);
        font.drawf(160.0f, 148.0f, 1, pal::kAmber, TextAlign::Center, 0.60f, "BALLS: %d  (%s)",
                   static_cast<int>(r.prepBallsLeft), bdef.name);
        wireBtn_.draw(gfx, font, 0.70f);
        pauseBtn_.draw(gfx, font, 0.70f);
        drawFpBox(gfx, font, 214.0f, 186.0f, 92.0f, 34.0f, "BOARDS", sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.70f);
    }
}

} // namespace plat
