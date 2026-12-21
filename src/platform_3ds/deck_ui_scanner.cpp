#include "platform_3ds/deck_ui.h"

#include <cstdio>
#include <cstring>

#include "sprites.h"

namespace plat {

void DeckUi::openQrScanner(AppScreen returnTo, bool expectTable) {
    qrReturnScreen_ = returnTo;
    qrExpectTable_ = expectTable;
    qrResultMsg_[0] = '\0';
    enterScreen(AppScreen::QrScanner);
    if (!qrScanner_.start()) {
        std::snprintf(qrResultMsg_, sizeof(qrResultMsg_), "%s", qrScanner_.statusText());
    }
}

void DeckUi::updateQrScanner(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                             core::GameState& state, core::PinballWorld& world,
                             core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    (void)state; (void)boss; (void)rng;
    backBtn_.x = 64.0f; backBtn_.y = 182.0f; backBtn_.w = 192.0f; backBtn_.h = 38.0f;
    if (backBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_B)) {
        qrScanner_.shutdown();
        enterScreen(qrReturnScreen_);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }

    QrScanResult res{};
    if (!qrScanner_.poll(res) || !res.valid) return;

    data::CustomTableSpec imported{};
    if (data::decodeCustomTableBinary(res.payload, static_cast<size_t>(res.payloadLen), imported)) {
        char savedPath[96]{};
        const bool saved = data::saveCustomTableFile(imported, savedPath, sizeof(savedPath));
        refreshCustomTablesList();
        qrScanner_.shutdown();
        openTableBuilder(imported, savedPath, 0, world);
        std::snprintf(builderMsg_, sizeof(builderMsg_), saved ? "IMPORTED & SAVED!" : "IMPORTED (SD SAVE ERR)");
        bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 5});
        return;
    }

    core::SeedSpec seedSpec{};
    if (core::parsePnrgSeedCode(reinterpret_cast<const char*>(res.payload), seedSpec)) {
        char full[16]{};
        core::formatPnrgSeedCode(seedSpec, full);
        seedLen_ = 0;
        for (int i = 5; full[i] != '\0' && seedLen_ < 8; ++i) {
            if (full[i] != '-') seedBuf_[seedLen_++] = full[i];
        }
        seedBuf_[seedLen_] = '\0';
        qrScanner_.shutdown();
        enterScreen(AppScreen::SeedMenu);
        bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 5});
        return;
    }

    std::snprintf(qrResultMsg_, sizeof(qrResultMsg_), "NOT A PINROGUE QR (%dB)", res.payloadLen);
    bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.8f, 0, 0});
    qrScanner_.resumeCapture();
}

void DeckUi::drawQrScannerTop(const GfxEngine& gfx, const PixelFont& font) const {
    qrScanner_.drawTopViewfinder(gfx, font,
                                 qrExpectTable_ ? "SCAN CUSTOM TABLE QR" : "SCAN PINROGUE SEED QR");
}

void DeckUi::drawQrScannerScreen(const GfxEngine& gfx, const PixelFont& font) const {
    font.draw("3DS QR SCANNER", 160.0f, 14.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    drawNineSlice(gfx, sprites_panel_9slice_idx, 18.0f, 40.0f, 284.0f, 126.0f, 6, 0.48f);

    font.draw(qrExpectTable_ ? "HOLD TABLE QR IN TOP RETICLE" : "HOLD SEED QR IN TOP RETICLE",
              160.0f, 60.0f, 1, pal::kWhiteHi, TextAlign::Center, 0.85f);
    font.draw("ACCEPTS BOTH .PNTBL & SEED QRS",
              160.0f, 80.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);

    const char* msg = qrResultMsg_[0] ? qrResultMsg_ : qrScanner_.statusText();
    drawFittedText(font, msg, 160.0f, 116.0f, 264.0f, 1,
                   qrScanner_.isActive() ? pal::kCyanBright : pal::kCrimsonHi, TextAlign::Center, 0.85f);

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 64.0f, 182.0f, 192.0f, 38.0f, 5, 0.52f);
    font.draw("B: CANCEL", 160.0f, 197.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
}

}
