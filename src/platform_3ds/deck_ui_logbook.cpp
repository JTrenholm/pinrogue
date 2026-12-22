#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "core/challenge_system.h"
#include "data/challenges_data.h"
#include "data/items_lore.h"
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

}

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

    gfx.drawRectSolid(6.0f, 6.0f, 308.0f, 48.0f, 0.65f, pal::kBgDeep);
    gfx.drawRectSolid(6.0f, kViewBotY, 308.0f, 50.0f, 0.65f, pal::kBgDeep);

    const int cleared = core::countChallengesCompleted(s);
    char logHdr[48]{};
    std::snprintf(logHdr, sizeof(logHdr), "LOGBOOK  %d/%d  MARKS %d/%d", cleared, data::kChallengeCount,
                  core::countTotalBallMarks(s), data::kStarterBallCount * 4);
    drawFittedText(font, logHdr, 160.0f, 12.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.78f);

    char tLbl[16]{};
    std::snprintf(tLbl, sizeof(tLbl), "TRIALS %d", cleared);
    const char* tabs[3] = { tLbl, "MARKS", "STATS" };
    for (int t = 0; t < 3; ++t) {
        const bool sel = (logbookTab_ == t);
        drawLogBox(gfx, font, 14.0f + static_cast<float>(t) * 99.0f, 28.0f, 94.0f, 20.0f,
                   tabs[t], sel ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                   sel ? pal::kGoldHi : pal::kSteelLight, 0.72f);
    }
    drawFocusOutline(gfx, 14.0f + static_cast<float>(logbookTab_) * 99.0f, 28.0f, 94.0f, 20.0f, 0.80f);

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
                drawFittedText(font, gate, 20.0f, ry + 22.0f, 272.0f, 1, pal::kSteelMid, TextAlign::Left, 0.50f);
            } else {
                font.drawf(20.0f, ry + 5.0f, 1, done ? pal::kGoldHi : pal::kWhiteHi,
                           TextAlign::Left, 0.50f, "#%02d %s", i + 1, def.title);
                if (done) font.draw("[CLEAR]", 292.0f, ry + 5.0f, 1, pal::kGoldHi, TextAlign::Right, 0.50f);
                else {
                    const int32_t prog = core::getChallengeProgress(s, emptyRun, i);
                    if (def.metric == data::ChallengeMetric::FastestBossSec) {
                        if (prog > 0) {
                            font.drawf(292.0f, ry + 5.0f, 1, pal::kCyanHi, TextAlign::Right, 0.50f,
                                       "%d/%dS", static_cast<int>(prog), static_cast<int>(def.target));
                        } else {
                            font.drawf(292.0f, ry + 5.0f, 1, pal::kCyanHi, TextAlign::Right, 0.50f,
                                       "--/%dS", static_cast<int>(def.target));
                        }
                    } else {
                        font.drawf(292.0f, ry + 5.0f, 1, pal::kCyanHi, TextAlign::Right, 0.50f,
                                   "%d/%d", static_cast<int>(std::min(prog, def.target)), static_cast<int>(def.target));
                    }
                }
                drawFittedText(font, def.hint, 20.0f, ry + 16.0f, 272.0f, 1, pal::kSteelLight, TextAlign::Left, 0.50f);
                char rewBuf[64]{};
                std::snprintf(rewBuf, sizeof(rewBuf), "REWARD: %s", done ? def.rewardName : "???");
                drawFittedText(font, rewBuf, 20.0f, ry + 27.0f, 272.0f, 1, done ? pal::kCyanBright : pal::kAmber, TextAlign::Left, 0.50f);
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
    font.drawf(24.0f, 80.0f,  1, pal::kCyanHi,    TextAlign::Left, 0.55f, "TOP FLOOR:F%d", static_cast<int>(s.bestFloor));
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
    font.drawf(166.0f, 148.0f, 1, pal::kGoldHi,   TextAlign::Left, 0.55f, "MAX COMBO:%dX", static_cast<int>(s.maxComboEver));
    font.drawf(166.0f, 165.0f, 1, pal::kSteelLight,TextAlign::Left, 0.55f, "VAULTS : %d", static_cast<int>(s.secretVaultsTriggered));
    drawLogBox(gfx, font, 14.0f, 190.0f, 292.0f, 32.0f, "B: BACK", sprites_panel_gold_9slice_idx, pal::kGoldHi);
}

