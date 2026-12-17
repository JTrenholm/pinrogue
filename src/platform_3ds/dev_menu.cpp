#include "platform_3ds/dev_menu.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/config_io.h"
#include "sprites.h"

namespace plat {
namespace {

enum class KnobKind : uint8_t {
    Float = 0,
    Int
};

struct KnobDef {
    const char* label;
    KnobKind kind;
    float step;
    float minVal;
    float maxVal;
    const char* fmt;
    float cfg::TuningConfig::* fPtr;
    int cfg::TuningConfig::* iPtr;
};

constexpr KnobDef kKnobs[] = {
    // Page 0
    { "GRAVITY",  KnobKind::Float, 0.5f,   8.0f,  32.0f, "%.1f", &cfg::TuningConfig::gravityMps2,          nullptr },
    { "FLIP UP",  KnobKind::Float, 1.0f,  10.0f,  40.0f, "%.0f", &cfg::TuningConfig::flipperUpRadPerSec,   nullptr },
    { "FLIP DN",  KnobKind::Float, 1.0f, -30.0f,  -6.0f, "%.0f", &cfg::TuningConfig::flipperDownRadPerSec, nullptr },
    { "FLIP TRQ", KnobKind::Float, 2.0f,  15.0f,  90.0f, "%.0f", &cfg::TuningConfig::flipperMaxTorqueNm,   nullptr },
    { "BALL RST", KnobKind::Float, 0.05f,  0.10f,  0.90f,"%.2f", &cfg::TuningConfig::ballRestitution,      nullptr },
    // Page 1
    { "MAX SPD",  KnobKind::Float, 1.0f,  12.0f,  40.0f, "%.0f", &cfg::TuningConfig::ballMaxSpeedMps,      nullptr },
    { "BUMP IMP", KnobKind::Float, 0.2f,   1.0f,  10.0f, "%.1f", &cfg::TuningConfig::bumperImpulseNs,      nullptr },
    { "SLNG IMP", KnobKind::Float, 0.2f,   1.0f,   9.0f, "%.1f", &cfg::TuningConfig::slingshotImpulseNs,   nullptr },
    { "PLNG IMP", KnobKind::Float, 0.2f,   3.0f,  14.0f, "%.1f", &cfg::TuningConfig::plungerMaxImpulseNs,  nullptr },
    { "NUDG IMP", KnobKind::Float, 0.2f,   0.6f,   6.0f, "%.1f", &cfg::TuningConfig::nudgeImpulseNs,       nullptr },
    // Page 2
    { "BALL SAV", KnobKind::Float, 1.0f,   0.0f,  20.0f, "%.0fS",&cfg::TuningConfig::ballSaveSec,          nullptr },
    { "CAM LERP", KnobKind::Float, 0.5f,   2.0f,  20.0f, "%.1f", &cfg::TuningConfig::cameraLerpPerSec,     nullptr },
    { "HIT STOP", KnobKind::Int,   1.0f,   0.0f,   6.0f, "%dF",  nullptr, &cfg::TuningConfig::hitStopFrames },
    { "SHAKE",    KnobKind::Float, 0.1f,   0.0f,   2.0f, "%.1f", &cfg::TuningConfig::shakeScale,           nullptr }
};

constexpr int kKnobCount = static_cast<int>(sizeof(kKnobs) / sizeof(kKnobs[0]));

void resetButtonInteraction(TouchButton& b) {
    b.pressed = false;
    b.hovered = false;
    b.prevTouchDown = false;
    b.scaleSpring.value = 1.0f;
    b.scaleSpring.target = 1.0f;
    b.scaleSpring.velocity = 0.0f;
}

void adjustKnob(const KnobDef& k, cfg::TuningConfig& tuning, int dir) {
    if (k.kind == KnobKind::Int && k.iPtr) {
        int val = tuning.*(k.iPtr) + dir * static_cast<int>(k.step);
        val = std::max(static_cast<int>(k.minVal), std::min(static_cast<int>(k.maxVal), val));
        tuning.*(k.iPtr) = val;
    } else if (k.fPtr) {
        float val = tuning.*(k.fPtr) + static_cast<float>(dir) * k.step;
        val = std::max(k.minVal, std::min(k.maxVal, val));
        tuning.*(k.fPtr) = std::round(val * 100.0f) / 100.0f;
    }
}

void formatKnobValue(const KnobDef& k, const cfg::TuningConfig& tuning, char* out, size_t outSize) {
    if (k.kind == KnobKind::Int && k.iPtr) {
        std::snprintf(out, outSize, k.fmt, tuning.*(k.iPtr));
    } else if (k.fPtr) {
        std::snprintf(out, outSize, k.fmt, tuning.*(k.fPtr));
    } else {
        out[0] = '\0';
    }
}

void pushUiClick(core::EventBus& bus, uint8_t tag = 0) {
    bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, tag});
}

} // namespace

