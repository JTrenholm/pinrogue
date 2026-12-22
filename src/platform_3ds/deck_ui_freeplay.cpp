#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/constants.h"

namespace plat {
namespace {

constexpr float kFpRowStepY = 36.0f;
constexpr float kFpTopY = 54.0f;
constexpr float kFpBotY = 182.0f;
constexpr float kFpViewH = kFpBotY - kFpTopY;

float maxFreePlayScrollFor(int count) {
    return std::max(0.0f, static_cast<float>(count) * kFpRowStepY - kFpViewH);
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

}

void DeckUi::refreshCustomTablesList() {
    customListCount_ = data::listCustomTableFiles(customList_, kMaxCustomList);
}

void DeckUi::startFreePlayFlow(data::BiomeId biome, core::GameState& state, core::PinballWorld& world,
                               core::BossSystem& boss, core::Rng& rng) {
    if (activeSlotIdx_ >= 0) state.bindSlot(&slots_[activeSlotIdx_], activeSlotIdx_);
    builderTestMode_ = false;
    clearTransientHud();
    visualResetPending_ = true;
    state.beginFreePlay(rng, biome, selectedBall_, world, boss);
    inspectingDeck_ = false;
    enterScreen(AppScreen::InRun);
}

void DeckUi::startCustomFreePlayFlow(const data::CustomTableSpec& spec, bool fromBuilder,
                                     core::GameState& state, core::PinballWorld& world,
                                     core::BossSystem& boss, core::Rng& rng) {
    if (activeSlotIdx_ >= 0) state.bindSlot(&slots_[activeSlotIdx_], activeSlotIdx_);
    builderSpec_ = spec;
    builderTestMode_ = fromBuilder;
    clearTransientHud();
    visualResetPending_ = true;
    state.beginCustomFreePlay(rng, spec, selectedBall_, world, boss);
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

    shopUtilBtns_[0].x = 12.0f;  shopUtilBtns_[0].y = 6.0f; shopUtilBtns_[0].w = 86.0f;  shopUtilBtns_[0].h = 18.0f;
    shopUtilBtns_[1].x = 101.0f; shopUtilBtns_[1].y = 6.0f; shopUtilBtns_[1].w = 92.0f;  shopUtilBtns_[1].h = 18.0f;
    shopUtilBtns_[2].x = 196.0f; shopUtilBtns_[2].y = 6.0f; shopUtilBtns_[2].w = 112.0f; shopUtilBtns_[2].h = 18.0f;

    if (shopUtilBtns_[0].update(touchDown, tx, ty, dtSec) || ((kDown & KEY_L) && freePlayTab_ != 0)) {
        freePlayTab_ = 0; freePlayScrollY_ = 0.0f; menuCursor_ = 0;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0}); return;
    }
    if (shopUtilBtns_[1].update(touchDown, tx, ty, dtSec) || ((kDown & KEY_R) && freePlayTab_ != 1)) {
        freePlayTab_ = 1; freePlayScrollY_ = 0.0f; menuCursor_ = 0; refreshCustomTablesList();
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 1, 0}); return;
    }
    if (shopUtilBtns_[2].update(touchDown, tx, ty, dtSec)) {
        openSavedQrGallery(AppScreen::FreePlay);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 1, 0}); return;
    }
    if (kDown & KEY_X) {
        openTableBuilder(data::makeDefaultCustomTable(), "", 0, world);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
    }

    prevBtn_.x = 14.0f;  prevBtn_.y = 28.0f; prevBtn_.w = 24.0f; prevBtn_.h = 22.0f;
    nextBtn_.x = 282.0f; nextBtn_.y = 28.0f; nextBtn_.w = 24.0f; nextBtn_.h = 22.0f;
    if (prevBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DLEFT)) {
        cycleUnlockedBall(slot, selectedBall_, -1); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DRIGHT)) {
        cycleUnlockedBall(slot, selectedBall_, 1); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
    }

    const int rowCount = (freePlayTab_ == 0) ? data::kBiomeCount : customListCount_;
    const float maxSc = maxFreePlayScrollFor(rowCount);
    if (rowCount > 0) {
        menuCursor_ = std::max(0, std::min(rowCount - 1, menuCursor_));
        if (kDown & KEY_DUP) { menuCursor_ = (menuCursor_ + rowCount - 1) % rowCount; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        else if (kDown & KEY_DDOWN) { menuCursor_ = (menuCursor_ + 1) % rowCount; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        if (kDown & (KEY_DUP | KEY_DDOWN)) {
            const float rowTop = static_cast<float>(menuCursor_) * kFpRowStepY;
            if (rowTop < freePlayScrollY_) freePlayScrollY_ = rowTop;
            if (rowTop + 32.0f > freePlayScrollY_ + kFpViewH) freePlayScrollY_ = std::min(maxSc, rowTop + 32.0f - kFpViewH);
        }
    } else menuCursor_ = 0;

    const bool inList = (tx >= 12 && tx < 304 && ty >= static_cast<int>(kFpTopY) && ty < static_cast<int>(kFpBotY));
    if (touchDown) {
        if (!draggingFreePlay_ && inList) { draggingFreePlay_ = true; freePlayLastY_ = ty; }
        else if (draggingFreePlay_) { freePlayScrollY_ = std::max(0.0f, std::min(maxSc, freePlayScrollY_ - static_cast<float>(ty - freePlayLastY_))); freePlayLastY_ = ty; }
    } else draggingFreePlay_ = false;

    if (freePlayTab_ == 0) {
        auto activateBoard = [&](int i) {
            const auto bid = static_cast<data::BiomeId>(i);
            if (core::isFreePlayBoardUnlocked(slot, bid)) {
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
                startFreePlayFlow(bid, state, world, boss, rng);
            } else {
                const int cost = core::freePlayBoardCost(bid);
                if (slot.legendaryTokens >= cost) {
                    slot.legendaryTokens -= cost; core::unlockFreePlayBoard(slot, bid);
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
            if (btn.update(touchDown, tx, ty, dtSec)) { menuCursor_ = i; activateBoard(i); return; }
        }
    } else if (customListCount_ == 0) {
        offerBtns_[0].x = 56.0f; offerBtns_[0].y = 112.0f; offerBtns_[0].w = 208.0f; offerBtns_[0].h = 34.0f;
        if (offerBtns_[0].update(touchDown, tx, ty, dtSec) || (kDown & KEY_A)) {
            openTableBuilder(data::makeDefaultCustomTable(), "", 0, world);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }
    } else {
        auto playCustom = [&](int idx) {
            data::CustomTableSpec spec{};
            if (data::loadCustomTableFile(customList_[idx].filePath, spec)) {
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, idx, 0});
                startCustomFreePlayFlow(spec, false, state, world, boss, rng);
            }
        };
        auto editCustom = [&](int idx, int mode) {
            data::CustomTableSpec spec{};
            if (data::loadCustomTableFile(customList_[idx].filePath, spec)) {
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, idx, 0});
                openTableBuilder(spec, customList_[idx].filePath, mode, world);
            }
        };
        if (kDown & KEY_A) { playCustom(menuCursor_); return; }
        if (kDown & KEY_Y) { editCustom(menuCursor_, 0); return; }

        int hitAction = -1;
        if (touchDown && inList) {
            for (int i = 0; i < customListCount_; ++i) {
                const float ry = kFpTopY + static_cast<float>(i) * kFpRowStepY - freePlayScrollY_;
                if (ry + 32.0f < kFpTopY || ry > kFpBotY) continue;
                if (ty >= static_cast<int>(ry + 4.0f) && ty < static_cast<int>(ry + 28.0f)) {
                    if (tx >= 156 && tx < 208) { hitAction = i * 3 + 0; break; }
                    if (tx >= 211 && tx < 257) { hitAction = i * 3 + 1; break; }
                    if (tx >= 260 && tx < 294) { hitAction = i * 3 + 2; break; }
                }
            }
        }
        if (touchDown) {
            if (pressedBuilderBtn_ < 0 && hitAction >= 0) pressedBuilderBtn_ = hitAction;
            else if (pressedBuilderBtn_ >= 0 && hitAction != pressedBuilderBtn_) pressedBuilderBtn_ = -1;
        } else if (pressedBuilderBtn_ >= 0) {
            const int idx = pressedBuilderBtn_ / 3, act = pressedBuilderBtn_ % 3;
            pressedBuilderBtn_ = -1;
            if (idx >= 0 && idx < customListCount_) {
                menuCursor_ = idx;
                if (act == 0) { playCustom(idx); return; }
                if (act == 1) { editCustom(idx, 0); return; }
                if (act == 2) { editCustom(idx, 2); return; }
            }
        }
    }

    if (freePlayTab_ == 1) {
        secondaryBtn_.x   = 12.0f;  secondaryBtn_.y   = 188.0f; secondaryBtn_.w   = 36.0f; secondaryBtn_.h   = 34.0f;
        primaryBtn_.x     = 51.0f;  primaryBtn_.y     = 188.0f; primaryBtn_.w     = 36.0f; primaryBtn_.h     = 34.0f;
        devBtn_.x         = 90.0f;  devBtn_.y         = 188.0f; devBtn_.w         = 72.0f; devBtn_.h         = 34.0f;
        shopUtilBtns_[3].x = 165.0f; shopUtilBtns_[3].y = 188.0f; shopUtilBtns_[3].w = 74.0f; shopUtilBtns_[3].h = 34.0f;
        backBtn_.x        = 242.0f; backBtn_.y        = 188.0f; backBtn_.w        = 66.0f; backBtn_.h        = 34.0f;
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            openTableBuilder(data::makeDefaultCustomTable(), "", 0, world);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }
        if (shopUtilBtns_[3].update(touchDown, tx, ty, dtSec)) {
            openQrScanner(AppScreen::FreePlay, true);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }
    } else {
        secondaryBtn_.x = 12.0f;  secondaryBtn_.y = 188.0f; secondaryBtn_.w = 54.0f; secondaryBtn_.h = 34.0f;
        primaryBtn_.x   = 70.0f;  primaryBtn_.y   = 188.0f; primaryBtn_.w   = 54.0f; primaryBtn_.h   = 34.0f;
        devBtn_.x       = 128.0f; devBtn_.y       = 188.0f; devBtn_.w       = 90.0f; devBtn_.h       = 34.0f;
        backBtn_.x      = 222.0f; backBtn_.y      = 188.0f; backBtn_.w      = 86.0f; backBtn_.h      = 34.0f;
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            openTableBuilder(data::makeDefaultCustomTable(), "", 0, world);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }
    }
    if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) { freePlayScrollY_ = std::max(0.0f, freePlayScrollY_ - kFpRowStepY * 3.0f); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }
    if (primaryBtn_.update(touchDown, tx, ty, dtSec))   { freePlayScrollY_ = std::min(maxSc, freePlayScrollY_ + kFpRowStepY * 3.0f); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }
    if (backBtn_.update(touchDown, tx, ty, dtSec))      { enterScreen(AppScreen::MainHub); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }
}

}
