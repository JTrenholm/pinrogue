#include "platform_3ds/game_renderer.h"

#include <algorithm>
#include <cmath>

#include "core/boss_system.h"
#include "core/game_state.h"
#include "core/tween.h"
#include "data/constants.h"
#include "data/cosmetics_data.h"
#include "platform_3ds/ui_kit.h"
#include "sprites.h"

namespace plat {

void drawBonusRoomHudBanner(const GfxEngine& gfx, const PixelFont& font,
                            const core::GameState* state, const TopHudInfo& hud) {
    if (!state || !state->isInBonusRoom() || hud.attractMode) return;
    const float rem = std::max(0.0f, state->bonusRoomTimer());
    const float prog = core::clamp01(rem / core::GameState::kVaultBonusDurationSec);
    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 76.0f, 6.0f, 248.0f, 26.0f, 6, 0.86f);
    if (hud.equippedPaletteId > 0) {
        const auto& th = data::getThemeCosmetic(hud.equippedPaletteId);
        gfx.drawRectSolid(77.0f, 7.0f, 246.0f, 1.0f, 0.865f, th.primaryAccent);
        gfx.drawRectSolid(77.0f, 30.0f, 246.0f, 1.0f, 0.865f, th.secondaryAccent);
    }
    font.drawf(84.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Left, 0.87f,
               "CRACK THE LOCK: PIN %d/3", std::min(3, state->vaultPinStep() + 1));
    font.drawf(316.0f, 11.0f, 1, pal::kCyanHi, TextAlign::Right, 0.87f, "%.1fS", rem);
    drawChargeBar(gfx, 84.0f, 21.0f, 232.0f, 6.0f, prog, pal::kGoldHi, pal::kBgDeep, 0.87f);
}

void drawDailyObjectiveBanner(const GfxEngine& gfx, const PixelFont& font, const TopHudInfo& hud) {
    if (!hud.inDailyObj || hud.attractMode) return;
    const float y = hud.inBossBattle ? 30.0f : 6.0f;
    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 76.0f, y, 248.0f, 26.0f, 6, 0.86f);
    if (hud.equippedPaletteId > 0) {
        const auto& th = data::getThemeCosmetic(hud.equippedPaletteId);
        gfx.drawRectSolid(77.0f, y + 1.0f, 246.0f, 1.0f, 0.865f, th.primaryAccent);
        gfx.drawRectSolid(77.0f, y + 24.0f, 246.0f, 1.0f, 0.865f, th.secondaryAccent);
    }
    font.draw(hud.dailyLine1, 84.0f, y + 5.0f, 1, pal::kGoldHi, TextAlign::Left, 0.87f);
    font.draw(hud.dailyLine2, 316.0f, y + 5.0f, 1, pal::kCyanHi, TextAlign::Right, 0.87f);
    drawChargeBar(gfx, 84.0f, y + 15.0f, 232.0f, 6.0f, hud.dailyProg01,
                  cbColor(pal::kGoldHi, hud.colorblind), pal::kBgDeep, 0.87f);
}

void GameRenderer::drawEncounterOverlay(const GfxEngine& gfx, const PixelFont& font,
                                        const TopHudInfo& hud) const {
    if (!hud.inEncounter || hud.attractMode) return;
    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 76.0f, 6.0f, 248.0f, 26.0f, 6, 0.86f);
    if (hud.equippedPaletteId > 0) {
        const auto& th = data::getThemeCosmetic(hud.equippedPaletteId);
        gfx.drawRectSolid(77.0f, 7.0f, 246.0f, 1.0f, 0.865f, th.primaryAccent);
        gfx.drawRectSolid(77.0f, 30.0f, 246.0f, 1.0f, 0.865f, th.secondaryAccent);
    }
    font.draw(hud.encounterLine1, 84.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Left, 0.87f);
    font.draw(hud.encounterLine2, 316.0f, 11.0f, 1, pal::kCyanHi, TextAlign::Right, 0.87f);
    drawChargeBar(gfx, 84.0f, 21.0f, 232.0f, 6.0f, hud.encounterProg01,
                  cbColor(pal::kCyanBright, hud.colorblind), pal::kBgDeep, 0.87f);
}

