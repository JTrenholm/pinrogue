#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "data/assets_dims.h"
#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kCardStepX = 84.0f;

u32 colorForArch(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return pal::kCyanBright;
        case data::Archetype::Swarm:   return pal::kVioletBright;
        case data::Archetype::Kinetic: return pal::kAmber;
        case data::Archetype::Greed:   return pal::kGoldHi;
        default:                       return pal::kSteelLight;
    }
}

struct CardPose { float cx; float cy; float sc; float rockRad; };

CardPose evalCardPose(int idx, int focusedIdx, float scrollVal, float lift01,
                      float animTimeSec, float recoil, float sxOff, float syOff) {
    const float dist = static_cast<float>(idx) - scrollVal;
    const float floatY = std::sin(animTimeSec * 2.6f + static_cast<float>(idx) * 1.15f) * 2.5f;
    const float rockRad = std::sin(animTimeSec * 2.1f + static_cast<float>(idx) * 1.35f) * 0.035f;
    const float recoilBoost = (idx == focusedIdx) ? (0.12f * recoil) : 0.0f;
    const float sc = core::lerp(0.76f, 1.04f, lift01) + recoilBoost;
    return { 160.0f + dist * kCardStepX + sxOff, 112.0f + floatY - 14.0f * lift01 + syOff, sc, rockRad };
}

const char* durationShort(data::ItemDuration d) {
    if (d == data::ItemDuration::OneBall) return "1-BALL";
    if (d == data::ItemDuration::OneBoard) return "BOARD";
    return "RUN";
}

} // namespace

void DeckUi::scrollCarousel(int delta, const core::GameState& state, core::EventBus& bus) {
    const int count = static_cast<int>(state.run().handCardCount);
    if (count <= 1 || delta == 0) return;
    const int next = std::max(0, std::min(count - 1, focusedCard_ + delta));
    if (next == focusedCard_) return;
    carouselScroll_.target = static_cast<float>(next);
    focusedCard_ = next;
    lastSnappedCard_ = next;
    deckShake_ = std::max(deckShake_, 1.5f);
    bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, next, 0});
}

bool DeckUi::castFocusedCard(core::GameState& state, core::PinballWorld& world,
                             core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    const int count = static_cast<int>(state.run().handCardCount);
    if (count <= 0) return false;
    const int idx = std::max(0, std::min(count - 1, focusedCard_));
    if (!state.castHandCard(idx, world, boss, bus, rng)) return false;
    castRecoil_ = 1.0f;
    deckShake_ = 3.2f;
    return true;
}

