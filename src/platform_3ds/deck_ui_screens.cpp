#include "platform_3ds/deck_ui.h"

#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

size_t spriteForItem(const data::ItemDef& def) {
    switch (def.id) {
        case 1:  return sprites_card_volt_idx;
        case 2:  return sprites_card_split_idx;
        case 3:  return sprites_card_magnet_idx;
        case 4:  return sprites_item_overclock_idx;
        case 5:  return sprites_item_shield_cell_idx;
        case 6:  return sprites_item_lucky_chip_idx;
        case 10: return sprites_piece_tesla_idx;
        case 11: return sprites_piece_booster_idx;
        case 12: return sprites_piece_spinner_idx;
        case 20: return sprites_item_lead_core_idx;
        case 21: return sprites_item_glass_flipper_idx;
        case 22: return sprites_item_debt_ledger_idx;
        case 30: return sprites_item_phoenix_core_idx;
        case 31: return sprites_item_heavy_spring_idx;
        case 32: return sprites_item_capacitor_idx;
        case 33: return sprites_item_coin_mint_idx;
        case 34: return sprites_item_twin_prism_idx;
        case 35: return sprites_helper_turret_idx;
        default: return sprites_item_magnet_coil_idx;
    }
}

u32 colorForArchetype(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return pal::kCyanBright;
        case data::Archetype::Swarm:   return pal::kVioletBright;
        case data::Archetype::Kinetic: return pal::kAmber;
        case data::Archetype::Greed:   return pal::kGoldHi;
        default:                       return pal::kSteelLight;
    }
}

const char* archShort(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return "VOLT";
        case data::Archetype::Swarm:   return "SWARM";
        case data::Archetype::Kinetic: return "KINETIC";
        case data::Archetype::Greed:   return "GREED";
        default:                       return "CORE";
    }
}

} // namespace

