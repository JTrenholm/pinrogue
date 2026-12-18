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
    font.draw(lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, 1, col, TextAlign::Center, 0.85f);
}

} // namespace

void DeckUi::init(bool showWireframes, const core::UserSettings& settings) {
    core::loadAllSaveSlots(slots_);
    activeSlotIdx_ = -1;
    pendingSlotIdx_ = 0;
    selectedBall_ = data::StarterBallId::Steel;

    for (int i = 0; i < 3; ++i) {
        offerBtns_[i].init(14.0f + static_cast<float>(i) * 102.0f, 46.0f, 88.0f, 122.0f,
                           "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    }
    rouletteBtns_[0].init(14.0f, 50.0f, 140.0f, 118.0f, "", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    rouletteBtns_[1].init(166.0f, 50.0f, 140.0f, 118.0f, "", sprites_panel_9slice_idx, 1, pal::kAmber);

    static constexpr float kSockRects[cfg::kMaxSockets][4] = {
        { 22.0f, 40.0f, 104.0f, 42.0f }, { 194.0f, 40.0f, 104.0f, 42.0f },
        { 14.0f, 90.0f,  92.0f, 42.0f }, { 114.0f, 90.0f,  92.0f, 42.0f },
        { 214.0f, 90.0f, 92.0f, 42.0f }, { 104.0f, 140.0f, 112.0f, 42.0f }
    };
    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        socketBtns_[i].init(kSockRects[i][0], kSockRects[i][1], kSockRects[i][2], kSockRects[i][3],
                            "", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    }
    cancelSocketBtn_.init(60.0f, 190.0f, 200.0f, 34.0f, "CANCEL (REFUND)", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);

    prevBtn_.init(6.0f, 86.0f, 24.0f, 34.0f, "<", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    nextBtn_.init(290.0f, 86.0f, 24.0f, 34.0f, ">", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    wireBtn_.init(14.0f, 186.0f, 92.0f, 34.0f, "WIRE", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    setIconBtn_.init(114.0f, 186.0f, 92.0f, 34.0f, "SET", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    devBtn_.init(214.0f, 186.0f, 92.0f, 34.0f, "DEV", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    devBtn_.pressedTint = pal::kAmber;

    primaryBtn_.init(34.0f, 184.0f, 252.0f, 36.0f, "CONTINUE", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    secondaryBtn_.init(14.0f, 184.0f, 140.0f, 36.0f, "", sprites_panel_9slice_idx, 1, pal::kAmber);
    backBtn_.init(220.0f, 174.0f, 88.0f, 38.0f, "BACK", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    deleteBtn_.init(12.0f, 174.0f, 200.0f, 28.0f, "HOLD TO DELETE (2S)", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);

    for (int i = 0; i < 6; ++i) menuBtns_[i].init(14.0f, 40.0f, 142.0f, 38.0f, "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    for (int i = 0; i < 8; ++i) {
        const float cx = (i % 2 == 0) ? 12.0f : 164.0f;
        const float cy = 26.0f + static_cast<float>(i / 2) * 36.0f;
        setBtns_[i].init(cx, cy, 144.0f, 32.0f, "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    }
    for (int i = 0; i < data::kMaxHandCards; ++i) {
        cardFocus_[i] = core::SpringFloat{0.0f, 0.0f, 0.0f, 260.0f, 22.0f};
    }
    carouselScroll_ = core::SpringFloat{0.0f, 0.0f, 0.0f, 220.0f, 20.0f};
    (void)settings;
    syncWireLabel(showWireframes);
    enterScreen(AppScreen::Title);
}

void DeckUi::syncWireLabel(bool showWireframes) {
    wireBtn_.label = showWireframes ? "WIRE*" : "WIRE";
    wireBtn_.panelSpriteIdx = showWireframes ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    wireBtn_.labelColor = showWireframes ? pal::kGoldHi : pal::kCyanHi;
}

void DeckUi::notifyPhaseChanged() { waitTouchRelease_ = true; }

void DeckUi::resetAllButtonStates() {
    for (auto& b : menuBtns_) resetBtn(b);
    for (auto& b : setBtns_) resetBtn(b);
    for (auto& b : offerBtns_) resetBtn(b);
    for (auto& b : rouletteBtns_) resetBtn(b);
    for (auto& b : socketBtns_) resetBtn(b);
    resetBtn(prevBtn_); resetBtn(nextBtn_); resetBtn(wireBtn_);
    resetBtn(setIconBtn_); resetBtn(devBtn_); resetBtn(primaryBtn_);
    resetBtn(secondaryBtn_); resetBtn(backBtn_); resetBtn(deleteBtn_);
    resetBtn(cancelSocketBtn_);
    pressedKeyIdx_ = -1;
    draggingCarousel_ = false;
    deleteHoldSec_ = 0.0f;
}

void DeckUi::enterScreen(AppScreen next) {
    screen_ = next;
    waitTouchRelease_ = true;
    resetAllButtonStates();
}

void DeckUi::togglePause(core::GameState& state, core::EventBus& bus) {
    (void)state;
    if (screen_ == AppScreen::InRun) {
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
        std::snprintf(outBuf, outSize, "TAP TO ENTER");
    } else {
        const core::SaveSlot& s = slots_[activeSlotIdx_];
        std::snprintf(outBuf, outSize, "%s  BEST:F%d  LEG:%d",
                      s.playerName, static_cast<int>(s.bestFloor), static_cast<int>(s.legendaryTokens));
    }
}

void DeckUi::startNewRunFlow(core::GameState& state, core::PinballWorld& world,
                              core::BossSystem& boss, core::Rng& rng) {
    boss.reset();
    world.reset();
    state.beginNewRun(rng, selectedBall_);
    focusedCard_ = lastSnappedCard_ = 0;
    carouselScroll_.value = carouselScroll_.target = carouselScroll_.velocity = 0.0f;
    enterScreen(AppScreen::InRun);
}

DeckActions DeckUi::update(bool touchDown, int tx, int ty, float dtSec,
                           core::GameState& state, core::PinballWorld& world,
                           core::BossSystem& boss, cfg::TuningConfig& tuning,
                           core::UserSettings& settings, core::EventBus& bus, core::Rng& rng) {
    DeckActions act{};
    if (waitTouchRelease_) {
        if (!touchDown) waitTouchRelease_ = false;
        return act;
    }
    switch (screen_) {
        case AppScreen::Title:
        case AppScreen::NamePicker: updateTitleAndName(touchDown, tx, ty, dtSec, state, bus, act); break;
        case AppScreen::MainHub:    updateMainHub(touchDown, tx, ty, dtSec, state, world, boss, bus, rng, act); break;
        case AppScreen::BallSelect: updateBallSelect(touchDown, tx, ty, dtSec, bus); break;
        case AppScreen::MetaShop:   updateMetaShop(touchDown, tx, ty, dtSec, bus); break;
        case AppScreen::Tutorial:   updateTutorial(touchDown, tx, ty, dtSec, state, world, boss, bus, rng); break;
        case AppScreen::Settings:   updateSettings(touchDown, tx, ty, dtSec, state, world, boss, tuning, settings, bus, act); break;
        case AppScreen::Pause:      updatePause(touchDown, tx, ty, dtSec, state, world, boss, bus, act); break;
        case AppScreen::InRun:      updateInRun(touchDown, tx, ty, dtSec, state, world, boss, tuning, bus, rng, act); break;
    }
    return act;
}

void DeckUi::updateSettings(bool touchDown, int tx, int ty, float dtSec,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, cfg::TuningConfig& tuning,
                            core::UserSettings& settings, core::EventBus& bus, DeckActions& act) {
    for (int i = 0; i < 8; ++i) {
        if (!setBtns_[i].update(touchDown, tx, ty, dtSec)) continue;
        switch (i) {
            case 0: settings.sfxEnabled = !settings.sfxEnabled; break;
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
        }
        tuning.sfxEnabled = settings.sfxEnabled;
        tuning.shakeScale = settings.shakeScale;
        core::saveSettings(core::kSettingsPath, settings);
        act.settingsChanged = true;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
        return;
    }

    if (activeSlotIdx_ >= 0 && touchDown && tx >= 12 && tx < 212 && ty >= 174 && ty < 208) {
        deleteHoldSec_ += dtSec;
        if (deleteHoldSec_ >= 2.0f) {
            deleteHoldSec_ = 0.0f;
            core::deleteSaveSlot(activeSlotIdx_);
            slots_[activeSlotIdx_] = core::defaultSaveSlot();
            activeSlotIdx_ = -1;
            state.bindSlot(nullptr, 0);
            boss.reset();
            world.reset();
            bus.push({core::EventType::TiltTriggered, 0.0f, 0.0f, 1.0f, 0, 0});
            enterScreen(AppScreen::Title);
            return;
        }
    } else {
        deleteHoldSec_ = 0.0f;
    }

    backBtn_.x = 220.0f; backBtn_.y = 174.0f; backBtn_.w = 88.0f; backBtn_.h = 38.0f; backBtn_.label = "BACK";
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(settingsReturn_);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::updatePause(bool touchDown, int tx, int ty, float dtSec,
                         core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, core::EventBus& bus, DeckActions& act) {
    static constexpr const char* kLabels[4] = { "RESUME RUN", "SETTINGS", "SAVE & MAIN HUB", "EXIT GAME" };
    for (int i = 0; i < 4; ++i) {
        menuBtns_[i].x = 40.0f; menuBtns_[i].y = 48.0f + static_cast<float>(i) * 42.0f;
        menuBtns_[i].w = 240.0f; menuBtns_[i].h = 34.0f; menuBtns_[i].label = kLabels[i];
        if (!menuBtns_[i].update(touchDown, tx, ty, dtSec)) continue;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, i, 0});
        if (i == 0) enterScreen(AppScreen::InRun);
        else if (i == 1) { settingsReturn_ = AppScreen::Pause; enterScreen(AppScreen::Settings); }
        else if (i == 2) {
            if (activeSlotIdx_ >= 0) core::saveSaveSlot(activeSlotIdx_, slots_[activeSlotIdx_]);
            boss.reset();
            world.reset();
            (void)state;
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
        } else {
            if (activeSlotIdx_ >= 0) core::saveSaveSlot(activeSlotIdx_, slots_[activeSlotIdx_]);
            act.exitApp = true;
        }
        return;
    }
}

void DeckUi::drawSettingsScreen(const GfxEngine& gfx, const PixelFont& font,
                                const core::UserSettings& s) const {
    font.draw("SETTINGS", 160.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    char lbls[8][24]{};
    std::snprintf(lbls[0], 24, "SFX: %s", s.sfxEnabled ? "ON" : "OFF");
    std::snprintf(lbls[1], 24, "VOL: %d%%", static_cast<int>(s.sfxVolume01 * 100.0f + 0.5f));
    std::snprintf(lbls[2], 24, "SHAKE: %s", (s.shakeScale < 0.1f) ? "OFF" : ((s.shakeScale < 0.6f) ? "LOW" : "FULL"));
    std::snprintf(lbls[3], 24, "HITSTOP: %s", s.hitStopFlash ? "ON" : "OFF");
    std::snprintf(lbls[4], 24, "COLOR: %s", s.colorblind == core::ColorblindMode::Deuteranopia ? "DEUTER"
                                          : (s.colorblind == core::ColorblindMode::HighContrast ? "HICONT" : "DEF"));
    std::snprintf(lbls[5], 24, "CAM: %s", s.defaultCameraMode ? "LOCK" : "FOLLOW");
    std::snprintf(lbls[6], 24, "FLIP: %s", (s.flipperMap == core::FlipperMap::DpadAndFace) ? "DPAD+A" : "L+R");
    std::snprintf(lbls[7], 24, "NUDGE: %s", s.nudgeSens == core::NudgeSens::Low ? "LOW"
                                          : (s.nudgeSens == core::NudgeSens::High ? "HIGH" : "MED"));
    for (int i = 0; i < 8; ++i) {
        drawBox(gfx, font, setBtns_[i].x, setBtns_[i].y, setBtns_[i].w, setBtns_[i].h,
                lbls[i], sprites_panel_9slice_idx, pal::kCyanHi);
    }
    const u32 delCol = (activeSlotIdx_ >= 0) ? pal::kCrimsonHi : pal::kSteelMid;
    drawBox(gfx, font, 12.0f, 174.0f, 200.0f, 28.0f,
            (activeSlotIdx_ >= 0) ? "HOLD TO DELETE (2.0S)" : "NO ACTIVE PROFILE",
            sprites_panel_9slice_idx, delCol);
    drawChargeBar(gfx, 12.0f, 204.0f, 200.0f, 8.0f, deleteHoldSec_ / 2.0f, pal::kCrimsonHi, pal::kBgDeep, 0.65f);
    drawBox(gfx, font, 220.0f, 174.0f, 88.0f, 38.0f, "BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi);
}

void DeckUi::drawPauseScreen(const GfxEngine& gfx, const PixelFont& font) const {
    font.draw("PAUSED", 160.0f, 18.0f, 2, pal::kGoldHi, TextAlign::Center, 0.85f);
    static constexpr const char* kLabels[4] = { "RESUME RUN", "SETTINGS", "SAVE & MAIN HUB", "EXIT GAME" };
    static constexpr u32 kCols[4] = { pal::kGoldHi, pal::kCyanHi, pal::kWhiteHi, pal::kCrimsonHi };
    for (int i = 0; i < 4; ++i) {
        drawBox(gfx, font, 40.0f, 48.0f + static_cast<float>(i) * 42.0f, 240.0f, 34.0f,
                kLabels[i], (i == 0) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, kCols[i]);
    }
}

void DeckUi::draw(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state,
                  const core::UserSettings& settings, float fadeAlpha) const {
    drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);
    switch (screen_) {
        case AppScreen::Title:      drawTitleScreen(gfx, font); break;
        case AppScreen::NamePicker: drawNamePickerScreen(gfx, font); break;
        case AppScreen::MainHub:    drawMainHubScreen(gfx, font); break;
        case AppScreen::BallSelect: drawBallSelectScreen(gfx, font); break;
        case AppScreen::MetaShop:   drawMetaShopScreen(gfx, font); break;
        case AppScreen::Tutorial:   drawTutorialScreen(gfx, font); break;
        case AppScreen::Settings:   drawSettingsScreen(gfx, font, settings); break;
        case AppScreen::Pause:      drawPauseScreen(gfx, font); break;
        case AppScreen::InRun: {
            if (state.isPlacingSocketPiece()) {
                drawSocketBlueprintScreen(gfx, font, state);
                break;
            }
            const core::RunPhase ph = state.phase();
            const auto& r = state.run();
            char sub[48]{};
            if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
                drawPlayDeck(gfx, font, state, settings);
            } else if (ph == core::RunPhase::StarterPick) {
                drawOffersScreen(gfx, font, state, "CHOOSE STARTER BONUS", "INCLUDES VOLT BOLT + PICK 1", false, true);
            } else if (ph == core::RunPhase::LevelUpDraft) {
                std::snprintf(sub, sizeof(sub), "XP: %d   COINS: %d   BALLS: %d",
                              static_cast<int>(r.xp), static_cast<int>(r.coins), static_cast<int>(r.prepBallsLeft));
                drawOffersScreen(gfx, font, state, "LEVEL UP DRAFT (PICK 1)", sub, false, false);
                drawBox(gfx, font, 14.0f, 182.0f, 132.0f, 38.0f, "REROLL (15C)",
                        (r.coins >= 15) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                        (r.coins >= 15) ? pal::kGoldHi : pal::kSteelMid);
                drawBox(gfx, font, 154.0f, 182.0f, 152.0f, 38.0f, "SKIP / LAUNCH",
                        sprites_panel_gold_9slice_idx, pal::kGoldHi);
            } else if (ph == core::RunPhase::BetweenShop) {
                const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
                std::snprintf(sub, sizeof(sub), "COINS: %d  LEGEND: %d  DMG+: %d",
                              static_cast<int>(r.coins), leg, static_cast<int>(r.baseDamageBonus));
                drawOffersScreen(gfx, font, state, "CRYPT SHOP", sub, true, false);
                drawBox(gfx, font, 14.0f, 182.0f, 140.0f, 38.0f, "+6 DMG (25C)", sprites_panel_9slice_idx, pal::kAmber);
                drawBox(gfx, font, 166.0f, 182.0f, 140.0f, 38.0f, "NEXT: ROULETTE",
                        sprites_panel_gold_9slice_idx, pal::kGoldHi);
            } else if (ph == core::RunPhase::BoardRoulette) {
                drawRouletteScreen(gfx, font, state);
            } else if (ph == core::RunPhase::RunSummary) {
                drawSummaryScreen(gfx, font, state);
            }
            break;
        }
    }
    drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                    static_cast<float>(cfg::kBottomScreenHeightPx));
}

} // namespace plat
