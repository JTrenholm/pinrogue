#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "sprites.h"

namespace plat {
namespace {

constexpr const char kSeedAlpha[33] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

void drawSeedBtn(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                 const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 5, 0.50f);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 8.0f, 1, col, TextAlign::Center, 0.85f);
}

const char* seedModeTag(uint8_t modeBits) {
    if (modeBits == 3u) return "DAILY";
    if (modeBits == 2u) return "INFINITE";
    if (modeBits == 1u) return "HARD";
    return "NORMAL";
}

void buildTableSlug(const char* name, char outSlug[16]) {
    int n = 0;
    for (const char* p = name; p && *p && n < 12; ++p) {
        if ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')) outSlug[n++] = *p;
        else if (*p == ' ') outSlug[n++] = '_';
    }
    if (n == 0) std::snprintf(outSlug, 16, "TABLE");
    else outSlug[n] = '\0';
}

}

void DeckUi::refreshSavedQrGallery() {
    savedSeedCount_ = listSavedSeedEntries(savedSeeds_, kMaxSavedSeeds);
    refreshCustomTablesList();
    const int total = savedSeedCount_ + customListCount_;
    if (total <= 0) qrGalleryIdx_ = 0;
    else qrGalleryIdx_ = std::max(0, std::min(total - 1, qrGalleryIdx_));
    rebuildGallerySelection();
}

void DeckUi::rebuildGallerySelection() {
    qrGalleryQrReady_ = false;
    qrGalleryBmpSaved_ = false;
    qrGallerySpecValid_ = false;
    const int total = savedSeedCount_ + customListCount_;
    if (total <= 0 || qrGalleryIdx_ < 0 || qrGalleryIdx_ >= total) return;

    if (qrGalleryIdx_ < savedSeedCount_) {
        qrGalleryQrReady_ = encodeQrText(savedSeeds_[qrGalleryIdx_].code, qrGalleryQr_);
    } else {
        const int tblIdx = qrGalleryIdx_ - savedSeedCount_;
        if (data::loadCustomTableFile(customList_[tblIdx].filePath, qrGallerySpec_)) {
            qrGallerySpecValid_ = true;
            uint8_t bin[256]{};
            const size_t n = data::encodeCustomTableBinary(qrGallerySpec_, bin, sizeof(bin));
            qrGalleryQrReady_ = (n > 0) && encodeQrBinary(bin, n, qrGalleryQr_);
        }
    }
}

void DeckUi::openSavedQrGallery(AppScreen returnTo) {
    seedReturnScreen_ = returnTo;
    enterScreen(AppScreen::SeedMenu);
    seedMenuTab_ = 1;
    refreshSavedQrGallery();
}