void DeckUi::drawOffersScreen(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState& state, const char* title,
                              const char* subLine, bool isCoins, bool isFree) const {
    const auto& r = state.run();
    font.draw(title, 160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.draw(subLine, 160.0f, 26.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);

    for (int i = 0; i < 3; ++i) {
        const core::OfferSlot& off = state.offer(i);
        const TouchButton& b = offerBtns_[i];
        const float cx = b.x + b.w * 0.5f;
        drawNineSlice(gfx, off.sold ? sprites_panel_9slice_idx : sprites_panel_gold_9slice_idx,
                      b.x, b.y, b.w, b.h, 8, 0.45f);
        if (off.itemId == 0) {
            font.draw("NONE", cx, b.y + 52.0f, 1, pal::kSteelMid, TextAlign::Center, 0.85f);
            continue;
        }
        const data::ItemDef* def = data::findItemById(off.itemId);
        if (!def) continue;
        const u32 archCol = colorForArchetype(def->archetype);
        gfx.drawSpriteCentered(spriteForItem(*def), cx, b.y + 28.0f, 0.55f, 1.35f, 1.35f);
        font.draw(def->cardTag, cx, b.y + 54.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        font.draw(archShort(def->archetype), cx, b.y + 68.0f, 1, archCol, TextAlign::Center, 0.85f);
        font.draw((def->kind == data::ItemKind::TablePiece) ? "SOCKET"
                : ((def->kind == data::ItemKind::ActiveCard) ? "CARD" : "RELIC"),
                  cx, b.y + 82.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);

        if (off.sold) {
            font.draw("OWNED", cx, b.y + 102.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);
        } else if (isFree) {
            font.draw("PICK!", cx, b.y + 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        } else {
            const int balance = isCoins ? static_cast<int>(r.coins) : static_cast<int>(r.xp);
            const bool afford = (balance >= off.cost);
            font.drawf(cx, b.y + 102.0f, 1, afford ? pal::kGoldHi : pal::kCrimsonHi,
                       TextAlign::Center, 0.85f, "%d %s", off.cost, isCoins ? "C" : "XP");
        }
    }
    font.draw(state.statusLine(), 160.0f, 170.0f, 1, pal::kAmber, TextAlign::Center, 0.85f);
}

void DeckUi::drawRouletteScreen(const GfxEngine& gfx, const PixelFont& font,
                                const core::GameState& state) const {
    const auto& r = state.run();
    const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
    font.draw("2-BOARD ROULETTE", 160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 26.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f,
               "NEXT: FLOOR %d   LEGEND: %d", static_cast<int>(r.floorNum) + 1, leg);

    const uint8_t opts[2] = { r.nextOptionA, r.nextOptionB };
    for (int i = 0; i < 2; ++i) {
        const TouchButton& b = rouletteBtns_[i];
        const float cx = b.x + b.w * 0.5f;
        const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(opts[i]));
        drawNineSlice(gfx, sprites_panel_9slice_idx, b.x, b.y, b.w, b.h, 8, 0.45f);
        gfx.drawSpriteCentered(sprites_roulette_pointer_idx, cx, b.y + 22.0f, 0.55f);
        font.draw(mut.name, cx, b.y + 42.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        font.draw(mut.summary, cx, b.y + 62.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        font.draw(leg >= 5 ? "PICK (5L)" : "NEED 5L", cx, b.y + 92.0f, 1,
                  (leg >= 5) ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);
    }

    TouchButton spin = primaryBottomBtn_;
    spin.x = 34.0f; spin.w = 252.0f; spin.label = "FREE RANDOM SPIN!";
    spin.draw(gfx, font, 0.60f);
}

void DeckUi::drawSummaryScreen(const GfxEngine& gfx, const PixelFont& font,
                               const core::GameState& state) const {
    const auto& r = state.run();
    const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
    const int cos = state.slot() ? static_cast<int>(state.slot()->cosmicShards) : 0;
    font.draw("RUN SUMMARY", 160.0f, 14.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 30.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
               "FLOOR %d REACHED", static_cast<int>(r.floorNum));

    drawNineSlice(gfx, sprites_panel_9slice_idx, 16.0f, 48.0f, 288.0f, 122.0f, 8, 0.45f);
    font.drawf(28.0f, 62.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.85f, "BOSS DMG: %d", static_cast<int>(r.runBossDamage));
    font.drawf(28.0f, 80.0f, 1, pal::kCyanHi, TextAlign::Left, 0.85f, "BUMPERS : %d", static_cast<int>(r.runBumpersHit));
    font.drawf(28.0f, 98.0f, 1, pal::kAmber, TextAlign::Left, 0.85f, "MAX CMBO: %dX", static_cast<int>(r.runMaxCombo));
    font.drawf(170.0f, 62.0f, 1, pal::kVioletHi, TextAlign::Left, 0.85f, "MINIONS : %d", static_cast<int>(r.runMinionsKilled));
    font.drawf(170.0f, 80.0f, 1, pal::kCyanHi, TextAlign::Left, 0.85f, "RAMPS   : %d", static_cast<int>(r.runRampsCleared));
    font.drawf(170.0f, 98.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f, "DIVES   : %d", static_cast<int>(r.runDivesUsed));
    font.drawf(160.0f, 134.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
               "LEGEND: %d (+%d)   COSMIC: %d", leg, static_cast<int>(r.runLegendEarned), cos);

    TouchButton restart = primaryBottomBtn_;
    restart.x = 34.0f; restart.w = 252.0f; restart.label = "START NEW RUN";
    restart.draw(gfx, font, 0.60f);
}

void DeckUi::draw(const GfxEngine& gfx, const PixelFont& font,
                  const core::GameState& state, float fadeAlpha) const {
    drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);
    const core::RunPhase ph = state.phase();
    const auto& r = state.run();
    char sub[48]{};

    if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
        drawPlayDeck(gfx, font, state);
    } else if (ph == core::RunPhase::StarterPick) {
        drawOffersScreen(gfx, font, state, "CHOOSE STARTER BONUS",
                         "INCLUDES VOLT BOLT + PICK 1", false, true);
    } else if (ph == core::RunPhase::LevelUpDraft) {
        std::snprintf(sub, sizeof(sub), "XP: %d   COINS: %d   BALLS: %d",
                      static_cast<int>(r.xp), static_cast<int>(r.coins), static_cast<int>(r.prepBallsLeft));
        drawOffersScreen(gfx, font, state, "LEVEL UP DRAFT", sub, false, false);
        TouchButton skip = primaryBottomBtn_;
        skip.x = 34.0f; skip.w = 252.0f; skip.label = "SKIP / LAUNCH BALL";
        skip.draw(gfx, font, 0.60f);
    } else if (ph == core::RunPhase::BetweenShop) {
        const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
        std::snprintf(sub, sizeof(sub), "COINS: %d  LEGEND: %d  DMG+: %d",
                      static_cast<int>(r.coins), leg, static_cast<int>(r.baseDamageBonus));
        drawOffersScreen(gfx, font, state, "CRYPT SHOP", sub, true, false);
        secondaryBottomBtn_.draw(gfx, font, 0.60f);
        TouchButton next = primaryBottomBtn_;
        next.x = 166.0f; next.w = 140.0f; next.label = "NEXT: ROULETTE";
        next.draw(gfx, font, 0.60f);
    } else if (ph == core::RunPhase::BoardRoulette) {
        drawRouletteScreen(gfx, font, state);
    } else if (ph == core::RunPhase::RunSummary) {
        drawSummaryScreen(gfx, font, state);
    }

    drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                    static_cast<float>(cfg::kBottomScreenHeightPx));
}

} // namespace plat
