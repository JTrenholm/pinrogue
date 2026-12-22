#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "core/challenge_system.h"
#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr const char kNameKeys[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";

void drawTouchBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                  const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 6, 0.50f);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 10.0f, 1, col, TextAlign::Center, 0.85f);
}

}

void DeckUi::updateTitleAndName(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                                core::GameState& state, core::EventBus& bus, DeckActions& act) {
    if (screen_ == AppScreen::Title) {
        if (kDown & KEY_DUP) {
            menuCursor_ = (menuCursor_ <= 0) ? 3 : ((menuCursor_ >= 3) ? 2 : menuCursor_ - 1);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        } else if (kDown & KEY_DDOWN) {
            menuCursor_ = (menuCursor_ >= 3) ? 0 : menuCursor_ + 1;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        } else if ((kDown & (KEY_DLEFT | KEY_DRIGHT)) && menuCursor_ >= 3) {
            menuCursor_ = (menuCursor_ == 3) ? 4 : 3;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        }

        auto activateSlot = [&](int i) {
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
            if (slots_[i].occupied) {
                activeSlotIdx_ = i;
                state.bindSlot(&slots_[i], i);
                selectedModeFlags_ = 0;
                selectedBall_ = slots_[i].run.active
                    ? static_cast<data::StarterBallId>(slots_[i].run.starterBallId)
                    : data::StarterBallId::Steel;
                enterScreen(AppScreen::MainHub);
            } else {
                pendingSlotIdx_ = i;
                std::memset(nameBuf_, 0, sizeof(nameBuf_));
                nameLen_ = 0;
                enterScreen(AppScreen::NamePicker);
            }
        };

        for (int i = 0; i < core::kMaxSaveSlots; ++i) {
            menuBtns_[i].x = 14.0f;
            menuBtns_[i].y = 38.0f + static_cast<float>(i) * 50.0f;
            menuBtns_[i].w = 292.0f;
            menuBtns_[i].h = 44.0f;
            if (menuBtns_[i].update(touchDown, tx, ty, dtSec)) { activateSlot(i); return; }
        }

        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 190.0f; secondaryBtn_.w = 142.0f; secondaryBtn_.h = 34.0f;
        primaryBtn_.x = 164.0f; primaryBtn_.y = 190.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 34.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec) || ((kDown & KEY_A) && menuCursor_ == 3)) {
            settingsReturn_ = AppScreen::Title;
            enterScreen(AppScreen::Settings);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        if (primaryBtn_.update(touchDown, tx, ty, dtSec) || ((kDown & KEY_A) && menuCursor_ == 4)) {
            act.exitApp = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        if ((kDown & KEY_A) && menuCursor_ >= 0 && menuCursor_ < core::kMaxSaveSlots) {
            activateSlot(menuCursor_);
        }
        return;
    }

    if (kDown & KEY_DLEFT) {
        if (menuCursor_ < 27) menuCursor_ = (menuCursor_ / 9) * 9 + ((menuCursor_ % 9 + 8) % 9);
        else if (menuCursor_ < 30) menuCursor_ = 27 + ((menuCursor_ - 27 + 2) % 3);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    } else if (kDown & KEY_DRIGHT) {
        if (menuCursor_ < 27) menuCursor_ = (menuCursor_ / 9) * 9 + ((menuCursor_ % 9 + 1) % 9);
        else if (menuCursor_ < 30) menuCursor_ = 27 + ((menuCursor_ - 27 + 1) % 3);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    } else if (kDown & KEY_DUP) {
        if (menuCursor_ == 30) menuCursor_ = 29;
        else if (menuCursor_ >= 27) menuCursor_ = 18 + (menuCursor_ - 27) * 3;
        else if (menuCursor_ >= 9) menuCursor_ -= 9;
        else menuCursor_ = 30;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        if (menuCursor_ < 18) menuCursor_ += 9;
        else if (menuCursor_ < 27) menuCursor_ = (menuCursor_ < 21) ? 27 : ((menuCursor_ < 24) ? 28 : 29);
        else if (menuCursor_ < 30) menuCursor_ = 30;
        else menuCursor_ = 0;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    }

    auto pushChar = [&](char ch) {
        if (nameLen_ < 12 && !(ch == ' ' && nameLen_ == 0)) {
            nameBuf_[nameLen_++] = ch;
            nameBuf_[nameLen_] = '\0';
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    };
    auto commitName = [&]() {
        core::initNewProfile(slots_[pendingSlotIdx_], nameLen_ > 0 ? nameBuf_ : "ROGUE");
        core::saveSaveSlot(pendingSlotIdx_, slots_[pendingSlotIdx_]);
        activeSlotIdx_ = pendingSlotIdx_;
        state.bindSlot(&slots_[activeSlotIdx_], activeSlotIdx_);
        selectedModeFlags_ = 0;
        selectedBall_ = data::StarterBallId::Steel;
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::CardCast, 0.0f, 0.0f, 1.0f, 0, 0});
    };

    if (kDown & KEY_B) {
        if (nameLen_ > 0) {
            nameBuf_[--nameLen_] = '\0';
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        } else {
            enterScreen(AppScreen::Title);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }
    if (kDown & KEY_A) {
        if (menuCursor_ < 27) pushChar(kNameKeys[menuCursor_]);
        else if (menuCursor_ == 27 && nameLen_ > 0) { nameBuf_[--nameLen_] = '\0'; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }
        else if (menuCursor_ == 28) { nameLen_ = 0; nameBuf_[0] = '\0'; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }
        else if (menuCursor_ == 29) { commitName(); return; }
        else if (menuCursor_ == 30) { enterScreen(AppScreen::Title); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return; }
    }

    int hitKey = -1;
    if (touchDown) {
        for (int k = 0; k < 27; ++k) {
            const int r = k / 9, c = k % 9;
            const int kx = 17 + c * 32, ky = 56 + r * 30;
            if (tx >= kx && tx < kx + 29 && ty >= ky && ty < ky + 26) { hitKey = k; break; }
        }
    }
    if (touchDown) {
        if (pressedKeyIdx_ < 0 && hitKey >= 0) pressedKeyIdx_ = hitKey;
        else if (pressedKeyIdx_ >= 0 && hitKey != pressedKeyIdx_) pressedKeyIdx_ = -1;
    } else if (pressedKeyIdx_ >= 0) {
        const char ch = kNameKeys[pressedKeyIdx_];
        menuCursor_ = pressedKeyIdx_;
        pressedKeyIdx_ = -1;
        pushChar(ch);
    }

    menuBtns_[0].x = 14.0f; menuBtns_[0].y = 154.0f; menuBtns_[0].w = 70.0f; menuBtns_[0].h = 30.0f;
    menuBtns_[1].x = 90.0f; menuBtns_[1].y = 154.0f; menuBtns_[1].w = 70.0f; menuBtns_[1].h = 30.0f;
    if (menuBtns_[0].update(touchDown, tx, ty, dtSec)) {
        if (nameLen_ > 0) nameBuf_[--nameLen_] = '\0';
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    if (menuBtns_[1].update(touchDown, tx, ty, dtSec)) {
        nameLen_ = 0; nameBuf_[0] = '\0';
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    primaryBtn_.x = 166.0f; primaryBtn_.y = 154.0f; primaryBtn_.w = 140.0f; primaryBtn_.h = 30.0f;
    if (primaryBtn_.update(touchDown, tx, ty, dtSec)) { commitName(); return; }
    secondaryBtn_.x = 14.0f; secondaryBtn_.y = 192.0f; secondaryBtn_.w = 292.0f; secondaryBtn_.h = 32.0f;
    if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::Title);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::updateMainHub(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                           core::GameState& state, core::PinballWorld& world,
                           core::BossSystem& boss, core::EventBus& bus, core::Rng& rng, DeckActions& act) {
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    const core::SaveSlot& slot = slots_[activeSlotIdx_];
    const bool hasActive = (slot.run.active != 0);

    menuCursor_ = std::max(0, std::min(11, menuCursor_));
    if (!hasActive && menuCursor_ == 1) menuCursor_ = 0;

    if (kDown & KEY_DLEFT) {
        if (menuCursor_ >= 8) menuCursor_ = 8 + ((menuCursor_ - 8 + 3) % 4);
        else if (menuCursor_ >= 2 || hasActive) menuCursor_ ^= 1;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DRIGHT) {
        if (menuCursor_ >= 8) menuCursor_ = 8 + ((menuCursor_ - 8 + 1) % 4);
        else if (menuCursor_ >= 2 || hasActive) menuCursor_ ^= 1;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        if (menuCursor_ < 6) menuCursor_ += 2;
        else if (menuCursor_ == 6) menuCursor_ = 8;
        else if (menuCursor_ == 7) menuCursor_ = 10;
        else menuCursor_ = (menuCursor_ == 11 && hasActive) ? 1 : 0;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DUP) {
        if (menuCursor_ <= 1) menuCursor_ = (menuCursor_ == 1) ? 11 : 8;
        else if (menuCursor_ < 8) {
            menuCursor_ -= 2;
            if (!hasActive && menuCursor_ == 1) menuCursor_ = 0;
        } else if (menuCursor_ <= 9) menuCursor_ = 6;
        else menuCursor_ = 7;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    }

    if (kDown & KEY_B) {
        enterScreen(AppScreen::Title);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    const bool pressA = (kDown & KEY_A) != 0;

    auto launchSelectedMode = [&]() {
        if (selectedModeFlags_ == core::kModeFlagDaily) {
            startDailyRunFlow(core::currentLocalYmd(), state, world, boss, bus, rng);
        } else if (selectedModeFlags_ == core::kModeFlagSeeded) {
            seedReturnScreen_ = AppScreen::MainHub;
            enterScreen(AppScreen::SeedMenu);
        } else if (slot.tutorialDone == 0) {
            tutorialReturn_ = AppScreen::InRun;
            tutorialPage_ = 0;
            enterScreen(AppScreen::Tutorial);
        } else {
            startNewRunFlow(state, world, boss, rng);
        }
    };

    menuBtns_[0].x = 14.0f; menuBtns_[0].y = 36.0f; menuBtns_[0].w = hasActive ? 142.0f : 292.0f; menuBtns_[0].h = 34.0f;
    if (menuBtns_[0].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 0)) {
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        if (hasActive) {
            boss.reset();
            state.resumeFromSave(world, boss, rng);
            enterScreen(AppScreen::InRun);
        } else {
            launchSelectedMode();
        }
        return;
    }

    if (hasActive) {
        menuBtns_[1].x = 164.0f; menuBtns_[1].y = 36.0f; menuBtns_[1].w = 142.0f; menuBtns_[1].h = 34.0f;
        if (menuBtns_[1].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 1)) {
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            launchSelectedMode();
            return;
        }
    }

    menuBtns_[6].x = 14.0f; menuBtns_[6].y = 75.0f; menuBtns_[6].w = 142.0f; menuBtns_[6].h = 28.0f;
    if (menuBtns_[6].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 2)) {
        if (selectedModeFlags_ == 0) {
            if (slot.hardModeUnlocked) selectedModeFlags_ = 1;
            else if (slot.infiniteModeUnlocked) selectedModeFlags_ = 2;
            else selectedModeFlags_ = core::kModeFlagDaily;
        } else if (selectedModeFlags_ == 1) {
            selectedModeFlags_ = slot.infiniteModeUnlocked ? 2 : core::kModeFlagDaily;
        } else if (selectedModeFlags_ == 2) {
            selectedModeFlags_ = core::kModeFlagDaily;
        } else if (selectedModeFlags_ == core::kModeFlagDaily) {
            selectedModeFlags_ = core::kModeFlagSeeded;
        } else {
            selectedModeFlags_ = 0;
        }
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, selectedModeFlags_, 0});
        return;
    }

    primaryBtn_.x = 164.0f; primaryBtn_.y = 75.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 28.0f;
    if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 3)) {
        core::SaveSlot& mutSlot = slots_[activeSlotIdx_];
        if (mutSlot.freePlayUnlocked) {
            freePlayScrollY_ = 0.0f; draggingFreePlay_ = false;
            enterScreen(AppScreen::FreePlay);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        } else if (mutSlot.legendaryTokens >= core::kFreePlayUnlockTokens) {
            mutSlot.legendaryTokens -= core::kFreePlayUnlockTokens;
            mutSlot.freePlayUnlocked = 1;
            core::saveSaveSlot(activeSlotIdx_, mutSlot);
            freePlayScrollY_ = 0.0f; draggingFreePlay_ = false;
            enterScreen(AppScreen::FreePlay);
            bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 5});
        }
        return;
    }

    menuBtns_[2].x = 14.0f;  menuBtns_[2].y = 109.0f; menuBtns_[2].w = 142.0f; menuBtns_[2].h = 34.0f;
    menuBtns_[3].x = 164.0f; menuBtns_[3].y = 109.0f; menuBtns_[3].w = 142.0f; menuBtns_[3].h = 34.0f;
    menuBtns_[4].x = 14.0f;  menuBtns_[4].y = 149.0f; menuBtns_[4].w = 142.0f; menuBtns_[4].h = 34.0f;
    menuBtns_[7].x = 164.0f; menuBtns_[7].y = 149.0f; menuBtns_[7].w = 142.0f; menuBtns_[7].h = 34.0f;
    devBtn_.x = 14.0f;       devBtn_.y = 189.0f;      devBtn_.w = 78.0f;       devBtn_.h = 32.0f;
    menuBtns_[5].x = 96.0f;  menuBtns_[5].y = 189.0f; menuBtns_[5].w = 74.0f;  menuBtns_[5].h = 32.0f;
    backBtn_.x = 174.0f;     backBtn_.y = 189.0f;     backBtn_.w = 74.0f;      backBtn_.h = 32.0f;
    secondaryBtn_.x = 252.0f; secondaryBtn_.y = 189.0f; secondaryBtn_.w = 54.0f; secondaryBtn_.h = 32.0f;

    if (menuBtns_[2].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 4)) {
        ballBrowseIdx_ = data::starterBallBrowseSlot(selectedBall_);
        enterScreen(AppScreen::BallSelect);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (menuBtns_[3].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 5)) {
        metaTab_ = 0; metaPoolPage_ = 0;
        enterScreen(AppScreen::MetaShop);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (menuBtns_[4].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 6)) {
        codexTab_ = 0; codexCursor_ = 0; codexScrollIdx_ = 0;
        enterScreen(AppScreen::Codex);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (menuBtns_[7].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 7)) {
        logbookTab_ = 0; logbookScrollY_ = 0.0f; draggingLogbook_ = false;
        enterScreen(AppScreen::Logbook);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (devBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 8)) {
        openSavedQrGallery(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 1, 0});
    } else if (menuBtns_[5].update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 9)) {
        settingsReturn_ = AppScreen::MainHub;
        enterScreen(AppScreen::Settings);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (backBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 10)) {
        enterScreen(AppScreen::Title);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (secondaryBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 11)) {
        act.exitApp = true;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::updateTutorial(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    constexpr int kPages = 4;
    tutorialPage_ = std::max(0, std::min(kPages - 1, tutorialPage_));
    const bool fromRun = (tutorialReturn_ == AppScreen::InRun);

    auto finishGuide = [&]() {
        if (activeSlotIdx_ >= 0 && slots_[activeSlotIdx_].tutorialDone == 0) {
            slots_[activeSlotIdx_].tutorialDone = 1;
            core::saveSaveSlot(activeSlotIdx_, slots_[activeSlotIdx_]);
        }
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        if (fromRun) startNewRunFlow(state, world, boss, rng);
        else enterScreen(tutorialReturn_);
    };

    prevBtn_.x = 14.0f;  prevBtn_.y = 184.0f; prevBtn_.w = 70.0f;  prevBtn_.h = 38.0f;
    nextBtn_.x = 90.0f;  nextBtn_.y = 184.0f; nextBtn_.w = 70.0f;  nextBtn_.h = 38.0f;
    primaryBtn_.x = 168.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 138.0f; primaryBtn_.h = 38.0f;

    if (prevBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DLEFT)) {
        tutorialPage_ = (tutorialPage_ + kPages - 1) % kPages;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.85f, tutorialPage_, 0});
        return;
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DRIGHT)) {
        tutorialPage_ = (tutorialPage_ + 1) % kPages;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.85f, tutorialPage_, 0});
        return;
    }
    if (kDown & KEY_B) {
        finishGuide();
        return;
    }
    if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_A)) {
        if ((kDown & KEY_A) && tutorialPage_ < kPages - 1) {
            ++tutorialPage_;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, tutorialPage_, 0});
        } else {
            finishGuide();
        }
    }
}

