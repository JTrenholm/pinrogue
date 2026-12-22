#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "sprites.h"

namespace plat {
namespace {

struct ForgeEntry {
    uint8_t kind = 0;
    int slotIdx = 0;
    const data::ItemDef* def = nullptr;
    bool mk2 = false;
    int cost = 50;
};

int collectForgeEntries(const core::GameState& state, ForgeEntry out[28]) {
    const auto& r = state.run();
    int n = 0;
    for (int i = 0; i < r.handCardCount && n < 28; ++i) {
        if (const auto* d = data::findItemById(r.handCardIds[i])) {
            out[n++] = { 0u, i, d, state.isItemSlotMk2(0u, i), state.forgeUpgradeCost(0u) };
        }
    }
    for (int s = 0; s < cfg::kMaxSockets && n < 28; ++s) {
        const auto pk = static_cast<data::TablePieceKind>(r.socketPieces[s]);
        if (pk == data::TablePieceKind::None) continue;
        if (const auto* d = data::findItemByPieceKind(pk)) {
            out[n++] = { 1u, s, d, state.isItemSlotMk2(1u, s), state.forgeUpgradeCost(1u) };
        }
    }
    for (int i = 0; i < r.relicCount && i < 16 && n < 28; ++i) {
        if (const auto* d = data::findItemById(r.relicIds[i])) {
            out[n++] = { 2u, i, d, state.isItemSlotMk2(2u, i), state.forgeUpgradeCost(2u) };
        }
    }
    return n;
}

void drawForgeBtn(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                  const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 5, 0.50f);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 8.0f, 1, col, TextAlign::Center, 0.85f);
}

const char* forgeKindWord(uint8_t k) {
    return (k == 0u) ? "CARD" : ((k == 1u) ? "PIECE" : "RELIC");
}

u32 forgeKindColor(uint8_t k) {
    return (k == 0u) ? pal::kCyanBright : ((k == 1u) ? pal::kAmber : pal::kGoldHi);
}

const char* forgeBonusLine(uint8_t k) {
    if (k == 0u) return "MK II: +50% POWER & +30% FREE ECHO";
    if (k == 1u) return "MK II: +50% EFFECT & -25% COOLDOWN";
    return "MK II: +50% STAT & TRIGGER POWER";
}

}

void DeckUi::updateForgeOverlay(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                                core::GameState& state, core::EventBus& bus) {
    ForgeEntry entries[28]{};
    const int n = collectForgeEntries(state, entries);
    if (n <= 0) { state.finishForge(bus); return; }

    const int maxTop = std::max(0, n - 4);
    menuCursor_ = std::max(0, std::min(n - 1, menuCursor_));
    if (kDown & KEY_B) { state.finishForge(bus); return; }
    if (kDown & KEY_DUP) {
        menuCursor_ = (menuCursor_ + n - 1) % n;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        menuCursor_ = (menuCursor_ + 1) % n;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    }
    if (menuCursor_ < forgeScroll_) forgeScroll_ = menuCursor_;
    if (menuCursor_ >= forgeScroll_ + 4) forgeScroll_ = menuCursor_ - 3;
    forgeScroll_ = std::max(0, std::min(maxTop, forgeScroll_));

    for (int r = 0; r < 4; ++r) {
        const int idx = forgeScroll_ + r;
        if (idx >= n) break;
        offerBtns_[r].x = 12.0f; offerBtns_[r].y = 34.0f + static_cast<float>(r) * 26.0f;
        offerBtns_[r].w = 286.0f; offerBtns_[r].h = 24.0f;
        if (offerBtns_[r].update(touchDown, tx, ty, dtSec)) {
            if (menuCursor_ == idx) state.forgeUpgradeItem(entries[idx].kind, entries[idx].slotIdx, bus);
            else { menuCursor_ = idx; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, idx, 0}); }
            return;
        }
    }

    if (kDown & KEY_A) {
        state.forgeUpgradeItem(entries[menuCursor_].kind, entries[menuCursor_].slotIdx, bus);
        return;
    }

    prevBtn_.x = 14.0f;  prevBtn_.y = 188.0f; prevBtn_.w = 42.0f;  prevBtn_.h = 34.0f;
    nextBtn_.x = 60.0f;  nextBtn_.y = 188.0f; nextBtn_.w = 42.0f;  nextBtn_.h = 34.0f;
    secondaryBtn_.x = 108.0f; secondaryBtn_.y = 188.0f; secondaryBtn_.w = 104.0f; secondaryBtn_.h = 34.0f;
    primaryBtn_.x   = 218.0f; primaryBtn_.y   = 188.0f; primaryBtn_.w   = 88.0f;  primaryBtn_.h   = 34.0f;

    if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
        forgeScroll_ = std::max(0, forgeScroll_ - 4); menuCursor_ = forgeScroll_;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
    } else if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
        forgeScroll_ = std::min(maxTop, forgeScroll_ + 4); menuCursor_ = forgeScroll_;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
    } else if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
        state.forgeUpgradeItem(entries[menuCursor_].kind, entries[menuCursor_].slotIdx, bus);
    } else if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
        state.finishForge(bus);
    }
}