void DeckUi::updateCarousel(bool touchDown, int tx, int ty, float dtSec,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng,
                            bool allowCast) {
    const int count = static_cast<int>(state.run().handCardCount);
    const int maxIdx = std::max(0, count - 1);
    carouselTimeSec_ += dtSec;
    deckShake_ = std::max(0.0f, deckShake_ - dtSec * 14.0f);
    castRecoil_ = std::max(0.0f, castRecoil_ - dtSec * 4.5f);
    focusedCard_ = std::max(0, std::min(maxIdx, focusedCard_));
    carouselScroll_.target = std::max(0.0f, std::min(static_cast<float>(maxIdx), carouselScroll_.target));

    prevBtn_.x = 4.0f; prevBtn_.y = 94.0f; prevBtn_.w = 20.0f; prevBtn_.h = 30.0f; prevBtn_.label = "<";
    nextBtn_.x = 296.0f; nextBtn_.y = 94.0f; nextBtn_.w = 20.0f; nextBtn_.h = 30.0f; nextBtn_.label = ">";
    if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
        scrollCarousel(-1, state, bus);
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
        scrollCarousel(1, state, bus);
    }

    const bool inDeckArea = (tx >= 28 && tx < 292 && ty >= 28 && ty < 166);
    if (touchDown) {
        if (!draggingCarousel_ && inDeckArea) {
            draggingCarousel_ = true;
            dragMoved_ = false;
            dragStartX_ = dragLastX_ = tx;
            dragLastY_ = ty;
            dragStartScroll_ = carouselScroll_.value;
            dragVelIdx_ = 0.0f;
        } else if (draggingCarousel_) {
            const int dxTotal = tx - dragStartX_;
            if (std::abs(dxTotal) > 6) dragMoved_ = true;
            const float raw = dragStartScroll_ - static_cast<float>(dxTotal) / kCardStepX;
            carouselScroll_.value = std::max(-0.35f, std::min(static_cast<float>(maxIdx) + 0.35f, raw));
            carouselScroll_.target = carouselScroll_.value;
            const float stepDelta = -static_cast<float>(tx - dragLastX_) / kCardStepX;
            dragVelIdx_ = stepDelta / std::max(0.008f, dtSec);
            dragLastX_ = tx;
            dragLastY_ = ty;
        }
    } else if (draggingCarousel_) {
        draggingCarousel_ = false;
        if (dragMoved_) {
            const float proj = carouselScroll_.value + dragVelIdx_ * 0.12f;
            const int snap = std::max(0, std::min(maxIdx, static_cast<int>(std::lround(proj))));
            carouselScroll_.target = static_cast<float>(snap);
            carouselScroll_.velocity = dragVelIdx_ * 0.35f;
        } else if (count > 0) {
            int order[data::kMaxHandCards]{};
            for (int i = 0; i < count; ++i) order[i] = i;
            for (int i = 1; i < count; ++i) {
                const int key = order[i];
                const float keyDist = std::fabs(static_cast<float>(key) - carouselScroll_.value);
                int j = i - 1;
                while (j >= 0 && std::fabs(static_cast<float>(order[j]) - carouselScroll_.value) > keyDist) {
                    order[j + 1] = order[j];
                    --j;
                }
                order[j + 1] = key;
            }
            const float tapX = static_cast<float>(dragLastX_);
            const float tapY = static_cast<float>(dragLastY_);
            int hitIdx = -1;
            for (int k = 0; k < count; ++k) {
                const int i = order[k];
                const CardPose pose = evalCardPose(i, focusedCard_, carouselScroll_.value,
                                                   core::clamp01(cardFocus_[i].value),
                                                   carouselTimeSec_, castRecoil_, 0.0f, 0.0f);
                const float halfW = 0.5f * static_cast<float>(asset_dims::kCardVoltW) * pose.sc;
                const float halfH = 0.5f * static_cast<float>(asset_dims::kCardVoltH) * pose.sc;
                if (tapX >= pose.cx - halfW && tapX < pose.cx + halfW &&
                    tapY >= pose.cy - halfH && tapY < pose.cy + halfH) {
                    hitIdx = i;
                    break;
                }
            }
            if (hitIdx == focusedCard_) {
                if (allowCast) castFocusedCard(state, world, boss, bus, rng);
            } else if (hitIdx >= 0) {
                carouselScroll_.target = static_cast<float>(hitIdx);
            }
        }
    }

    if (!draggingCarousel_) carouselScroll_.step(dtSec);

    const int nearest = std::max(0, std::min(maxIdx, static_cast<int>(std::lround(carouselScroll_.value))));
    if (nearest != lastSnappedCard_) {
        lastSnappedCard_ = nearest;
        focusedCard_ = nearest;
        deckShake_ = std::max(deckShake_, 1.5f);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, nearest, 0});
    } else {
        focusedCard_ = nearest;
    }

    for (int i = 0; i < data::kMaxHandCards; ++i) {
        cardFocus_[i].target = (i == focusedCard_) ? 1.0f : 0.0f;
        cardFocus_[i].step(dtSec);
    }
}