void DeckUi::drawTitleScreen(const GfxEngine& gfx, const PixelFont& font) const {
    font.draw("SELECT PROFILE", 160.0f, 12.0f, 1, ui::kHeader, TextAlign::Center, 0.85f);
    font.draw("V3.0", 304.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Right, 0.85f);
    font.draw("D-PAD + A TO SELECT", 160.0f, 24.0f, 1, ui::kSubheader, TextAlign::Center, 0.85f);
    for (int i = 0; i < core::kMaxSaveSlots; ++i) {
        const float y = 38.0f + static_cast<float>(i) * 50.0f;
        const core::SaveSlot& s = slots_[i];
        drawNineSlice(gfx, s.occupied ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      14.0f, y, 292.0f, 44.0f, 6, 0.48f);
        if (menuCursor_ == i) drawFocusOutline(gfx, 14.0f, y, 292.0f, 44.0f, 0.80f);
        if (!s.occupied) {
            font.drawf(24.0f, y + 10.0f, 1, ui::kActionMuted, TextAlign::Left, 0.85f, "SLOT %d - EMPTY", i + 1);
            font.draw("PRESS A TO CREATE PROFILE", 24.0f, y + 25.0f, 1, ui::kSubheader, TextAlign::Left, 0.85f);
        } else {
            char nameLine[32]{};
            std::snprintf(nameLine, sizeof(nameLine), "%d. %s", i + 1, s.playerName);
            drawFittedText(font, nameLine, 24.0f, y + 9.0f, s.run.active ? 196.0f : 272.0f, 1, ui::kActionUtil, TextAlign::Left, 0.85f);
            char statLine[48]{};
            std::snprintf(statLine, sizeof(statLine), "BEST F%d  LEG:%d  RUNS:%d",
                          static_cast<int>(s.bestFloor), static_cast<int>(s.legendaryTokens), static_cast<int>(s.totalRuns));
            drawFittedText(font, statLine, 24.0f, y + 25.0f, 272.0f, 1, ui::kCurrencyCoin, TextAlign::Left, 0.85f);
            if (s.run.active) {
                drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 224.0f, y + 8.0f, 74.0f, 18.0f, 4, 0.55f);
                font.drawf(261.0f, y + 13.0f, 1, ui::kCurrencyLegend, TextAlign::Center, 0.88f,
                           "RESUME F%d", static_cast<int>(s.run.floorNum));
            }
        }
    }
    drawTouchBox(gfx, font, 14.0f, 190.0f, 142.0f, 34.0f, "SETTINGS", sprites_panel_9slice_idx, ui::kActionUtil);
    drawTouchBox(gfx, font, 164.0f, 190.0f, 142.0f, 34.0f, "EXIT GAME", sprites_panel_9slice_idx, ui::kActionDanger);
    if (menuCursor_ == 3) drawFocusOutline(gfx, 14.0f, 190.0f, 142.0f, 34.0f, 0.80f);
    else if (menuCursor_ == 4) drawFocusOutline(gfx, 164.0f, 190.0f, 142.0f, 34.0f, 0.80f);
}

