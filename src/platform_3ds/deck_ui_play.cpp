#include "platform_3ds/deck_ui.h"

#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

void drawRunBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 6, 0.50f);
    font.draw(lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, 1, col, TextAlign::Center, 0.85f);
}

} // namespace

void DeckUi::updateInRun(bool touchDown, int tx, int ty, float dtSec,
                         core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, cfg::TuningConfig& tuning,
                         core::EventBus& bus, core::Rng& rng, DeckActions& act) {
    const core::RunPhase ph = state.phase();
    const bool placing = state.isPlacingSocketPiece();
    if (ph != lastPhase_ || placing != lastPlacingSocket_) {
        lastPhase_ = ph;
        lastPlacingSocket_ = placing;
        inspectingDeck_ = false;
        waitTouchRelease_ = true;
        return;
    }

    if (placing) {
        for (int i = 0; i < cfg::kMaxSockets; ++i) {
            if (socketBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.placePendingSocketPiece(i, world, bus, rng);
                return;
            }
        }
        if (cancelSocketBtn_.update(touchDown, tx, ty, dtSec)) state.cancelPendingSocketPiece(bus);
        return;
    }

    if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
        updateCarousel(touchDown, tx, ty, dtSec, state, world, boss, bus, rng);
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            tuning.showWireframes = !tuning.showWireframes;
            syncWireLabel(tuning.showWireframes);
            act.toggleWire = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (pauseBtn_.update(touchDown, tx, ty, dtSec)) {
            togglePause(state, bus);
            return;
        }
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            act.openDev = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    if (ph == core::RunPhase::StarterPick) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickStarterOption(i, world, bus, rng);
                return;
            }
        }
        return;
    }

    if (ph == core::RunPhase::LevelUpDraft || ph == core::RunPhase::BetweenShop) {
        const bool isDraft = (ph == core::RunPhase::LevelUpDraft);
        if (inspectingDeck_) {
            updateCarousel(touchDown, tx, ty, dtSec, state, world, boss, bus, rng, false);
            primaryBtn_.x = 34.0f; primaryBtn_.y = 186.0f; primaryBtn_.w = 252.0f; primaryBtn_.h = 34.0f;
            if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
                inspectingDeck_ = false;
                waitTouchRelease_ = true;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            return;
        }
        if (deckPeekBtn_.update(touchDown, tx, ty, dtSec)) {
            inspectingDeck_ = true;
            waitTouchRelease_ = true;
            prevBtn_.x = 6.0f; prevBtn_.y = 86.0f; prevBtn_.w = 24.0f; prevBtn_.h = 34.0f; prevBtn_.label = "<";
            nextBtn_.x = 290.0f; nextBtn_.y = 86.0f; nextBtn_.w = 24.0f; nextBtn_.h = 34.0f; nextBtn_.label = ">";
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                if (isDraft) state.buyDraftOption(i, world, bus, rng);
                else state.buyShopOption(i, bus);
                return;
            }
        }
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 182.0f;
        secondaryBtn_.w = isDraft ? 132.0f : 140.0f; secondaryBtn_.h = 38.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (isDraft) state.rerollDraftOffers(bus, rng);
            else state.buyShopBonusUpgrade(bus);
        }
        primaryBtn_.x = isDraft ? 154.0f : 166.0f; primaryBtn_.y = 182.0f;
        primaryBtn_.w = isDraft ? 152.0f : 140.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (isDraft) state.finishDraftAndLaunch(world, bus, rng);
            else state.enterBoardRoulette(bus, rng);
        }
        return;
    }

    if (ph == core::RunPhase::BoardRoulette) {
        for (int i = 0; i < 2; ++i) {
            if (rouletteBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickRouletteOption(i, world, bus, rng);
                return;
            }
        }
        primaryBtn_.x = 34.0f; primaryBtn_.y = 182.0f; primaryBtn_.w = 252.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) state.spinFreeRoulette(world, bus, rng);
        return;
    }

    if (ph == core::RunPhase::RunSummary) {
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 184.0f; secondaryBtn_.w = 142.0f; secondaryBtn_.h = 36.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
            boss.reset();
            world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        primaryBtn_.x = 164.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 36.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
            startNewRunFlow(state, world, boss, rng);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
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
                if (inspectingDeck_) {
                    drawPlayDeck(gfx, font, state, settings, true);
                } else {
                    std::snprintf(sub, sizeof(sub), "XP:%d  C:%d  BALLS:%d",
                                  static_cast<int>(r.xp), static_cast<int>(r.coins), static_cast<int>(r.prepBallsLeft));
                    drawOffersScreen(gfx, font, state, "LEVEL UP DRAFT", sub, false, false, true);
                    drawRunBox(gfx, font, 14.0f, 182.0f, 132.0f, 38.0f, "REROLL (15C)",
                               (r.coins >= 15) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                               (r.coins >= 15) ? pal::kGoldHi : pal::kSteelMid);
                    drawRunBox(gfx, font, 154.0f, 182.0f, 152.0f, 38.0f, "SKIP / LAUNCH",
                               sprites_panel_gold_9slice_idx, pal::kGoldHi);
                }
            } else if (ph == core::RunPhase::BetweenShop) {
                if (inspectingDeck_) {
                    drawPlayDeck(gfx, font, state, settings, true);
                } else {
                    const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
                    std::snprintf(sub, sizeof(sub), "C:%d  LEG:%d  DMG+%d",
                                  static_cast<int>(r.coins), leg, static_cast<int>(r.baseDamageBonus));
                    drawOffersScreen(gfx, font, state, "CRYPT SHOP", sub, true, false, true);
                    drawRunBox(gfx, font, 14.0f, 182.0f, 140.0f, 38.0f, "+6 DMG (25C)", sprites_panel_9slice_idx, pal::kAmber);
                    drawRunBox(gfx, font, 166.0f, 182.0f, 140.0f, 38.0f, "NEXT: ROULETTE",
                               sprites_panel_gold_9slice_idx, pal::kGoldHi);
                }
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