void DevMenu::init() {
    open_ = false;
    waitTouchRelease_ = false;
    page_ = 0;
    bannerTimer_ = 0.0f;
    bannerText_[0] = '\0';

    prevBtn_.init(12.0f, 10.0f, 52.0f, 24.0f, "PREV", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    nextBtn_.init(256.0f, 10.0f, 52.0f, 24.0f, "NEXT", sprites_panel_9slice_idx, 1, pal::kCyanHi);

    for (int r = 0; r < kRowsPerPage; ++r) {
        const float rowY = 38.0f + static_cast<float>(r) * 26.0f;
        minusBtns_[r].init(152.0f, rowY, 36.0f, 23.0f, "-", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);
        plusBtns_[r].init(266.0f, rowY, 36.0f, 23.0f, "+", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    }

    wireBtn_.init(12.0f, 172.0f, 94.0f, 24.0f, "WIRE:OFF", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    godBtn_.init(113.0f, 172.0f, 94.0f, 24.0f, "GOD:OFF", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    sfxBtn_.init(214.0f, 172.0f, 94.0f, 24.0f, "SFX:ON", sprites_panel_9slice_idx, 1, pal::kWhiteHi);

    saveBtn_.init(12.0f, 200.0f, 94.0f, 28.0f, "SAVE", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    saveBtn_.pressedTint = pal::kAmber;
    resetBtn_.init(113.0f, 200.0f, 94.0f, 28.0f, "RESET", sprites_panel_9slice_idx, 1, pal::kAmber);
    backBtn_.init(214.0f, 200.0f, 94.0f, 28.0f, "BACK", sprites_panel_9slice_idx, 1, pal::kCyanHi);
}

void DevMenu::setOpen(bool open) {
    open_ = open;
    waitTouchRelease_ = open;
    clearButtonStates();
}

void DevMenu::clearButtonStates() {
    resetButtonInteraction(prevBtn_);
    resetButtonInteraction(nextBtn_);
    for (int r = 0; r < kRowsPerPage; ++r) {
        resetButtonInteraction(minusBtns_[r]);
        resetButtonInteraction(plusBtns_[r]);
    }
    resetButtonInteraction(wireBtn_);
    resetButtonInteraction(godBtn_);
    resetButtonInteraction(sfxBtn_);
    resetButtonInteraction(saveBtn_);
    resetButtonInteraction(resetBtn_);
    resetButtonInteraction(backBtn_);
}

void DevMenu::syncToggleLabels(const cfg::TuningConfig& tuning) {
    wireBtn_.label = tuning.showWireframes ? "WIRE:ON" : "WIRE:OFF";
    wireBtn_.panelSpriteIdx = tuning.showWireframes ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    wireBtn_.labelColor = tuning.showWireframes ? pal::kGoldHi : pal::kSteelLight;

    godBtn_.label = tuning.godModeNoDrain ? "GOD:ON" : "GOD:OFF";
    godBtn_.panelSpriteIdx = tuning.godModeNoDrain ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    godBtn_.labelColor = tuning.godModeNoDrain ? pal::kVioletHi : pal::kSteelLight;

    sfxBtn_.label = tuning.sfxEnabled ? "SFX:ON" : "SFX:OFF";
    sfxBtn_.panelSpriteIdx = tuning.sfxEnabled ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    sfxBtn_.labelColor = tuning.sfxEnabled ? pal::kCyanHi : pal::kAmber;
}

bool DevMenu::update(bool touchDown, int tx, int ty, float dtSec,
                     cfg::TuningConfig& tuning, core::EventBus& bus) {
    if (!open_) return false;

    if (bannerTimer_ > 0.0f) {
        bannerTimer_ = std::max(0.0f, bannerTimer_ - dtSec);
    }

    syncToggleLabels(tuning);

    if (waitTouchRelease_) {
        if (!touchDown) {
            waitTouchRelease_ = false;
        }
        return false;
    }

    bool changed = false;

    if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
        page_ = (page_ + kPageCount - 1) % kPageCount;
        pushUiClick(bus);
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
        page_ = (page_ + 1) % kPageCount;
        pushUiClick(bus);
    }

    const int startIdx = page_ * kRowsPerPage;
    for (int r = 0; r < kRowsPerPage; ++r) {
        const int idx = startIdx + r;
        if (idx >= kKnobCount) continue;
        if (minusBtns_[r].update(touchDown, tx, ty, dtSec)) {
            adjustKnob(kKnobs[idx], tuning, -1);
            changed = true;
            pushUiClick(bus);
        }
        if (plusBtns_[r].update(touchDown, tx, ty, dtSec)) {
            adjustKnob(kKnobs[idx], tuning, +1);
            changed = true;
            pushUiClick(bus);
        }
    }

    if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning.showWireframes = !tuning.showWireframes;
        changed = true;
        pushUiClick(bus);
    }
    if (godBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning.godModeNoDrain = !tuning.godModeNoDrain;
        changed = true;
        pushUiClick(bus);
    }
    if (sfxBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning.sfxEnabled = !tuning.sfxEnabled;
        changed = true;
        pushUiClick(bus);
    }

    if (saveBtn_.update(touchDown, tx, ty, dtSec)) {
        const bool ok = core::saveTuningConfig(core::kDefaultTuningPath, tuning);
        std::snprintf(bannerText_, sizeof(bannerText_), "%s", ok ? "SAVED TO SD!" : "SD SAVE ERR!");
        bannerTimer_ = 1.8f;
        pushUiClick(bus);
    }
    if (resetBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning = cfg::defaultTuning();
        std::snprintf(bannerText_, sizeof(bannerText_), "DEFAULTS SET");
        bannerTimer_ = 1.5f;
        changed = true;
        pushUiClick(bus);
    }
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        setOpen(false);
        pushUiClick(bus);
    }

    syncToggleLabels(tuning);
    return changed;
}

void DevMenu::draw(const GfxEngine& gfx, const PixelFont& font,
                   const cfg::TuningConfig& tuning) const {
    if (!open_) return;

    drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);

    prevBtn_.draw(gfx, font, 0.60f);
    nextBtn_.draw(gfx, font, 0.60f);
    if (bannerTimer_ > 0.0f) {
        font.draw(bannerText_, 160.0f, 18.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);
    } else {
        font.drawf(160.0f, 18.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
                   "DEV TUNER %d/%d", page_ + 1, kPageCount);
    }

    const int startIdx = page_ * kRowsPerPage;
    char valBuf[16]{};
    for (int r = 0; r < kRowsPerPage; ++r) {
        const int idx = startIdx + r;
        if (idx >= kKnobCount) break;
        const float rowY = 38.0f + static_cast<float>(r) * 26.0f;
        gfx.drawRectSolid(12.0f, rowY, 296.0f, 23.0f, 0.35f, pal::kBgDeep);
        font.draw(kKnobs[idx].label, 18.0f, rowY + 8.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);
        minusBtns_[r].draw(gfx, font, 0.60f);
        formatKnobValue(kKnobs[idx], tuning, valBuf, sizeof(valBuf));
        font.draw(valBuf, 226.0f, rowY + 8.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        plusBtns_[r].draw(gfx, font, 0.60f);
    }

    wireBtn_.draw(gfx, font, 0.60f);
    godBtn_.draw(gfx, font, 0.60f);
    sfxBtn_.draw(gfx, font, 0.60f);

    saveBtn_.draw(gfx, font, 0.60f);
    resetBtn_.draw(gfx, font, 0.60f);
    backBtn_.draw(gfx, font, 0.60f);
}

} // namespace plat
