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
    if (modeBits == 2u) return "INF";
    if (modeBits == 1u) return "HARD";
    return "NORM";
}

}

void DeckUi::updateSeedMenu(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {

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
            enterScreen(AppScreen::MainHub);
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
        else if (menuCursor_ == 36) { enterScreen(AppScreen::MainHub); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return; }
        else if (menuCursor_ == 37 && tryStartSeed()) return;
    }

    int hitKey = -1;
    if (touchDown) {
        for (int k = 0; k < 32; ++k) {
            const int r = k / 8, c = k % 8;
            const int kx = 12 + c * 37, ky = 60 + r * 24;
            if (tx >= kx && tx < kx + 34 && ty >= ky && ty < ky + 21) { hitKey = k; break; }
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

    menuBtns_[0].x = 14.0f;  menuBtns_[0].y = 158.0f; menuBtns_[0].w = 70.0f;  menuBtns_[0].h = 26.0f;
    menuBtns_[1].x = 88.0f;  menuBtns_[1].y = 158.0f; menuBtns_[1].w = 70.0f;  menuBtns_[1].h = 26.0f;
    menuBtns_[2].x = 162.0f; menuBtns_[2].y = 158.0f; menuBtns_[2].w = 70.0f;  menuBtns_[2].h = 26.0f;
    menuBtns_[3].x = 236.0f; menuBtns_[3].y = 158.0f; menuBtns_[3].w = 70.0f;  menuBtns_[3].h = 26.0f;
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

    secondaryBtn_.x = 14.0f;  secondaryBtn_.y = 190.0f; secondaryBtn_.w = 104.0f; secondaryBtn_.h = 34.0f;
    primaryBtn_.x   = 124.0f; primaryBtn_.y   = 190.0f; primaryBtn_.w   = 182.0f; primaryBtn_.h   = 34.0f;
    if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
        if (tryStartSeed()) return;
    }
}

void DeckUi::drawSeedMenuScreen(const GfxEngine& gfx, const PixelFont& font) const {
    font.draw("OFFLINE SEED RUNNER", 160.0f, 9.0f, 1, ui::kHeader, TextAlign::Center, 0.85f);

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 14.0f, 22.0f, 292.0f, 22.0f, 5, 0.48f);
    char disp[20]{};
    char p[9]{};
    for (int i = 0; i < 8; ++i) p[i] = (i < seedLen_) ? seedBuf_[i] : '_';
    std::snprintf(disp, sizeof(disp), "PNRG-%.4s-%.4s", p, p + 4);
    font.draw(disp, 160.0f, 29.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);

    core::SeedSpec parsed{};
    const bool valid = (seedLen_ == 8) && core::parsePnrgSeedCode(seedBuf_, parsed);
    if (valid) {
        const auto& bdef = data::getStarterBallDef(static_cast<data::StarterBallId>(parsed.starterBallId));
        char okBuf[48]{};
        std::snprintf(okBuf, sizeof(okBuf), "VALID: %s (%s)", bdef.name, seedModeTag(parsed.modeBits));
        drawFittedText(font, okBuf, 160.0f, 47.0f, 292.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);
    } else if (seedLen_ == 8) {
        font.draw("INVALID CHECKSUM - CHECK CODE", 160.0f, 47.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.85f);
    } else {
        font.draw("ENTER 8 CHARS OR TAP RANDOM", 160.0f, 47.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);
    }

    for (int k = 0; k < 32; ++k) {
        const int r = k / 8, c = k % 8;
        const float kx = 12.0f + static_cast<float>(c) * 37.0f;
        const float ky = 60.0f + static_cast<float>(r) * 24.0f;
        const bool pr = (pressedSeedKey_ == k);
        drawNineSlice(gfx, pr ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx, kx, ky, 34.0f, 21.0f, 4, 0.50f);
        if (menuCursor_ == k) drawFocusOutline(gfx, kx, ky, 34.0f, 21.0f, 0.80f);
        char lbl[2] = { kSeedAlpha[k], '\0' };
        font.draw(lbl, kx + 17.0f, ky + 6.5f, 1, pr ? pal::kGoldHi : pal::kWhiteHi, TextAlign::Center, 0.85f);
    }

    drawSeedBtn(gfx, font, 14.0f,  158.0f, 70.0f,  26.0f, "BKSP", sprites_panel_9slice_idx, pal::kAmber);
    drawSeedBtn(gfx, font, 88.0f,  158.0f, 70.0f,  26.0f, "CLEAR", sprites_panel_9slice_idx, pal::kCrimsonHi);
    drawSeedBtn(gfx, font, 162.0f, 158.0f, 70.0f, 26.0f, "RANDOM",  sprites_panel_9slice_idx, pal::kCyanHi);
    drawSeedBtn(gfx, font, 236.0f, 158.0f, 70.0f, 26.0f, "SCAN QR", sprites_panel_9slice_idx, pal::kAmber);
    drawSeedBtn(gfx, font, 14.0f,  190.0f, 104.0f, 34.0f, "B: BACK", sprites_panel_9slice_idx, pal::kSteelLight);
    drawSeedBtn(gfx, font, 124.0f, 190.0f, 182.0f, 34.0f, "START SEED RUN",
                valid ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                valid ? pal::kGoldHi : pal::kSteelMid);

    if (menuCursor_ == 32) drawFocusOutline(gfx, 14.0f, 158.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 33) drawFocusOutline(gfx, 88.0f, 158.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 34) drawFocusOutline(gfx, 162.0f, 158.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 35) drawFocusOutline(gfx, 236.0f, 158.0f, 70.0f, 26.0f, 0.80f);
    else if (menuCursor_ == 36) drawFocusOutline(gfx, 14.0f, 190.0f, 104.0f, 34.0f, 0.80f);
    else if (menuCursor_ == 37) drawFocusOutline(gfx, 124.0f, 190.0f, 182.0f, 34.0f, 0.80f);
}

}