void DeckUi::drawNamePickerScreen(const GfxEngine& gfx, const PixelFont& font) const {
    font.drawf(160.0f, 10.0f, 1, ui::kHeader, TextAlign::Center, 0.85f, "NEW PROFILE (SLOT %d)", pendingSlotIdx_ + 1);
    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 14.0f, 24.0f, 292.0f, 24.0f, 6, 0.48f);
    font.drawf(160.0f, 32.0f, 1, ui::kActionUtil, TextAlign::Center, 0.85f, "%s_", nameBuf_);
    for (int k = 0; k < 27; ++k) {
        const int r = k / 9, c = k % 9;
        const float kx = 17.0f + static_cast<float>(c) * 32.0f;
        const float ky = 56.0f + static_cast<float>(r) * 30.0f;
        const bool p = (pressedKeyIdx_ == k);
        drawNineSlice(gfx, p ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, kx, ky, 29.0f, 26.0f, 4, 0.50f);
        if (menuCursor_ == k) drawFocusOutline(gfx, kx, ky, 29.0f, 26.0f, 0.80f);
        char lbl[4] = { k == 26 ? '_' : kNameKeys[k], '\0' };
        font.draw(lbl, kx + 14.5f, ky + 9.0f, 1, p ? ui::kActionPrimary : ui::kActionUtil, TextAlign::Center, 0.85f);
    }
    drawTouchBox(gfx, font, 14.0f, 154.0f, 70.0f, 30.0f, "BKSP", sprites_panel_9slice_idx, ui::kActionShop);
    drawTouchBox(gfx, font, 90.0f, 154.0f, 70.0f, 30.0f, "CLEAR", sprites_panel_9slice_idx, ui::kActionDanger);
    drawTouchBox(gfx, font, 166.0f, 154.0f, 140.0f, 30.0f, "OK", sprites_panel_gold_9slice_idx, ui::kActionPrimary);
    drawTouchBox(gfx, font, 14.0f, 192.0f, 292.0f, 32.0f, "CANCEL", sprites_panel_9slice_idx, ui::kActionMuted);
    if (menuCursor_ == 27) drawFocusOutline(gfx, 14.0f, 154.0f, 70.0f, 30.0f, 0.80f);
    else if (menuCursor_ == 28) drawFocusOutline(gfx, 90.0f, 154.0f, 70.0f, 30.0f, 0.80f);
    else if (menuCursor_ == 29) drawFocusOutline(gfx, 166.0f, 154.0f, 140.0f, 30.0f, 0.80f);
    else if (menuCursor_ == 30) drawFocusOutline(gfx, 14.0f, 192.0f, 292.0f, 32.0f, 0.80f);
}

