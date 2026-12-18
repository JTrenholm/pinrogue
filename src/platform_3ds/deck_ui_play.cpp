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

size_t badgeSpriteForDef(const data::ItemDef& def) {
    if (def.rarity == data::ItemRarity::Cursed) return sprites_badge_cursed_idx;
    switch (def.archetype) {
        case data::Archetype::Volt:    return sprites_badge_volt_idx;
        case data::Archetype::Swarm:   return sprites_badge_swarm_idx;
        case data::Archetype::Kinetic: return sprites_badge_kinetic_idx;
        case data::Archetype::Greed:   return sprites_badge_greed_idx;
        default:                       return sprites_badge_volt_idx;
    }
}

u32 frameTintForDef(const data::ItemDef& def) {
    if (def.rarity == data::ItemRarity::Cursed) return pal::kCrimsonHi;
    switch (def.archetype) {
        case data::Archetype::Volt:    return pal::kCyanBright;
        case data::Archetype::Swarm:   return pal::kVioletBright;
        case data::Archetype::Kinetic: return pal::kAmber;
        case data::Archetype::Greed:   return pal::kGoldHi;
        default:                       return pal::kSteelLight;
    }
}

} // namespace

bool hasDedicatedCardSprite(const data::ItemDef& def, size_t& outSpriteIdx) {
    switch (def.id) {
        case 1: outSpriteIdx = sprites_card_volt_idx; return true;
        case 2: outSpriteIdx = sprites_card_split_idx; return true;
        case 3: outSpriteIdx = sprites_card_magnet_idx; return true;
        case 4: outSpriteIdx = sprites_card_overclock_idx; return true;
        case 5: outSpriteIdx = sprites_card_aegis_idx; return true;
        case 6: outSpriteIdx = sprites_card_gold_burst_idx; return true;
        case 7: outSpriteIdx = sprites_card_nova_idx; return true;
        case 8: outSpriteIdx = sprites_card_turret_idx; return true;
        case 9: outSpriteIdx = sprites_card_cursed_pact_idx; return true;
        default: return false;
    }
}

size_t itemIconSpriteForDef(const data::ItemDef& def) {
    switch (def.id) {
        case 1:  return sprites_item_arc_relay_idx;
        case 2:  return sprites_item_twin_prism_idx;
        case 3:  return sprites_item_magnet_coil_idx;
        case 4:  return sprites_item_overclock_idx;
        case 5:  return sprites_item_shield_cell_idx;
        case 6:  return sprites_item_lucky_chip_idx;
        case 7:  return sprites_item_nitro_plunger_idx;
        case 8:  return sprites_helper_turret_idx;
        case 9:  return sprites_item_blood_chalice_idx;
        case 10: return sprites_piece_tesla_idx;
        case 11: return sprites_piece_booster_idx;
        case 12: return sprites_piece_spinner_idx;
        case 13: return sprites_piece_sawblade_idx;
        case 14: return sprites_piece_grav_well_idx;
        case 15: return sprites_piece_coin_mint_idx;
        case 20: return sprites_item_lead_core_idx;
        case 21: return sprites_item_glass_flipper_idx;
        case 22: return sprites_item_debt_ledger_idx;
        case 30: return sprites_item_phoenix_core_idx;
        case 31: return sprites_item_last_stand_idx;
        case 32: return sprites_item_arc_relay_idx;
        case 33: return sprites_item_coin_mint_idx;
        case 34: return sprites_item_shatter_core_idx;
        case 35: return sprites_helper_turret_idx;
        default: return sprites_item_magnet_coil_idx;
    }
}

void drawCardArt(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                 float scale, float angleRad, float depth, bool ready, bool isFocused) {
    const u32 archCol = frameTintForDef(def);
    size_t cardSpr = 0;
    if (hasDedicatedCardSprite(def, cardSpr)) {
        if (isFocused) {
            gfx.drawSpriteCentered(cardSpr, cx, cy, depth - 0.005f,
                                   scale * 1.07f, scale * 1.07f, angleRad,
                                   ready ? pal::kGoldHi : archCol, 1.0f);
        }
        gfx.drawSpriteCentered(cardSpr, cx, cy, depth, scale, scale, angleRad,
                               ready ? 0xFFFFFFFFu : pal::kBgDeep, ready ? 0.0f : 0.48f);
        return;
    }

    const float w = 88.0f * scale, h = 112.0f * scale;
    const size_t panelIdx = (def.archetype == data::Archetype::Greed || def.rarity == data::ItemRarity::Epic)
        ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    if (isFocused) {
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx, cx - w * 0.54f, cy - h * 0.54f,
                      w * 1.08f, h * 1.08f, 8, depth - 0.005f, ready ? pal::kGoldHi : archCol, 1.0f);
    }
    drawNineSlice(gfx, panelIdx, cx - w * 0.5f, cy - h * 0.5f, w, h, 8, depth,
                  ready ? archCol : pal::kBgDeep, ready ? 0.18f : 0.48f);
    gfx.drawRectSolid(cx - 28.0f * scale, cy - 42.0f * scale, 56.0f * scale, 48.0f * scale,
                      depth + 0.005f, pal::kBgDeep);
    gfx.drawSpriteCentered(itemIconSpriteForDef(def), cx, cy - 18.0f * scale, depth + 0.01f,
                           1.8f * scale, 1.8f * scale, angleRad,
                           ready ? 0xFFFFFFFFu : pal::kBgDeep, ready ? 0.0f : 0.45f);
    gfx.drawSpriteCentered(badgeSpriteForDef(def), cx + 26.0f * scale, cy - 38.0f * scale,
                           depth + 0.015f, scale, scale);
}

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
        case AppScreen::Logbook:    drawLogbookScreen(gfx, font); break;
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
                drawOffersScreen(gfx, font, state, "CHOOSE STARTER BONUS", "PICK 1 STARTER ITEM", false, true);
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
                    char dmgLbl[24]{};
                    std::snprintf(dmgLbl, sizeof(dmgLbl), "+6 DMG (%dC)", state.shopDmgCost());
                    drawRunBox(gfx, font, 14.0f, 182.0f, 140.0f, 38.0f, dmgLbl, sprites_panel_9slice_idx, pal::kAmber);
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
