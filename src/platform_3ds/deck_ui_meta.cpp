#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/constants.h"
#include "data/cosmetics_data.h"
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

int metaUpgradeCostForLevel(int lv) {
    static constexpr int kCosts[5] = { 3, 6, 10, 15, 20 };
    return (lv >= 0 && lv < 5) ? kCosts[lv] : 20;
}

int collectPoolUnlocks(int outEntries[], int maxEntries) {
    int count = 0;
    if (count < maxEntries) outEntries[count++] = -1;
    for (int i = 0; i < data::kItemCatalogCount && count < maxEntries; ++i) {
        if (data::kItemCatalog[i].unlockGate == data::UnlockGate::MetaShop &&
            data::kItemCatalog[i].metaTokenCost > 0) {
            outEntries[count++] = i;
        }
    }
    if (count > 2) {
        std::stable_sort(outEntries + 1, outEntries + count, [](int a, int b) {
            return data::kItemCatalog[a].metaTokenCost < data::kItemCatalog[b].metaTokenCost;
        });
    }
    return count;
}

void drawCosmeticPreview(const GfxEngine& gfx, int cat, int id, float cx, float cy, float depth) {
    if (cat == 0) {
        const auto& th = data::getThemeCosmetic(id);
        const u32 c0 = th.primaryAccent;
        const u32 c1 = th.secondaryAccent;
        const u32 c2 = (th.dmdTint != 0u) ? th.dmdTint : pal::kSteelMid;
        gfx.drawRectSolid(cx - 18.0f, cy - 8.0f, 36.0f, 16.0f, depth, pal::kOutline);
        gfx.drawRectSolid(cx - 17.0f, cy - 7.0f, 11.0f, 14.0f, depth + 0.01f, c0);
        gfx.drawRectSolid(cx - 5.0f,  cy - 7.0f, 10.0f, 14.0f, depth + 0.01f, c1);
        gfx.drawRectSolid(cx + 6.0f,  cy - 7.0f, 11.0f, 14.0f, depth + 0.01f, c2);
        return;
    }
    if (cat == 1) {
        const auto& fl = data::getFlipperCosmetic(id);
        if (id > 0 && fl.leftSpriteIdx >= 0 && gfx.hasCosmeticsSheet()) {
            gfx.drawCosmeticSpriteCentered(static_cast<size_t>(fl.leftSpriteIdx), cx, cy, depth + 0.01f, 0.78f, 0.78f);
        } else {
            gfx.drawSpriteCentered(sprites_flipper_l_idx, cx, cy, depth + 0.01f, 0.78f, 0.78f);
        }
        return;
    }
    if (cat == 2) {
        const auto& bm = data::getBumperCosmetic(id);
        if (id > 0 && bm.onSpriteIdx >= 0 && gfx.hasCosmeticsSheet()) {
            gfx.drawCosmeticSpriteCentered(static_cast<size_t>(bm.onSpriteIdx), cx, cy, depth + 0.01f, 0.78f, 0.78f);
        } else {
            gfx.drawSpriteCentered(sprites_bumper_cyan_on_idx, cx, cy, depth + 0.01f, 0.78f, 0.78f);
        }
        return;
    }
    const auto& tr = data::getTrailCosmetic(id);
    gfx.drawRectSolid(cx - 18.0f, cy - 7.0f, 36.0f, 14.0f, depth, pal::kBgDeep);
    if (tr.rainbow) {
        static constexpr u32 kRainbow[4] = {
            data::cosRgba(224, 60, 82),
            data::cosRgba(255, 217, 125),
            data::cosRgba(68, 214, 132),
            data::cosRgba(46, 204, 214)
        };
        for (int i = 0; i < 4; ++i) {
            const float rx = cx - 16.0f + static_cast<float>(i) * 8.0f;
            const float h = 4.0f + static_cast<float>(i) * 2.0f;
            gfx.drawRectSolid(rx, cy - h * 0.5f, 8.0f, h, depth + 0.01f, kRainbow[i]);
        }
    } else {
        for (int i = 0; i < 4; ++i) {
            const float rx = cx - 16.0f + static_cast<float>(i) * 8.0f;
            const float h = 4.0f + static_cast<float>(i) * 2.0f;
            const u32 col = (i < 2) ? tr.secondaryColor : tr.primaryColor;
            gfx.drawRectSolid(rx, cy - h * 0.5f, 8.0f, h, depth + 0.01f, col);
        }
    }
}

}