void DeckUi::drawMainHubScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    const bool hasActive = (s.run.active != 0);
    const auto& bdef = data::getStarterBallDef(selectedBall_);

    char hdrBuf[56]{}, subBuf[56]{};
    std::snprintf(hdrBuf, sizeof(hdrBuf), "%s   LEG:%d   SHD:%d",
                  s.playerName, static_cast<int>(s.legendaryTokens), static_cast<int>(s.cosmicShards));
    if (selectedModeFlags_ == core::kModeFlagDaily) {
        const uint32_t ymd = (cachedDailyYmd_ != 0u) ? cachedDailyYmd_ : core::currentLocalYmd();
        const auto dChall = core::dailyChallengeForYmd(ymd);
        const auto& dBall = data::getStarterBallDef(dChall.forcedBall);
        std::snprintf(hdrBuf, sizeof(hdrBuf), "DAILY: %s%s",
                      dChall.title, cachedDaily_.goalCompleted ? " [CLEARED]" : "");
        std::snprintf(subBuf, sizeof(subBuf), "%s | %s | %s",
                      dChall.goalSummary, data::biomeShortName(dChall.forcedBiome), dBall.name);
    } else if (selectedModeFlags_ == core::kModeFlagSeeded) {
        std::snprintf(subBuf, sizeof(subBuf), "ENTER SEED OR BROWSE SAVED QR");
    } else {
        std::snprintf(subBuf, sizeof(subBuf), "BALL:%s   BEST:F%d", bdef.name, static_cast<int>(s.bestFloor));
    }
    drawFittedText(font, hdrBuf, 160.0f, 10.0f, 296.0f, 1, ui::kHeader, TextAlign::Center, 0.85f);
    drawFittedText(font, subBuf, 160.0f, 22.0f, 296.0f, 1, ui::kSubheader, TextAlign::Center, 0.85f);

    const char* newRunLbl = (selectedModeFlags_ == core::kModeFlagDaily) ? "PLAY DAILY"
                          : ((selectedModeFlags_ == core::kModeFlagSeeded) ? "SEEDS & QR" : "NEW RUN");
    if (hasActive) {
        drawTouchBox(gfx, font, 14.0f, 36.0f, 142.0f, 34.0f, "CONTINUE RUN", sprites_panel_gold_9slice_idx, ui::kActionPrimary);
        drawTouchBox(gfx, font, 164.0f, 36.0f, 142.0f, 34.0f, newRunLbl, sprites_panel_9slice_idx, ui::kActionUtil);
    } else {
        drawTouchBox(gfx, font, 14.0f, 36.0f, 292.0f, 34.0f, newRunLbl, sprites_panel_gold_9slice_idx, ui::kActionPrimary);
    }

    const char* modeLbl = (selectedModeFlags_ == 1) ? "MODE: HARD"
                        : ((selectedModeFlags_ == 2) ? "MODE: INFINITE"
                        : ((selectedModeFlags_ == core::kModeFlagDaily) ? "MODE: DAILY"
                        : ((selectedModeFlags_ == core::kModeFlagSeeded) ? "MODE: SEED" : "MODE: NORMAL")));
    const u32 modeCol = (selectedModeFlags_ == 1) ? ui::kActionDanger
                      : ((selectedModeFlags_ == 2) ? pal::kVioletBright
                      : ((selectedModeFlags_ == core::kModeFlagDaily) ? pal::kGoldHi
                      : ((selectedModeFlags_ == core::kModeFlagSeeded) ? pal::kCyanBright : ui::kActionNav)));
    drawTouchBox(gfx, font, 14.0f, 75.0f, 142.0f, 28.0f, modeLbl,
                 selectedModeFlags_ ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, modeCol);

    char fpLbl[24]{};
    if (s.freePlayUnlocked) std::snprintf(fpLbl, sizeof(fpLbl), "FREE PLAY");
    else std::snprintf(fpLbl, sizeof(fpLbl), "FREE PLAY %dL", core::kFreePlayUnlockTokens);
    const bool fpCan = (s.freePlayUnlocked != 0) || (s.legendaryTokens >= core::kFreePlayUnlockTokens);
    drawTouchBox(gfx, font, 164.0f, 75.0f, 142.0f, 28.0f, fpLbl,
                 sprites_panel_9slice_idx, s.freePlayUnlocked ? ui::kActionNav : (fpCan ? ui::kActionShop : ui::kActionMuted));

    drawTouchBox(gfx, font, 14.0f, 109.0f, 142.0f, 34.0f, "BALL SELECT", sprites_panel_9slice_idx, ui::kActionNav);
    drawTouchBox(gfx, font, 164.0f, 109.0f, 142.0f, 34.0f, "META SHOP", sprites_panel_9slice_idx, ui::kActionShop);

    char codexLbl[20]{}, logLbl[20]{};
    std::snprintf(codexLbl, sizeof(codexLbl), "CODEX %d/%d",
                  core::countEncounteredItems(s), data::kItemCatalogCount);
    std::snprintf(logLbl, sizeof(logLbl), "TRIALS %d/%d",
                  core::countChallengesCompleted(s), data::kChallengeCount);
    drawTouchBox(gfx, font, 14.0f, 149.0f, 142.0f, 34.0f, codexLbl, sprites_panel_9slice_idx, ui::kActionNav);
    drawTouchBox(gfx, font, 164.0f, 149.0f, 142.0f, 34.0f, logLbl, sprites_panel_9slice_idx, ui::kActionNav);

    drawTouchBox(gfx, font, 14.0f,  189.0f, 78.0f, 32.0f, "SAVED QR", sprites_panel_gold_9slice_idx, pal::kGoldHi);
    drawTouchBox(gfx, font, 96.0f,  189.0f, 74.0f, 32.0f, "SETTINGS", sprites_panel_9slice_idx, ui::kActionUtil);
    drawTouchBox(gfx, font, 174.0f, 189.0f, 74.0f, 32.0f, "PROFILES", sprites_panel_9slice_idx, ui::kActionUtil);
    drawTouchBox(gfx, font, 252.0f, 189.0f, 54.0f, 32.0f, "EXIT",     sprites_panel_9slice_idx, ui::kActionDanger);

    if (menuCursor_ >= 8) {
        static constexpr float kBotX[4] = { 14.0f, 96.0f, 174.0f, 252.0f };
        static constexpr float kBotW[4] = { 78.0f, 74.0f, 74.0f,  54.0f };
        const int bi = std::max(0, std::min(3, menuCursor_ - 8));
        drawFocusOutline(gfx, kBotX[bi], 189.0f, kBotW[bi], 32.0f, 0.80f);
    } else {
        const float fx = (menuCursor_ == 0 && !hasActive) ? 14.0f : ((menuCursor_ % 2 == 0) ? 14.0f : 164.0f);
        const float fw = (menuCursor_ == 0 && !hasActive) ? 292.0f : 142.0f;
        static constexpr float kRowY[4] = { 36.0f, 75.0f, 109.0f, 149.0f };
        static constexpr float kRowH[4] = { 34.0f, 28.0f,  34.0f,  34.0f };
        const int r = std::max(0, std::min(3, menuCursor_ / 2));
        drawFocusOutline(gfx, fx, kRowY[r], fw, kRowH[r], 0.80f);
    }
}

