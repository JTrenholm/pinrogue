#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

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

const char* socketSlotName(int idx) {
    static constexpr const char* kNames[cfg::kMaxSockets] = {
        "1:UP-L", "2:UP-R", "3:MID-L", "4:MID-C", "5:MID-R", "6:LOW-C"
    };
    return (idx >= 0 && idx < cfg::kMaxSockets) ? kNames[idx] : "SOCKET";
}

const char* pieceLabel(data::TablePieceKind kind) {
    switch (kind) {
        case data::TablePieceKind::TeslaCoil:    return "TESLA";
        case data::TablePieceKind::RailBooster:  return "BOOSTER";
        case data::TablePieceKind::ChainSpinner: return "SPINNER";
        case data::TablePieceKind::Sawblade:     return "SAWBLADE";
        case data::TablePieceKind::GravWell:     return "GRAV WELL";
        case data::TablePieceKind::CoinMint:     return "COIN MINT";
        default:                                 return "EMPTY";
    }
}

void drawBtnPanel(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                  const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 8, 0.50f);
    font.draw(lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, 1, col, TextAlign::Center, 0.85f);
}

} // namespace

void DeckUi::drawOffersScreen(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState& state, const char* title,
                              const char* subLine, bool isCoins, bool isFree, bool showDeckBtn) const {
    const auto& r = state.run();
    if (showDeckBtn) {
        font.draw(title, 16.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f);
        font.draw(subLine, 16.0f, 25.0f, 1, pal::kCyanHi, TextAlign::Left, 0.85f);
        char deckLbl[16]{};
        std::snprintf(deckLbl, sizeof(deckLbl), "DECK %d/%d",
                      static_cast<int>(r.handCardCount), data::kMaxHandCards);
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx,
                      deckPeekBtn_.x, deckPeekBtn_.y, deckPeekBtn_.w, deckPeekBtn_.h, 6, 0.50f);
        font.draw(deckLbl, deckPeekBtn_.x + deckPeekBtn_.w * 0.5f,
                  deckPeekBtn_.y + (deckPeekBtn_.h - 8.0f) * 0.5f,
                  1, pal::kGoldHi, TextAlign::Center, 0.85f);
    } else {
        font.draw(title, 160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        font.draw(subLine, 160.0f, 26.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
    }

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
        size_t sprIdx = 0;
        if (!hasDedicatedCardSprite(*def, sprIdx)) sprIdx = itemIconSpriteForDef(*def);
        float sprW = 24.0f, sprH = 24.0f;
        gfx.getSpriteSize(sprIdx, sprW, sprH);
        const float iconScale = (sprH > 40.0f)
            ? std::min(44.0f / std::max(1.0f, sprW), 42.0f / std::max(1.0f, sprH))
            : std::min(1.35f, std::min(36.0f / std::max(1.0f, sprW), 36.0f / std::max(1.0f, sprH)));
        gfx.drawSpriteCentered(sprIdx, cx, b.y + 29.0f, 0.55f, iconScale, iconScale);
        font.draw(def->cardTag, cx, b.y + 55.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        font.draw(archShort(def->archetype), cx, b.y + 69.0f, 1, archCol, TextAlign::Center, 0.85f);
        font.draw((def->kind == data::ItemKind::TablePiece) ? "SOCKET"
                : ((def->kind == data::ItemKind::ActiveCard) ? "CARD" : "RELIC"),
                  cx, b.y + 83.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);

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
    const uint8_t biomes[2] = { r.nextBiomeA, r.nextBiomeB };
    const uint8_t variants[2] = { r.nextVariantA, r.nextVariantB };
    const int nextFloor = static_cast<int>(r.floorNum) + 1;
    const int nextFloorInAct = ((nextFloor - 1) % 4) + 1;
    for (int i = 0; i < 2; ++i) {
        const TouchButton& b = rouletteBtns_[i];
        const float cx = b.x + b.w * 0.5f;
        const auto bId = static_cast<data::BiomeId>(biomes[i]);
        const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(opts[i]));
        const bool isNewAct = (nextFloorInAct == 1);
        const char* varTag = isNewAct
            ? ((bId == data::BiomeId::CosmicCore) ? "ACT 5 CORE" : "NEW ACT!")
            : data::floorVariantTag(bId, nextFloorInAct, variants[i]);
        drawNineSlice(gfx, isNewAct ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      b.x, b.y, b.w, b.h, 8, 0.45f);
        gfx.drawSpriteCentered(sprites_roulette_pointer_idx, cx, b.y + 18.0f, 0.55f);
        font.draw(data::biomeShortName(bId), cx, b.y + 34.0f, 1,
                  isNewAct ? pal::kGoldHi : pal::kCyanBright, TextAlign::Center, 0.85f);
        font.draw(varTag, cx, b.y + 46.0f, 1,
                  isNewAct ? pal::kAmber : pal::kGoldHi, TextAlign::Center, 0.85f);
        font.draw(mut.name, cx, b.y + 62.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
        font.draw(mut.summary, cx, b.y + 76.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        font.draw(leg >= 5 ? "PICK (5L)" : "NEED 5L", cx, b.y + 98.0f, 1,
                  (leg >= 5) ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);
    }
    drawBtnPanel(gfx, font, 34.0f, 182.0f, 252.0f, 38.0f, "FREE RANDOM SPIN!",
                 sprites_panel_gold_9slice_idx, pal::kGoldHi);
}

void DeckUi::drawSocketBlueprintScreen(const GfxEngine& gfx, const PixelFont& font,
                                         const core::GameState& state) const {
    font.draw("TAP A SOCKET TO BOLT", 160.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.draw(state.pendingSocketPieceName(), 160.0f, 24.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);

    gfx.drawLine(74.0f, 61.0f, 60.0f, 111.0f, 2.0f, 0.35f, pal::kSteelDark);
    gfx.drawLine(246.0f, 61.0f, 260.0f, 111.0f, 2.0f, 0.35f, pal::kSteelDark);
    gfx.drawLine(60.0f, 111.0f, 260.0f, 111.0f, 2.0f, 0.35f, pal::kSteelDark);
    gfx.drawLine(160.0f, 111.0f, 160.0f, 161.0f, 2.0f, 0.35f, pal::kSteelDark);

    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        const TouchButton& b = socketBtns_[i];
        const auto pk = state.socketPiece(i);
        const bool empty = (pk == data::TablePieceKind::None);
        const float cx = b.x + b.w * 0.5f;
        drawNineSlice(gfx, empty ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      b.x, b.y, b.w, b.h, 6, 0.48f);
        font.draw(socketSlotName(i), cx, b.y + 8.0f, 1, empty ? pal::kGoldHi : pal::kSteelLight,
                  TextAlign::Center, 0.85f);
        font.draw(pieceLabel(pk), cx, b.y + 24.0f, 1, empty ? pal::kCyanBright : pal::kAmber,
                  TextAlign::Center, 0.85f);
    }
    cancelSocketBtn_.draw(gfx, font, 0.60f);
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

    const bool isWin = (r.bossHullHearts > 0 && r.floorNum >= 20);
    font.draw(isWin ? "CAMPAIGN VICTORY!" : "RUN SUMMARY", 160.0f, 12.0f, 1,
              isWin ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 26.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
               "FLOOR %d REACHED  (BOSSES: %d)", static_cast<int>(r.floorNum), runBosses);

    drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 42.0f, 292.0f, 130.0f, 8, 0.45f);
    font.drawf(24.0f, 54.0f,  1, pal::kWhiteHi,  TextAlign::Left, 0.85f, "BOSS DMG: %d", static_cast<int>(r.runBossDamage));
    font.drawf(24.0f, 72.0f,  1, pal::kCyanHi,   TextAlign::Left, 0.85f, "BUMPERS : %d", static_cast<int>(r.runBumpersHit));
    font.drawf(24.0f, 90.0f,  1, pal::kAmber,    TextAlign::Left, 0.85f, "MAX CMBO: %dX", static_cast<int>(r.runMaxCombo));
    font.drawf(24.0f, 108.0f, 1, pal::kGoldHi,   TextAlign::Left, 0.85f, "ITEMS   : %d", itemsCollected);
    font.drawf(168.0f, 54.0f, 1, pal::kVioletHi, TextAlign::Left, 0.85f, "MINIONS : %d", static_cast<int>(r.runMinionsKilled));
    font.drawf(168.0f, 72.0f, 1, pal::kCyanHi,   TextAlign::Left, 0.85f, "RAMPS   : %d", static_cast<int>(r.runRampsCleared));
    font.drawf(168.0f, 90.0f, 1, pal::kGoldHi,   TextAlign::Left, 0.85f, "DIVES   : %d", static_cast<int>(r.runDivesUsed));
    font.drawf(168.0f, 108.0f,1, pal::kSteelLight, TextAlign::Left, 0.85f, "LIFETIME: %dB", totalBosses);
    font.drawf(160.0f, 140.0f, 1, pal::kGoldHi,  TextAlign::Center, 0.85f,
               "LEGEND: %d (+%d THIS RUN)", leg, static_cast<int>(r.runLegendEarned));

    drawBtnPanel(gfx, font, 14.0f, 184.0f, 142.0f, 36.0f, "MAIN HUB", sprites_panel_9slice_idx, pal::kCyanHi);
    drawBtnPanel(gfx, font, 164.0f, 184.0f, 142.0f, 36.0f, "NEW RUN", sprites_panel_gold_9slice_idx, pal::kGoldHi);
}

} // namespace plat
