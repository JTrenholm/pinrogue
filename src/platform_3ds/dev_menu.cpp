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
    const char* hint;
    KnobKind kind;
    float step;
    float minVal;
    float maxVal;
    const char* fmt;
    float cfg::TuningConfig::* fPtr;
    int cfg::TuningConfig::* iPtr;
};

constexpr KnobDef kKnobs[] = {

    { "GRAVITY",  "GRAVITY: BALL FALL SPEED",         KnobKind::Float, 0.5f,   8.0f,  32.0f, "%.1f", &cfg::TuningConfig::gravityMps2,          nullptr },
    { "FLIP UP",  "FLIP UP: FLIPPER SNAP POWER",      KnobKind::Float, 1.0f,  10.0f,  40.0f, "%.0f", &cfg::TuningConfig::flipperUpRadPerSec,   nullptr },
    { "FLIP DN",  "FLIP DN: FLIPPER RETURN SPEED",    KnobKind::Float, 1.0f, -30.0f,  -6.0f, "%.0f", &cfg::TuningConfig::flipperDownRadPerSec, nullptr },
    { "FLIP TRQ", "FLIP TRQ: BALL STRIKE FORCE",      KnobKind::Float, 2.0f,  15.0f,  90.0f, "%.0f", &cfg::TuningConfig::flipperMaxTorqueNm,   nullptr },
    { "BALL RST", "BALL RST: BALL BOUNCINESS",        KnobKind::Float, 0.05f,  0.10f,  0.90f,"%.2f", &cfg::TuningConfig::ballRestitution,      nullptr },

    { "MAX SPD",  "MAX SPD: TOP BALL SPEED LIMIT",    KnobKind::Float, 0.5f,  12.0f,  40.0f, "%.1f", &cfg::TuningConfig::ballMaxSpeedMps,      nullptr },
    { "BUMP IMP", "BUMP IMP: POP BUMPER KICK",        KnobKind::Float, 0.2f,   1.0f,  10.0f, "%.1f", &cfg::TuningConfig::bumperImpulseNs,      nullptr },
    { "SLNG IMP", "SLNG IMP: SLINGSHOT KICK POWER",   KnobKind::Float, 0.2f,   1.0f,   9.0f, "%.1f", &cfg::TuningConfig::slingshotImpulseNs,   nullptr },
    { "PLNG IMP", "PLNG IMP: PLUNGER LAUNCH SCALE",   KnobKind::Float, 0.2f,   3.0f,  14.0f, "%.1f", &cfg::TuningConfig::plungerMaxImpulseNs,  nullptr },
    { "NUDG IMP", "NUDG IMP: TABLE SHOVE STRENGTH",   KnobKind::Float, 0.2f,   0.6f,   6.0f, "%.1f", &cfg::TuningConfig::nudgeImpulseNs,       nullptr },

    { "BALL SAV", "BALL SAV: EARLY DRAIN SAVE TIME",  KnobKind::Float, 1.0f,   0.0f,  20.0f, "%.0fS",&cfg::TuningConfig::ballSaveSec,          nullptr },
    { "CAM LERP", "CAM LERP: CAMERA FOLLOW TIGHTNESS",KnobKind::Float, 0.5f,   2.0f,  20.0f, "%.1f", &cfg::TuningConfig::cameraLerpPerSec,     nullptr },
    { "HIT STOP", "HIT STOP: IMPACT FREEZE FRAMES",   KnobKind::Int,   1.0f,   0.0f,   6.0f, "%dF",  nullptr, &cfg::TuningConfig::hitStopFrames },
    { "SHAKE",    "SHAKE: SCREEN SHAKE INTENSITY",    KnobKind::Float, 0.1f,   0.0f,   2.0f, "%.1f", &cfg::TuningConfig::shakeScale,           nullptr }
};

constexpr int kKnobCount = static_cast<int>(sizeof(kKnobs) / sizeof(kKnobs[0]));
constexpr const char* kDefaultHint = "TAP PREV FOR PAGE 4/4 QA GRANTS";

void applyPresetValues(int idx, cfg::TuningConfig& t) {
    const bool wire = t.showWireframes, god = t.godModeNoDrain, sfx = t.sfxEnabled;
    if (idx == 1) {
        t = cfg::TuningConfig{23.0f, 31.0f, -18.0f, 66.0f, 0.14f, 0.34f, 0.05f, 0.02f, 25.0f,
                              4.2f, 3.6f, 11.0f, 2.8f, 6.0f, 13.0f, 2, 1.0f, wire, god, sfx};
    } else if (idx == 2) {
        t = cfg::TuningConfig{13.5f, 22.0f, -12.0f, 44.0f, 0.20f, 0.48f, 0.06f, 0.05f, 19.0f,
                              2.9f, 2.6f, 8.5f, 2.2f, 12.0f, 8.5f, 1, 0.7f, wire, god, sfx};
    } else {
        t = cfg::defaultTuning();
        t.showWireframes = wire; t.godModeNoDrain = god; t.sfxEnabled = sfx;
    }
}

