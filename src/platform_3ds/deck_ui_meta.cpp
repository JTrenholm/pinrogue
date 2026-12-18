#include "platform_3ds/deck_ui.h"

#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

size_t spriteForStarterBall(const data::StarterBallDef& def) {
    if (def.id == data::StarterBallId::Gilded) return sprites_ball_gold_idx;
    switch (def.visualBallType) {
        case 1:  return sprites_ball_volt_idx;
        case 2:  return sprites_ball_iron_idx;
        case 3:  return sprites_ball_mini_idx;
        default: return sprites_ball_silver_idx;
    }
}

void drawMetaBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                 const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 6, 0.50f);
    font.draw(lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, 1, col, TextAlign::Center, 0.85f);
}

int collectPoolUnlocks(int outCatalogIndices[4]) {
    int count = 0;
    for (int i = 0; i < data::kItemCatalogCount && count < 4; ++i) {
        if (data::kItemCatalog[i].metaTokenCost > 0) outCatalogIndices[count++] = i;
    }
    return count;
}

} // namespace

void DeckUi::updateBallSelect(bool touchDown, int tx, int ty, float dtSec, core::EventBus& bus) {
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    core::SaveSlot& slot = slots_[activeSlotIdx_];

    prevBtn_.x = 14.0f; prevBtn_.y = 82.0f; prevBtn_.w = 28.0f; prevBtn_.h = 36.0f; prevBtn_.label = "<";
    nextBtn_.x = 278.0f; nextBtn_.y = 82.0f; nextBtn_.w = 28.0f; nextBtn_.h = 36.0f; nextBtn_.label = ">";
    if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
        ballBrowseIdx_ = (ballBrowseIdx_ + data::kStarterBallCount - 1) % data::kStarterBallCount;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
        ballBrowseIdx_ = (ballBrowseIdx_ + 1) % data::kStarterBallCount;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }

    const auto& def = data::kStarterBalls[ballBrowseIdx_];
    const bool unlocked = core::isBallUnlocked(slot, def.id);
    char btnLbl[28]{};
    if (unlocked) {
        std::snprintf(btnLbl, sizeof(btnLbl), (selectedBall_ == def.id) ? "EQUIPPED" : "SELECT BALL");
    } else {
        std::snprintf(btnLbl, sizeof(btnLbl), "UNLOCK (%dL)", def.unlockTokens);
    }
    primaryBtn_.x = 110.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 196.0f; primaryBtn_.h = 38.0f;
    primaryBtn_.label = btnLbl;
    if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
        if (unlocked) {
            selectedBall_ = def.id;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        } else if (slot.legendaryTokens >= def.unlockTokens) {
            slot.legendaryTokens -= def.unlockTokens;
            core::unlockBall(slot, def.id);
            selectedBall_ = def.id;
            core::saveSaveSlot(activeSlotIdx_, slot);
            bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, 0, 0});
        }
    }
    backBtn_.x = 14.0f; backBtn_.y = 184.0f; backBtn_.w = 88.0f; backBtn_.h = 38.0f; backBtn_.label = "BACK";
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::updateMetaShop(bool touchDown, int tx, int ty, float dtSec, core::EventBus& bus) {
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    core::SaveSlot& slot = slots_[activeSlotIdx_];

    menuBtns_[0].x = 14.0f;  menuBtns_[0].y = 34.0f; menuBtns_[0].w = 142.0f; menuBtns_[0].h = 24.0f; menuBtns_[0].label = "UPGRADES";
    menuBtns_[1].x = 164.0f; menuBtns_[1].y = 34.0f; menuBtns_[1].w = 142.0f; menuBtns_[1].h = 24.0f; menuBtns_[1].label = "POOL UNLOCKS";
    if (menuBtns_[0].update(touchDown, tx, ty, dtSec)) { metaTab_ = 0; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }
    if (menuBtns_[1].update(touchDown, tx, ty, dtSec)) { metaTab_ = 1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); }

    int poolIdx[4]{};
    const int poolCount = collectPoolUnlocks(poolIdx);
    const int rowCount = (metaTab_ == 0) ? core::kMetaUpgradeCount : poolCount;
    for (int r = 0; r < rowCount; ++r) {
        TouchButton& rowBtn = menuBtns_[2 + r];
        rowBtn.x = 14.0f;
        rowBtn.y = 64.0f + static_cast<float>(r) * 30.0f;
        rowBtn.w = 292.0f;
        rowBtn.h = 26.0f;
        if (!rowBtn.update(touchDown, tx, ty, dtSec)) continue;
        if (metaTab_ == 0) {
            const uint8_t lv = slot.metaLevels[r];
            const int cost = 10 + static_cast<int>(lv) * 10;
            if (lv < 5 && slot.legendaryTokens >= cost) {
                slot.legendaryTokens -= cost;
                slot.metaLevels[r] = lv + 1;
                core::saveSaveSlot(activeSlotIdx_, slot);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, r, 5});
            }
        } else {
            const int catIdx = poolIdx[r];
            const auto& item = data::kItemCatalog[catIdx];
            const bool owned = core::isItemUnlocked(slot, item.id);
            if (!owned && slot.legendaryTokens >= item.metaTokenCost) {
                slot.legendaryTokens -= item.metaTokenCost;
                core::unlockItem(slot, item.id);
                core::saveSaveSlot(activeSlotIdx_, slot);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, r, 0});
            }
        }
        return;
    }

    backBtn_.x = 14.0f; backBtn_.y = 188.0f; backBtn_.w = 292.0f; backBtn_.h = 34.0f; backBtn_.label = "BACK";
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::drawBallSelectScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    const auto& def = data::kStarterBalls[ballBrowseIdx_];
    const bool unlocked = core::isBallUnlocked(s, def.id);
    font.drawf(160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
               "STARTER BALL (%d/%d)  LEG:%d", ballBrowseIdx_ + 1, data::kStarterBallCount, static_cast<int>(s.legendaryTokens));
    drawMetaBox(gfx, font, 14.0f, 82.0f, 28.0f, 36.0f, "<", sprites_panel_9slice_idx, pal::kCyanHi);
    drawMetaBox(gfx, font, 278.0f, 82.0f, 28.0f, 36.0f, ">", sprites_panel_9slice_idx, pal::kCyanHi);
    drawNineSlice(gfx, unlocked ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                  48.0f, 34.0f, 224.0f, 140.0f, 8, 0.48f);
    gfx.drawSpriteCentered(spriteForStarterBall(def), 160.0f, 62.0f, 0.56f, 2.0f, 2.0f);
    font.draw(def.name, 160.0f, 82.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
    font.draw(def.tagLine, 160.0f, 98.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 113.0f, 1, pal::kAmber, TextAlign::Center, 0.85f,
               "GRV %.2f   DMG %.2fX", def.gravityScale, def.bossDmgMult);
    font.drawf(160.0f, 126.0f, 1, pal::kAmber, TextAlign::Center, 0.85f,
               "COIN %.1fX  CMBO %.2fX", def.coinYieldMult, def.comboWindowScale);
    font.draw(unlocked ? (selectedBall_ == def.id ? "STATUS: EQUIPPED" : "STATUS: UNLOCKED") : def.unlockHint,
              160.0f, 142.0f, 1, unlocked ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);
    static constexpr const char* kMarkTags[4] = { "A2", "A4", "20", "H20" };
    static constexpr u32 kMarkCols[4] = { pal::kCyanBright, pal::kAmber, pal::kGoldHi, pal::kCrimsonHi };
    for (int m = 0; m < 4; ++m) {
        const bool has = core::hasBallMark(s, ballBrowseIdx_, static_cast<uint8_t>(m));
        const float mx = 100.0f + static_cast<float>(m) * 31.0f;
        gfx.drawRectSolid(mx, 155.0f, 27.0f, 13.0f, 0.56f, has ? kMarkCols[m] : pal::kBgDeep);
        font.draw(kMarkTags[m], mx + 13.5f, 158.0f, 1, has ? pal::kBgDeep : pal::kSteelMid, TextAlign::Center, 0.58f);
    }

    drawMetaBox(gfx, font, 14.0f, 184.0f, 88.0f, 38.0f, "BACK", sprites_panel_9slice_idx, pal::kSteelLight);
    char actLbl[24]{};
    if (unlocked) std::snprintf(actLbl, sizeof(actLbl), (selectedBall_ == def.id) ? "EQUIPPED" : "SELECT");
    else std::snprintf(actLbl, sizeof(actLbl), "UNLOCK (%dL)", def.unlockTokens);
    const bool canBuy = unlocked || (s.legendaryTokens >= def.unlockTokens);
    drawMetaBox(gfx, font, 110.0f, 184.0f, 196.0f, 38.0f, actLbl,
                canBuy ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                canBuy ? pal::kGoldHi : pal::kSteelMid);
}