void DeckUi::drawTutorialScreen(const GfxEngine& gfx, const PixelFont& font) const {
    static constexpr const char* kTitles[4] = {
        "1/4: CONTROLS & CARDS",
        "2/4: PREP & BOSS LOOP",
        "3/4: SOCKETS & BOARD FORGE",
        "4/4: SECRETS, L-TOKENS & MODES"
    };
    static constexpr const char* kRows[4][4][2] = {
        {
            { "L / R  (OR ZL/ZR)", "FLIP LEFT & RIGHT PADDLES" },
            { "HOLD A (SHOOTER)",  "CHARGE PLUNGER & LAUNCH BALL" },
            { "D-PAD / SELECT",    "NUDGE TABLE (CAREFUL: TILT!) / CAM" },
            { "C-PAD + X / TAP",   "SCROLL & CAST 1-USE ACTION CARDS" }
        },
        {
            { "3 PREP BALLS",      "EARN XP TO DRAFT BETWEEN BALLS" },
            { "SURVIVE DREAD!",    "PRE-BOSS DRAFT + BANK MULTIBALL!" },
            { "HOLD A IN PLAY",    "DIVE BALL EARLY FOR BONUS XP" },
            { "BOSS BATTLE",       "SMASH SHIELDS -> CORE -> PORTAL" }
        },
        {
            { "TABLE SOCKETS",     "BOLT PIECES DIRECTLY ONTO BOARD" },
            { "ARCHETYPES 2 & 4",  "KINETIC/SWARM/VOLT/GREED SYNERGIES" },
            { "BOARD FORGE",       "SWITCH BIOMES TO FORGE MK II ITEMS" },
            { "MK II UPGRADES",    "BOOST CARDS, PIECES & RELICS +50%" }
        },
        {
            { "TOP HOLES",         "LOOT, LOCK, VAULT, BOOST, BOUNTY, WARP" },
            { "HIDDEN PORTALS",    "EVERY BIOME HIDES A SECRET ROOM" },
            { "LEGEND TOKENS (L)", "DEFEAT BOSSES (+1L) FOR META SHOP" },
            { "DAILY & SEEDS",     "CYCLE MODE ON HUB FOR DAILY/SEEDS" }
        }
    };
    static constexpr size_t kPageIcons[4] = {
        sprites_flipper_l_idx, sprites_boss_clockwork_idx, sprites_piece_tesla_idx, sprites_portal_void_idx
    };

    const int pg = std::max(0, std::min(3, tutorialPage_));
    const bool fromRun = (tutorialReturn_ == AppScreen::InRun);

    font.draw("FIELD GUIDE", 160.0f, 10.0f, 1, ui::kHeader, TextAlign::Center, 0.85f);
    font.draw(kTitles[pg], 160.0f, 23.0f, 1, ui::kSubheader, TextAlign::Center, 0.85f);

    drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 36.0f, 292.0f, 142.0f, 8, 0.48f);
    const float sc = (pg == 1) ? 0.34f : ((pg == 0) ? 0.50f : ((pg == 3) ? 0.65f : 1.0f));
    gfx.drawSpriteCentered(kPageIcons[pg], 284.0f, 54.0f, 0.55f, sc, sc);

    for (int i = 0; i < 4; ++i) {
        const float ry = 46.0f + static_cast<float>(i) * 32.0f;
        drawFittedText(font, kRows[pg][i][0], 24.0f, ry, (i == 0) ? 228.0f : 272.0f, 1,
                       (i % 2 == 0) ? pal::kGoldHi : pal::kCyanBright, TextAlign::Left, 0.85f);
        drawFittedText(font, kRows[pg][i][1], 24.0f, ry + 11.0f, 272.0f, 1,
                       pal::kWhiteHi, TextAlign::Left, 0.85f);
    }

    drawTouchBox(gfx, font, 14.0f,  184.0f, 70.0f,  38.0f, "< PREV", sprites_panel_9slice_idx, pal::kCyanHi);
    drawTouchBox(gfx, font, 90.0f,  184.0f, 70.0f,  38.0f, "NEXT >", sprites_panel_9slice_idx, pal::kCyanHi);
    const char* cta = fromRun ? ((pg < 3) ? "A:NEXT / B:GO" : "START RUN")
                              : ((pg < 3) ? "B: CLOSE" : "DONE");
    drawTouchBox(gfx, font, 168.0f, 184.0f, 138.0f, 38.0f, cta, sprites_panel_gold_9slice_idx, ui::kActionPrimary);
    drawFocusOutline(gfx, 168.0f, 184.0f, 138.0f, 38.0f, 0.80f);
}

}