void DeckUi::updateSeedMenu(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    shopUtilBtns_[0].x = 14.0f;  shopUtilBtns_[0].y = 8.0f; shopUtilBtns_[0].w = 142.0f; shopUtilBtns_[0].h = 18.0f;
    shopUtilBtns_[1].x = 164.0f; shopUtilBtns_[1].y = 8.0f; shopUtilBtns_[1].w = 142.0f; shopUtilBtns_[1].h = 18.0f;

    const bool tapEnter = shopUtilBtns_[0].update(touchDown, tx, ty, dtSec);
    const bool tapSaved = shopUtilBtns_[1].update(touchDown, tx, ty, dtSec);
    if (tapEnter || ((kDown & KEY_L) && seedMenuTab_ != 0)) {
        seedMenuTab_ = 0;
        pressedSeedKey_ = -1;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        return;
    }
    if (tapSaved || ((kDown & KEY_R) && seedMenuTab_ != 1)) {
        seedMenuTab_ = 1;
        pressedSeedKey_ = -1;
        refreshSavedQrGallery();
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 1, 0});
        return;
    }
    if (kDown & KEY_Y) {
        seedMenuTab_ ^= 1;
        pressedSeedKey_ = -1;
        if (seedMenuTab_ == 1) refreshSavedQrGallery();
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, seedMenuTab_, 0});
        return;
    }

    if (seedMenuTab_ == 1) {
        const int total = savedSeedCount_ + customListCount_;
        if (kDown & KEY_B) {
            enterScreen(seedReturnScreen_);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        if (total <= 0) {
            backBtn_.x = 14.0f; backBtn_.y = 190.0f; backBtn_.w = 292.0f; backBtn_.h = 32.0f;
            if (backBtn_.update(touchDown, tx, ty, dtSec)) {
                enterScreen(seedReturnScreen_);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            return;
        }

        prevBtn_.x = 14.0f;  prevBtn_.y = 190.0f; prevBtn_.w = 92.0f; prevBtn_.h = 32.0f;
        nextBtn_.x = 114.0f; nextBtn_.y = 190.0f; nextBtn_.w = 92.0f; nextBtn_.h = 32.0f;
        backBtn_.x = 214.0f; backBtn_.y = 190.0f; backBtn_.w = 92.0f; backBtn_.h = 32.0f;
        primaryBtn_.x = 154.0f; primaryBtn_.y = 119.0f; primaryBtn_.w = 152.0f; primaryBtn_.h = 25.0f;
        devBtn_.x     = 154.0f; devBtn_.y     = 148.0f; devBtn_.w     = 152.0f; devBtn_.h     = 25.0f;

        if (prevBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DLEFT)) {
            qrGalleryIdx_ = (qrGalleryIdx_ + total - 1) % total;
            rebuildGallerySelection();
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, qrGalleryIdx_, 0});
            return;
        }
        if (nextBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_DRIGHT)) {
            qrGalleryIdx_ = (qrGalleryIdx_ + 1) % total;
            rebuildGallerySelection();
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, qrGalleryIdx_, 0});
            return;
        }
        if (backBtn_.update(touchDown, tx, ty, dtSec)) {
            enterScreen(seedReturnScreen_);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_A)) {
            if (qrGalleryIdx_ < savedSeedCount_) {
                core::SeedSpec spec{};
                if (core::parsePnrgSeedCode(savedSeeds_[qrGalleryIdx_].code, spec)) {
                    bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, 0, 0});
                    startSeededRunFlow(spec, state, world, boss, rng);
                    return;
                }
            } else if (qrGallerySpecValid_) {
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
                startCustomFreePlayFlow(qrGallerySpec_, false, state, world, boss, rng);
                return;
            }
            bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.7f, 0, 0});
            return;
        }
        if (devBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_X)) {
            if (qrGalleryQrReady_) {
                char bmpPath[96]{};
                char qrSub[48]{};
                if (qrGalleryIdx_ < savedSeedCount_) {
                    const auto& e = savedSeeds_[qrGalleryIdx_];
                    std::snprintf(bmpPath, sizeof(bmpPath), "sdmc:/3ds/pinrogue/exports/%s.bmp", e.code);
                    std::snprintf(qrSub, sizeof(qrSub), "%s", e.label[0] ? e.label : e.code);
                    qrGalleryBmpSaved_ = exportQrBmp(qrGalleryQr_, bmpPath, 4, 4, "PINROGUE SEED", qrSub);
                } else if (qrGallerySpecValid_) {
                    char slug[16]{};
                    buildTableSlug(qrGallerySpec_.name, slug);
                    std::snprintf(bmpPath, sizeof(bmpPath), "sdmc:/3ds/pinrogue/exports/TBL_%s.bmp", slug);
                    std::snprintf(qrSub, sizeof(qrSub), "%s - %s %dPX",
                                  qrGallerySpec_.name,
                                  data::biomeShortName(static_cast<data::BiomeId>(qrGallerySpec_.biomeId)),
                                  data::customBoardHeightPx(qrGallerySpec_.heightMode));
                    qrGalleryBmpSaved_ = exportQrBmp(qrGalleryQr_, bmpPath, 4, 4, "PINROGUE BOARD", qrSub);
                }
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, 0,
                          static_cast<uint8_t>(qrGalleryBmpSaved_ ? 5u : 8u)});
            } else {
                bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.7f, 0, 0});
            }
            return;
        }
        return;
    }

    menuCursor_ = std::max(0, std::min(37, menuCursor_));
    if (kDown & KEY_DLEFT) {
        if (menuCursor_ < 32) menuCursor_ = (menuCursor_ / 8) * 8 + ((menuCursor_ % 8 + 7) % 8);
        else if (menuCursor_ < 36) menuCursor_ = 32 + ((menuCursor_ - 32 + 3) % 4);
        else menuCursor_ = (menuCursor_ == 36) ? 37 : 36;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    } else if (kDown & KEY_DRIGHT) {
        if (menuCursor_ < 32) menuCursor_ = (menuCursor_ / 8) * 8 + ((menuCursor_ % 8 + 1) % 8);
        else if (menuCursor_ < 36) menuCursor_ = 32 + ((menuCursor_ - 32 + 1) % 4);
        else menuCursor_ = (menuCursor_ == 36) ? 37 : 36;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    } else if (kDown & KEY_DUP) {
        if (menuCursor_ >= 36) menuCursor_ = (menuCursor_ == 36) ? 32 : 34;
        else if (menuCursor_ >= 32) menuCursor_ = 24 + (menuCursor_ - 32) * 2;
        else if (menuCursor_ >= 8) menuCursor_ -= 8;
        else menuCursor_ = 37;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    } else if (kDown & KEY_DDOWN) {
        if (menuCursor_ < 24) menuCursor_ += 8;
        else if (menuCursor_ < 32) menuCursor_ = 32 + ((menuCursor_ - 24) / 2);
        else if (menuCursor_ < 36) menuCursor_ = (menuCursor_ == 32) ? 36 : 37;
        else menuCursor_ = 0;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0});
    }

    auto pushChar = [&](char ch) {
        if (seedLen_ < 8) {
            seedBuf_[seedLen_++] = ch;
            seedBuf_[seedLen_] = '\0';
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.95f, 0, 0});
        }
    };
    auto rollRandomSeed = [&]() {
        core::SeedSpec spec{};
        spec.runSeed = (rng.nextU32() & 0x0FFFFFFFu);
        if (spec.runSeed == 0u) spec.runSeed = 0x050494Eu;
        spec.starterBallId = static_cast<uint8_t>(selectedBall_);
        spec.modeBits = 0u;
        char full[16]{};
        core::formatPnrgSeedCode(spec, full);

        seedLen_ = 0;
        for (int i = 5; full[i] != '\0' && seedLen_ < 8; ++i) {
            if (full[i] != '-') seedBuf_[seedLen_++] = full[i];
        }
        seedBuf_[seedLen_] = '\0';
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    };
    auto tryStartSeed = [&]() {
        core::SeedSpec spec{};
        if (seedLen_ == 8 && core::parsePnrgSeedCode(seedBuf_, spec)) {
            bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.1f, 0, 0});
            startSeededRunFlow(spec, state, world, boss, rng);
            return true;
        }
        bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.7f, 0, 0});
        return false;
    };

    if (kDown & KEY_B) {
        if (seedLen_ > 0) {
            seedBuf_[--seedLen_] = '\0';
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.85f, 0, 0});
        } else {
            enterScreen(seedReturnScreen_);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }
    if (kDown & KEY_A) {
        if (menuCursor_ < 32) pushChar(kSeedAlpha[menuCursor_]);
        else if (menuCursor_ == 32 && seedLen_ > 0) { seedBuf_[--seedLen_] = '\0'; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0}); }
        else if (menuCursor_ == 33) { seedLen_ = 0; seedBuf_[0] = '\0'; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0}); }
        else if (menuCursor_ == 34) rollRandomSeed();
        else if (menuCursor_ == 35) { openQrScanner(AppScreen::SeedMenu, false); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return; }
        else if (menuCursor_ == 36) { enterScreen(seedReturnScreen_); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return; }
        else if (menuCursor_ == 37 && tryStartSeed()) return;
    }

    int hitKey = -1;
    if (touchDown) {
        for (int k = 0; k < 32; ++k) {
            const int r = k / 8, c = k % 8;
            const int kx = 12 + c * 37, ky = 62 + r * 23;
            if (tx >= kx && tx < kx + 34 && ty >= ky && ty < ky + 20) { hitKey = k; break; }
        }
    }
    if (touchDown) {
        if (pressedSeedKey_ < 0 && hitKey >= 0) pressedSeedKey_ = hitKey;
        else if (pressedSeedKey_ >= 0 && hitKey != pressedSeedKey_) pressedSeedKey_ = -1;
    } else if (pressedSeedKey_ >= 0) {
        const char ch = kSeedAlpha[pressedSeedKey_];
        menuCursor_ = pressedSeedKey_;
        pressedSeedKey_ = -1;
        pushChar(ch);
    }

    menuBtns_[0].x = 14.0f;  menuBtns_[0].y = 156.0f; menuBtns_[0].w = 70.0f;  menuBtns_[0].h = 26.0f;
    menuBtns_[1].x = 88.0f;  menuBtns_[1].y = 156.0f; menuBtns_[1].w = 70.0f;  menuBtns_[1].h = 26.0f;
    menuBtns_[2].x = 162.0f; menuBtns_[2].y = 156.0f; menuBtns_[2].w = 70.0f;  menuBtns_[2].h = 26.0f;
    menuBtns_[3].x = 236.0f; menuBtns_[3].y = 156.0f; menuBtns_[3].w = 70.0f;  menuBtns_[3].h = 26.0f;
    if (menuBtns_[0].update(touchDown, tx, ty, dtSec)) {
        if (seedLen_ > 0) seedBuf_[--seedLen_] = '\0';
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
    }
    if (menuBtns_[1].update(touchDown, tx, ty, dtSec)) {
        seedLen_ = 0; seedBuf_[0] = '\0';
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
    }
    if (menuBtns_[2].update(touchDown, tx, ty, dtSec)) rollRandomSeed();
    if (menuBtns_[3].update(touchDown, tx, ty, dtSec)) {
        openQrScanner(AppScreen::SeedMenu, false);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    secondaryBtn_.x = 14.0f;  secondaryBtn_.y = 188.0f; secondaryBtn_.w = 104.0f; secondaryBtn_.h = 34.0f;
    primaryBtn_.x   = 124.0f; primaryBtn_.y   = 188.0f; primaryBtn_.w   = 182.0f; primaryBtn_.h   = 34.0f;
    if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(seedReturnScreen_);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
        if (tryStartSeed()) return;
    }
}

