#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

void resetBtn(TouchButton& b) {
    b.pressed = b.hovered = b.prevTouchDown = false;
    b.scaleSpring.value = b.scaleSpring.target = 1.0f;
    b.scaleSpring.velocity = 0.0f;
}

void drawBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
             const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 6, 0.50f);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 8.0f, 1, col, TextAlign::Center, 0.85f);
}

}

void DeckUi::init(bool showWireframes, const core::UserSettings& settings) {
    core::loadAllSaveSlots(slots_);
    activeSlotIdx_ = -1;
    pendingSlotIdx_ = 0;
    selectedBall_ = data::StarterBallId::Steel;

    for (int i = 0; i < 4; ++i) {
        offerBtns_[i].init(14.0f + static_cast<float>(i % 3) * 102.0f, 40.0f, 88.0f, 110.0f,
                           "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    }
    for (int i = 0; i < 4; ++i) {
        shopUtilBtns_[i].init(10.0f + static_cast<float>(i) * 76.0f, 156.0f, 72.0f, 26.0f,
                              "", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    }
    rouletteBtns_[0].init(12.0f, 50.0f, 144.0f, 118.0f, "", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    rouletteBtns_[1].init(164.0f, 50.0f, 144.0f, 118.0f, "", sprites_panel_9slice_idx, 1, pal::kAmber);

    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        socketBtns_[i].init(40.0f, 60.0f, 58.0f, 26.0f, "", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    }
    cancelSocketBtn_.init(60.0f, 190.0f, 200.0f, 34.0f, "B: CANCEL (REFUND)", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);

    prevBtn_.init(4.0f, 94.0f, 20.0f, 30.0f, "<", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    nextBtn_.init(296.0f, 94.0f, 20.0f, 30.0f, ">", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    wireBtn_.init(14.0f, 186.0f, 92.0f, 34.0f, "WIRE", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    pauseBtn_.init(114.0f, 186.0f, 92.0f, 34.0f, "PAUSE", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    deckPeekBtn_.init(222.0f, 8.0f, 84.0f, 24.0f, "DECK", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    devBtn_.init(214.0f, 186.0f, 92.0f, 34.0f, "DEV", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    devBtn_.pressedTint = pal::kAmber;

    primaryBtn_.init(34.0f, 184.0f, 252.0f, 36.0f, "CONTINUE", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    secondaryBtn_.init(14.0f, 184.0f, 140.0f, 36.0f, "", sprites_panel_9slice_idx, 1, pal::kAmber);
    backBtn_.init(220.0f, 174.0f, 88.0f, 38.0f, "BACK", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    deleteBtn_.init(12.0f, 174.0f, 200.0f, 28.0f, "HOLD TO DELETE (2S)", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);

    for (int i = 0; i < 8; ++i) menuBtns_[i].init(14.0f, 40.0f, 142.0f, 38.0f, "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    for (int i = 0; i < 8; ++i) {
        const float cx = (i % 2 == 0) ? 12.0f : 164.0f;
        const float cy = 26.0f + static_cast<float>(i / 2) * 30.0f;
        setBtns_[i].init(cx, cy, 144.0f, 26.0f, "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    }
    setBtns_[8].init(12.0f, 146.0f, 296.0f, 24.0f, "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    for (int i = 0; i < data::kMaxHandCards; ++i) {
        cardFocus_[i] = core::SpringFloat{0.0f, 0.0f, 0.0f, 260.0f, 22.0f};
    }
    carouselScroll_ = core::SpringFloat{0.0f, 0.0f, 0.0f, 220.0f, 20.0f};
    (void)settings;
    syncWireLabel(showWireframes);
    enterScreen(AppScreen::Title);
}

void DeckUi::syncWireLabel(bool showWireframes) {
    (void)showWireframes;
}

void DeckUi::notifyPhaseChanged() { waitTouchRelease_ = true; }

void DeckUi::resetAllButtonStates() {
    for (auto& b : menuBtns_) resetBtn(b);
    for (auto& b : setBtns_) resetBtn(b);
    for (auto& b : offerBtns_) resetBtn(b);
    for (auto& b : shopUtilBtns_) resetBtn(b);
    for (auto& b : rouletteBtns_) resetBtn(b);
    for (auto& b : socketBtns_) resetBtn(b);
    resetBtn(prevBtn_); resetBtn(nextBtn_); resetBtn(wireBtn_);
    resetBtn(pauseBtn_); resetBtn(deckPeekBtn_); resetBtn(devBtn_); resetBtn(primaryBtn_);
    resetBtn(secondaryBtn_); resetBtn(backBtn_); resetBtn(deleteBtn_);
    resetBtn(cancelSocketBtn_);
    pressedKeyIdx_ = -1;
    pressedSeedKey_ = -1;
    pressedBuilderBtn_ = -1;
    builderNameKey_ = -1;
    builderCanvasHeld_ = false;
    draggingCarousel_ = false;
    confirmAbandon_ = false;
    deleteHoldSec_ = 0.0f;
    rouletteSpinning_ = false;
    rouletteSpinTimer_ = 0.0f;
}

void DeckUi::enterScreen(AppScreen next) {
    const AppScreen prev = screen_;
    screen_ = next;
    menuCursor_ = 0;
    waitTouchRelease_ = true;
    aboutModalOpen_ = false;
    aboutModalItemId_ = 0;
    resetAllButtonStates();
    if (next == AppScreen::MainHub || next == AppScreen::SeedMenu) {
        cachedDailyYmd_ = core::currentLocalYmd();
        core::loadDailyRecord(cachedDailyYmd_, cachedDaily_);
    }
    if (next == AppScreen::SeedMenu) {
        seedMenuTab_ = 0;
        qrGalleryIdx_ = 0;
        qrGalleryBmpSaved_ = false;
        refreshSavedQrGallery();
    }
    const bool keepPauseState =
        (prev == AppScreen::InRun && next == AppScreen::Pause) ||
        (prev == AppScreen::Pause && (next == AppScreen::InRun || next == AppScreen::Settings)) ||
        (prev == AppScreen::Settings && (next == AppScreen::Pause || next == AppScreen::Tutorial)) ||
        (prev == AppScreen::Tutorial && next == AppScreen::Settings);
    if (!keepPauseState &&
        (prev == AppScreen::InRun || prev == AppScreen::Pause || prev == AppScreen::TableBuilder ||
         next == AppScreen::InRun || next == AppScreen::TableBuilder || next == AppScreen::Title)) {
        clearTransientHud();
        visualResetPending_ = true;
    }
    if (prev == AppScreen::QrScanner && next != AppScreen::QrScanner) qrScanner_.shutdown();
    if (next == AppScreen::FreePlay) {
        refreshCustomTablesList();
        savedSeedCount_ = listSavedSeedEntries(savedSeeds_, kMaxSavedSeeds);
        builderTestMode_ = false;
    } else if (next != AppScreen::InRun && next != AppScreen::TableBuilder) {
        builderTestMode_ = false;
    }
}

void DeckUi::togglePause(core::GameState& state, core::EventBus& bus) {
    if (screen_ == AppScreen::InRun) {
        if (state.isFloorOverlayActive() || state.isInBonusRoom() || rouletteSpinning_ ||
            state.phase() == core::RunPhase::RunSummary || state.isFreePlayGameOver()) {
            return;
        }
        enterScreen(AppScreen::Pause);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    } else if (screen_ == AppScreen::Pause) {
        enterScreen(AppScreen::InRun);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::fillAttractBanner(char* outBuf, size_t outSize) const {
    if (!outBuf || outSize == 0) return;
    if (screen_ == AppScreen::Title || screen_ == AppScreen::NamePicker || activeSlotIdx_ < 0) {
        std::snprintf(outBuf, outSize, "PRESS A OR TAP");
    } else {
        const core::SaveSlot& s = slots_[activeSlotIdx_];
        std::snprintf(outBuf, outSize, "%s  BEST:F%d  LEG:%d",
                      s.playerName, static_cast<int>(s.bestFloor), static_cast<int>(s.legendaryTokens));
    }
}

void DeckUi::startNewRunFlow(core::GameState& state, core::PinballWorld& world,
                              core::BossSystem& boss, core::Rng& rng) {
    boss.reset();
    clearTransientHud();
    visualResetPending_ = true;
    const uint8_t runFlags = selectedModeFlags_ & static_cast<uint8_t>(core::kModeFlagHard | core::kModeFlagInf);
    state.beginNewRun(rng, selectedBall_, runFlags);
    const auto startBiome = static_cast<data::BiomeId>(state.run().currentBiomeId);
    world.init(data::buildFloorTable(startBiome, 1, 0, nullptr), world.tuning());
    focusedCard_ = lastSnappedCard_ = 0;
    carouselScroll_.value = carouselScroll_.target = carouselScroll_.velocity = 0.0f;
    inspectingDeck_ = false;
    enterScreen(AppScreen::InRun);
}

void DeckUi::startSeededRunFlow(const core::SeedSpec& spec, core::GameState& state,
                                core::PinballWorld& world, core::BossSystem& boss, core::Rng& rng) {
    boss.reset();
    clearTransientHud();
    visualResetPending_ = true;
    const auto ballId = static_cast<data::StarterBallId>(
        std::min<int>(data::kStarterBallCount - 1, static_cast<int>(spec.starterBallId)));
    const uint8_t flags = core::modeFlagsFromSeedBits(spec.modeBits);
    state.beginNewRun(rng, ballId, flags, spec.runSeed);
    const auto startBiome = static_cast<data::BiomeId>(state.run().currentBiomeId);
    world.init(data::buildFloorTable(startBiome, 1, 0, nullptr), world.tuning());
    focusedCard_ = lastSnappedCard_ = 0;
    carouselScroll_.value = carouselScroll_.target = carouselScroll_.velocity = 0.0f;
    inspectingDeck_ = false;
    enterScreen(AppScreen::InRun);
}

void DeckUi::startDailyRunFlow(uint32_t ymd, core::GameState& state,
                               core::PinballWorld& world, core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    boss.reset();
    clearTransientHud();
    visualResetPending_ = true;
    state.beginDailyRun(ymd, world, boss, bus, rng);
    focusedCard_ = lastSnappedCard_ = 0;
    carouselScroll_.value = carouselScroll_.target = carouselScroll_.velocity = 0.0f;
    inspectingDeck_ = false;
    enterScreen(AppScreen::InRun);
}

DeckActions DeckUi::update(bool touchDown, int tx, int ty, float dtSec,
                           core::GameState& state, core::PinballWorld& world,
                           core::BossSystem& boss, cfg::TuningConfig& tuning,
                           core::UserSettings& settings, core::EventBus& bus, core::Rng& rng,
                           u32 kDown, u32 kHeld) {
    DeckActions act{};
    if (waitTouchRelease_) {
        if (!touchDown) waitTouchRelease_ = false;
        return act;
    }
    switch (screen_) {
        case AppScreen::Title:
        case AppScreen::NamePicker: updateTitleAndName(touchDown, tx, ty, dtSec, kDown, state, bus, act); break;
        case AppScreen::MainHub:    updateMainHub(touchDown, tx, ty, dtSec, kDown, state, world, boss, bus, rng, act); break;
        case AppScreen::BallSelect: updateBallSelect(touchDown, tx, ty, dtSec, kDown, bus); break;
        case AppScreen::MetaShop:   updateMetaShop(touchDown, tx, ty, dtSec, kDown, bus); break;
        case AppScreen::FreePlay:   updateFreePlay(touchDown, tx, ty, dtSec, kDown, kHeld, state, world, boss, bus, rng); break;
        case AppScreen::Logbook:    updateLogbook(touchDown, tx, ty, dtSec, kDown, kHeld, bus); break;
        case AppScreen::Codex:      updateCodex(touchDown, tx, ty, dtSec, kDown, kHeld, bus); break;
        case AppScreen::Tutorial:   updateTutorial(touchDown, tx, ty, dtSec, kDown, state, world, boss, bus, rng); break;
        case AppScreen::SeedMenu:   updateSeedMenu(touchDown, tx, ty, dtSec, kDown, state, world, boss, bus, rng); break;
        case AppScreen::TableBuilder: updateTableBuilder(touchDown, tx, ty, dtSec, kDown, state, world, boss, bus, rng); break;
        case AppScreen::QrScanner:    updateQrScanner(touchDown, tx, ty, dtSec, kDown, state, world, boss, bus, rng); break;
        case AppScreen::Settings:   updateSettings(touchDown, tx, ty, dtSec, kDown, state, world, boss, tuning, settings, bus, act); break;
        case AppScreen::Pause:      updatePause(touchDown, tx, ty, dtSec, kDown, state, world, boss, bus, act); break;
        case AppScreen::InRun:      updateInRun(touchDown, tx, ty, dtSec, kDown, state, world, boss, tuning, bus, rng, act); break;
    }
    return act;
}

void DeckUi::updateSettings(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, cfg::TuningConfig& tuning,
                            core::UserSettings& settings, core::EventBus& bus, DeckActions& act) {
    menuCursor_ = std::max(0, std::min(10, menuCursor_));
    if (kDown & KEY_B) {
        enterScreen(settingsReturn_);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (kDown & (KEY_DLEFT | KEY_DRIGHT)) {
        if (menuCursor_ < 8) menuCursor_ ^= 1;
        else if (menuCursor_ >= 9) menuCursor_ = (menuCursor_ == 9) ? 10 : 9;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DUP) {
        if (menuCursor_ >= 9) menuCursor_ = 8;
        else if (menuCursor_ == 8) menuCursor_ = 6;
        else if (menuCursor_ < 2) menuCursor_ = (menuCursor_ == 0) ? 9 : 10;
        else menuCursor_ -= 2;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        if (menuCursor_ >= 9) menuCursor_ = (menuCursor_ == 9) ? 0 : 1;
        else if (menuCursor_ == 8) menuCursor_ = 9;
        else if (menuCursor_ >= 6) menuCursor_ = 8;
        else menuCursor_ += 2;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    }

    const bool pressA = (kDown & KEY_A) != 0;
    for (int i = 0; i < 9; ++i) {
        if (!setBtns_[i].update(touchDown, tx, ty, dtSec) && !(pressA && menuCursor_ == i)) continue;
        menuCursor_ = i;
        switch (i) {
            case 0:
                if (settings.sfxEnabled && settings.bgmEnabled) { settings.bgmEnabled = false; }
                else if (settings.sfxEnabled) { settings.sfxEnabled = false; settings.bgmEnabled = false; }
                else { settings.sfxEnabled = true; settings.bgmEnabled = true; }
                break;
            case 1:
                if (settings.sfxVolume01 < 0.25f) settings.sfxVolume01 = 0.5f;
                else if (settings.sfxVolume01 < 0.75f) settings.sfxVolume01 = 1.0f;
                else settings.sfxVolume01 = 0.0f;
                break;
            case 2:
                if (settings.shakeScale < 0.1f) settings.shakeScale = 0.45f;
                else if (settings.shakeScale < 0.6f) settings.shakeScale = 0.85f;
                else settings.shakeScale = 0.0f;
                break;
            case 3: settings.hitStopFlash = !settings.hitStopFlash; break;
            case 4: settings.colorblind = static_cast<core::ColorblindMode>((static_cast<int>(settings.colorblind) + 1) % 3); break;
            case 5: settings.defaultCameraMode = (settings.defaultCameraMode + 1) % 2; break;
            case 6: settings.flipperMap = (settings.flipperMap == core::FlipperMap::ShoulderButtons)
                        ? core::FlipperMap::DpadAndFace : core::FlipperMap::ShoulderButtons; break;
            case 7: settings.nudgeSens = static_cast<core::NudgeSens>((static_cast<int>(settings.nudgeSens) + 1) % 3); break;
            case 8: settings.stereo3dEnabled = !settings.stereo3dEnabled; break;
        }
        tuning.sfxEnabled = settings.sfxEnabled;
        tuning.shakeScale = settings.shakeScale;
        core::saveSettings(core::kSettingsPath, settings);
        act.settingsChanged = true;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
        return;
    }

    if (activeSlotIdx_ >= 0 && touchDown && tx >= 12 && tx < 142 && ty >= 174 && ty < 212) {
        deleteHoldSec_ += dtSec;
        if (deleteHoldSec_ >= 2.0f) {
            deleteHoldSec_ = 0.0f;
            core::deleteSaveSlot(activeSlotIdx_);
            slots_[activeSlotIdx_] = core::defaultSaveSlot();
            activeSlotIdx_ = -1;
            state.exitFreePlay();
            state.bindSlot(nullptr, 0);
            boss.reset();
            world.reset();
            clearTransientHud();
            visualResetPending_ = true;
            bus.push({core::EventType::TiltTriggered, 0.0f, 0.0f, 1.0f, 0, 0});
            enterScreen(AppScreen::Title);
            return;
        }
    } else {
        deleteHoldSec_ = 0.0f;
    }

    secondaryBtn_.x = 148.0f; secondaryBtn_.y = 174.0f; secondaryBtn_.w = 66.0f; secondaryBtn_.h = 38.0f;
    if (secondaryBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 9)) {
        tutorialReturn_ = AppScreen::Settings;
        tutorialPage_ = 0;
        enterScreen(AppScreen::Tutorial);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    backBtn_.x = 220.0f; backBtn_.y = 174.0f; backBtn_.w = 88.0f; backBtn_.h = 38.0f;
    if (backBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == 10)) {
        enterScreen(settingsReturn_);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::updatePause(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                         core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, core::EventBus& bus, DeckActions& act) {
    (void)act;
    menuCursor_ = std::max(0, std::min(3, menuCursor_));
    if (kDown & KEY_B) {
        confirmAbandon_ = false;
        enterScreen(AppScreen::InRun);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (kDown & (KEY_DLEFT | KEY_DRIGHT)) { confirmAbandon_ = false; menuCursor_ ^= 1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
    if (kDown & (KEY_DUP | KEY_DDOWN))    { confirmAbandon_ = false; menuCursor_ ^= 2; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }

    const bool pressA = (kDown & KEY_A) != 0;
    for (int i = 0; i < 4; ++i) {
        menuBtns_[i].x = (i % 2 == 0) ? 14.0f : 164.0f;
        menuBtns_[i].y = (i < 2) ? 144.0f : 184.0f;
        menuBtns_[i].w = 142.0f; menuBtns_[i].h = 34.0f;
        if (!menuBtns_[i].update(touchDown, tx, ty, dtSec) && !(pressA && menuCursor_ == i)) continue;
        menuCursor_ = i;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
        if (i == 0) {
            confirmAbandon_ = false;
            enterScreen(AppScreen::InRun);
        } else if (i == 1) {
            confirmAbandon_ = false;
            settingsReturn_ = AppScreen::Pause;
            enterScreen(AppScreen::Settings);
        } else if (state.isFreePlay()) {
            confirmAbandon_ = false;
            state.exitFreePlay();
            boss.reset();
            world.reset();
            if (i == 2) {
                freePlayScrollY_ = 0.0f;
                enterScreen(AppScreen::FreePlay);
            } else {
                enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
            }
        } else if (i == 2) {
            confirmAbandon_ = false;
            state.saveLaunchCheckpointToSlot();
            boss.reset();
            world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
        } else if (!confirmAbandon_) {
            confirmAbandon_ = true;
        } else {
            confirmAbandon_ = false;
            state.abandonRun();
            boss.reset();
            world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
        }
        return;
    }
}

void DeckUi::drawSettingsScreen(const GfxEngine& gfx, const PixelFont& font,
                                const core::UserSettings& s) const {
    font.draw("SETTINGS", 160.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.draw("V3.0", 304.0f, 11.0f, 1, pal::kSteelMid, TextAlign::Right, 0.85f);
    char lbls[9][28]{};
    std::snprintf(lbls[0], 28, "AUDIO: %s", (s.sfxEnabled && s.bgmEnabled) ? "ALL" : (s.sfxEnabled ? "SFX" : "OFF"));
    std::snprintf(lbls[1], 28, "VOL: %d%%", static_cast<int>(s.sfxVolume01 * 100.0f + 0.5f));
    std::snprintf(lbls[2], 28, "SHAKE: %s", (s.shakeScale < 0.1f) ? "OFF" : ((s.shakeScale < 0.6f) ? "LOW" : "FULL"));
    std::snprintf(lbls[3], 28, "HITSTOP: %s", s.hitStopFlash ? "ON" : "OFF");
    std::snprintf(lbls[4], 28, "COLOR: %s", s.colorblind == core::ColorblindMode::Deuteranopia ? "DEUTER"
                                          : (s.colorblind == core::ColorblindMode::HighContrast ? "HICONT" : "DEF"));
    std::snprintf(lbls[5], 28, "CAM: %s", s.defaultCameraMode ? "FULL" : "FOLLOW");
    std::snprintf(lbls[6], 28, "FLIP: %s", (s.flipperMap == core::FlipperMap::DpadAndFace) ? "DPAD+A" : "L+R");
    std::snprintf(lbls[7], 28, "NUDGE: %s", s.nudgeSens == core::NudgeSens::Low ? "LOW"
                                          : (s.nudgeSens == core::NudgeSens::High ? "HIGH" : "MED"));
    std::snprintf(lbls[8], 28, "3D DEPTH (BETA): %s", s.stereo3dEnabled ? "ON" : "OFF");
    for (int i = 0; i < 9; ++i) {
        const size_t pnl = (i == 8 && s.stereo3dEnabled) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
        const u32 col = (i == 8 && s.stereo3dEnabled) ? pal::kGoldHi : pal::kCyanHi;
        drawBox(gfx, font, setBtns_[i].x, setBtns_[i].y, setBtns_[i].w, setBtns_[i].h,
                lbls[i], pnl, col);
        if (menuCursor_ == i) drawFocusOutline(gfx, setBtns_[i].x, setBtns_[i].y, setBtns_[i].w, setBtns_[i].h, 0.80f);
    }
    const u32 delCol = (activeSlotIdx_ >= 0) ? pal::kCrimsonHi : pal::kSteelMid;
    drawBox(gfx, font, 12.0f, 174.0f, 130.0f, 28.0f,
            (activeSlotIdx_ >= 0) ? "HOLD DEL (2S)" : "NO PROFILE",
            sprites_panel_9slice_idx, delCol);
    drawChargeBar(gfx, 12.0f, 204.0f, 130.0f, 8.0f, deleteHoldSec_ / 2.0f, pal::kCrimsonHi, pal::kBgDeep, 0.65f);
    drawBox(gfx, font, 148.0f, 174.0f, 66.0f, 38.0f, "GUIDE", sprites_panel_9slice_idx, pal::kGoldHi);
    drawBox(gfx, font, 220.0f, 174.0f, 88.0f, 38.0f, "B:BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi);
    if (menuCursor_ == 9) drawFocusOutline(gfx, 148.0f, 174.0f, 66.0f, 38.0f, 0.80f);
    else if (menuCursor_ == 10) drawFocusOutline(gfx, 220.0f, 174.0f, 88.0f, 38.0f, 0.80f);
}

void DeckUi::drawPauseScreen(const GfxEngine& gfx, const PixelFont& font,
                             const core::GameState& state) const {
    const auto& r = state.run();
    const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));

    if (state.isFreePlay()) {
        const int best = (!state.isCustomFreePlay() && state.slot() && r.currentBiomeId < core::kMaxFreePlayBoards)
            ? static_cast<int>(state.slot()->freePlayHighScores[r.currentBiomeId]) : 0;
        font.draw("PAUSED - FREE PLAY", 160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        drawNineSlice(gfx, sprites_panel_9slice_idx, 12.0f, 24.0f, 296.0f, 114.0f, 6, 0.45f);
        drawFittedText(font, state.freePlayBoardTitle(), 160.0f, 38.0f, 280.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        char ballBuf[40]{};
        std::snprintf(ballBuf, sizeof(ballBuf), "BALL: %s   LEFT: %d", bdef.name, static_cast<int>(r.prepBallsLeft));
        drawFittedText(font, ballBuf, 160.0f, 58.0f, 280.0f, 1, pal::kAmber, TextAlign::Center, 0.85f);
        font.drawf(160.0f, 82.0f, 2, pal::kCyanBright, TextAlign::Center, 0.85f, "%d", static_cast<int>(state.freePlayScore()));
        char bestBuf[32]{};
        std::snprintf(bestBuf, sizeof(bestBuf), "BEST SCORE: %d", best);
        drawFittedText(font, bestBuf, 160.0f, 112.0f, 280.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);

        const char* labels[4] = { "RESUME", "SETTINGS", "EXIT BOARDS", "MAIN HUB" };
        const u32 cols[4] = { pal::kGoldHi, pal::kCyanHi, pal::kWhiteHi, pal::kCrimsonHi };
        for (int i = 0; i < 4; ++i) {
            const float x = (i % 2 == 0) ? 14.0f : 164.0f;
            const float y = (i < 2) ? 144.0f : 184.0f;
            drawBox(gfx, font, x, y, 142.0f, 34.0f, labels[i],
                    (i == 0) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, cols[i]);
            if (menuCursor_ == i) drawFocusOutline(gfx, x, y, 142.0f, 34.0f, 0.80f);
        }
        return;
    }

    const auto syn = state.synergies();
    font.draw("PAUSED - RUN LOADOUT", 160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 12.0f, 24.0f, 296.0f, 114.0f, 6, 0.45f);

    char hdr[48]{};
    std::snprintf(hdr, sizeof(hdr), "FLOOR %d  %s  BALL:%s",
                  static_cast<int>(r.floorNum),
                  data::biomeShortName(static_cast<data::BiomeId>(r.currentBiomeId)),
                  bdef.name);
    drawFittedText(font, hdr, 160.0f, 31.0f, 282.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);

    font.drawf(18.0f,  44.0f, 1, syn.kinetic >= 2 ? pal::kAmber : pal::kSteelMid,        TextAlign::Left, 0.85f, "KINETIC:%d", syn.kinetic);
    font.drawf(104.0f, 44.0f, 1, syn.swarm >= 2   ? pal::kVioletBright : pal::kSteelMid, TextAlign::Left, 0.85f, "SWARM:%d", syn.swarm);
    font.drawf(174.0f, 44.0f, 1, syn.volt >= 2    ? pal::kCyanBright : pal::kSteelMid,   TextAlign::Left, 0.85f, "VOLT:%d", syn.volt);
    font.drawf(236.0f, 44.0f, 1, syn.greed >= 2   ? pal::kGoldHi : pal::kSteelMid,       TextAlign::Left, 0.85f, "GREED:%d", syn.greed);

    auto appendTag = [](char* buf, size_t cap, const char* tag) {
        size_t len = 0;
        while (len < cap && buf[len] != '\0') ++len;
        if (len + 2 >= cap) return;
        std::snprintf(buf + len, cap - len, "%s%s", (len > 0) ? " " : "", tag);
    };

    char cardsBuf[96] = {};
    for (int i = 0; i < r.handCardCount && i < data::kMaxHandCards; ++i) {
        if (const auto* d = data::findItemById(r.handCardIds[i])) appendTag(cardsBuf, sizeof(cardsBuf), d->cardTag);
    }
    char lineCards[112]{};
    std::snprintf(lineCards, sizeof(lineCards), "CARDS(%d): %s",
                  static_cast<int>(r.handCardCount), cardsBuf[0] ? cardsBuf : "NONE");
    drawFittedText(font, lineCards, 20.0f, 59.0f, 280.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.85f);

    char piecesBuf[96] = {};
    int pieceCnt = 0;
    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        const auto pk = static_cast<data::TablePieceKind>(r.socketPieces[s]);
        if (pk == data::TablePieceKind::None) continue;
        ++pieceCnt;
        const auto* d = data::findItemByPieceKind(pk);
        char slotTag[16]{};
        std::snprintf(slotTag, sizeof(slotTag), "S%d:%s", s + 1, d ? d->cardTag : "PC");
        appendTag(piecesBuf, sizeof(piecesBuf), slotTag);
    }
    char linePieces[112]{};
    std::snprintf(linePieces, sizeof(linePieces), "PIECES(%d): %s",
                  pieceCnt, piecesBuf[0] ? piecesBuf : "NONE");
    drawFittedText(font, linePieces, 20.0f, 74.0f, 280.0f, 1, pal::kAmber, TextAlign::Left, 0.85f);

    char rel1[96] = {}, rel2[96] = {};
    for (int i = 0; i < r.relicCount && i < data::kMaxRunRelics; ++i) {
        const auto* d = data::findItemById(r.relicIds[i]);
        if (!d) continue;
        if (i < 4) appendTag(rel1, sizeof(rel1), d->cardTag);
        else if (i < 9) appendTag(rel2, sizeof(rel2), d->cardTag);
    }
    char lineRel1[112]{};
    std::snprintf(lineRel1, sizeof(lineRel1), "RELICS(%d): %s",
                  static_cast<int>(r.relicCount), rel1[0] ? rel1 : "NONE");
    drawFittedText(font, lineRel1, 20.0f, 89.0f, 280.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f);
    if (rel2[0]) {
        drawFittedText(font, rel2, 20.0f, 102.0f, 280.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f);
    } else {
        drawFittedText(font, "SURVIVE PREP: +HULL, +15%DMG, +COINS", 20.0f, 102.0f, 280.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);
    }

    char statsBuf[64]{};
    std::snprintf(statsBuf, sizeof(statsBuf), "COINS:%d   XP:%d   BASE DMG:+%d",
                  static_cast<int>(r.coins), static_cast<int>(r.xp), static_cast<int>(r.baseDamageBonus));
    drawFittedText(font, statsBuf, 160.0f, 121.0f, 280.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);

    const char* labels[4] = {
        "RESUME", "SETTINGS", "SAVE & QUIT",
        confirmAbandon_ ? "CONFIRM?" : "ABANDON RUN"
    };
    const u32 cols[4] = {
        pal::kGoldHi, pal::kCyanHi, pal::kWhiteHi,
        confirmAbandon_ ? pal::kGoldHi : pal::kCrimsonHi
    };
    for (int i = 0; i < 4; ++i) {
        const float x = (i % 2 == 0) ? 14.0f : 164.0f;
        const float y = (i < 2) ? 144.0f : 184.0f;
        drawBox(gfx, font, x, y, 142.0f, 34.0f, labels[i],
                (i == 0 || (i == 3 && confirmAbandon_)) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                cols[i]);
        if (menuCursor_ == i) drawFocusOutline(gfx, x, y, 142.0f, 34.0f, 0.80f);
    }
}

}
