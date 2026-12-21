#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "data/constants.h"
#include "content.h"
#include "sprites.h"

namespace plat {
namespace {

size_t cardFrameForDef(const data::ItemDef& def) {
    if (def.hardOnly) return content_frame_card_apex_idx;
    if (def.rarity == data::ItemRarity::Cursed) return content_frame_card_cursed_idx;
    switch (def.archetype) {
        case data::Archetype::Volt:    return content_frame_card_volt_idx;
        case data::Archetype::Swarm:   return content_frame_card_swarm_idx;
        case data::Archetype::Kinetic: return content_frame_card_kinetic_idx;
        case data::Archetype::Greed:   return content_frame_card_greed_idx;
        default:                       return content_frame_card_volt_idx;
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

const char* pieceLabel(data::TablePieceKind kind) {
    if (kind == data::TablePieceKind::None) return "EMPTY";
    if (const auto* d = data::findItemByPieceKind(kind)) return d->cardTag;
    return "PIECE";
}

void drawBtnPanel(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                  const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 6, 0.50f);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 8.0f, 1, col, TextAlign::Center, 0.85f);
}

}

void drawFocusOutline(const GfxEngine& gfx, float x, float y, float w, float h, float depth) {
    const u32 c = pal::kCyanBright;
    gfx.drawRectSolid(x - 2.0f, y - 2.0f, w + 4.0f, 2.0f, depth, c);
    gfx.drawRectSolid(x - 2.0f, y + h,    w + 4.0f, 2.0f, depth, c);
    gfx.drawRectSolid(x - 2.0f, y,        2.0f,     h,    depth, c);
    gfx.drawRectSolid(x + w,    y,        2.0f,     h,    depth, c);
}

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

void drawItemIcon(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                  float maxBoxPx, float depth) {
    if (def.kind == data::ItemKind::TablePiece) {
        const int16_t pc = data::pieceContentSpriteIdx(def.pieceKind);
        if (pc >= 0) {
            float w = 24.0f, h = 24.0f;
            gfx.getContentSpriteSize(static_cast<size_t>(pc), w, h);
            const float sc = std::min(maxBoxPx / std::max(1.0f, w), maxBoxPx / std::max(1.0f, h));
            gfx.drawContentSpriteCentered(static_cast<size_t>(pc), cx, cy, depth, sc, sc);
            return;
        }
    }
    if (def.contentIconIdx >= 0) {
        float w = 20.0f, h = 20.0f;
        gfx.getContentSpriteSize(static_cast<size_t>(def.contentIconIdx), w, h);
        const float sc = std::min(maxBoxPx / std::max(1.0f, w), maxBoxPx / std::max(1.0f, h));
        gfx.drawContentSpriteCentered(static_cast<size_t>(def.contentIconIdx), cx, cy, depth, sc, sc);
        return;
    }
    size_t sprIdx = 0;
    if (!hasDedicatedCardSprite(def, sprIdx)) sprIdx = itemIconSpriteForDef(def);
    float w = 24.0f, h = 24.0f;
    gfx.getSpriteSize(sprIdx, w, h);
    const float sc = std::min(maxBoxPx / std::max(1.0f, w), maxBoxPx / std::max(1.0f, h));
    gfx.drawSpriteCentered(sprIdx, cx, cy, depth, sc, sc);
}

void drawCardArt(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                 float scale, float angleRad, float depth, bool ready, bool isFocused) {
    const u32 archCol = frameTintForDef(def);
    size_t cardSpr = 0;
    if (def.contentIconIdx < 0 && hasDedicatedCardSprite(def, cardSpr)) {
        if (isFocused) {
            gfx.drawSpriteCentered(cardSpr, cx, cy, depth - 0.005f,
                                   scale * 1.07f, scale * 1.07f, angleRad,
                                   ready ? pal::kGoldHi : archCol, 1.0f);
        }
        gfx.drawSpriteCentered(cardSpr, cx, cy, depth, scale, scale, angleRad,
                               ready ? 0xFFFFFFFFu : pal::kBgDeep, ready ? 0.0f : 0.48f);
        return;
    }
    const size_t frameIdx = cardFrameForDef(def);
    if (isFocused) {
        gfx.drawContentSpriteCentered(frameIdx, cx, cy, depth - 0.005f,
                                      scale * 1.07f, scale * 1.07f, angleRad,
                                      ready ? pal::kGoldHi : archCol, 1.0f);
    }
    gfx.drawContentSpriteCentered(frameIdx, cx, cy, depth, scale, scale, angleRad,
                                  ready ? 0xFFFFFFFFu : pal::kBgDeep, ready ? 0.0f : 0.48f);
    if (def.contentIconIdx >= 0) {
        const float ix = cx + std::sin(angleRad) * 18.0f * scale;
        const float iy = cy - std::cos(angleRad) * 18.0f * scale;
        gfx.drawContentSpriteCentered(static_cast<size_t>(def.contentIconIdx), ix, iy, depth + 0.01f,
                                      2.0f * scale, 2.0f * scale, angleRad,
                                      ready ? 0xFFFFFFFFu : pal::kBgDeep, ready ? 0.0f : 0.45f);
    }
}

void DeckUi::drawOffersScreen(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState& state, const char* title,
                              const char* subLine, bool isCoins, bool isFree, bool showDeckBtn) const {
    const auto& r = state.run();
    const int nOffers = state.offerCount();
    const bool compact = (nOffers == 4);

    if (compact && isCoins) {
        const auto mKind = state.shopMerchant();
        const bool isDevil = (mKind == core::ShopMerchantKind::DevilCursed);
        const float textX = (mKind == core::ShopMerchantKind::FlipAndFlop) ? 74.0f : 46.0f;
        if (mKind == core::ShopMerchantKind::FlipAndFlop) {
            gfx.drawContentSpriteCentered(content_merchant_flip_idx, 24.0f, 24.0f, 0.62f, 1.0f, 1.0f);
            gfx.drawContentSpriteCentered(content_merchant_flop_idx, 56.0f, 24.0f, 0.62f, 1.0f, 1.0f);
        } else if (mKind == core::ShopMerchantKind::SoloFlipPieces) {
            gfx.drawContentSpriteCentered(content_merchant_flip_idx, 26.0f, 24.0f, 0.62f, 1.0f, 1.0f);
        } else if (mKind == core::ShopMerchantKind::SoloFlopRelics) {
            gfx.drawContentSpriteCentered(content_merchant_flop_idx, 26.0f, 24.0f, 0.62f, 1.0f, 1.0f);
        } else {
            gfx.drawContentSpriteCentered(content_merchant_devil_idx, 26.0f, 24.0f, 0.62f, 1.0f, 1.0f);
        }

        drawFittedText(font, title, textX, 9.0f, 228.0f - textX, 1,
                       isDevil ? pal::kCrimsonHi : pal::kGoldHi, TextAlign::Left, 0.85f);
        drawFittedText(font, subLine, textX, 19.0f, 228.0f - textX, 1, pal::kCyanHi, TextAlign::Left, 0.85f);

        char deckLbl[14]{};
        std::snprintf(deckLbl, sizeof(deckLbl), "DECK %d/%d",
                      static_cast<int>(r.handCardCount), data::kMaxHandCards);
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx,
                      deckPeekBtn_.x, deckPeekBtn_.y, deckPeekBtn_.w, deckPeekBtn_.h, 4, 0.50f);
        font.draw(deckLbl, deckPeekBtn_.x + deckPeekBtn_.w * 0.5f,
                  deckPeekBtn_.y + (deckPeekBtn_.h - 8.0f) * 0.5f,
                  1, pal::kGoldHi, TextAlign::Center, 0.85f);

        gfx.drawRectSolid(10.0f, 31.0f, 300.0f, 12.0f, 0.44f, pal::kBgDeep);
        drawFittedText(font, state.shopMerchantBanter(), 160.0f, 33.0f, 292.0f, 1,
                       isDevil ? pal::kCrimsonHi : pal::kAmber, TextAlign::Center, 0.85f);
    } else if (showDeckBtn) {
        font.draw(title, 16.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f);
        font.draw(subLine, 16.0f, 22.0f, 1, pal::kCyanHi, TextAlign::Left, 0.85f);
        char deckLbl[16]{};
        std::snprintf(deckLbl, sizeof(deckLbl), "DECK %d/%d",
                      static_cast<int>(r.handCardCount), data::kMaxHandCards);
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx,
                      deckPeekBtn_.x, deckPeekBtn_.y, deckPeekBtn_.w, deckPeekBtn_.h, 6, 0.50f);
        font.draw(deckLbl, deckPeekBtn_.x + deckPeekBtn_.w * 0.5f,
                  deckPeekBtn_.y + (deckPeekBtn_.h - 8.0f) * 0.5f,
                  1, pal::kGoldHi, TextAlign::Center, 0.85f);
    } else {
        font.draw(title, 160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        font.draw(subLine, 160.0f, 22.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
    }

    for (int i = 0; i < nOffers; ++i) {
        const core::OfferSlot& off = state.offer(i);
        const TouchButton& b = offerBtns_[i];
        const float cx = b.x + b.w * 0.5f;
        drawNineSlice(gfx, off.sold ? sprites_panel_9slice_idx : sprites_panel_gold_9slice_idx,
                      b.x, b.y, b.w, b.h, compact ? 5 : 6, 0.45f);
        if (menuCursor_ == i) drawFocusOutline(gfx, b.x, b.y, b.w, b.h, 0.80f);
        if (off.itemId == 0) {
            font.draw("NONE", cx, b.y + b.h * 0.45f, 1, pal::kSteelMid, TextAlign::Center, 0.85f);
            continue;
        }
        const data::ItemDef* def = data::findItemById(off.itemId);
        if (!def) continue;
        const u32 archCol = colorForArchetype(def->archetype);
        const float boxPx = compact ? 26.0f : 34.0f;
        drawItemIcon(gfx, *def, cx, b.y + (compact ? 19.0f : 26.0f), boxPx, 0.55f);
        if (!off.sold && def->archetype != data::Archetype::None) {
            const auto synNow = state.synergies();
            const int curArch = (def->archetype == data::Archetype::Kinetic) ? synNow.kinetic
                              : ((def->archetype == data::Archetype::Swarm) ? synNow.swarm
                              : ((def->archetype == data::Archetype::Volt) ? synNow.volt : synNow.greed));
            if (curArch == 1 || curArch == 3) {
                const bool hit4 = (curArch == 3);
                const float pw = compact ? 26.0f : 30.0f;
                const float px = b.x + b.w - pw - 5.0f;
                const float py = b.y + 5.0f;
                gfx.drawRectSolid(px - 1.0f, py - 1.0f, pw + 2.0f, 12.0f, 0.71f, pal::kBgDeep);
                gfx.drawRectSolid(px, py, pw, 10.0f, 0.72f, hit4 ? pal::kGoldHi : pal::kCyanBright);
                drawFittedText(font, hit4 ? "4PC" : "2PC", px + pw * 0.5f, py + 1.0f, pw - 4.0f, 1,
                               pal::kBgDeep, TextAlign::Center, 0.76f);
            }
        }
        font.draw(def->cardTag, cx, b.y + (compact ? 37.0f : 49.0f), 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        font.draw(archShort(def->archetype), cx, b.y + (compact ? 48.0f : 62.0f), 1, archCol, TextAlign::Center, 0.85f);
        font.draw((def->kind == data::ItemKind::TablePiece) ? "SOCKET"
                : ((def->kind == data::ItemKind::ActiveCard) ? "CARD" : "RELIC"),
                  cx, b.y + (compact ? 59.0f : 74.0f), 1, pal::kSteelLight, TextAlign::Center, 0.85f);

        const float priceY = b.y + (compact ? 73.0f : 90.0f);
        if (off.sold) {
            font.draw("OWNED", cx, priceY, 1, pal::kCyanBright, TextAlign::Center, 0.85f);
        } else if (isFree || off.cost == 0) {
            font.draw(isFree ? "A:PICK" : "FREE!", cx, priceY, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        } else {
            const int balance = isCoins ? static_cast<int>(r.coins) : static_cast<int>(r.xp);
            const bool afford = (balance >= off.cost);
            font.drawf(cx, priceY, 1, afford ? pal::kGoldHi : pal::kCrimsonHi,
                       TextAlign::Center, 0.85f, "%d%s", off.cost, isCoins ? "C" : "XP");
        }
    }

    const data::ItemDef* focusDef = nullptr;
    if (menuCursor_ >= 0 && menuCursor_ < nOffers) {
        const core::OfferSlot& off = state.offer(menuCursor_);
        if (off.itemId != 0) focusDef = data::findItemById(off.itemId);
    }

    if (isFree) {

        drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 156.0f, 292.0f, 64.0f, 6, 0.48f);
        if (focusDef) {
            char nameBuf[48]{};
            std::snprintf(nameBuf, sizeof(nameBuf), "%s  (%s)", focusDef->name, archShort(focusDef->archetype));
            drawFittedText(font, nameBuf, 160.0f, 165.0f, 280.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
            drawFittedText(font, focusDef->shortDesc, 160.0f, 182.0f, 280.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
            font.draw("D-PAD: BROWSE   A: CONFIRM", 160.0f, 202.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        } else {
            drawFittedText(font, state.statusLine(), 160.0f, 184.0f, 280.0f, 1, pal::kAmber, TextAlign::Center, 0.85f);
        }
    } else if (!compact) {

        gfx.drawRectSolid(14.0f, 150.0f, 292.0f, 26.0f, 0.46f, pal::kBgDeep);
        if (focusDef) {
            drawFittedText(font, focusDef->name, 160.0f, 153.0f, 280.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
            drawFittedText(font, focusDef->shortDesc, 160.0f, 164.0f, 280.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        } else {
            drawFittedText(font, state.statusLine(), 160.0f, 159.0f, 280.0f, 1, pal::kAmber, TextAlign::Center, 0.85f);
        }
    } else {

        gfx.drawRectSolid(10.0f, 135.0f, 300.0f, 17.0f, 0.46f, pal::kBgDeep);
        if (focusDef) {
            char prevBuf[64]{};
            std::snprintf(prevBuf, sizeof(prevBuf), "%s: %s", focusDef->cardTag, focusDef->shortDesc);
            drawFittedText(font, prevBuf, 160.0f, 140.0f, 292.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        } else {
            drawFittedText(font, state.statusLine(), 160.0f, 140.0f, 292.0f, 1, pal::kAmber, TextAlign::Center, 0.85f);
        }
    }
}

void DeckUi::drawRouletteScreen(const GfxEngine& gfx, const PixelFont& font,
                                const core::GameState& state) const {
    const auto& r = state.run();
    const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
    font.draw("2-BOARD ROULETTE", 160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 26.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f,
               "NEXT: FLOOR %d   LEGEND: %d", static_cast<int>(r.floorNum) + 1, leg);

    const uint8_t opts[2] = { r.nextOptionA, r.nextOptionB };
    const uint8_t biomes[2] = { r.nextBiomeA, r.nextBiomeB };
    const uint8_t variants[2] = { r.nextVariantA, r.nextVariantB };
    const int nextFloor = static_cast<int>(r.floorNum) + 1;
    const int nextFloorInAct = core::GameState::miniActFloorInAct(nextFloor, state.isInfiniteMode());
    for (int i = 0; i < 2; ++i) {
        const TouchButton& b = rouletteBtns_[i];
        const float cx = b.x + b.w * 0.5f;
        const auto bId = static_cast<data::BiomeId>(biomes[i]);
        const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(opts[i]));
        const bool isNewAct = (nextFloorInAct == 1);
        const char* varTag = isNewAct
            ? ((bId == data::BiomeId::CosmicCore) ? "ACT 5 CORE" : "NEW ACT!")
            : data::floorVariantTag(bId, nextFloorInAct, variants[i]);
        const bool spinLit = rouletteSpinning_ && (rouletteVisualPick_ == i);
        drawNineSlice(gfx, (spinLit || (!rouletteSpinning_ && isNewAct)) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      b.x, b.y, b.w, b.h, 6, 0.45f);
        if (spinLit || (!rouletteSpinning_ && menuCursor_ == i)) drawFocusOutline(gfx, b.x, b.y, b.w, b.h, 0.80f);
        gfx.drawSpriteCentered(sprites_roulette_pointer_idx, cx, b.y + 18.0f, 0.55f);
        drawFittedText(font, data::biomeShortName(bId), cx, b.y + 34.0f, b.w - 12.0f, 1,
                       isNewAct ? pal::kGoldHi : pal::kCyanBright, TextAlign::Center, 0.85f);
        drawFittedText(font, varTag, cx, b.y + 46.0f, b.w - 12.0f, 1,
                       isNewAct ? pal::kAmber : pal::kGoldHi, TextAlign::Center, 0.85f);
        drawFittedText(font, mut.name, cx, b.y + 62.0f, b.w - 12.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        drawFittedText(font, mut.summary, cx, b.y + 76.0f, b.w - 12.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        const int pickCost = state.roulettePickCost();
        font.drawf(cx, b.y + 98.0f, 1, (leg >= pickCost) ? pal::kGoldHi : pal::kCrimsonHi,
                   TextAlign::Center, 0.85f, (leg >= pickCost) ? "PICK (%dL)" : "NEED %dL", pickCost);
    }
    char spinLbl[28]{};
    if (rouletteSpinning_) {
        if (rouletteSpinTimer_ >= 1.25f) {
            const auto winB = static_cast<data::BiomeId>(biomes[rouletteFinalPick_]);
            std::snprintf(spinLbl, sizeof(spinLbl), "LOCKED: %s!", data::biomeShortName(winB));
        } else {
            std::snprintf(spinLbl, sizeof(spinLbl), "SPINNING...");
        }
    } else {
        std::snprintf(spinLbl, sizeof(spinLbl), "FREE RANDOM SPIN!");
    }
    drawBtnPanel(gfx, font, 34.0f, 182.0f, 252.0f, 38.0f, spinLbl,
                 sprites_panel_gold_9slice_idx, rouletteSpinning_ ? pal::kCyanBright : pal::kGoldHi);
    if (!rouletteSpinning_ && menuCursor_ == 2) drawFocusOutline(gfx, 34.0f, 182.0f, 252.0f, 38.0f, 0.80f);
}

void DeckUi::drawSocketBlueprintScreen(const GfxEngine& gfx, const PixelFont& font,
                                         const core::GameState& state) const {
    const bool reloc = state.isRelocatingSockets();
    const int heldIdx = state.relocateSelectedSocket();
    if (reloc) {
        char hdrBuf[64]{};
        std::snprintf(hdrBuf, sizeof(hdrBuf), "RELOCATE PIECES: %s", socketBiomeName_);
        drawFittedText(font, hdrBuf, 160.0f, 10.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        drawFittedText(font, state.statusLine(), 160.0f, 22.0f, 296.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
    } else {
        char hdrBuf[64]{}, subBuf[64]{};
        std::snprintf(hdrBuf, sizeof(hdrBuf), "BOLT ON: %s (OVERWRITE +10C)", state.pendingSocketPieceName());
        std::snprintf(subBuf, sizeof(subBuf), "%s  (D-PAD + A / B:CANCEL)", socketBiomeName_);
        drawFittedText(font, hdrBuf, 160.0f, 10.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        drawFittedText(font, subBuf, 160.0f, 22.0f, 296.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
    }

    gfx.drawRectSolid(16.0f, 36.0f, 288.0f, 148.0f, 0.30f, pal::kBgDeep);
    gfx.drawLine(24.0f, 40.0f, 296.0f, 40.0f, 1.5f, 0.34f, pal::kSteelDark);
    gfx.drawLine(24.0f, 40.0f, 24.0f, 178.0f, 1.5f, 0.34f, pal::kSteelDark);
    gfx.drawLine(296.0f, 40.0f, 296.0f, 178.0f, 1.5f, 0.34f, pal::kSteelDark);
    gfx.drawLine(98.0f, 174.0f, 146.0f, 181.0f, 2.5f, 0.36f, pal::kCyanBright);
    gfx.drawLine(222.0f, 174.0f, 174.0f, 181.0f, 2.5f, 0.36f, pal::kAmber);

    const int n = std::min(socketMapCount_, cfg::kMaxSockets);
    for (int i = 0; i < n; ++i) {
        const TouchButton& b = socketBtns_[i];
        const auto pk = state.socketPiece(i);
        const bool empty = (pk == data::TablePieceKind::None);
        const bool isHeld = (reloc && heldIdx == i);
        const float cx = b.x + b.w * 0.5f;
        const float cy = b.y + b.h * 0.5f;
        if (std::hypot(socketMapPts_[i].x - cx, socketMapPts_[i].y - cy) > 4.0f) {
            gfx.drawLine(cx, cy, socketMapPts_[i].x, socketMapPts_[i].y, 1.5f, 0.42f, pal::kSteelMid);
            gfx.drawRectSolid(socketMapPts_[i].x - 2.0f, socketMapPts_[i].y - 2.0f, 4.0f, 4.0f, 0.44f, pal::kCyanHi);
        }
        const bool useGold = isHeld || (reloc ? !empty : empty);
        drawNineSlice(gfx, useGold ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      b.x, b.y, b.w, b.h, 4, 0.48f);
        if (menuCursor_ == i) drawFocusOutline(gfx, b.x, b.y, b.w, b.h, 0.80f);
        font.drawf(cx, b.y + 4.0f, 1, isHeld ? pal::kCyanBright : (empty ? pal::kSteelLight : pal::kGoldHi),
                   TextAlign::Center, 0.85f, isHeld ? "HOLD S%d" : "S%d", i + 1);
        font.draw(pieceLabel(pk), cx, b.y + 14.0f, 1, empty ? pal::kSteelMid : pal::kAmber,
                  TextAlign::Center, 0.85f);
    }

    if (reloc) {
        drawBtnPanel(gfx, font, 14.0f, 190.0f, 138.0f, 34.0f, "X: DELETE (+10C)",
                     sprites_panel_9slice_idx, pal::kCrimsonHi);
        drawBtnPanel(gfx, font, 160.0f, 190.0f, 146.0f, 34.0f, "B: DONE / LAUNCH",
                     sprites_panel_gold_9slice_idx, pal::kGoldHi);
        if (menuCursor_ == n) drawFocusOutline(gfx, 14.0f, 190.0f, 138.0f, 34.0f, 0.80f);
        else if (menuCursor_ == n + 1) drawFocusOutline(gfx, 160.0f, 190.0f, 146.0f, 34.0f, 0.80f);
    } else {
        cancelSocketBtn_.draw(gfx, font, 0.60f);
        if (menuCursor_ == n) drawFocusOutline(gfx, cancelSocketBtn_.x, cancelSocketBtn_.y,
                                               cancelSocketBtn_.w, cancelSocketBtn_.h, 0.80f);
    }
}

void DeckUi::drawBoardOverviewScreen(const GfxEngine& gfx, const PixelFont& font,
                                     const core::GameState& state) const {
    const auto& r = state.run();
    const auto biome = static_cast<data::BiomeId>(r.currentBiomeId);
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    const int floorInAct = core::GameState::miniActFloorInAct(r.floorNum, state.isInfiniteMode());
    const char* varTag = data::floorVariantTag(biome, floorInAct, r.activeFloorVariant);

    char hdr[40]{};
    std::snprintf(hdr, sizeof(hdr), "FLOOR %d - %s", static_cast<int>(r.floorNum), data::biomeName(biome));
    drawFittedText(font, hdr, 160.0f, 11.0f, 296.0f, 1, ui::kHeader, TextAlign::Center, 0.85f);
    char layoutBuf[48]{};
    std::snprintf(layoutBuf, sizeof(layoutBuf), "LAYOUT: %s   %s", varTag,
                  state.isHardMode() ? "HARD MODE" : (state.isInfiniteMode() ? "INFINITE" : "NORMAL"));
    drawFittedText(font, layoutBuf, 160.0f, 24.0f, 296.0f, 1, ui::kSubheader, TextAlign::Center, 0.85f);

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 14.0f, 38.0f, 292.0f, 52.0f, 6, 0.46f);
    font.drawf(160.0f, 45.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f, "MODIFIER: %s", mut.name);
    drawFittedText(font, mut.summary, 160.0f, 59.0f, 276.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 73.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f,
               "GRV:%d%% XP:%d%% C:%d%% DRD:%d%%",
               static_cast<int>(mut.gravityScale * 100.0f + 0.5f),
               static_cast<int>(mut.xpMult * 100.0f + 0.5f),
               static_cast<int>(mut.coinMult * 100.0f + 0.5f),
               static_cast<int>(mut.dreadRateMult * 100.0f + 0.5f));

    const auto enc = state.activeEncounterKind();
    const char* objTitle = "FLOOR BOSS BATTLE";
    const char* objDesc  = "3 PREP BALLS -> FIGHT BOSS";
    if (enc == data::FloorEncounterKind::SurvivalGauntlet) {
        objTitle = "SURVIVAL GAUNTLET";
        objDesc  = "SURVIVE 45S VS MINIONS & ORBS";
    } else if (enc == data::FloorEncounterKind::VaultHeist) {
        objTitle = "VAULT HEIST";
        objDesc  = "HIT RAMPS, DROPS & BUMPERS";
    } else if (enc == data::FloorEncounterKind::MinionSiege) {
        objTitle = "MINION SIEGE";
        objDesc  = "CLEAR ALL MINION WAVES";
    } else if (r.floorNum >= 20 && (r.floorNum % 20) == 0) {
        objTitle = "FINAL BOSS - FLOOR 20!";
        objDesc  = "3 PREP BALLS -> COSMIC BOSS";
    } else if ((r.floorNum % 4) == 0) {
        objTitle = "ACT MEGA BOSS FLOOR!";
        objDesc  = "3 PREP BALLS -> MEGA BOSS";
    }
    drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 95.0f, 292.0f, 48.0f, 6, 0.46f);
    font.draw(objTitle, 160.0f, 104.0f, 1, pal::kAmber, TextAlign::Center, 0.85f);
    drawFittedText(font, objDesc, 160.0f, 121.0f, 276.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);

    gfx.drawRectSolid(14.0f, 148.0f, 292.0f, 26.0f, 0.44f, pal::kBgDeep);
    drawFittedText(font, "SURVIVE PREP: SPARE=+HULL/+15%DMG/+C", 160.0f, 152.0f, 286.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    const bool pKnown = state.isCurrentBiomePortalDiscovered();
    drawFittedText(font, pKnown ? "2 RAMPS+DROP: SECRET PORTAL (1/FLR)" : "SECRET PORTAL: ??? (UNDISCOVERED)",
                   160.0f, 163.0f, 286.0f, 1, pKnown ? pal::kCyanHi : pal::kSteelMid, TextAlign::Center, 0.85f);

    const char* goLbl = state.isForgeActive() ? "A: FORGE BENCH"
                      : (state.isRelocatingSockets() ? "A: MOVE PIECES" : "A: START FLOOR");
    drawBtnPanel(gfx, font, 14.0f, 184.0f, 138.0f, 36.0f, "B: SAVE & QUIT", sprites_panel_9slice_idx, ui::kActionUtil);
    drawBtnPanel(gfx, font, 160.0f, 184.0f, 146.0f, 36.0f, goLbl, sprites_panel_gold_9slice_idx, ui::kActionPrimary);
    if (menuCursor_ == 1) drawFocusOutline(gfx, 14.0f, 184.0f, 138.0f, 36.0f, 0.80f);
    else drawFocusOutline(gfx, 160.0f, 184.0f, 146.0f, 36.0f, 0.80f);
}

void DeckUi::drawSummaryScreen(const GfxEngine& gfx, const PixelFont& font,
                               const core::GameState& state) const {
    const auto& r = state.run();
    const int leg = state.slot() ? static_cast<int>(state.slot()->legendaryTokens) : 0;
    const int totalBosses = state.slot() ? static_cast<int>(state.slot()->bossesDefeated) : 0;
    const int runBosses = std::max(0, static_cast<int>(r.floorNum) - 1);
    int mounted = 0;
    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        if (r.socketPieces[i] != 0) ++mounted;
    }
    const int itemsCollected = static_cast<int>(r.handCardCount + r.relicCount) + mounted;

    (void)totalBosses;
    const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const bool isWin = (r.bossHullHearts > 0 && r.floorNum >= 20);
    const char* titleTxt = isWin ? "CAMPAIGN VICTORY!"
                         : (state.isDailyMode() ? "DAILY RUN RECAP"
                         : (state.isSeededMode() ? "SEEDED RUN RECAP" : "RUN RECAP CARD"));
    font.draw(titleTxt, 160.0f, 11.0f, 1, isWin ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);
    char floorBuf[52]{};
    std::snprintf(floorBuf, sizeof(floorBuf), "FLR %d  BOSS:%d  BALL:%s",
                  static_cast<int>(r.floorNum), runBosses, bdef.name);
    drawFittedText(font, floorBuf, 160.0f, 24.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);

    drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 38.0f, 292.0f, 138.0f, 8, 0.45f);
    font.drawf(24.0f, 48.0f,  1, pal::kWhiteHi,   TextAlign::Left, 0.85f, "BOSS DMG: %d", static_cast<int>(r.runBossDamage));
    font.drawf(24.0f, 63.0f,  1, pal::kCyanHi,    TextAlign::Left, 0.85f, "BUMPERS : %d", static_cast<int>(r.runBumpersHit));
    font.drawf(24.0f, 78.0f,  1, pal::kAmber,     TextAlign::Left, 0.85f, "MAX CMBO: %dX", static_cast<int>(r.runMaxCombo));
    font.drawf(24.0f, 93.0f,  1, pal::kVioletHi,  TextAlign::Left, 0.85f, "MINIONS : %d", static_cast<int>(r.runMinionsKilled));
    font.drawf(24.0f, 108.0f, 1, pal::kCyanHi,    TextAlign::Left, 0.85f, "RAMPS   : %d", static_cast<int>(r.runRampsCleared));
    font.drawf(24.0f, 123.0f, 1, pal::kGoldHi,    TextAlign::Left, 0.85f, "ITEMS:%d  DIV:%d", itemsCollected, static_cast<int>(r.runDivesUsed));
    char legBuf[36]{};
    std::snprintf(legBuf, sizeof(legBuf), "LEG:%d (+%d RUN)", leg, static_cast<int>(r.runLegendEarned));
    drawFittedText(font, legBuf, 24.0f, 142.0f, 178.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f);
    char modeNote[32]{};
    std::snprintf(modeNote, sizeof(modeNote), "SOCK:%d  RELIC:%d", mounted, static_cast<int>(r.relicCount));
    drawFittedText(font, modeNote, 24.0f, 156.0f, 178.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);

    if (summaryQrReady_) {
        drawQrCode(gfx, summaryQr_, 253.0f, 91.0f, 92.0f, 0.55f);
    }
    drawFittedText(font, summarySeedStr_, 253.0f, 142.0f, 96.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    drawFittedText(font, summaryBmpSaved_ ? "BMP SAVED!" : (state.isDailyMode() ? "DAILY SEED" : "SHARE SEED"),
                   253.0f, 156.0f, 96.0f, 1, summaryBmpSaved_ ? pal::kCyanBright : pal::kSteelLight,
                   TextAlign::Center, 0.85f);

    drawBtnPanel(gfx, font, 14.0f,  184.0f, 90.0f, 36.0f, "HUB", sprites_panel_9slice_idx, pal::kCyanHi);
    drawBtnPanel(gfx, font, 112.0f, 184.0f, 96.0f, 36.0f, summaryBmpSaved_ ? "SAVED!" : "SAVE QR",
                 summaryBmpSaved_ ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                 summaryBmpSaved_ ? pal::kCyanBright : pal::kAmber);
    drawBtnPanel(gfx, font, 216.0f, 184.0f, 90.0f, 36.0f, state.isDailyMode() ? "RETRY" : "NEW RUN",
                 sprites_panel_gold_9slice_idx, pal::kGoldHi);
    if (menuCursor_ == 0) drawFocusOutline(gfx, 14.0f, 184.0f, 90.0f, 36.0f, 0.80f);
    else if (menuCursor_ == 1) drawFocusOutline(gfx, 112.0f, 184.0f, 96.0f, 36.0f, 0.80f);
    else drawFocusOutline(gfx, 216.0f, 184.0f, 90.0f, 36.0f, 0.80f);
}

}