void DeckUi::drawForgeOverlay(const GfxEngine& gfx, const PixelFont& font,
                              const core::GameState& state) const {
    ForgeEntry entries[28]{};
    const int n = collectForgeEntries(state, entries);
    if (n <= 0) return;
    const auto& r = state.run();

    char hdr[48]{};
    std::snprintf(hdr, sizeof(hdr), "BOARD FORGE   COINS: %d", static_cast<int>(r.coins));
    drawFittedText(font, hdr, 160.0f, 8.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    const char* sub = (state.statusLine()[0] != '\0') ? state.statusLine() : "UPGRADE ITEMS TO MK II";
    drawFittedText(font, sub, 160.0f, 20.0f, 296.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);

    for (int row = 0; row < 4; ++row) {
        const int idx = forgeScroll_ + row;
        if (idx >= n) break;
        const ForgeEntry& e = entries[idx];
        const float ry = 34.0f + static_cast<float>(row) * 26.0f;
        const bool selRow = (menuCursor_ == idx);
        drawNineSlice(gfx, e.mk2 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      12.0f, ry, 286.0f, 24.0f, 4, 0.48f);
        if (selRow) {
            gfx.drawRectSolid(16.0f, ry + 3.0f, 278.0f, 18.0f, 0.50f, pal::kBgTile);
            drawFocusOutline(gfx, 12.0f, ry, 286.0f, 24.0f, 0.80f);
        }
        if (e.def) drawItemIcon(gfx, *e.def, 26.0f, ry + 12.0f, 18.0f, 0.58f);
        gfx.drawRectSolid(40.0f, ry + 6.0f, 40.0f, 12.0f, 0.56f, forgeKindColor(e.kind));
        drawFittedText(font, forgeKindWord(e.kind), 60.0f, ry + 8.0f, 36.0f, 1, pal::kBgDeep, TextAlign::Center, 0.62f);
        drawFittedText(font, e.def ? e.def->name : "ITEM", 85.0f, ry + 8.0f, 152.0f, 1,
                       pal::kWhiteHi, TextAlign::Left, 0.62f);
        if (e.mk2) {
            gfx.drawRectSolid(244.0f, ry + 5.0f, 48.0f, 14.0f, 0.56f, pal::kCyanDark);
            font.draw("MK II", 268.0f, ry + 8.0f, 1, pal::kCyanHi, TextAlign::Center, 0.62f);
        } else {
            const bool afford = (r.coins >= e.cost);
            font.drawf(291.0f, ry + 8.0f, 1, afford ? pal::kGoldHi : pal::kCrimsonHi,
                       TextAlign::Right, 0.62f, "%dC", e.cost);
        }
    }

    const float maxTop = static_cast<float>(std::max(1, n - 4));
    const float frac = static_cast<float>(forgeScroll_) / maxTop;
    gfx.drawRectSolid(302.0f, 36.0f, 4.0f, 98.0f, 0.55f, pal::kBgSlate);
    gfx.drawRectSolid(302.0f, 36.0f + frac * 80.0f, 4.0f, 18.0f, 0.58f, pal::kGoldHi);

    const ForgeEntry& sel = entries[std::max(0, std::min(n - 1, menuCursor_))];
    drawNineSlice(gfx, sprites_panel_9slice_idx, 12.0f, 141.0f, 296.0f, 42.0f, 5, 0.48f);
    if (sel.def) {
        char nowLine[72]{};
        std::snprintf(nowLine, sizeof(nowLine), "NOW: %s", sel.def->shortDesc);
        drawFittedText(font, nowLine, 160.0f, 149.0f, 284.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.65f);
        drawFittedText(font, forgeBonusLine(sel.kind), 160.0f, 165.0f, 284.0f, 1,
                       sel.mk2 ? pal::kCyanBright : pal::kGoldHi, TextAlign::Center, 0.65f);
    }

    const bool canBuy = (!sel.mk2 && r.coins >= sel.cost);
    char buyLbl[20]{};
    if (sel.mk2) std::snprintf(buyLbl, sizeof(buyLbl), "MAXED");
    else std::snprintf(buyLbl, sizeof(buyLbl), "A:FORGE %dC", sel.cost);

    drawForgeBtn(gfx, font, 14.0f,  188.0f, 42.0f,  34.0f, "UP", sprites_panel_9slice_idx, pal::kCyanHi);
    drawForgeBtn(gfx, font, 60.0f,  188.0f, 42.0f,  34.0f, "DN", sprites_panel_9slice_idx, pal::kCyanHi);
    drawForgeBtn(gfx, font, 108.0f, 188.0f, 104.0f, 34.0f, buyLbl,
                 canBuy ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                 canBuy ? pal::kGoldHi : pal::kSteelMid);
    drawForgeBtn(gfx, font, 218.0f, 188.0f, 88.0f,  34.0f, "B: DONE", sprites_panel_gold_9slice_idx, pal::kCyanHi);
}

}
