#include "platform_3ds/deck_ui.h"

#include <algorithm>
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
        lastPhase_ = ph; lastPlacingSocket_ = placing;
        inspectingDeck_ = false; waitTouchRelease_ = true;
        return;
    }

    if (placing) {
        for (int i = 0; i < cfg::kMaxSockets; ++i) {
            if (socketBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.placePendingSocketPiece(i, world, bus, rng); return;
            }
        }
        if (cancelSocketBtn_.update(touchDown, tx, ty, dtSec)) state.cancelPendingSocketPiece(bus);
        return;
    }

    if (state.isFreePlay()) {
        if (state.isFreePlayGameOver()) {
            secondaryBtn_.x = 14.0f; secondaryBtn_.y = 184.0f; secondaryBtn_.w = 142.0f; secondaryBtn_.h = 36.0f;
            primaryBtn_.x = 164.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 36.0f;
            if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
                state.exitFreePlay(); boss.reset(); world.reset();
                freePlayScrollY_ = 0.0f; enterScreen(AppScreen::FreePlay);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            } else if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
                startFreePlayFlow(static_cast<data::BiomeId>(state.run().currentBiomeId), state, world, boss, rng);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            return;
        }
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            tuning.showWireframes = !tuning.showWireframes; syncWireLabel(tuning.showWireframes);
            act.toggleWire = true; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (pauseBtn_.update(touchDown, tx, ty, dtSec)) { togglePause(state, bus); return; }
        devBtn_.x = 214.0f; devBtn_.y = 186.0f; devBtn_.w = 92.0f; devBtn_.h = 34.0f;
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            state.exitFreePlay(); boss.reset(); world.reset();
            freePlayScrollY_ = 0.0f; enterScreen(AppScreen::FreePlay);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
        updateCarousel(touchDown, tx, ty, dtSec, state, world, boss, bus, rng);
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            tuning.showWireframes = !tuning.showWireframes; syncWireLabel(tuning.showWireframes);
            act.toggleWire = true; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (pauseBtn_.update(touchDown, tx, ty, dtSec)) { togglePause(state, bus); return; }
        devBtn_.x = 214.0f; devBtn_.y = 186.0f; devBtn_.w = 92.0f; devBtn_.h = 34.0f;
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            act.openDev = true; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    if (ph == core::RunPhase::StarterPick) {
        for (int i = 0; i < 3; ++i) {
            offerBtns_[i].x = 14.0f + static_cast<float>(i) * 102.0f;
            offerBtns_[i].y = 46.0f; offerBtns_[i].w = 88.0f; offerBtns_[i].h = 122.0f;
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickStarterOption(i, world, bus, rng); return;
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
                inspectingDeck_ = false; waitTouchRelease_ = true;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            return;
        }
        if (deckPeekBtn_.update(touchDown, tx, ty, dtSec)) {
            inspectingDeck_ = true; waitTouchRelease_ = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }
        const int nOffers = isDraft ? 3 : 4;
        for (int i = 0; i < nOffers; ++i) {
            if (isDraft) {
                offerBtns_[i].x = 14.0f + static_cast<float>(i) * 102.0f;
                offerBtns_[i].y = 46.0f; offerBtns_[i].w = 88.0f; offerBtns_[i].h = 122.0f;
            } else {
                offerBtns_[i].x = 10.0f + static_cast<float>(i) * 76.0f;
                offerBtns_[i].y = 38.0f; offerBtns_[i].w = 72.0f; offerBtns_[i].h = 102.0f;
            }
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                if (isDraft) state.buyDraftOption(i, world, bus, rng);
                else state.buyShopOption(i, bus);
                return;
            }
        }
        if (!isDraft) {
            for (int u = 0; u < 3; ++u) {
                shopUtilBtns_[u].x = 10.0f + static_cast<float>(u) * 102.0f;
                shopUtilBtns_[u].y = 156.0f; shopUtilBtns_[u].w = 96.0f; shopUtilBtns_[u].h = 26.0f;
                if (shopUtilBtns_[u].update(touchDown, tx, ty, dtSec)) {
                    if (u == 0) state.rerollShopOffers(bus, rng);
                    else if (u == 1) state.buyShopHullPatch(bus);
                    else state.buyShopMk2Upgrade(bus);
                    return;
                }
            }
        }
        secondaryBtn_.x = isDraft ? 14.0f : 10.0f; secondaryBtn_.y = isDraft ? 182.0f : 188.0f;
        secondaryBtn_.w = isDraft ? 132.0f : 146.0f; secondaryBtn_.h = isDraft ? 38.0f : 34.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (isDraft) state.rerollDraftOffers(bus, rng);
            else state.buyShopBonusUpgrade(bus);
        }
        primaryBtn_.x = isDraft ? 154.0f : 164.0f; primaryBtn_.y = isDraft ? 182.0f : 188.0f;
        primaryBtn_.w = isDraft ? 152.0f : 146.0f; primaryBtn_.h = isDraft ? 38.0f : 34.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (isDraft) state.finishDraftAndLaunch(world, bus, rng);
            else state.enterBoardRoulette(bus, rng);
        }
        return;
    }

    if (ph == core::RunPhase::BoardRoulette) {
        for (int i = 0; i < 2; ++i) {
            if (rouletteBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickRouletteOption(i, world, boss, bus, rng); return;
            }
        }
        primaryBtn_.x = 34.0f; primaryBtn_.y = 182.0f; primaryBtn_.w = 252.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) state.spinFreeRoulette(world, boss, bus, rng);
        return;
    }

    if (ph == core::RunPhase::RunSummary) {
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 184.0f; secondaryBtn_.w = 142.0f; secondaryBtn_.h = 36.0f;
        primaryBtn_.x = 164.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 36.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
            boss.reset(); world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        } else if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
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
        case AppScreen::FreePlay:   drawFreePlayScreen(gfx, font); break;
        case AppScreen::Logbook:    drawLogbookScreen(gfx, font); break;
        case AppScreen::Tutorial:   drawTutorialScreen(gfx, font); break;
        case AppScreen::Settings:   drawSettingsScreen(gfx, font, settings); break;
        case AppScreen::Pause:      drawPauseScreen(gfx, font); break;
        case AppScreen::InRun: {
            if (state.isPlacingSocketPiece()) { drawSocketBlueprintScreen(gfx, font, state); break; }
            if (state.isFreePlay()) { drawFreePlayDeck(gfx, font, state); break; }
            const core::RunPhase ph = state.phase();
            const auto& r = state.run();
            char sub[48]{};
            if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
                drawPlayDeck(gfx, font, state, settings);
            } else if (ph == core::RunPhase::StarterPick) {
                drawOffersScreen(gfx, font, state, "CHOOSE STARTER BONUS", "PICK 1 STARTER ITEM", false, true);
            } else if (ph == core::RunPhase::LevelUpDraft) {
                if (inspectingDeck_) drawPlayDeck(gfx, font, state, settings, true);
                else {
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
                if (inspectingDeck_) drawPlayDeck(gfx, font, state, settings, true);
                else {
                    const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
                    std::snprintf(sub, sizeof(sub), "C:%d  LEG:%d  HULL:%d",
                                  static_cast<int>(r.coins), leg, static_cast<int>(r.bossHullHearts));
                    drawOffersScreen(gfx, font, state, "CRYPT SHOP", sub, true, false, true);
                    char rrLbl[18]{}, dmgLbl[24]{};
                    const int rrCost = state.shopRerollCost();
                    std::snprintf(rrLbl, sizeof(rrLbl), "REROLL %dC", rrCost);
                    drawRunBox(gfx, font, 10.0f, 156.0f, 96.0f, 26.0f, rrLbl,
                               sprites_panel_9slice_idx, (r.coins >= rrCost) ? pal::kCyanHi : pal::kSteelMid);
                    drawRunBox(gfx, font, 112.0f, 156.0f, 96.0f, 26.0f, "HULL 75C",
                               sprites_panel_9slice_idx, (r.coins >= 75) ? pal::kGoldHi : pal::kSteelMid);
                    const bool mk2Ok = state.canBuyShopMk2() && (r.coins >= 90);
                    drawRunBox(gfx, font, 214.0f, 156.0f, 96.0f, 26.0f,
                               state.canBuyShopMk2() ? "MK II 90C" : "MK II MAX",
                               sprites_panel_9slice_idx, mk2Ok ? pal::kGoldHi : pal::kSteelMid);
                    std::snprintf(dmgLbl, sizeof(dmgLbl), "+6 DMG (%dC)", state.shopDmgCost());
                    drawRunBox(gfx, font, 10.0f, 188.0f, 146.0f, 34.0f, dmgLbl, sprites_panel_9slice_idx, pal::kAmber);
                    drawRunBox(gfx, font, 164.0f, 188.0f, 146.0f, 34.0f, "NEXT: ROULETTE",
                               sprites_panel_gold_9slice_idx, pal::kGoldHi);
                }
            } else if (ph == core::RunPhase::BoardRoulette) drawRouletteScreen(gfx, font, state);
            else if (ph == core::RunPhase::RunSummary) drawSummaryScreen(gfx, font, state);
            break;
        }
    }
    drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                    static_cast<float>(cfg::kBottomScreenHeightPx));
}

} // namespace plat