void DeckUi::drawSeedMenuScreen(const GfxEngine& gfx, const PixelFont& font) const {
    const int total = savedSeedCount_ + customListCount_;
    char savedTabLbl[24]{};
    std::snprintf(savedTabLbl, sizeof(savedTabLbl), "SAVED QR (%d)", total);
    drawSeedBtn(gfx, font, 14.0f, 8.0f, 142.0f, 18.0f, "ENTER SEED",
                seedMenuTab_ == 0 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                seedMenuTab_ == 0 ? pal::kGoldHi : pal::kSteelLight);
    drawSeedBtn(gfx, font, 164.0f, 8.0f, 142.0f, 18.0f, savedTabLbl,
                seedMenuTab_ == 1 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                seedMenuTab_ == 1 ? pal::kGoldHi : (total > 0 ? pal::kAmber : pal::kSteelLight));
    drawFocusOutline(gfx, (seedMenuTab_ == 0) ? 14.0f : 164.0f, 8.0f, 142.0f, 18.0f, 0.80f);

    if (seedMenuTab_ == 1) {
        if (total <= 0) {
            drawNineSlice(gfx, sprites_panel_9slice_idx, 16.0f, 36.0f, 288.0f, 134.0f, 6, 0.48f);
            font.draw("NO SAVED SEEDS OR BOARDS YET", 160.0f, 86.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
            font.draw("SAVE FROM RUN RECAP OR BUILDER", 160.0f, 108.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
            drawFittedText(font, "SD:/3DS/PINROGUE/EXPORTS/*.BMP", 160.0f, 177.0f, 296.0f, 1,
                           pal::kSteelLight, TextAlign::Center, 0.85f);
            drawSeedBtn(gfx, font, 14.0f, 190.0f, 292.0f, 32.0f, "B: BACK",
                        sprites_panel_gold_9slice_idx, pal::kGoldHi);
            return;
        }

        const bool isSeed = (qrGalleryIdx_ < savedSeedCount_);
        font.draw(isSeed ? "RUN SEED" : "CUSTOM BOARD", 16.0f, 30.0f, 1,
                  isSeed ? pal::kCyanBright : pal::kAmber, TextAlign::Left, 0.85f);
        font.drawf(304.0f, 30.0f, 1, pal::kGoldHi, TextAlign::Right, 0.85f,
                   "%d/%d", qrGalleryIdx_ + 1, total);

        drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 14.0f, 43.0f, 134.0f, 130.0f, 5, 0.46f);
        if (qrGalleryQrReady_) {
            drawQrCode(gfx, qrGalleryQr_, 81.0f, 108.0f, 118.0f, 0.56f);
        } else {
            font.draw("QR UNAVAILABLE", 81.0f, 104.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.85f);
        }

        drawNineSlice(gfx, sprites_panel_9slice_idx, 154.0f, 43.0f, 152.0f, 72.0f, 5, 0.46f);
        if (isSeed) {
            const auto& e = savedSeeds_[qrGalleryIdx_];
            core::SeedSpec parsed{};
            const bool ok = core::parsePnrgSeedCode(e.code, parsed);
            drawFittedText(font, e.code, 230.0f, 50.0f, 140.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
            drawFittedText(font, e.label, 230.0f, 66.0f, 140.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
            if (ok) {
                const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(parsed.starterBallId));
                char metaBuf[40]{};
                std::snprintf(metaBuf, sizeof(metaBuf), "%s - %s", bdef.name, seedModeTag(parsed.modeBits));
                drawFittedText(font, metaBuf, 230.0f, 82.0f, 140.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
            } else {
                font.draw("INVALID SEED DATA", 230.0f, 82.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.85f);
            }
            font.draw(qrGalleryBmpSaved_ ? "BMP SAVED!" : "READY TO PLAY", 230.0f, 99.0f, 1,
                      qrGalleryBmpSaved_ ? pal::kCyanBright : pal::kSteelLight, TextAlign::Center, 0.85f);
        } else {
            const int tblIdx = qrGalleryIdx_ - savedSeedCount_;
            const auto& e = customList_[tblIdx];
            const char* nameTxt = qrGallerySpecValid_ ? qrGallerySpec_.name : e.name;
            const auto bid = static_cast<data::BiomeId>(qrGallerySpecValid_ ? qrGallerySpec_.biomeId : e.biomeId);
            const uint8_t hMode = qrGallerySpecValid_ ? qrGallerySpec_.heightMode : e.heightMode;
            char heightBuf[28]{};
            std::snprintf(heightBuf, sizeof(heightBuf), "HEIGHT: %dPX", data::customBoardHeightPx(hMode));
            drawFittedText(font, nameTxt, 230.0f, 50.0f, 140.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
            drawFittedText(font, data::biomeName(bid), 230.0f, 66.0f, 140.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
            drawFittedText(font, heightBuf, 230.0f, 82.0f, 140.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
            font.draw(qrGalleryBmpSaved_ ? "BMP SAVED!" : "CUSTOM FREE PLAY", 230.0f, 99.0f, 1,
                      qrGalleryBmpSaved_ ? pal::kCyanBright : pal::kSteelLight, TextAlign::Center, 0.85f);
        }

        drawSeedBtn(gfx, font, 154.0f, 119.0f, 152.0f, 25.0f, "A: PLAY",
                    sprites_panel_gold_9slice_idx, pal::kGoldHi);
        drawSeedBtn(gfx, font, 154.0f, 148.0f, 152.0f, 25.0f,
                    qrGalleryBmpSaved_ ? "BMP SAVED!" : "X: EXPORT BMP",
                    qrGalleryBmpSaved_ ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                    qrGalleryBmpSaved_ ? pal::kCyanBright : pal::kAmber);

        drawFittedText(font, "SD:/3DS/PINROGUE/EXPORTS/*.BMP", 160.0f, 177.0f, 296.0f, 1,
                       pal::kSteelLight, TextAlign::Center, 0.85f);

        drawSeedBtn(gfx, font, 14.0f,  190.0f, 92.0f, 32.0f, "< PREV",  sprites_panel_9slice_idx, pal::kCyanHi);
        drawSeedBtn(gfx, font, 114.0f, 190.0f, 92.0f, 32.0f, "NEXT >",  sprites_panel_9slice_idx, pal::kCyanHi);
        drawSeedBtn(gfx, font, 214.0f, 190.0f, 92.0f, 32.0f, "B: BACK", sprites_panel_9slice_idx, pal::kSteelLight);
        return;
    }

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 14.0f, 29.0f, 292.0f, 20.0f, 5, 0.48f);
    char disp[20]{};
    char p[9]{};
    for (int i = 0; i < 8; ++i) p[i] = (i < seedLen_) ? seedBuf_[i] : '_';
    std::snprintf(disp, sizeof(disp), "PNRG-%.4s-%.4s", p, p + 4);
    font.draw(disp, 160.0f, 35.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);

    core::SeedSpec parsed{};
    const bool valid = (seedLen_ == 8) && core::parsePnrgSeedCode(seedBuf_, parsed);
    if (valid) {
        const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(parsed.starterBallId));
        char okBuf[48]{};
        std::snprintf(okBuf, sizeof(okBuf), "VALID: %s (%s)", bdef.name, seedModeTag(parsed.modeBits));
        drawFittedText(font, okBuf, 160.0f, 51.0f, 292.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);
    } else if (seedLen_ == 8) {
        font.draw("INVALID CHECKSUM - CHECK CODE", 160.0f, 51.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.85f);
    } else {
        font.draw("ENTER 8 CHARS OR TAP RANDOM", 160.0f, 51.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);
    }

    for (int k = 0; k < 32; ++k) {
        const int r = k / 8, c = k % 8;
        const float kx = 12.0f + static_cast<float>(c) * 37.0f;
        const float ky = 62.0f + static_cast<float>(r) * 23.0f;
        const bool pr = (pressedSeedKey_ == k);
        drawNineSlice(gfx, pr ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, kx, ky, 34.0f, 20.0f, 4, 0.50f);
        if (menuCursor_ == k) drawFocusOutline(gfx, kx, ky, 34.0f, 20.0f, 0.80f);
        char lbl[2] = { kSeedAlpha[k], '\0' };
        font.draw(lbl, kx + 17.0f, ky + 6.0f, 1, pr ? pal::kGoldHi : pal::kWhiteHi, TextAlign::Center, 0.85f);
    }

    drawSeedBtn(gfx, font, 14.0f,  156.0f, 70.0f,  26.0f, "BKSP",    sprites_panel_9slice_idx, pal::kAmber);
    drawSeedBtn(gfx, font, 88.0f,  156.0f, 70.0f,  26.0f, "CLEAR",   sprites_panel_9slice_idx, pal::kCrimsonHi);
    drawSeedBtn(gfx, font, 162.0f, 156.0f, 70.0f,  26.0f, "RANDOM",  sprites_panel_9slice_idx, pal::kCyanHi);
    drawSeedBtn(gfx, font, 236.0f, 156.0f, 70.0f,  26.0f, "SCAN QR", sprites_panel_9slice_idx, pal::kAmber);
    drawSeedBtn(gfx, font, 14.0f,  188.0f, 104.0f, 34.0f, "B: BACK", sprites_panel_9slice_idx, pal::kSteelLight);
    drawSeedBtn(gfx, font, 124.0f, 188.0f, 182.0f, 34.0f, "START SEED RUN",
                valid ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                valid ? pal::kGoldHi : pal::kSteelMid);

    if (menuCursor_ == 32) drawFocusOutline(gfx, 14.0f, 156.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 33) drawFocusOutline(gfx, 88.0f, 156.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 34) drawFocusOutline(gfx, 162.0f, 156.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 35) drawFocusOutline(gfx, 236.0f, 156.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 36) drawFocusOutline(gfx, 14.0f, 188.0f, 104.0f, 34.0f, 0.80f);
    else if (menuCursor_ == 37) drawFocusOutline(gfx, 124.0f, 188.0f, 182.0f, 34.0f, 0.80f);
}

}