namespace {

u32 codexArchColor(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return pal::kCyanBright;
        case data::Archetype::Swarm:   return pal::kVioletBright;
        case data::Archetype::Kinetic: return pal::kAmber;
        case data::Archetype::Greed:   return pal::kGoldHi;
        default:                       return pal::kSteelLight;
    }
}

const char* codexArchTag(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return "VOLT";
        case data::Archetype::Swarm:   return "SWARM";
        case data::Archetype::Kinetic: return "KINETIC";
        case data::Archetype::Greed:   return "GREED";
        default:                       return "CORE";
    }
}

const char* codexKindTag(data::ItemKind k) {
    if (k == data::ItemKind::ActiveCard) return "CARD";
    if (k == data::ItemKind::TablePiece) return "PIECE";
    if (k == data::ItemKind::CursedRelic) return "CURSED";
    if (k == data::ItemKind::Helper) return "HELPER";
    return "RELIC";
}

const char* codexGateHint(const data::ItemDef& d) {
    if (d.hardOnly) return "HARD MODE UNLOCK ONLY";
    switch (d.unlockGate) {
        case data::UnlockGate::StarterPool: return "STARTER POOL - DRAFT OR SHOP";
        case data::UnlockGate::MetaShop:    return "UNLOCK IN META SHOP";
        case data::UnlockGate::TrialReward: return "COMPLETE LOGBOOK TRIAL";
        case data::UnlockGate::BiomeMega:   return "CLEAR A BIOME MEGA BOSS";
        case data::UnlockGate::BallMark:    return "EARN BALL COMPLETION MARKS";
        default:                            return "DISCOVER DURING A RUN";
    }
}

const char* triggerPlainText(data::TriggerKind t) {
    switch (t) {
        case data::TriggerKind::OnCast:         return "ACTIVE CARD";
        case data::TriggerKind::OnBumper:       return "ON BUMPER HIT";
        case data::TriggerKind::OnDropTarget:   return "ON DROP TARGET";
        case data::TriggerKind::OnRollover:     return "ON ROLLOVER";
        case data::TriggerKind::OnRamp:         return "ON RAMP SHOT";
        case data::TriggerKind::OnSpinner:      return "ON SPINNER";
        case data::TriggerKind::OnDrain:        return "ON DRAIN";
        case data::TriggerKind::OnDive:         return "ON DIVE";
        case data::TriggerKind::OnBossHit:      return "ON BOSS HIT";
        case data::TriggerKind::OnBarrierBreak: return "ON SHIELD BREAK";
        case data::TriggerKind::PassiveStat:    return "PASSIVE";
        case data::TriggerKind::OnFlipper:      return "ON FLIPPER";
        case data::TriggerKind::OnMinionKill:   return "ON MINION KILL";
        case data::TriggerKind::OnFloorClear:   return "ON FLOOR CLEAR";
        case data::TriggerKind::OnSacrifice:    return "ON DIVE";
        case data::TriggerKind::OnCardCast:     return "ON CARD CAST";
        default:                                return "PASSIVE";
    }
}

u32 codexArchBgColor(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return pal::kCyanDark;
        case data::Archetype::Swarm:   return pal::kVioletDark;
        case data::Archetype::Kinetic: return pal::kBrassDark;
        case data::Archetype::Greed:   return pal::kBrassMid;
        default:                       return pal::kSteelDark;
    }
}

const char* rarityTag(data::ItemRarity r) {
    switch (r) {
        case data::ItemRarity::Common: return "COMMON";
        case data::ItemRarity::Rare:   return "RARE";
        case data::ItemRarity::Epic:   return "EPIC";
        case data::ItemRarity::Cursed: return "CURSED";
        default:                       return "COMMON";
    }
}

u32 rarityBgColor(data::ItemRarity r) {
    switch (r) {
        case data::ItemRarity::Common: return pal::kSteelDark;
        case data::ItemRarity::Rare:   return pal::kCyanDark;
        case data::ItemRarity::Epic:   return pal::kVioletDark;
        case data::ItemRarity::Cursed: return pal::kCrimsonDark;
        default:                       return pal::kSteelDark;
    }
}