void DeckUi::drawPlayDeck(const GfxEngine& gfx, const PixelFont& font,
                          const core::GameState& state, const core::UserSettings& settings,
                          bool inspectMode) const {
    const auto& r = state.run();
    const auto syn = state.synergies();
    const float shAmp = (!inspectMode && settings.shakeScale > 0.01f) ? (deckShake_ * settings.shakeScale) : 0.0f;
    const float sxOff = std::sin(carouselTimeSec_ * 57.0f) * shAmp;
    const float syOff = std::cos(carouselTimeSec_ * 71.0f) * shAmp * 0.65f;
    const int count = std::max(0, std::min(static_cast<int>(r.handCardCount), data::kMaxHandCards));

    if (inspectMode) {
        font.drawf(160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f,
                   "OWNED DECK (%d/%d)", count, data::kMaxHandCards);
        font.drawf(160.0f, 21.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f,
                   "KIN:%d SWM:%d VLT:%d GRD:%d  RLC:%d",
                   syn.kinetic, syn.swarm, syn.volt, syn.greed, static_cast<int>(r.relicCount));
    } else {
        drawFittedText(font, state.statusLine(), 160.0f, 10.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
        int mountedPcs = 0;
        for (int s = 0; s < cfg::kMaxSockets; ++s) { if (r.socketPieces[s] != 0) ++mountedPcs; }
        const int boostPct = static_cast<int>(std::lround(state.cardPowerBonus01() * 100.0f));
        if (count > 0) {
            font.drawf(16.0f, 21.0f, 1, pal::kSteelLight, TextAlign::Left, 0.85f,
                       "RELICS:%d  PIECES:%d", static_cast<int>(r.relicCount), mountedPcs);
            font.drawf(304.0f, 21.0f, 1, boostPct > 0 ? pal::kCyanBright : pal::kSteelMid, TextAlign::Right, 0.85f,
                       "CARD BOOST:+%d%%", boostPct);
        } else {
            char hdrBuf[48]{};
            std::snprintf(hdrBuf, sizeof(hdrBuf), "RELICS:%d  PIECES:%d  START:LOADOUT",
                          static_cast<int>(r.relicCount), mountedPcs);
            drawFittedText(font, hdrBuf, 160.0f, 21.0f, 296.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f);
        }
    }

    int order[data::kMaxHandCards]{};
    for (int i = 0; i < count; ++i) order[i] = i;
    for (int i = 1; i < count; ++i) {
        const int key = order[i];
        const float keyDist = std::fabs(static_cast<float>(key) - carouselScroll_.value);
        int j = i - 1;
        while (j >= 0 && std::fabs(static_cast<float>(order[j]) - carouselScroll_.value) < keyDist) {
            order[j + 1] = order[j];
            --j;
        }
        order[j + 1] = key;
    }

    for (int k = 0; k < count; ++k) {
        const int i = order[k];
        const data::ItemDef* def = data::findItemById(r.handCardIds[i]);
        if (!def) continue;

        const float dist = std::fabs(static_cast<float>(i) - carouselScroll_.value);
        if (dist > 1.55f) continue;

        const CardPose pose = evalCardPose(i, focusedCard_, carouselScroll_.value,
                                           core::clamp01(cardFocus_[i].value),
                                           carouselTimeSec_, castRecoil_, sxOff, syOff);

        const float cd = state.cardCastCooldown();
        const bool inBonus = state.isInBonusRoom();
        const bool ballLive = state.hasPlayfieldBall();
        const float ch = inspectMode ? 1.0f : ((ballLive && !inBonus) ? std::max(0.0f, std::min(1.0f, 1.0f - cd)) : 0.0f);
        const bool ready = inspectMode || (cd <= 0.001f && ballLive && !inBonus);
        const u32 col = colorForArch(def->archetype);
        const float depth = 0.36f + static_cast<float>(k) * 0.06f;
        const bool isFocused = (i == focusedCard_);
        const bool isMk2 = (r.handCardUpgradedMask & (1u << i)) != 0u;
        drawCardArt(gfx, *def, pose.cx, pose.cy, pose.sc, pose.rockRad, depth, ready, isFocused);

        // Zero-text-spill rule: flank cards render frame + art icon + charge bar ONLY.
        if (isFocused) {
            if (isMk2) {
                gfx.drawRectSolid(pose.cx + 14.0f * pose.sc, pose.cy - 49.0f * pose.sc,
                                  24.0f, 10.0f, depth + 0.025f, pal::kGoldHi);
                font.draw("MK2", pose.cx + 26.0f * pose.sc, pose.cy - 48.0f * pose.sc, 1,
                          pal::kBgDeep, TextAlign::Center, depth + 0.03f);
            }
            font.draw(def->cardTag, pose.cx, pose.cy + 16.0f * pose.sc, 1,
                      ready ? pal::kWhiteHi : pal::kSteelLight, TextAlign::Center, depth + 0.02f);
            if (inspectMode) {
                font.draw(durationShort(def->duration), pose.cx, pose.cy + 28.0f * pose.sc, 1,
                          pal::kGoldHi, TextAlign::Center, depth + 0.02f);
                font.draw((def->archetype == data::Archetype::Volt) ? "VOLT"
                        : ((def->archetype == data::Archetype::Swarm) ? "SWARM"
                        : ((def->archetype == data::Archetype::Greed) ? "GREED" : "KINETIC")),
                          pose.cx, pose.cy + 39.0f * pose.sc, 1, col, TextAlign::Center, depth + 0.02f);
            } else {
                font.drawf(pose.cx, pose.cy + 28.0f * pose.sc, 1,
                           ready ? pal::kGoldHi : pal::kSteelMid,
                           TextAlign::Center, depth + 0.02f,
                           ready ? "1-USE RDY" : (inBonus ? "BONUS ROOM" : (!ballLive ? "LAUNCH BALL" : "WAIT...")));
                drawChargeBar(gfx, pose.cx - 32.0f * pose.sc, pose.cy + 40.0f * pose.sc,
                              64.0f * pose.sc, 7.0f, ch, ready ? col : pal::kSteelMid, pal::kBgDeep, depth + 0.03f);
            }
        } else if (!inspectMode) {
            drawChargeBar(gfx, pose.cx - 28.0f * pose.sc, pose.cy + 39.0f * pose.sc,
                          56.0f * pose.sc, 6.0f, ch, ready ? col : pal::kSteelMid, pal::kBgDeep, depth + 0.03f);
        }
    }

    if (count == 0) {
        drawNineSlice(gfx, sprites_panel_9slice_idx, 28.0f, 82.0f, 264.0f, 48.0f, 6, 0.45f);
        font.draw("NO 1-USE CARDS IN HAND", 160.0f, 94.0f, 1, pal::kSteelLight, TextAlign::Center, 0.60f);
        font.draw("DRAFT OR BUY IN CRYPT SHOP", 160.0f, 110.0f, 1, pal::kCyanHi, TextAlign::Center, 0.60f);
        drawFittedText(font, "2 RAMPS+DROP = SECRET PORTAL (1/FLR)", 160.0f, 169.0f, 296.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    } else if (focusedCard_ >= 0 && focusedCard_ < count) {
        if (const auto* fdef = data::findItemById(r.handCardIds[focusedCard_])) {
            char descBuf[56]{};
            std::snprintf(descBuf, sizeof(descBuf), "%d/%d: %s", focusedCard_ + 1, count, fdef->shortDesc);
            drawFittedText(font, descBuf, 160.0f, 169.0f, 296.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        }
    }

    prevBtn_.draw(gfx, font, 0.80f);
    nextBtn_.draw(gfx, font, 0.80f);
    if (inspectMode) {
        const char* backLbl = (state.phase() == core::RunPhase::BetweenShop) ? "BACK TO SHOP" : "BACK TO DRAFT";
        drawNineSlice(gfx, sprites_panel_gold_9slice_idx, 34.0f, 186.0f, 252.0f, 34.0f, 8, 0.70f);
        font.draw(backLbl, 160.0f, 199.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    } else {
        drawNineSlice(gfx, sprites_panel_9slice_idx, 14.0f, 186.0f, 142.0f, 34.0f, 6, 0.70f);
        font.draw("CAM VIEW", 85.0f, 199.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f);
        drawNineSlice(gfx, sprites_panel_9slice_idx, 164.0f, 186.0f, 142.0f, 34.0f, 6, 0.70f);
        font.draw("PAUSE", 235.0f, 199.0f, 1, state.isInBonusRoom() ? pal::kSteelMid : pal::kWhiteHi, TextAlign::Center, 0.85f);
    }
}

} // namespace plat