void DeckUi::drawMetaShopScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    font.drawf(160.0f, 14.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
               "META SHOP   LEGEND TOKENS: %d", static_cast<int>(s.legendaryTokens));
    drawMetaBox(gfx, font, 14.0f, 34.0f, 142.0f, 24.0f, "UPGRADES",
                metaTab_ == 0 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                metaTab_ == 0 ? pal::kGoldHi : pal::kSteelLight);
    drawMetaBox(gfx, font, 164.0f, 34.0f, 142.0f, 24.0f, "POOL UNLOCKS",
                metaTab_ == 1 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                metaTab_ == 1 ? pal::kGoldHi : pal::kSteelLight);

    if (metaTab_ == 0) {
        static constexpr const char* kUpNames[4] = {
            "+XP GAIN (+8%/LV)", "+COINS (+8%/LV)", "+BALL SAVE (+1.5S)", "+BASE DMG (+2/LV)"
        };
        for (int r = 0; r < core::kMetaUpgradeCount; ++r) {
            const float ry = 64.0f + static_cast<float>(r) * 30.0f;
            const int lv = static_cast<int>(s.metaLevels[r]);
            const int cost = 10 + lv * 10;
            drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, ry, 292.0f, 26.0f, 5, 0.48f);
            font.drawf(22.0f, ry + 9.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.85f, "%s LV%d/5", kUpNames[r], lv);
            if (lv >= 5) font.draw("MAX", 296.0f, ry + 9.0f, 1, pal::kCyanBright, TextAlign::Right, 0.85f);
            else font.drawf(296.0f, ry + 9.0f, 1, (s.legendaryTokens >= cost) ? pal::kGoldHi : pal::kCrimsonHi,
                            TextAlign::Right, 0.85f, "%dL", cost);
        }
    } else {
        int poolIdx[4]{};
        const int count = collectPoolUnlocks(poolIdx);
        for (int r = 0; r < count; ++r) {
            const float ry = 64.0f + static_cast<float>(r) * 30.0f;
            const int catIdx = poolIdx[r];
            const auto& item = data::kItemCatalog[catIdx];
            const bool owned = core::isItemUnlocked(s, item.id);
            drawNineSlice(gfx, owned ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                          14.0f, ry, 292.0f, 26.0f, 5, 0.48f);
            font.draw(item.name, 22.0f, ry + 5.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.85f);
            font.draw(item.shortDesc, 22.0f, ry + 15.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);
            if (owned) font.draw("UNLOCKED", 296.0f, ry + 9.0f, 1, pal::kCyanBright, TextAlign::Right, 0.85f);
            else font.drawf(296.0f, ry + 9.0f, 1, (s.legendaryTokens >= item.metaTokenCost) ? pal::kGoldHi : pal::kCrimsonHi,
                            TextAlign::Right, 0.85f, "%dL", item.metaTokenCost);
        }
    }
    drawMetaBox(gfx, font, 14.0f, 188.0f, 292.0f, 34.0f, "BACK", sprites_panel_9slice_idx, pal::kCyanHi);
}

} // namespace plat