u32 rarityTextColor(data::ItemRarity r) {
    switch (r) {
        case data::ItemRarity::Common: return pal::kWhiteHi;
        case data::ItemRarity::Rare:   return pal::kCyanHi;
        case data::ItemRarity::Epic:   return pal::kGoldHi;
        case data::ItemRarity::Cursed: return pal::kCrimsonHi;
        default:                       return pal::kWhiteHi;
    }
}

void drawMiniPill(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w,
                  const char* lbl, u32 bgCol, u32 txtCol, float depth) {
    gfx.drawRectSolid(x, y, w, 13.0f, depth, bgCol);
    drawFittedText(font, lbl, x + w * 0.5f, y + 3.0f, w - 4.0f, 1, txtCol, TextAlign::Center, depth + 0.01f);
}

}

bool DeckUi::updateAboutModal(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                              core::EventBus& bus) {
    if (!aboutModalOpen_) return false;
    cancelSocketBtn_.x = 80.0f;
    cancelSocketBtn_.y = 188.0f;
    cancelSocketBtn_.w = 160.0f;
    cancelSocketBtn_.h = 26.0f;
    if (cancelSocketBtn_.update(touchDown, tx, ty, dtSec) || (kDown & (KEY_Y | KEY_B))) {
        aboutModalOpen_ = false;
        aboutModalItemId_ = 0;
        waitTouchRelease_ = true;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
    }
    return true;
}

void DeckUi::drawAboutModal(const GfxEngine& gfx, const PixelFont& font) const {
    if (!aboutModalOpen_) return;
    const data::ItemDef* def = data::findItemById(aboutModalItemId_);
    if (!def) return;
    const data::ItemLore& lore = data::findItemLore(def->id);

    gfx.drawRectSolid(0.0f, 0.0f, 320.0f, 240.0f, 0.88f, C2D_Color32(7, 9, 15, 200));
    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 16.0f, 18.0f, 288.0f, 204.0f, 6, 0.90f);

    drawNineSlice(gfx, sprites_panel_9slice_idx, 24.0f, 26.0f, 48.0f, 48.0f, 5, 0.92f);
    drawItemIcon(gfx, *def, 48.0f, 50.0f, 38.0f, 0.94f);

    drawFittedText(font, def->name, 78.0f, 27.0f, 218.0f, 1, pal::kGoldHi, TextAlign::Left, 0.93f);
    drawMiniPill(gfx, font, 78.0f,  40.0f, 68.0f, codexArchTag(def->archetype),
                 codexArchBgColor(def->archetype), codexArchColor(def->archetype), 0.92f);
    drawMiniPill(gfx, font, 150.0f, 40.0f, 64.0f, rarityTag(def->rarity),
                 rarityBgColor(def->rarity), rarityTextColor(def->rarity), 0.92f);
    drawMiniPill(gfx, font, 218.0f, 40.0f, 66.0f, codexKindTag(def->kind),
                 pal::kSteelDark, pal::kWhiteHi, 0.92f);

    char trigBuf[40]{};
    std::snprintf(trigBuf, sizeof(trigBuf), "TRIGGER: %s", triggerPlainText(def->trigger));
    drawFittedText(font, trigBuf, 78.0f, 58.0f, 218.0f, 1, pal::kSteelLight, TextAlign::Left, 0.93f);

    gfx.drawRectSolid(24.0f, 78.0f, 272.0f, 26.0f, 0.92f, pal::kBgSlate);
    drawFittedText(font, lore.quipLine1, 160.0f, 81.0f, 262.0f, 1, pal::kAmber, TextAlign::Center, 0.93f);
    drawFittedText(font, lore.quipLine2, 160.0f, 92.0f, 262.0f, 1, pal::kAmber, TextAlign::Center, 0.93f);

    font.draw("EFFECT", 24.0f, 110.0f, 1, pal::kCyanHi, TextAlign::Left, 0.93f);
    drawFittedText(font, lore.detailLine1, 24.0f, 121.0f, 272.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.93f);
    drawFittedText(font, lore.detailLine2, 24.0f, 132.0f, 272.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.93f);

    font.draw("WORKS WELL WITH", 24.0f, 150.0f, 1, pal::kGoldHi, TextAlign::Left, 0.93f);
    drawWrappedLeftText(font, lore.synergyHint, 24.0f, 161.0f, 272.0f, 10.0f, pal::kCyanBright, 0.93f, 2);

    drawLogBox(gfx, font, 80.0f, 188.0f, 160.0f, 26.0f, "Y / B: CLOSE",
               sprites_panel_gold_9slice_idx, pal::kGoldHi, 0.92f);
}

