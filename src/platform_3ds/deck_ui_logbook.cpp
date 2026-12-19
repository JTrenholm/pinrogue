#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "core/challenge_system.h"
#include "data/challenges_data.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kRowCardH = 40.0f;
constexpr float kRowStepY = 43.0f;
constexpr float kMarkRowStepY = 22.0f;
constexpr float kViewTopY = 54.0f;
constexpr float kViewBotY = 184.0f;
constexpr float kViewH = kViewBotY - kViewTopY;

float maxScrollForTab(int tab) {
    if (tab == 0) return std::max(0.0f, static_cast<float>(data::kChallengeCount) * kRowStepY - kViewH);
    if (tab == 1) return std::max(0.0f, static_cast<float>(data::kStarterBallCount) * kMarkRowStepY - kViewH);
    return 0.0f;
}

void drawLogBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                const char* lbl, size_t panelIdx, u32 col, float depth = 0.72f) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 5, depth);
    font.draw(lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, 1, col, TextAlign::Center, depth + 0.04f);
}

} // namespace

void DeckUi::updateLogbook(bool touchDown, int tx, int ty, float dtSec, u32 kDown, u32 kHeld,
                           core::EventBus& bus) {
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }

    if (kDown & KEY_B) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (kDown & KEY_DLEFT) {
        logbookTab_ = (logbookTab_ + 2) % 3;
        logbookScrollY_ = 0.0f; draggingLogbook_ = false;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, logbookTab_, 0});
    } else if (kDown & KEY_DRIGHT) {
        logbookTab_ = (logbookTab_ + 1) % 3;
        logbookScrollY_ = 0.0f; draggingLogbook_ = false;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, logbookTab_, 0});
    }

    menuBtns_[0].x = 14.0f;  menuBtns_[0].y = 28.0f; menuBtns_[0].w = 94.0f; menuBtns_[0].h = 20.0f;
    menuBtns_[1].x = 113.0f; menuBtns_[1].y = 28.0f; menuBtns_[1].w = 94.0f; menuBtns_[1].h = 20.0f;
    menuBtns_[2].x = 212.0f; menuBtns_[2].y = 28.0f; menuBtns_[2].w = 94.0f; menuBtns_[2].h = 20.0f;
    for (int t = 0; t < 3; ++t) {
        if (menuBtns_[t].update(touchDown, tx, ty, dtSec)) {
            logbookTab_ = t;
            logbookScrollY_ = 0.0f;
            draggingLogbook_ = false;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, t, 0});
            return;
        }
    }

    const bool scrollable = (logbookTab_ == 0 || logbookTab_ == 1);
    if (scrollable) {
        const float maxSc = maxScrollForTab(logbookTab_);
        if (kHeld & KEY_DUP) logbookScrollY_ = std::max(0.0f, logbookScrollY_ - 170.0f * dtSec);
        if (kHeld & KEY_DDOWN) logbookScrollY_ = std::min(maxSc, logbookScrollY_ + 170.0f * dtSec);

        const bool inList = (tx >= 12 && tx < 308 && ty >= 54 && ty < 184);
        if (touchDown) {
            if (!draggingLogbook_ && inList) {
                draggingLogbook_ = true;
                logbookLastY_ = ty;
            } else if (draggingLogbook_) {
                const int dy = ty - logbookLastY_;
                logbookScrollY_ = std::max(0.0f, std::min(maxSc, logbookScrollY_ - static_cast<float>(dy)));
                logbookLastY_ = ty;
            }
        } else {
            draggingLogbook_ = false;
        }

        const float stepJump = (logbookTab_ == 0) ? (kRowStepY * 3.0f) : (kMarkRowStepY * 4.0f);
        menuBtns_[3].x = 14.0f; menuBtns_[3].y = 190.0f; menuBtns_[3].w = 66.0f; menuBtns_[3].h = 32.0f;
        menuBtns_[4].x = 86.0f; menuBtns_[4].y = 190.0f; menuBtns_[4].w = 66.0f; menuBtns_[4].h = 32.0f;
        if (menuBtns_[3].update(touchDown, tx, ty, dtSec)) {
            logbookScrollY_ = std::max(0.0f, logbookScrollY_ - stepJump);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (menuBtns_[4].update(touchDown, tx, ty, dtSec)) {
            logbookScrollY_ = std::min(maxSc, logbookScrollY_ + stepJump);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    }

    backBtn_.x = scrollable ? 160.0f : 14.0f;
    backBtn_.y = 190.0f;
    backBtn_.w = scrollable ? 146.0f : 292.0f;
    backBtn_.h = 32.0f;
    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::drawLogbookScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    const core::RunChallengeSnapshot emptyRun{};

    // Full-coverage header & footer masks prevent any scrolled row from bleeding top or bottom
    gfx.drawRectSolid(6.0f, 6.0f, 308.0f, 48.0f, 0.65f, pal::kBgDeep);
    gfx.drawRectSolid(6.0f, kViewBotY, 308.0f, 50.0f, 0.65f, pal::kBgDeep);

    const int cleared = core::countChallengesCompleted(s);
    font.drawf(160.0f, 12.0f, 1, pal::kGoldHi, TextAlign::Center, 0.78f,
               "LOGBOOK  %d/%d  MARKS %d/64", cleared, data::kChallengeCount, core::countTotalBallMarks(s));

    char tLbl[16]{};
    std::snprintf(tLbl, sizeof(tLbl), "TRIALS %d", cleared);
    const char* tabs[3] = { tLbl, "MARKS", "STATS" };
    for (int t = 0; t < 3; ++t) {
        const bool sel = (logbookTab_ == t);
        drawLogBox(gfx, font, 14.0f + static_cast<float>(t) * 99.0f, 28.0f, 94.0f, 20.0f,
                   tabs[t], sel ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                   sel ? pal::kGoldHi : pal::kSteelLight, 0.72f);
    }

    if (logbookTab_ == 0) {
        for (int i = 0; i < data::kChallengeCount; ++i) {
            const float ry = kViewTopY + static_cast<float>(i) * kRowStepY - logbookScrollY_;
            if (ry + kRowCardH < kViewTopY || ry > kViewBotY) continue;
            const auto& def = data::kChallenges[i];
            const bool done = core::isChallengeDone(s, i);
            const bool rev = core::isChallengeRevealed(s, i);
            drawNineSlice(gfx, done ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                          14.0f, ry, 284.0f, kRowCardH, 4, 0.44f);
            if (!rev) {
                char gate[48]{};
                core::formatChallengeLockGate(s, i, gate, sizeof(gate));
                font.drawf(20.0f, ry + 6.0f, 1, pal::kSteelLight, TextAlign::Left, 0.50f, "#%02d  ???", i + 1);
                font.draw("[LOCKED]", 292.0f, ry + 6.0f, 1, pal::kCrimsonHi, TextAlign::Right, 0.50f);
                font.draw(gate, 20.0f, ry + 22.0f, 1, pal::kSteelMid, TextAlign::Left, 0.50f);
            } else {
                font.drawf(20.0f, ry + 5.0f, 1, done ? pal::kGoldHi : pal::kWhiteHi,
                           TextAlign::Left, 0.50f, "#%02d %s", i + 1, def.title);
                if (done) font.draw("[CLEAR]", 292.0f, ry + 5.0f, 1, pal::kGoldHi, TextAlign::Right, 0.50f);
                else {
                    const int32_t prog = core::getChallengeProgress(s, emptyRun, i);
                    if (def.metric == data::ChallengeMetric::FastestBossSec) {
                        font.drawf(292.0f, ry + 5.0f, 1, pal::kCyanHi, TextAlign::Right, 0.50f,
                                   prog > 0 ? "%d/%dS" : "--/%dS", static_cast<int>(prog), static_cast<int>(def.target));
                    } else {
                        font.drawf(292.0f, ry + 5.0f, 1, pal::kCyanHi, TextAlign::Right, 0.50f,
                                   "%d/%d", static_cast<int>(std::min(prog, def.target)), static_cast<int>(def.target));
                    }
                }
                font.draw(def.hint, 20.0f, ry + 16.0f, 1, pal::kSteelLight, TextAlign::Left, 0.50f);
                font.drawf(20.0f, ry + 27.0f, 1, done ? pal::kCyanBright : pal::kAmber,
                           TextAlign::Left, 0.50f, "REWARD: %s", done ? def.rewardName : "???");
            }
        }
        const float maxSc = maxScrollForTab(0);
        const float frac = (maxSc > 0.0f) ? (logbookScrollY_ / maxSc) : 0.0f;
        gfx.drawRectSolid(301.0f, kViewTopY + 2.0f, 4.0f, kViewH - 4.0f, 0.55f, pal::kBgSlate);
        gfx.drawRectSolid(301.0f, kViewTopY + 2.0f + frac * (kViewH - 22.0f), 4.0f, 18.0f, 0.58f, pal::kGoldHi);
        drawLogBox(gfx, font, 14.0f, 190.0f, 66.0f, 32.0f, "UP", sprites_panel_9slice_idx, pal::kCyanHi);
        drawLogBox(gfx, font, 86.0f, 190.0f, 66.0f, 32.0f, "DN", sprites_panel_9slice_idx, pal::kCyanHi);
        drawLogBox(gfx, font, 160.0f, 190.0f, 146.0f, 32.0f, "B: BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi);
        return;
    }

    if (logbookTab_ == 1) {
        static constexpr const char* kMarkTags[4] = { "A2", "A4", "20", "H20" };
        static constexpr u32 kMarkCols[4] = { pal::kCyanBright, pal::kAmber, pal::kGoldHi, pal::kCrimsonHi };
        for (int b = 0; b < data::kStarterBallCount; ++b) {
            const float ry = kViewTopY + static_cast<float>(b) * kMarkRowStepY - logbookScrollY_;
            if (ry + 19.0f < kViewTopY || ry > kViewBotY) continue;
            const auto& bd = data::kStarterBalls[b];
            const bool unl = core::isBallUnlocked(s, bd.id);
            drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, ry, 284.0f, 19.0f, 4, 0.45f);
            font.draw(unl ? bd.name : "???", 20.0f, ry + 6.0f, 1, unl ? pal::kWhiteHi : pal::kSteelMid,
                      TextAlign::Left, 0.52f);
            if (bd.hardOnly) {
                font.draw("[HARD]", 128.0f, ry + 6.0f, 1, pal::kCrimsonHi, TextAlign::Left, 0.52f);
            }
            for (int m = 0; m < 4; ++m) {
                const bool has = core::hasBallMark(s, b, static_cast<uint8_t>(m));
                const float mx = 172.0f + static_cast<float>(m) * 30.0f;
                gfx.drawRectSolid(mx, ry + 3.0f, 26.0f, 13.0f, 0.50f, has ? kMarkCols[m] : pal::kBgDeep);
                font.draw(kMarkTags[m], mx + 13.0f, ry + 6.0f, 1, has ? pal::kBgDeep : pal::kSteelMid,
                          TextAlign::Center, 0.54f);
            }
        }
        const float maxSc = maxScrollForTab(1);
        const float frac = (maxSc > 0.0f) ? (logbookScrollY_ / maxSc) : 0.0f;
        gfx.drawRectSolid(301.0f, kViewTopY + 2.0f, 4.0f, kViewH - 4.0f, 0.55f, pal::kBgSlate);
        gfx.drawRectSolid(301.0f, kViewTopY + 2.0f + frac * (kViewH - 22.0f), 4.0f, 18.0f, 0.58f, pal::kGoldHi);
        drawLogBox(gfx, font, 14.0f, 190.0f, 66.0f, 32.0f, "UP", sprites_panel_9slice_idx, pal::kCyanHi);
        drawLogBox(gfx, font, 86.0f, 190.0f, 66.0f, 32.0f, "DN", sprites_panel_9slice_idx, pal::kCyanHi);
        drawLogBox(gfx, font, 160.0f, 190.0f, 146.0f, 32.0f, "B: BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi);
        return;
    }

    drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 55.0f, 292.0f, 126.0f, 6, 0.45f);
    font.drawf(24.0f, 63.0f,  1, pal::kWhiteHi,   TextAlign::Left, 0.55f, "RUNS    : %d", static_cast<int>(s.totalRuns));
    font.drawf(24.0f, 80.0f,  1, pal::kCyanHi,    TextAlign::Left, 0.55f, "BEST FLR: F%d", static_cast<int>(s.bestFloor));
    font.drawf(24.0f, 97.0f,  1, pal::kGoldHi,    TextAlign::Left, 0.55f, "BOSSES  : %d", static_cast<int>(s.bossesDefeated));
    if (s.fastestBossSec > 0) font.drawf(24.0f, 114.0f, 1, pal::kAmber, TextAlign::Left, 0.55f, "FASTEST : %dS", static_cast<int>(s.fastestBossSec));
    else font.draw("FASTEST : --", 24.0f, 114.0f, 1, pal::kAmber, TextAlign::Left, 0.55f);
    font.drawf(24.0f, 131.0f, 1, pal::kCrimsonHi, TextAlign::Left, 0.55f, "BEST HIT: %d", static_cast<int>(s.bestSingleHit));
    font.drawf(24.0f, 148.0f, 1, pal::kVioletHi,  TextAlign::Left, 0.55f, "FLAWLESS: %d", static_cast<int>(s.flawlessBosses));
    font.drawf(24.0f, 165.0f, 1, pal::kSteelLight,TextAlign::Left, 0.55f, "ENCNTRS : %d", static_cast<int>(s.encountersClearedTotal));

    font.drawf(166.0f, 63.0f,  1, pal::kGoldHi,   TextAlign::Left, 0.55f, "BIOMES : %d/10", core::countSetBits32(s.clearedBiomesMask));
    font.drawf(166.0f, 80.0f,  1, pal::kCyanHi,   TextAlign::Left, 0.55f, "RAMPS  : %d", static_cast<int>(s.totalRampsCleared));
    font.drawf(166.0f, 97.0f,  1, pal::kVioletHi, TextAlign::Left, 0.55f, "HARD F : F%d", static_cast<int>(s.hardBestFloor));
    font.drawf(166.0f, 114.0f, 1, pal::kAmber,    TextAlign::Left, 0.55f, "F20 N/H: %d/%d",
               static_cast<int>(s.normalF20Clears), static_cast<int>(s.hardF20Clears));
    font.drawf(166.0f, 131.0f, 1, pal::kCyanBright,TextAlign::Left,0.55f, "INF BST: F%d", static_cast<int>(s.infiniteBestFloor));
    font.drawf(166.0f, 148.0f, 1, pal::kGoldHi,   TextAlign::Left, 0.55f, "MAX CMB: %dX", static_cast<int>(s.maxComboEver));
    font.drawf(166.0f, 165.0f, 1, pal::kSteelLight,TextAlign::Left, 0.55f, "VAULTS : %d", static_cast<int>(s.secretVaultsTriggered));
    drawLogBox(gfx, font, 14.0f, 190.0f, 292.0f, 32.0f, "B: BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi);
}

} // namespace plat