void GameRenderer::drawBezelsAndHud(const GfxEngine& gfx, const PixelFont& font,
                                    const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                                    const TopHudInfo& hud, const core::BossSystem* boss) const {
    const float rightBezelX = static_cast<float>(cfg::kTopScreenWidthPx - cfg::kBezelWidthPx);
    const auto cb = hud.colorblind;
    const bool hasTheme = (hud.equippedPaletteId > 0 && hud.equippedPaletteId < data::kCosmeticsPerCategory);
    const auto& theme = data::getThemeCosmetic(hud.equippedPaletteId);
    const float savedOff = gfx.stereoOffsetPx();
    gfx.setStereoOffsetPx(0.0f);
    gfx.drawRectSolid(0.0f, 0.0f, 60.0f, static_cast<float>(cfg::kTopScreenHeightPx), 0.89f, pal::kBgDeep);
    gfx.drawRectSolid(rightBezelX, 0.0f, 60.0f, static_cast<float>(cfg::kTopScreenHeightPx), 0.89f, pal::kBgDeep);
    gfx.setStereoOffsetPx(savedOff);
    if (hasTheme && theme.dmdTint != 0u) {
        gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f, 1.0f, 1.0f, 0.0f, theme.dmdTint, 0.26f);
        gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f, 1.0f, 1.0f, 0.0f, theme.dmdTint, 0.26f);
        gfx.drawRectSolid(56.0f, 0.0f, 2.0f, static_cast<float>(cfg::kTopScreenHeightPx), 0.91f, theme.primaryAccent);
        gfx.drawRectSolid(rightBezelX + 2.0f, 0.0f, 2.0f, static_cast<float>(cfg::kTopScreenHeightPx), 0.91f, theme.primaryAccent);
    } else {
        gfx.drawSprite(sprites_bezel_left_idx, 0.0f, 0.0f, 0.90f);
        gfx.drawSprite(sprites_bezel_right_idx, rightBezelX, 0.0f, 0.90f);
    }
    const u32 hudPrimary = hasTheme ? theme.primaryAccent : pal::kCyanHi;
    const u32 hudSecondary = hasTheme ? theme.secondaryAccent : pal::kGoldHi;
    const u32 hudLabelCol = cbColor(hasTheme ? theme.secondaryAccent : pal::kSteelLight, cb);

    const float leftCx = 29.0f, rightCx = rightBezelX + 31.0f;
    if (hud.inFreePlay) {
        font.draw("MODE", leftCx, 20.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
        font.draw("FREE", leftCx, 36.0f, 1, hudSecondary, TextAlign::Center, 0.95f);
        font.draw("SCORE", leftCx, 86.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
        font.drawf(leftCx, 102.0f, 1, hudPrimary, TextAlign::Center, 0.95f, "%d", std::min<int>(999999, static_cast<int>(hud.freePlayScore)));
        const int fpMult = std::min(5, 1 + std::max(0, world.comboCount()) / 3);
        font.draw("MULT", leftCx, 164.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
        font.drawf(leftCx, 180.0f, 1, cbColor(pal::kAmber, cb), TextAlign::Center, 0.95f, "%dX", fpMult);

        font.draw("BALLS", rightCx, 20.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 36.0f, 1, cbColor(hasTheme ? theme.primaryAccent : pal::kCyanBright, cb), TextAlign::Center, 0.95f, "%d", hud.prepBallsLeft);
        font.draw("BEST", rightCx, 86.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 102.0f, 1, hudSecondary, TextAlign::Center, 0.95f, "%d", std::min<int>(999999, static_cast<int>(hud.freePlayBest)));
        if (world.ballSaveTimer() > 0.0f) {
            font.draw("SAVE", rightCx, 148.0f, 1, pal::kCyanBright, TextAlign::Center, 0.95f);
            font.drawf(rightCx, 160.0f, 1, hudPrimary, TextAlign::Center, 0.95f, "%.1fS", world.ballSaveTimer());
        }
        font.draw("CAM", rightCx, 184.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
        font.draw((mode_ == CameraMode::Follow) ? "FLLW" : "FULL", rightCx, 196.0f, 1,
                  (mode_ == CameraMode::Follow) ? hudPrimary : pal::kAmber, TextAlign::Center, 0.95f);
        return;
    }

    font.draw("FLOOR", leftCx, 20.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 36.0f, 1, hudPrimary, TextAlign::Center, 0.95f, "%02d", hud.floorNum);
    font.draw("XP", leftCx, 86.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 102.0f, 1, hudSecondary, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.displayedXp));
    font.draw("COMBO", leftCx, 164.0f, 1, hudLabelCol, TextAlign::Center, 0.95f);
    font.drawf(leftCx, 180.0f, 1, cbColor(pal::kAmber, cb), TextAlign::Center, 0.95f, "%dX", std::max(1, world.comboCount()));

    if (hud.inBossBattle || hud.isRunSummary) {
        font.draw("HULL", rightCx, 18.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        const int maxDraw = std::min(3, std::max(3, hud.bossHullHearts));
        for (int h = 0; h < maxDraw; ++h) {
            const bool full = (h < hud.bossHullHearts);
            gfx.drawSpriteCentered(full ? sprites_heart_full_idx : sprites_heart_empty_idx,
                                   rightCx + static_cast<float>(h - 1) * 12.0f, 38.0f, 0.95f, 0.78f, 0.78f);
        }
        if (hud.bossHullHearts > 3) {
            font.drawf(rightCx, 48.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "+%d", hud.bossHullHearts - 3);
        }
    } else if (hud.prepBallsLeft <= 0) {
        font.draw("FLOOR", rightCx, 20.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw("CLR", rightCx, 36.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f);
    } else {
        font.draw("BALLS", rightCx, 20.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.drawf(rightCx, 36.0f, 1, cbColor(pal::kCyanBright, cb), TextAlign::Center, 0.95f, "%d", hud.prepBallsLeft);
    }

    if (world.isTilted()) {
        font.draw("STATE", rightCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw("TILT", rightCx, 102.0f, 1, cbColor(pal::kCrimsonHi, cb), TextAlign::Center, 0.95f);
    } else if (tuning.godModeNoDrain) {
        font.draw("STATE", rightCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw("GOD", rightCx, 102.0f, 1, cbColor(pal::kVioletHi, cb), TextAlign::Center, 0.95f);
    } else if (world.ballSaveTimer() > 0.0f) {
        font.draw("SAVE", rightCx, 86.0f, 1, pal::kCyanHi, TextAlign::Center, 0.95f);
        font.drawf(rightCx, 102.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%.1fS", world.ballSaveTimer());
    } else if (hud.inBossBattle) {
        const bool jammed = (boss && boss->isFlipperJammed());
        font.draw("BOSS", rightCx, 86.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        font.draw(jammed ? "JAM!" : "LIVE", rightCx, 102.0f, 1,
                  jammed ? cbColor(pal::kCrimsonHi, cb) : cbColor(pal::kCyanBright, cb), TextAlign::Center, 0.95f);
    } else {
        const float d01 = core::clamp01(hud.dread01);
        const bool warn = (d01 >= 0.50f);
        const bool blink = warn && (std::sin(animTimeSec_ * 12.0f) > 0.0f);
        const u32 dreadCol = cbColor(warn ? (blink ? pal::kCrimsonHi : pal::kCrimson) : pal::kAmber, cb);
        font.draw("DREAD", rightCx, 83.0f, 1, warn ? dreadCol : cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
        drawChargeBar(gfx, rightBezelX + 12.0f, 94.0f, 38.0f, 6.0f, d01, dreadCol, pal::kBgDeep, 0.95f);
        font.drawf(rightCx, 104.0f, 1, dreadCol, TextAlign::Center, 0.95f, "%d%%",
                   static_cast<int>(std::lround(d01 * 100.0f)));
    }

    font.draw("COINS", rightCx, 150.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    font.drawf(rightCx, 162.0f, 1, pal::kGoldHi, TextAlign::Center, 0.95f, "%d", std::min(99999, hud.coins));
    font.draw("CAM", rightCx, 184.0f, 1, cbColor(pal::kSteelLight, cb), TextAlign::Center, 0.95f);
    const char* camTxt = hud.attractMode ? "AUTO" : ((mode_ == CameraMode::Follow) ? "FLLW" : "FULL");
    font.draw(camTxt, rightCx, 196.0f, 1,
              hud.attractMode ? pal::kGoldHi : ((mode_ == CameraMode::Follow) ? pal::kCyanHi : pal::kAmber),
              TextAlign::Center, 0.95f);

    if (hud.diveHold01 > 0.01f) {
        drawNineSlice(gfx, sprites_panel_9slice_idx, 84.0f, 202.0f, 232.0f, 32.0f, 8, 0.94f);
        font.draw("SACRIFICE", 200.0f, 208.0f, 1,
                  (hud.diveHold01 > 0.80f) ? pal::kGoldHi : cbColor(pal::kCrimsonHi, cb), TextAlign::Center, 0.95f);
        drawChargeBar(gfx, 94.0f, 221.0f, 212.0f, 8.0f, hud.diveHold01,
                      (hud.diveHold01 > 0.80f) ? pal::kGoldHi : cbColor(pal::kCrimsonHi, cb), pal::kBgDeep, 0.95f);
    }

    if (hud.hasToast && !hud.attractMode) {
        const float slideIn = core::easeOutCubic(core::clamp01((3.2f - hud.toastTimer) / 0.25f));
        const float slideOut = core::clamp01(hud.toastTimer / 0.25f);
        const float vis = std::min(slideIn, slideOut);
        const float baseY = (hud.inBossBattle || hud.inEncounter || hud.inDailyObj) ? 34.0f : 8.0f;
        const float ty = baseY - (1.0f - vis) * 36.0f;
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 70.0f, ty, 260.0f, 28.0f, 6, 0.96f);
        if (hasTheme) {
            gfx.drawRectSolid(71.0f, ty + 1.0f, 258.0f, 1.0f, 0.965f, theme.primaryAccent);
            gfx.drawRectSolid(71.0f, ty + 26.0f, 258.0f, 1.0f, 0.965f, theme.secondaryAccent);
        }
        drawFittedText(font, hud.toastTitle, 200.0f, ty + 5.0f, 248.0f, 1, hudSecondary, TextAlign::Center, 0.97f);
        drawFittedText(font, hud.toastDetail, 200.0f, ty + 15.0f, 248.0f, 1, hudPrimary, TextAlign::Center, 0.97f);
    }
}

void GameRenderer::drawAttractOverlay(const GfxEngine& gfx, const PixelFont& font,
                                      const TopHudInfo& hud) const {
    gfx.drawRectSolid(60.0f, 54.0f, 280.0f, 120.0f, 0.80f, C2D_Color32(11, 14, 22, 145));
    const float bobY = 94.0f + std::sin(animTimeSec_ * 2.4f) * 5.0f;
    gfx.drawSpriteCentered(sprites_logo_pinrogue_idx, 200.0f, bobY, 0.84f);

    drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 78.0f, 134.0f, 244.0f, 28.0f, 8, 0.85f);
    if (hud.equippedPaletteId > 0) {
        const auto& th = data::getThemeCosmetic(hud.equippedPaletteId);
        gfx.drawRectSolid(79.0f, 135.0f, 242.0f, 1.0f, 0.86f, th.primaryAccent);
        gfx.drawRectSolid(79.0f, 160.0f, 242.0f, 1.0f, 0.86f, th.secondaryAccent);
    }
    const bool blink = (std::sin(animTimeSec_ * 4.5f) > 0.0f);
    const u32 txtCol = blink ? pal::kCyanHi : pal::kGoldHi;
    drawFittedText(font, hud.attractBanner[0] ? hud.attractBanner : "TAP TO ENTER",
                   200.0f, 144.0f, 232.0f, 1, txtCol, TextAlign::Center, 0.87f);
}

}