void DeckUi::updateCodex(bool touchDown, int tx, int ty, float dtSec, u32 kDown, u32 kHeld,
                         core::EventBus& bus) {
    (void)kHeld;
    if (activeSlotIdx_ < 0) { enterScreen(AppScreen::Title); return; }
    if (aboutModalOpen_) {
        updateAboutModal(touchDown, tx, ty, dtSec, kDown, bus);
        return;
    }

    if (kDown & KEY_B) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return;
    }
    if (kDown & (KEY_DLEFT | KEY_DRIGHT)) {
        codexTab_ ^= 1;
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, codexTab_, 0});
    }

    menuBtns_[0].x = 14.0f;  menuBtns_[0].y = 26.0f; menuBtns_[0].w = 142.0f; menuBtns_[0].h = 20.0f;
    menuBtns_[1].x = 164.0f; menuBtns_[1].y = 26.0f; menuBtns_[1].w = 142.0f; menuBtns_[1].h = 20.0f;
    if (menuBtns_[0].update(touchDown, tx, ty, dtSec)) { codexTab_ = 0; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return; }
    if (menuBtns_[1].update(touchDown, tx, ty, dtSec)) { codexTab_ = 1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 1, 0}); return; }

    if (codexTab_ == 0) {
        const int n = data::kItemCatalogCount;
        const int maxTop = std::max(0, n - 4);
        codexCursor_ = std::max(0, std::min(n - 1, codexCursor_));
        if (kDown & KEY_DUP)    { codexCursor_ = (codexCursor_ + n - 1) % n; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0}); }
        if (kDown & KEY_DDOWN)  { codexCursor_ = (codexCursor_ + 1) % n;     bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, 0, 0}); }
        if (kDown & KEY_L)      { codexCursor_ = std::max(0, codexCursor_ - 10); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        if (kDown & KEY_R)      { codexCursor_ = std::min(n - 1, codexCursor_ + 10); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }

        if (codexCursor_ < codexScrollIdx_) codexScrollIdx_ = codexCursor_;
        if (codexCursor_ >= codexScrollIdx_ + 4) codexScrollIdx_ = codexCursor_ - 3;
        codexScrollIdx_ = std::max(0, std::min(maxTop, codexScrollIdx_));

        for (int r = 0; r < 4; ++r) {
            const int idx = codexScrollIdx_ + r;
            if (idx >= n) break;
            offerBtns_[r].x = 14.0f; offerBtns_[r].y = 50.0f + static_cast<float>(r) * 22.0f;
            offerBtns_[r].w = 284.0f; offerBtns_[r].h = 20.0f;
            if (offerBtns_[r].update(touchDown, tx, ty, dtSec)) {
                codexCursor_ = idx;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, idx, 0});
                return;
            }
        }

        menuBtns_[3].x = 14.0f;  menuBtns_[3].y = 190.0f; menuBtns_[3].w = 56.0f; menuBtns_[3].h = 32.0f;
        menuBtns_[4].x = 74.0f;  menuBtns_[4].y = 190.0f; menuBtns_[4].w = 56.0f; menuBtns_[4].h = 32.0f;
        primaryBtn_.x  = 134.0f; primaryBtn_.y  = 190.0f; primaryBtn_.w  = 86.0f; primaryBtn_.h  = 32.0f;
        if (menuBtns_[3].update(touchDown, tx, ty, dtSec)) {
            codexScrollIdx_ = std::max(0, codexScrollIdx_ - 4);
            codexCursor_ = codexScrollIdx_;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        }
        if (menuBtns_[4].update(touchDown, tx, ty, dtSec)) {
            codexScrollIdx_ = std::min(maxTop, codexScrollIdx_ + 4);
            codexCursor_ = codexScrollIdx_;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        }
        const auto& sel = data::kItemCatalog[codexCursor_];
        const bool selSeen = core::isItemEncountered(slots_[activeSlotIdx_], sel.id);
        if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_Y)) {
            if (selSeen) {
                aboutModalOpen_ = true;
                aboutModalItemId_ = sel.id;
                waitTouchRelease_ = true;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, sel.id, 0});
                return;
            }
            bus.push({core::EventType::NudgeWarn, 0.0f, 0.0f, 0.6f, 0, 0});
        }
        backBtn_.x = 224.0f; backBtn_.y = 190.0f; backBtn_.w = 82.0f; backBtn_.h = 32.0f;
    } else {
        backBtn_.x = 14.0f; backBtn_.y = 190.0f; backBtn_.w = 292.0f; backBtn_.h = 32.0f;
    }

    if (backBtn_.update(touchDown, tx, ty, dtSec)) {
        enterScreen(AppScreen::MainHub);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
}