void drawStarterBallIcon(const GfxEngine& gfx, const data::StarterBallDef& def,
                         float cx, float cy, float scale, float depth) {
    if (def.contentSpriteIdx >= 0) {
        gfx.drawContentSpriteCentered(static_cast<size_t>(def.contentSpriteIdx), cx, cy, depth, scale, scale);
    } else {
        gfx.drawSpriteCentered(spriteForStarterBall(def), cx, cy, depth, scale, scale);
    }
}

void DeckUi::updateBallSelect(bool touchDown, int tx, int ty, float dtSec, u32 kDown, core::EventBus& bus) {
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    core::SaveSlot& slot = slots_[activeSlotIdx_];

    prevBtn_.x = 14.0f; prevBtn_.y = 82.0f; prevBtn_.w = 28.0f; prevBtn_.h = 36.0f;
    nextBtn_.x = 278.0f; nextBtn_.y = 82.0f; nextBtn_.w = 28.0f; nextBtn_.h = 36.0f;
    if (prevBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DLEFT)) {
        ballBrowseIdx_ = (ballBrowseIdx_ + data::kStarterBallCount - 1) % data::kStarterBallCount;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DRIGHT)) {
        ballBrowseIdx_ = (ballBrowseIdx_ + 1) % data::kStarterBallCount;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }

    const int actualIdx = data::starterBallDisplayIndex(ballBrowseIdx_);
    const auto& def = data::kStarterBalls[actualIdx];
    const bool unlocked = core::isBallUnlocked(slot, def.id);
    primaryBtn_.x = 110.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 196.0f; primaryBtn_.h = 38.0f;
    if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_A)) {
        if (unlocked) {
            selectedBall_ = def.id;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        } else if (def.unlockTokens > 0 && slot.legendaryTokens >= def.unlockTokens) {
            slot.legendaryTokens -= def.unlockTokens;
            core::unlockBall(slot, def.id);
            selectedBall_ = def.id;
            core::saveSaveSlot(activeSlotIdx_, slot);
            bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, 0, 0});
        }
    }
    backBtn_.x = 14.0f; backBtn_.y = 184.0f; backBtn_.w = 88.0f; backBtn_.h = 38.0f;
    if (backBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_B)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::updateMetaShop(bool touchDown, int tx, int ty, float dtSec, u32 kDown, core::EventBus& bus) {
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    if (aboutModalOpen_) {
        updateAboutModal(touchDown, tx, ty, dtSec, kDown, bus);
        return;
    }
    core::SaveSlot& slot = slots_[activeSlotIdx_];

    int poolEntries[128]{};
    const int poolCount = collectPoolUnlocks(poolEntries, 128);
    const int poolTotalPages = std::max(1, (poolCount + 3) / 4);
    metaPoolPage_ = std::max(0, std::min(poolTotalPages - 1, metaPoolPage_));

    const int cosTotalPages = (data::kCosmeticsPerCategory + 3) / 4;
    metaCosCat_ = std::max(0, std::min(data::kCosmeticCategoryCount - 1, metaCosCat_));
    metaCosPage_ = std::max(0, std::min(cosTotalPages - 1, metaCosPage_));

    const int startIdx = (metaTab_ == 0) ? 0
                       : ((metaTab_ == 1) ? (metaPoolPage_ * 4) : (metaCosPage_ * 4));
    const int rowCount = (metaTab_ == 0) ? core::kMetaUpgradeCount
                       : ((metaTab_ == 1) ? std::min(4, poolCount - startIdx)
                                          : std::min(4, data::kCosmeticsPerCategory - startIdx));
    const int maxCur = rowCount + 1;
    menuCursor_ = std::max(0, std::min(maxCur, menuCursor_));

    if (kDown & KEY_B) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (kDown & (KEY_L | KEY_R)) {
        const int dir = (kDown & KEY_L) ? 2 : 1;
        metaTab_ = (metaTab_ + dir) % 3;
        metaPoolPage_ = 0;
        metaCosPage_ = 0;
        menuCursor_ = 0;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        return;
    }
    if (kDown & KEY_DUP) {
        menuCursor_ = (menuCursor_ + maxCur) % (maxCur + 1);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        menuCursor_ = (menuCursor_ + 1) % (maxCur + 1);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
    } else if (kDown & (KEY_DLEFT | KEY_DRIGHT)) {
        if (menuCursor_ == 0) {
            metaTab_ = (metaTab_ + ((kDown & KEY_DLEFT) ? 2 : 1)) % 3;
            metaPoolPage_ = 0;
            metaCosPage_ = 0;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
            return;
        } else if (metaTab_ == 1) {
            metaPoolPage_ = (metaPoolPage_ + ((kDown & KEY_DLEFT) ? (poolTotalPages - 1) : 1)) % poolTotalPages;
            const int newRows = std::min(4, poolCount - metaPoolPage_ * 4);
            menuCursor_ = std::max(0, std::min(newRows + 1, menuCursor_));
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
            return;
        } else if (metaTab_ == 2) {
            metaCosCat_ = (metaCosCat_ + ((kDown & KEY_DLEFT) ? (data::kCosmeticCategoryCount - 1) : 1)) % data::kCosmeticCategoryCount;
            metaCosPage_ = 0;
            menuCursor_ = std::max(0, std::min(5, menuCursor_));
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
            return;
        }
    }

    for (int t = 0; t < 3; ++t) {
        menuBtns_[t].x = 12.0f + static_cast<float>(t) * 100.0f;
        menuBtns_[t].y = 26.0f;
        menuBtns_[t].w = 96.0f;
        menuBtns_[t].h = 20.0f;
        if (menuBtns_[t].update(touchDown, tx, ty, dtSec)) {
            metaTab_ = t;
            metaPoolPage_ = 0;
            metaCosPage_ = 0;
            menuCursor_ = 0;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    }

    const bool pressA = (kDown & KEY_A) != 0;
    if (pressA && menuCursor_ == 0) {
        metaTab_ = (metaTab_ + 1) % 3;
        metaPoolPage_ = 0;
        metaCosPage_ = 0;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    if (metaTab_ == 2) {
        for (int c = 0; c < data::kCosmeticCategoryCount; ++c) {
            const float cx = 12.0f + static_cast<float>(c) * 74.0f;
            if (touchDown && !waitTouchRelease_ && tx >= static_cast<int>(cx) &&
                tx < static_cast<int>(cx + 72.0f) && ty >= 50 && ty < 68) {
                metaCosCat_ = c;
                metaCosPage_ = 0;
                menuCursor_ = 1;
                waitTouchRelease_ = true;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
                return;
            }
        }
        for (int r = 0; r < rowCount; ++r) {
            TouchButton& rowBtn = menuBtns_[3 + r];
            rowBtn.x = 12.0f;
            rowBtn.y = 72.0f + static_cast<float>(r) * 28.0f;
            rowBtn.w = 296.0f;
            rowBtn.h = 26.0f;
            const bool triggered = rowBtn.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == (1 + r));
            if (!triggered) continue;
            menuCursor_ = 1 + r;
            const int cosId = startIdx + r;
            const bool owned = data::isCosmeticUnlocked(slot, metaCosCat_, cosId);
            const int cost = static_cast<int>(data::cosmeticTokenCost(metaCosCat_, cosId));
            if (owned) {
                data::setEquippedCosmeticId(slot, metaCosCat_, static_cast<uint8_t>(cosId));
                core::saveSaveSlot(activeSlotIdx_, slot);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, cosId, 0});
            } else if (slot.legendaryTokens >= cost) {
                slot.legendaryTokens -= cost;
                data::unlockCosmetic(slot, metaCosCat_, cosId);
                data::setEquippedCosmeticId(slot, metaCosCat_, static_cast<uint8_t>(cosId));
                core::saveSaveSlot(activeSlotIdx_, slot);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, cosId, 5});
            } else {
                bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.6f, 0, 0});
            }
            return;
        }
        backBtn_.x = 12.0f;  backBtn_.y = 192.0f; backBtn_.w = 82.0f; backBtn_.h = 34.0f;
        prevBtn_.x = 102.0f; prevBtn_.y = 192.0f; prevBtn_.w = 40.0f; prevBtn_.h = 34.0f;
        nextBtn_.x = 268.0f; nextBtn_.y = 192.0f; nextBtn_.w = 40.0f; nextBtn_.h = 34.0f;
        if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
            metaCosPage_ = (metaCosPage_ + cosTotalPages - 1) % cosTotalPages;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
            metaCosPage_ = (metaCosPage_ + 1) % cosTotalPages;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (backBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == maxCur)) {
            enterScreen(AppScreen::MainHub);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    for (int r = 0; r < rowCount; ++r) {
        TouchButton& rowBtn = menuBtns_[3 + r];
        rowBtn.x = 14.0f; rowBtn.y = 54.0f + static_cast<float>(r) * 31.0f;
        rowBtn.w = 292.0f; rowBtn.h = 28.0f;
        const bool triggered = rowBtn.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == (1 + r));
        if (!triggered) continue;
        menuCursor_ = 1 + r;
        if (metaTab_ == 0) {
            const uint8_t lv = slot.metaLevels[r];
            const int cost = metaUpgradeCostForLevel(static_cast<int>(lv));
            if (lv < 5 && slot.legendaryTokens >= cost) {
                slot.legendaryTokens -= cost; slot.metaLevels[r] = lv + 1;
                core::saveSaveSlot(activeSlotIdx_, slot);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, r, 5});
            }
        } else {
            const int entry = poolEntries[startIdx + r];
            if (entry < 0) {
                if (!slot.freePlayUnlocked && slot.legendaryTokens >= core::kFreePlayUnlockTokens) {
                    slot.legendaryTokens -= core::kFreePlayUnlockTokens;
                    slot.freePlayUnlocked = 1;
                    core::saveSaveSlot(activeSlotIdx_, slot);
                    bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, 0, 5});
                }
            } else {
                const auto& item = data::kItemCatalog[entry];
                if (!core::isItemUnlocked(slot, item.id) && slot.legendaryTokens >= item.metaTokenCost) {
                    slot.legendaryTokens -= item.metaTokenCost;
                    core::unlockItem(slot, item.id);
                    core::saveSaveSlot(activeSlotIdx_, slot);
                    bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, r, 0});
                }
            }
        }
        return;
    }

    if (metaTab_ == 1) {
        prevBtn_.x    = 14.0f;  prevBtn_.y    = 188.0f; prevBtn_.w    = 38.0f;  prevBtn_.h    = 34.0f;
        primaryBtn_.x = 56.0f;  primaryBtn_.y = 188.0f; primaryBtn_.w = 92.0f;  primaryBtn_.h = 34.0f;
        backBtn_.x    = 152.0f; backBtn_.y    = 188.0f; backBtn_.w    = 112.0f; backBtn_.h    = 34.0f;
        nextBtn_.x    = 268.0f; nextBtn_.y    = 188.0f; nextBtn_.w    = 38.0f;  nextBtn_.h    = 34.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_Y)) {
            const int hiRow = menuCursor_ - 1;
            if (hiRow >= 0 && hiRow < rowCount) {
                const int entry = poolEntries[startIdx + hiRow];
                if (entry >= 0) {
                    aboutModalOpen_ = true;
                    aboutModalItemId_ = data::kItemCatalog[entry].id;
                    waitTouchRelease_ = true;
                    bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, aboutModalItemId_, 0});
                    return;
                }
            }
            bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.6f, 0, 0});
        }
        if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
            metaPoolPage_ = (metaPoolPage_ + poolTotalPages - 1) % poolTotalPages;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
            metaPoolPage_ = (metaPoolPage_ + 1) % poolTotalPages;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    } else {
        backBtn_.x = 14.0f; backBtn_.y = 188.0f; backBtn_.w = 292.0f; backBtn_.h = 34.0f;
    }
    if (backBtn_.update(touchDown, tx, ty, dtSec) || (pressA && menuCursor_ == maxCur)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::drawBallSelectScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    const int actualIdx = data::starterBallDisplayIndex(ballBrowseIdx_);
    const auto& def = data::kStarterBalls[actualIdx];
    const bool unlocked = core::isBallUnlocked(s, def.id);
    char hdrBuf[48]{};
    std::snprintf(hdrBuf, sizeof(hdrBuf), "STARTER BALL (%d/%d)  LEG:%d",
                  ballBrowseIdx_ + 1, data::kStarterBallCount, static_cast<int>(s.legendaryTokens));
    drawFittedText(font, hdrBuf, 160.0f, 12.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    drawMetaBox(gfx, font, 14.0f, 82.0f, 28.0f, 36.0f, "<", sprites_panel_9slice_idx, pal::kCyanHi);
    drawMetaBox(gfx, font, 278.0f, 82.0f, 28.0f, 36.0f, ">", sprites_panel_9slice_idx, pal::kCyanHi);
    drawNineSlice(gfx, unlocked ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                  48.0f, 34.0f, 224.0f, 140.0f, 8, 0.48f);
    drawStarterBallIcon(gfx, def, 160.0f, 62.0f, 2.0f, 0.56f);
    if (def.hardOnly) font.draw("[HARD]", 264.0f, 40.0f, 1, pal::kCrimsonHi, TextAlign::Right, 0.60f);
    font.draw(def.name, 160.0f, 82.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
    drawFittedText(font, def.tagLine, 160.0f, 98.0f, 212.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 113.0f, 1, pal::kAmber, TextAlign::Center, 0.85f,
               "GRV %.2f   DMG %.2fX", def.gravityScale, def.bossDmgMult);
    font.drawf(160.0f, 126.0f, 1, pal::kAmber, TextAlign::Center, 0.85f,
               "COIN %.1fX  COMBO %.2fX", def.coinYieldMult, def.comboWindowScale);
    drawFittedText(font, unlocked ? (selectedBall_ == def.id ? "STATUS: EQUIPPED" : "STATUS: UNLOCKED") : def.unlockHint,
                   160.0f, 142.0f, 212.0f, 1, unlocked ? pal::kGoldHi : pal::kCrimsonHi, TextAlign::Center, 0.85f);
    static constexpr const char* kMarkTags[4] = { "A2", "A4", "20", "H20" };
    static constexpr u32 kMarkCols[4] = { pal::kCyanBright, pal::kAmber, pal::kGoldHi, pal::kCrimsonHi };
    for (int m = 0; m < 4; ++m) {
        const bool has = core::hasBallMark(s, actualIdx, static_cast<uint8_t>(m));
        const float mx = 100.0f + static_cast<float>(m) * 31.0f;
        gfx.drawRectSolid(mx, 155.0f, 27.0f, 13.0f, 0.56f, has ? kMarkCols[m] : pal::kBgDeep);
        font.draw(kMarkTags[m], mx + 13.5f, 158.0f, 1, has ? pal::kBgDeep : pal::kSteelMid, TextAlign::Center, 0.58f);
    }

    drawMetaBox(gfx, font, 14.0f, 184.0f, 88.0f, 38.0f, "B:BACK", sprites_panel_9slice_idx, pal::kSteelLight);
    char actLbl[24]{};
    bool canBuy = false;
    if (unlocked) {
        std::snprintf(actLbl, sizeof(actLbl), (selectedBall_ == def.id) ? "EQUIPPED" : "A: SELECT");
        canBuy = true;
    } else if (def.unlockTokens > 0) {
        std::snprintf(actLbl, sizeof(actLbl), "A: UNLOCK %dL", def.unlockTokens);
        canBuy = (s.legendaryTokens >= def.unlockTokens);
    } else {
        std::snprintf(actLbl, sizeof(actLbl), "TRIAL LOCKED");
    }
    drawMetaBox(gfx, font, 110.0f, 184.0f, 196.0f, 38.0f, actLbl,
                canBuy ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                canBuy ? pal::kGoldHi : pal::kSteelMid);
    drawFocusOutline(gfx, 110.0f, 184.0f, 196.0f, 38.0f, 0.80f);
}

void DeckUi::drawMetaShopScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    char hdrBuf[48]{};
    std::snprintf(hdrBuf, sizeof(hdrBuf), "META SHOP   LEGEND TOKENS: %d", static_cast<int>(s.legendaryTokens));
    drawFittedText(font, hdrBuf, 160.0f, 10.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);

    static constexpr const char* kTabLabels[3] = { "UPGRADES", "UNLOCKS", "COSMETICS" };
    for (int t = 0; t < 3; ++t) {
        const float tx = 12.0f + static_cast<float>(t) * 100.0f;
        drawMetaBox(gfx, font, tx, 26.0f, 96.0f, 20.0f, kTabLabels[t],
                    metaTab_ == t ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                    metaTab_ == t ? pal::kGoldHi : pal::kSteelLight);
    }
    if (menuCursor_ == 0) {
        drawFocusOutline(gfx, 12.0f + static_cast<float>(metaTab_) * 100.0f, 26.0f, 96.0f, 20.0f, 0.80f);
    }

    if (metaTab_ == 0) {
        static constexpr const char* kUpNames[4] = {
            "+8% XP GAIN / LVL", "+8% COINS / LVL", "+1.5S BALL SAVE / LVL", "+2 BASE DMG / LVL"
        };
        for (int r = 0; r < core::kMetaUpgradeCount; ++r) {
            const float ry = 54.0f + static_cast<float>(r) * 31.0f;
            const int lv = static_cast<int>(s.metaLevels[r]);
            const int cost = metaUpgradeCostForLevel(lv);
            drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, ry, 292.0f, 28.0f, 4, 0.48f);
            if (menuCursor_ == 1 + r) drawFocusOutline(gfx, 14.0f, ry, 292.0f, 28.0f, 0.80f);
            char upBuf[48]{};
            std::snprintf(upBuf, sizeof(upBuf), "%s (%d/5)", kUpNames[r], lv);
            drawFittedText(font, upBuf, 22.0f, ry + 10.0f, 228.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.85f);
            if (lv >= 5) font.draw("MAX", 296.0f, ry + 10.0f, 1, pal::kCyanBright, TextAlign::Right, 0.85f);
            else font.drawf(296.0f, ry + 10.0f, 1, (s.legendaryTokens >= cost) ? pal::kGoldHi : pal::kCrimsonHi,
                            TextAlign::Right, 0.85f, "%dL", cost);
        }
        drawMetaBox(gfx, font, 14.0f, 188.0f, 292.0f, 34.0f, "BACK", sprites_panel_9slice_idx, pal::kCyanHi);
        if (menuCursor_ == core::kMetaUpgradeCount + 1) drawFocusOutline(gfx, 14.0f, 188.0f, 292.0f, 34.0f, 0.80f);
    } else if (metaTab_ == 1) {
        int poolEntries[128]{};
        const int count = collectPoolUnlocks(poolEntries, 128);
        const int totalPages = std::max(1, (count + 3) / 4);
        const int startIdx = metaPoolPage_ * 4;
        const int rows = std::min(4, count - startIdx);
        for (int r = 0; r < rows; ++r) {
            const float ry = 54.0f + static_cast<float>(r) * 31.0f;
            const int entry = poolEntries[startIdx + r];
            if (entry < 0) {
                const bool owned = (s.freePlayUnlocked != 0);
                drawNineSlice(gfx, owned ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                              14.0f, ry, 292.0f, 28.0f, 4, 0.48f);
                gfx.drawSpriteCentered(sprites_icon_legendary_idx, 28.0f, ry + 14.0f, 0.56f, 0.85f, 0.85f);
                font.draw("FREE PLAY MODE", 42.0f, ry + 4.0f, 1, pal::kGoldHi, TextAlign::Left, 0.85f);
                drawFittedText(font, "3-BALL ARCADE HIGH SCORE", 42.0f, ry + 15.0f, 184.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);
                if (owned) font.draw("UNLOCKED", 296.0f, ry + 10.0f, 1, pal::kCyanBright, TextAlign::Right, 0.85f);
                else font.drawf(296.0f, ry + 10.0f, 1, (s.legendaryTokens >= core::kFreePlayUnlockTokens) ? pal::kGoldHi : pal::kCrimsonHi,
                                TextAlign::Right, 0.85f, "%dL", core::kFreePlayUnlockTokens);
            } else {
                const auto& item = data::kItemCatalog[entry];
                const bool owned = core::isItemUnlocked(s, item.id);
                drawNineSlice(gfx, owned ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                              14.0f, ry, 292.0f, 28.0f, 4, 0.48f);
                drawItemIcon(gfx, item, 26.0f, ry + 14.0f, 18.0f, 0.56f);
                const char* kTag = (item.kind == data::ItemKind::ActiveCard) ? "[CARD]"
                                 : ((item.kind == data::ItemKind::TablePiece) ? "[PIECE]"
                                 : ((item.kind == data::ItemKind::CursedRelic) ? "[CURSE]"
                                 : ((item.kind == data::ItemKind::Helper) ? "[HLPR]" : "[RELIC]")));
                const u32 kCol = (item.kind == data::ItemKind::ActiveCard) ? pal::kCyanBright
                               : ((item.kind == data::ItemKind::TablePiece) ? pal::kAmber
                               : ((item.kind == data::ItemKind::CursedRelic) ? pal::kCrimsonHi
                               : ((item.kind == data::ItemKind::Helper) ? pal::kVioletBright : pal::kGoldHi)));
                drawFittedText(font, item.name, 38.0f, ry + 4.0f, 136.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.85f);
                font.draw(kTag, 178.0f, ry + 4.0f, 1, kCol, TextAlign::Left, 0.85f);
                drawFittedText(font, item.shortDesc, 38.0f, ry + 15.0f, 192.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);
                if (owned) font.draw("UNLOCKED", 296.0f, ry + 10.0f, 1, pal::kCyanBright, TextAlign::Right, 0.85f);
                else font.drawf(296.0f, ry + 10.0f, 1, (s.legendaryTokens >= item.metaTokenCost) ? pal::kGoldHi : pal::kCrimsonHi,
                                TextAlign::Right, 0.85f, "%dL", item.metaTokenCost);
            }
            if (menuCursor_ == 1 + r) drawFocusOutline(gfx, 14.0f, ry, 292.0f, 28.0f, 0.80f);
        }
        const int hiRow = menuCursor_ - 1;
        const bool canInspect = (hiRow >= 0 && hiRow < rows && poolEntries[startIdx + hiRow] >= 0);
        drawMetaBox(gfx, font, 14.0f,  188.0f, 38.0f,  34.0f, "<", sprites_panel_9slice_idx, pal::kCyanHi);
        drawMetaBox(gfx, font, 56.0f,  188.0f, 92.0f,  34.0f, "Y: ABOUT", sprites_panel_9slice_idx,
                    canInspect ? pal::kCyanBright : pal::kSteelMid);
        char backLbl[28]{};
        std::snprintf(backLbl, sizeof(backLbl), "BACK %d/%d", metaPoolPage_ + 1, totalPages);
        drawMetaBox(gfx, font, 152.0f, 188.0f, 112.0f, 34.0f, backLbl, sprites_panel_gold_9slice_idx, pal::kGoldHi);
        drawMetaBox(gfx, font, 268.0f, 188.0f, 38.0f,  34.0f, ">", sprites_panel_9slice_idx, pal::kCyanHi);
        if (menuCursor_ == rows + 1) drawFocusOutline(gfx, 152.0f, 188.0f, 112.0f, 34.0f, 0.80f);
        if (aboutModalOpen_) drawAboutModal(gfx, font);
    } else {
        for (int c = 0; c < data::kCosmeticCategoryCount; ++c) {
            const float cx = 12.0f + static_cast<float>(c) * 74.0f;
            const bool active = (metaCosCat_ == c);
            drawMetaBox(gfx, font, cx, 50.0f, 72.0f, 18.0f, data::cosmeticCategoryName(c),
                        active ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                        active ? pal::kGoldHi : pal::kSteelLight);
        }
        const int cosTotalPages = (data::kCosmeticsPerCategory + 3) / 4;
        const int startIdx = metaCosPage_ * 4;
        const int rows = std::min(4, data::kCosmeticsPerCategory - startIdx);
        const uint8_t eqId = data::equippedCosmeticId(s, metaCosCat_);
        for (int r = 0; r < rows; ++r) {
            const int cosId = startIdx + r;
            const float ry = 72.0f + static_cast<float>(r) * 28.0f;
            const bool owned = data::isCosmeticUnlocked(s, metaCosCat_, cosId);
            const bool equipped = (eqId == static_cast<uint8_t>(cosId));
            const int cost = static_cast<int>(data::cosmeticTokenCost(metaCosCat_, cosId));
            drawNineSlice(gfx, equipped ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                          12.0f, ry, 296.0f, 26.0f, 4, 0.48f);
            drawCosmeticPreview(gfx, metaCosCat_, cosId, 38.0f, ry + 13.0f, 0.56f);
            drawFittedText(font, data::cosmeticName(metaCosCat_, cosId), 64.0f, ry + 9.0f, 160.0f, 1,
                           equipped ? pal::kGoldHi : pal::kWhiteHi, TextAlign::Left, 0.85f);
            if (equipped) {
                font.draw("EQUIPPED", 300.0f, ry + 9.0f, 1, pal::kGoldHi, TextAlign::Right, 0.85f);
            } else if (owned) {
                font.draw("EQUIP", 300.0f, ry + 9.0f, 1, pal::kCyanBright, TextAlign::Right, 0.85f);
            } else {
                font.drawf(300.0f, ry + 9.0f, 1,
                           (s.legendaryTokens >= cost) ? pal::kAmber : pal::kSteelLight,
                           TextAlign::Right, 0.85f, "%dL", cost);
            }
            if (menuCursor_ == 1 + r) drawFocusOutline(gfx, 12.0f, ry, 296.0f, 26.0f, 0.80f);
        }
        drawMetaBox(gfx, font, 12.0f,  192.0f, 82.0f, 34.0f, "BACK", sprites_panel_9slice_idx, pal::kCyanHi);
        drawMetaBox(gfx, font, 102.0f, 192.0f, 40.0f, 34.0f, "<", sprites_panel_9slice_idx, pal::kCyanHi);
        font.drawf(205.0f, 205.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
                   "PAGE %d/%d", metaCosPage_ + 1, cosTotalPages);
        drawMetaBox(gfx, font, 268.0f, 192.0f, 40.0f, 34.0f, ">", sprites_panel_9slice_idx, pal::kCyanHi);
        if (menuCursor_ == rows + 1) drawFocusOutline(gfx, 12.0f, 192.0f, 82.0f, 34.0f, 0.80f);
    }
}

}