void resetButtonInteraction(TouchButton& b) {
    b.pressed = b.hovered = b.prevTouchDown = false;
    b.scaleSpring.value = b.scaleSpring.target = 1.0f;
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

}

void DevMenu::init() {
    open_ = false; waitTouchRelease_ = false;
    pendingGrant_ = DevGrantAction::None;
    page_ = 0; activePreset_ = 0;
    hintText_ = kDefaultHint; bannerTimer_ = 0.0f; bannerText_[0] = '\0';

    prevBtn_.init(10.0f, 8.0f, 48.0f, 20.0f, "PREV", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    nextBtn_.init(262.0f, 8.0f, 48.0f, 20.0f, "NEXT", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    presetBtns_[0].init(10.0f, 31.0f, 96.0f, 20.0f, "ARCADE", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    presetBtns_[1].init(112.0f, 31.0f, 96.0f, 20.0f, "HEAVY", sprites_panel_9slice_idx, 1, pal::kSteelLight);
    presetBtns_[2].init(214.0f, 31.0f, 96.0f, 20.0f, "FLOATY", sprites_panel_9slice_idx, 1, pal::kSteelLight);

    for (int r = 0; r < kRowsPerPage; ++r) {
        const float rowY = 54.0f + static_cast<float>(r) * 21.0f;
        minusBtns_[r].init(154.0f, rowY, 34.0f, 19.0f, "-", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);
        plusBtns_[r].init(270.0f, rowY, 34.0f, 19.0f, "+", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    }

    grantBtns_[0].init(12.0f,  54.0f, 144.0f, 19.0f, "+200 COINS",              sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    grantBtns_[1].init(164.0f, 54.0f, 144.0f, 19.0f, "+500 L-TOK",              sprites_panel_gold_9slice_idx, 1, pal::kCyanHi);
    grantBtns_[2].init(12.0f,  75.0f, 144.0f, 19.0f, "+25 SHARDS",              sprites_panel_9slice_idx,      1, pal::kVioletHi);
    grantBtns_[3].init(164.0f, 75.0f, 144.0f, 19.0f, "MAX CARD BOOST",          sprites_panel_9slice_idx,      1, pal::kCyanHi);
    grantBtns_[4].init(12.0f,  96.0f, 296.0f, 19.0f, "UNLOCK FREE PLAY + 10 BOARDS", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    grantBtns_[5].init(12.0f, 117.0f, 296.0f, 19.0f, "UNLOCK ALL 26 BALLS + MODES",  sprites_panel_9slice_idx,      1, pal::kAmber);
    grantBtns_[6].init(12.0f, 138.0f, 296.0f, 19.0f, "UNLOCK ALL 193 ITEMS",         sprites_panel_9slice_idx,      1, pal::kVioletHi);

    wireBtn_.init(8.0f, 179.0f, 36.0f, 22.0f, "WIRE", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    godBtn_.init(46.0f, 179.0f, 32.0f, 22.0f, "GOD", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    sfxBtn_.init(80.0f, 179.0f, 34.0f, 22.0f, "SFX*", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    stereoBtn_.init(116.0f, 179.0f, 30.0f, 22.0f, "3D", sprites_panel_9slice_idx, 1, pal::kSteelLight);
    biomeBtn_.init(148.0f, 179.0f, 54.0f, 22.0f, "CRYPT", sprites_panel_gold_9slice_idx, 1, pal::kCyanHi);
    bossBtn_.init(204.0f, 179.0f, 36.0f, 22.0f, "BOSS", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);
    f20Btn_.init(242.0f, 179.0f, 34.0f, 22.0f, "F20", sprites_panel_9slice_idx, 1, pal::kGoldHi);
    h20Btn_.init(278.0f, 179.0f, 34.0f, 22.0f, "H20", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);

    saveBtn_.init(10.0f, 204.0f, 96.0f, 26.0f, "SAVE", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    saveBtn_.pressedTint = pal::kAmber;
    resetBtn_.init(112.0f, 204.0f, 96.0f, 26.0f, "RESET", sprites_panel_9slice_idx, 1, pal::kAmber);
    backBtn_.init(214.0f, 204.0f, 96.0f, 26.0f, "BACK", sprites_panel_9slice_idx, 1, pal::kCyanHi);
}

void DevMenu::setCurrentBiome(data::BiomeId b) { selectedBiome_ = b; biomeBtn_.label = data::biomeShortName(b); }
bool DevMenu::consumeJumpBoss() { const bool r = jumpBossRequested_; jumpBossRequested_ = false; return r; }
bool DevMenu::consumeJumpBiome(data::BiomeId& outBiome) {
    if (!jumpBiomeRequested_) return false;
    jumpBiomeRequested_ = false; outBiome = selectedBiome_; return true;
}
bool DevMenu::consumeJumpF20(bool& outHard) {
    if (!jumpF20Requested_) return false;
    jumpF20Requested_ = false; outHard = jumpF20Hard_; return true;
}
DevGrantAction DevMenu::consumeGrantAction() {
    const DevGrantAction a = pendingGrant_;
    pendingGrant_ = DevGrantAction::None;
    return a;
}
void DevMenu::setOpen(bool open) { open_ = open; waitTouchRelease_ = open; clearButtonStates(); }

void DevMenu::clearButtonStates() {
    for (int p = 0; p < kPresetCount; ++p) resetButtonInteraction(presetBtns_[p]);
    for (int r = 0; r < kRowsPerPage; ++r) { resetButtonInteraction(minusBtns_[r]); resetButtonInteraction(plusBtns_[r]); }
    for (int g = 0; g < kGrantButtonCount; ++g) resetButtonInteraction(grantBtns_[g]);
    TouchButton* singles[] = {
        &prevBtn_, &nextBtn_, &wireBtn_, &godBtn_, &sfxBtn_, &stereoBtn_,
        &biomeBtn_, &bossBtn_, &f20Btn_, &h20Btn_, &saveBtn_, &resetBtn_, &backBtn_
    };
    for (auto* b : singles) resetButtonInteraction(*b);
}

void DevMenu::syncPresetButtons() {
    for (int i = 0; i < kPresetCount; ++i) {
        const bool sel = (activePreset_ == i);
        presetBtns_[i].panelSpriteIdx = sel ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
        presetBtns_[i].labelColor = sel ? pal::kGoldHi : pal::kSteelLight;
    }
}

void DevMenu::syncToggleLabels(const cfg::TuningConfig& tuning) {
    wireBtn_.label = tuning.showWireframes ? "WIRE*" : "WIRE";
    wireBtn_.panelSpriteIdx = tuning.showWireframes ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    wireBtn_.labelColor = tuning.showWireframes ? pal::kGoldHi : pal::kSteelLight;

    godBtn_.label = tuning.godModeNoDrain ? "GOD*" : "GOD";
    godBtn_.panelSpriteIdx = tuning.godModeNoDrain ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    godBtn_.labelColor = tuning.godModeNoDrain ? pal::kVioletHi : pal::kSteelLight;

    sfxBtn_.label = tuning.sfxEnabled ? "SFX*" : "SFX";
    sfxBtn_.panelSpriteIdx = tuning.sfxEnabled ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    sfxBtn_.labelColor = tuning.sfxEnabled ? pal::kCyanHi : pal::kAmber;

    stereoBtn_.label = stereoTestOverride_ ? "3D*" : "3D";
    stereoBtn_.panelSpriteIdx = stereoTestOverride_ ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    stereoBtn_.labelColor = stereoTestOverride_ ? pal::kGoldHi : pal::kSteelLight;

    biomeBtn_.label = data::biomeShortName(selectedBiome_);
}

bool DevMenu::update(bool touchDown, int tx, int ty, float dtSec,
                     cfg::TuningConfig& tuning, core::EventBus& bus) {
    if (!open_) return false;

    if (bannerTimer_ > 0.0f) bannerTimer_ = std::max(0.0f, bannerTimer_ - dtSec);
    syncPresetButtons();
    syncToggleLabels(tuning);
    if (waitTouchRelease_) { if (!touchDown) waitTouchRelease_ = false; return false; }

    bool changed = false;
    if (prevBtn_.update(touchDown, tx, ty, dtSec)) { page_ = (page_ + kPageCount - 1) % kPageCount; pushUiClick(bus); }
    if (nextBtn_.update(touchDown, tx, ty, dtSec)) { page_ = (page_ + 1) % kPageCount; pushUiClick(bus); }

    static constexpr const char* kPresetHints[kPresetCount] = {
        "ARCADE: BALANCED PINBALL FEEL",
        "HEAVY: FAST STEEL + SNAPPY FLIPS",
        "FLOATY: SLOWER GRAVITY + LONG SAVE"
    };
    for (int p = 0; p < kPresetCount; ++p) {
        if (presetBtns_[p].update(touchDown, tx, ty, dtSec)) {
            applyPresetValues(p, tuning);
            activePreset_ = p;
            hintText_ = kPresetHints[p];
            changed = true;
            pushUiClick(bus);
        }
    }

    if (page_ == 3) {
        static constexpr DevGrantAction kGrantMap[kGrantButtonCount] = {
            DevGrantAction::AddCoins200,
            DevGrantAction::AddLegend500,
            DevGrantAction::AddShards25,
            DevGrantAction::ChargeHand,
            DevGrantAction::UnlockFreePlay,
            DevGrantAction::UnlockBallsModes,
            DevGrantAction::UnlockAllItems
        };
        static constexpr const char* kGrantBanners[kGrantButtonCount] = {
            "+200 RUN COINS!",
            "+500 LEGEND TOKENS!",
            "+25 COSMIC SHARDS!",
            "CARD BOOST +100%!",
            "FREE PLAY + 10 BOARDS!",
            "ALL 26 BALLS + MODES!",
            "ALL 193 ITEMS UNLOCKED!"
        };
        static constexpr const char* kGrantHints[kGrantButtonCount] = {
            "ADDED 200 COINS TO CURRENT RUN",
            "ADDED 500 L-TOK TO ACTIVE PROFILE",
            "ADDED 25 SHARDS TO ACTIVE PROFILE",
            "SET NEXT CARD BOOST TO +100%",
            "FREE PLAY & ALL 10 BOARDS UNLOCKED",
            "ALL 26 BALLS + HARD/INF UNLOCKED",
            "ALL 193 ITEMS ADDED TO RUN POOL"
        };
        for (int g = 0; g < kGrantButtonCount; ++g) {
            if (grantBtns_[g].update(touchDown, tx, ty, dtSec)) {
                pendingGrant_ = kGrantMap[g];
                std::snprintf(bannerText_, sizeof(bannerText_), "%s", kGrantBanners[g]);
                bannerTimer_ = 1.8f;
                hintText_ = kGrantHints[g];
                pushUiClick(bus);
            }
        }
    } else {
        const int startIdx = page_ * kRowsPerPage;
        for (int r = 0; r < kRowsPerPage; ++r) {
            const int idx = startIdx + r;
            if (idx >= kKnobCount) continue;
            const float rowY = 54.0f + static_cast<float>(r) * 21.0f;
            if (touchDown && tx >= 12 && tx < 152 && ty >= static_cast<int>(rowY) && ty < static_cast<int>(rowY + 19.0f)) {
                hintText_ = kKnobs[idx].hint;
            }
            if (minusBtns_[r].update(touchDown, tx, ty, dtSec)) {
                adjustKnob(kKnobs[idx], tuning, -1);
                activePreset_ = -1;
                hintText_ = kKnobs[idx].hint;
                changed = true;
                pushUiClick(bus);
            }
            if (plusBtns_[r].update(touchDown, tx, ty, dtSec)) {
                adjustKnob(kKnobs[idx], tuning, +1);
                activePreset_ = -1;
                hintText_ = kKnobs[idx].hint;
                changed = true;
                pushUiClick(bus);
            }
        }
    }

    if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning.showWireframes = !tuning.showWireframes;
        hintText_ = "WIRE: SHOW BOX2D COLLISION SHAPES";
        changed = true;
        pushUiClick(bus);
    }
    if (godBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning.godModeNoDrain = !tuning.godModeNoDrain;
        hintText_ = "GOD: NEVER DRAIN AT BOTTOM";
        changed = true;
        pushUiClick(bus);
    }
    if (sfxBtn_.update(touchDown, tx, ty, dtSec)) {
        tuning.sfxEnabled = !tuning.sfxEnabled;
        hintText_ = "SFX: TOGGLE SYNTH SOUND EFFECTS";
        changed = true;
        pushUiClick(bus);
    }
    if (stereoBtn_.update(touchDown, tx, ty, dtSec)) {
        stereoTestOverride_ = !stereoTestOverride_;
        hintText_ = stereoTestOverride_ ? "3D TEST OVERRIDE: 50%" : "3D TEST OVERRIDE: OFF";
        std::snprintf(bannerText_, sizeof(bannerText_), "%s", stereoTestOverride_ ? "3D OVERRIDE 50%" : "3D OVERRIDE OFF");
        bannerTimer_ = 1.4f;
        pushUiClick(bus);
    }
    if (biomeBtn_.update(touchDown, tx, ty, dtSec)) {
        selectedBiome_ = static_cast<data::BiomeId>((static_cast<int>(selectedBiome_) + 1) % data::kBiomeCount);
        biomeBtn_.label = data::biomeShortName(selectedBiome_);
        jumpBiomeRequested_ = true;
        std::snprintf(bannerText_, sizeof(bannerText_), "BIOME: %s", data::biomeShortName(selectedBiome_));
        bannerTimer_ = 1.6f;
        hintText_ = "WARPED BIOME! TAP BOSS TO TEST BOSS";
        pushUiClick(bus);
    }
    if (bossBtn_.update(touchDown, tx, ty, dtSec)) {
        jumpBossRequested_ = true; setOpen(false); pushUiClick(bus); return false;
    }
    if (f20Btn_.update(touchDown, tx, ty, dtSec)) {
        jumpF20Requested_ = true; jumpF20Hard_ = false; setOpen(false); pushUiClick(bus); return false;
    }
    if (h20Btn_.update(touchDown, tx, ty, dtSec)) {
        jumpF20Requested_ = true; jumpF20Hard_ = true; setOpen(false); pushUiClick(bus); return false;
    }

    if (saveBtn_.update(touchDown, tx, ty, dtSec)) {
        const bool ok = core::saveTuningConfig(core::kDefaultTuningPath, tuning);
        std::snprintf(bannerText_, sizeof(bannerText_), "%s", ok ? "SAVED TO SD!" : "SD SAVE ERR!");
        bannerTimer_ = 1.8f;
        pushUiClick(bus);
    }
    if (resetBtn_.update(touchDown, tx, ty, dtSec)) {
        applyPresetValues(0, tuning);
        activePreset_ = 0;
        hintText_ = kPresetHints[0];
        std::snprintf(bannerText_, sizeof(bannerText_), "ARCADE DEFAULTS");
        bannerTimer_ = 1.5f;
        changed = true;
        pushUiClick(bus);
    }
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        setOpen(false);
        pushUiClick(bus);
    }

    syncPresetButtons();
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
        drawFittedText(font, bannerText_, 160.0f, 14.0f, 196.0f, 1, pal::kCyanBright, TextAlign::Center, 0.85f);
    } else if (page_ == 3) {
        font.draw("DEV QA GRANTS 4/4", 160.0f, 14.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    } else {
        font.drawf(160.0f, 14.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
                   "DEV TUNER %d/%d", page_ + 1, kPageCount);
    }

    for (int p = 0; p < kPresetCount; ++p) {
        presetBtns_[p].draw(gfx, font, 0.60f);
    }

    if (page_ == 3) {
        for (int g = 0; g < kGrantButtonCount; ++g) {
            grantBtns_[g].draw(gfx, font, 0.60f);
        }
    } else {
        const int startIdx = page_ * kRowsPerPage;
        char valBuf[16]{};
        for (int r = 0; r < kRowsPerPage; ++r) {
            const int idx = startIdx + r;
            if (idx >= kKnobCount) break;
            const float rowY = 54.0f + static_cast<float>(r) * 21.0f;
            gfx.drawRectSolid(10.0f, rowY, 300.0f, 19.0f, 0.35f, pal::kBgDeep);
            font.draw(kKnobs[idx].label, 16.0f, rowY + 6.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f);
            minusBtns_[r].draw(gfx, font, 0.60f);
            formatKnobValue(kKnobs[idx], tuning, valBuf, sizeof(valBuf));
            font.draw(valBuf, 228.0f, rowY + 6.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
            plusBtns_[r].draw(gfx, font, 0.60f);
        }
    }

    gfx.drawRectSolid(10.0f, 160.0f, 300.0f, 15.0f, 0.35f, pal::kBgDeep);
    drawFittedText(font, hintText_ ? hintText_ : kDefaultHint, 160.0f, 164.0f, 292.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);

    wireBtn_.draw(gfx, font, 0.60f); godBtn_.draw(gfx, font, 0.60f); sfxBtn_.draw(gfx, font, 0.60f);
    stereoBtn_.draw(gfx, font, 0.60f);
    biomeBtn_.draw(gfx, font, 0.60f); bossBtn_.draw(gfx, font, 0.60f);
    f20Btn_.draw(gfx, font, 0.60f); h20Btn_.draw(gfx, font, 0.60f);
    saveBtn_.draw(gfx, font, 0.60f); resetBtn_.draw(gfx, font, 0.60f); backBtn_.draw(gfx, font, 0.60f);
}

}