void DeckUi::drawCodexScreen(const GfxEngine& gfx, const PixelFont& font) const {
    if (activeSlotIdx_ < 0) return;
    const core::SaveSlot& s = slots_[activeSlotIdx_];
    const int seenItems = core::countEncounteredItems(s);
    const int seenSyn = core::countDiscoveredSynergies(s);

    char codexHdr[48]{};
    std::snprintf(codexHdr, sizeof(codexHdr), "CODEX  BOUGHT %d/%d  SETS %d/8", seenItems, data::kItemCatalogCount, seenSyn);
    drawFittedText(font, codexHdr, 160.0f, 11.0f, 296.0f, 1, ui::kHeader, TextAlign::Center, 0.85f);

    drawLogBox(gfx, font, 14.0f, 26.0f, 142.0f, 20.0f, "ITEMS",
               codexTab_ == 0 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
               codexTab_ == 0 ? ui::kActionPrimary : ui::kActionMuted, 0.72f);
    drawLogBox(gfx, font, 164.0f, 26.0f, 142.0f, 20.0f, "SYNERGIES",
               codexTab_ == 1 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
               codexTab_ == 1 ? ui::kActionPrimary : ui::kActionMuted, 0.72f);
    drawFocusOutline(gfx, (codexTab_ == 0) ? 14.0f : 164.0f, 26.0f, 142.0f, 20.0f, 0.80f);

    if (codexTab_ == 0) {
        const int n = data::kItemCatalogCount;
        for (int r = 0; r < 4; ++r) {
            const int idx = codexScrollIdx_ + r;
            if (idx >= n) break;
            const auto& item = data::kItemCatalog[idx];
            const bool seen = core::isItemEncountered(s, item.id);
            const float ry = 50.0f + static_cast<float>(r) * 22.0f;
            drawNineSlice(gfx, seen ? sprites_panel_9slice_idx : sprites_panel_9slice_idx,
                          14.0f, ry, 284.0f, 20.0f, 4, 0.46f);
            if (codexCursor_ == idx) drawFocusOutline(gfx, 14.0f, ry, 284.0f, 20.0f, 0.78f);
            if (seen) {
                drawItemIcon(gfx, item, 26.0f, ry + 10.0f, 14.0f, 0.56f);
                drawFittedText(font, item.name, 38.0f, ry + 6.0f, 152.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.60f);
                char tagBuf[18]{};
                std::snprintf(tagBuf, sizeof(tagBuf), "%s %s", codexArchTag(item.archetype), codexKindTag(item.kind));
                drawFittedText(font, tagBuf, 292.0f, ry + 6.0f, 100.0f, 1, codexArchColor(item.archetype), TextAlign::Right, 0.60f);
            } else {
                font.drawf(22.0f, ry + 6.0f, 1, pal::kSteelMid, TextAlign::Left, 0.60f, "#%03d  ???", idx + 1);
                font.draw("[NOT BOUGHT]", 292.0f, ry + 6.0f, 1, pal::kSteelMid, TextAlign::Right, 0.60f);
            }
        }

        const float maxTop = static_cast<float>(std::max(1, n - 4));
        const float frac = static_cast<float>(codexScrollIdx_) / maxTop;
        gfx.drawRectSolid(301.0f, 52.0f, 4.0f, 84.0f, 0.55f, pal::kBgSlate);
        gfx.drawRectSolid(301.0f, 52.0f + frac * 68.0f, 4.0f, 16.0f, 0.58f, pal::kGoldHi);

        const auto& sel = data::kItemCatalog[std::max(0, std::min(n - 1, codexCursor_))];
        const bool selSeen = core::isItemEncountered(s, sel.id);
        drawNineSlice(gfx, selSeen ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      14.0f, 140.0f, 292.0f, 44.0f, 5, 0.48f);
        if (selSeen) {
            drawItemIcon(gfx, sel, 36.0f, 162.0f, 26.0f, 0.58f);
            char hdr[36]{};
            std::snprintf(hdr, sizeof(hdr), "%s  (%s %s)", sel.name, codexArchTag(sel.archetype), codexKindTag(sel.kind));
            drawFittedText(font, hdr, 56.0f, 148.0f, 244.0f, 1, codexArchColor(sel.archetype), TextAlign::Left, 0.62f);
            drawFittedText(font, sel.shortDesc, 56.0f, 164.0f, 244.0f, 1, pal::kWhiteHi, TextAlign::Left, 0.62f);
        } else {
            font.draw("BUY THIS ITEM IN A RUN TO UNLOCK", 160.0f, 149.0f, 1, pal::kSteelLight, TextAlign::Center, 0.62f);
            drawFittedText(font, codexGateHint(sel), 160.0f, 165.0f, 276.0f, 1, pal::kAmber, TextAlign::Center, 0.62f);
        }

        drawLogBox(gfx, font, 14.0f,  190.0f, 56.0f, 32.0f, "UP", sprites_panel_9slice_idx, ui::kActionNav);
        drawLogBox(gfx, font, 74.0f,  190.0f, 56.0f, 32.0f, "DN", sprites_panel_9slice_idx, ui::kActionNav);
        drawLogBox(gfx, font, 134.0f, 190.0f, 86.0f, 32.0f, "Y: ABOUT",
                   selSeen ? sprites_panel_9slice_idx : sprites_panel_9slice_idx,
                   selSeen ? pal::kCyanBright : pal::kSteelMid);
        drawLogBox(gfx, font, 224.0f, 190.0f, 82.0f, 32.0f, "B: BACK", sprites_panel_gold_9slice_idx, ui::kActionPrimary);
        if (aboutModalOpen_) drawAboutModal(gfx, font);
        return;
    }

    for (int i = 0; i < 4; ++i) {
        const auto& syn = data::kSynergies[i];
        const bool d2 = core::isSynergyDiscovered(s, i, false);
        const bool d4 = core::isSynergyDiscovered(s, i, true);
        const float ry = 52.0f + static_cast<float>(i) * 33.0f;
        drawNineSlice(gfx, d4 ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                      14.0f, ry, 292.0f, 30.0f, 5, 0.48f);
        font.draw(syn.name, 22.0f, ry + 11.0f, 1, codexArchColor(syn.archetype), TextAlign::Left, 0.60f);
        char l2[36]{}, l4[36]{};
        std::snprintf(l2, sizeof(l2), "2-SET: %s", d2 ? syn.tier2Desc : "??? (OWN 2)");
        std::snprintf(l4, sizeof(l4), "4-SET: %s", d4 ? syn.tier4Desc : "??? (OWN 4)");
        drawFittedText(font, l2, 86.0f, ry + 5.0f,  214.0f, 1, d2 ? pal::kWhiteHi : pal::kSteelMid, TextAlign::Left, 0.60f);
        drawFittedText(font, l4, 86.0f, ry + 17.0f, 214.0f, 1, d4 ? pal::kGoldHi  : pal::kSteelMid, TextAlign::Left, 0.60f);
    }
    drawLogBox(gfx, font, 14.0f, 190.0f, 292.0f, 32.0f, "B: BACK", sprites_panel_gold_9slice_idx, ui::kActionPrimary);
}
}
