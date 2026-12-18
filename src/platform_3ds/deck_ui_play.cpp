#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "data/assets_dims.h"
#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

constexpr float kCardStepX = 78.0f;

u32 colorForArch(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return pal::kCyanBright;
        case data::Archetype::Swarm:   return pal::kVioletBright;
        case data::Archetype::Kinetic: return pal::kAmber;
        case data::Archetype::Greed:   return pal::kGoldHi;
        default:                       return pal::kSteelLight;
    }
}

size_t cardArtForDef(const data::ItemDef& def) {
    if (def.id == 2 || def.archetype == data::Archetype::Swarm) return sprites_card_split_idx;
    if (def.id == 3 || def.archetype == data::Archetype::Kinetic || def.archetype == data::Archetype::Greed) {
        return sprites_card_magnet_idx;
    }
    return sprites_card_volt_idx;
}

} // namespace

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
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    const int count = static_cast<int>(state.run().handCardCount);
    const int maxIdx = std::max(0, count - 1);
    carouselTimeSec_ += dtSec;
    deckShake_ = std::max(0.0f, deckShake_ - dtSec * 14.0f);
    castRecoil_ = std::max(0.0f, castRecoil_ - dtSec * 4.5f);
    focusedCard_ = std::max(0, std::min(maxIdx, focusedCard_));
    carouselScroll_.target = std::max(0.0f, std::min(static_cast<float>(maxIdx), carouselScroll_.target));

    if (prevBtn_.update(touchDown, tx, ty, dtSec)) {
        carouselScroll_.target = static_cast<float>(std::max(0, focusedCard_ - 1));
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }
    if (nextBtn_.update(touchDown, tx, ty, dtSec)) {
        carouselScroll_.target = static_cast<float>(std::min(maxIdx, focusedCard_ + 1));
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    }

    const bool inDeckArea = (tx >= 32 && tx < 288 && ty >= 34 && ty < 176);
    if (touchDown) {
        if (!draggingCarousel_ && inDeckArea) {
            draggingCarousel_ = true;
            dragMoved_ = false;
            dragStartX_ = dragLastX_ = tx;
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
        }
    } else if (draggingCarousel_) {
        draggingCarousel_ = false;
        if (dragMoved_) {
            const float proj = carouselScroll_.value + dragVelIdx_ * 0.12f;
            const int snap = std::max(0, std::min(maxIdx, static_cast<int>(std::lround(proj))));
            carouselScroll_.target = static_cast<float>(snap);
            carouselScroll_.velocity = dragVelIdx_ * 0.35f;
        } else if (count > 0) {
            if (std::abs(tx - 160) <= 46) {
                castFocusedCard(state, world, boss, bus, rng);
            } else {
                const float clickF = carouselScroll_.value + static_cast<float>(tx - 160) / kCardStepX;
                const int clicked = std::max(0, std::min(maxIdx, static_cast<int>(std::lround(clickF))));
                carouselScroll_.target = static_cast<float>(clicked);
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

void DeckUi::updateInRun(bool touchDown, int tx, int ty, float dtSec,
                         core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, cfg::TuningConfig& tuning,
                         core::EventBus& bus, core::Rng& rng, DeckActions& act) {
    const core::RunPhase ph = state.phase();
    const bool placing = state.isPlacingSocketPiece();
    if (ph != lastPhase_ || placing != lastPlacingSocket_) {
        lastPhase_ = ph;
        lastPlacingSocket_ = placing;
        waitTouchRelease_ = true;
        return;
    }

    if (placing) {
        for (int i = 0; i < cfg::kMaxSockets; ++i) {
            if (socketBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.placePendingSocketPiece(i, world, bus, rng);
                return;
            }
        }
        if (cancelSocketBtn_.update(touchDown, tx, ty, dtSec)) state.cancelPendingSocketPiece(bus);
        return;
    }

    if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
        updateCarousel(touchDown, tx, ty, dtSec, state, world, boss, bus, rng);
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            tuning.showWireframes = !tuning.showWireframes;
            syncWireLabel(tuning.showWireframes);
            act.toggleWire = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (setIconBtn_.update(touchDown, tx, ty, dtSec)) {
            settingsReturn_ = AppScreen::InRun;
            enterScreen(AppScreen::Settings);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            act.openDev = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    if (ph == core::RunPhase::StarterPick) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickStarterOption(i, world, bus, rng);
                return;
            }
        }
        return;
    }

    if (ph == core::RunPhase::LevelUpDraft) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.buyDraftOption(i, world, bus, rng);
                return;
            }
        }
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 182.0f; secondaryBtn_.w = 132.0f; secondaryBtn_.h = 38.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) state.rerollDraftOffers(bus, rng);
        primaryBtn_.x = 154.0f; primaryBtn_.y = 182.0f; primaryBtn_.w = 152.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) state.finishDraftAndLaunch(world, bus, rng);
        return;
    }

    if (ph == core::RunPhase::BetweenShop) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.buyShopOption(i, bus);
                return;
            }
        }
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 182.0f; secondaryBtn_.w = 140.0f; secondaryBtn_.h = 38.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) state.buyShopBonusUpgrade(bus);
        primaryBtn_.x = 166.0f; primaryBtn_.y = 182.0f; primaryBtn_.w = 140.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) state.enterBoardRoulette(bus, rng);
        return;
    }

    if (ph == core::RunPhase::BoardRoulette) {
        for (int i = 0; i < 2; ++i) {
            if (rouletteBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickRouletteOption(i, world, bus, rng);
                return;
            }
        }
        primaryBtn_.x = 34.0f; primaryBtn_.y = 182.0f; primaryBtn_.w = 252.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) state.spinFreeRoulette(world, bus, rng);
        return;
    }

    if (ph == core::RunPhase::RunSummary) {
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 184.0f; secondaryBtn_.w = 142.0f; secondaryBtn_.h = 36.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
            boss.reset();
            world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        primaryBtn_.x = 164.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 36.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
            startNewRunFlow(state, world, boss, rng);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    }
}

void DeckUi::drawPlayDeck(const GfxEngine& gfx, const PixelFont& font,
                          const core::GameState& state, const core::UserSettings& settings) const {
    const auto& r = state.run();
    const auto syn = state.synergies();
    const float shAmp = (settings.shakeScale > 0.01f) ? (deckShake_ * settings.shakeScale) : 0.0f;
    const float sxOff = std::sin(carouselTimeSec_ * 57.0f) * shAmp;
    const float syOff = std::cos(carouselTimeSec_ * 71.0f) * shAmp * 0.65f;

    font.draw(state.statusLine(), 160.0f, 10.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 21.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f,
               "KIN:%d SWM:%d VLT:%d GRD:%d  SHD:%d/3",
               syn.kinetic, syn.swarm, syn.volt, syn.greed, state.cardShards());

    const int count = std::max(0, std::min(static_cast<int>(r.handCardCount), data::kMaxHandCards));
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

        const float dist = static_cast<float>(i) - carouselScroll_.value;
        const float lift = core::clamp01(cardFocus_[i].value);
        const float floatY = std::sin(carouselTimeSec_ * 2.6f + static_cast<float>(i) * 1.15f) * 2.5f;
        const float rockRad = std::sin(carouselTimeSec_ * 2.1f + static_cast<float>(i) * 1.35f) * 0.035f;
        const bool isFocused = (i == focusedCard_);
        const float recoilBoost = isFocused ? (0.12f * castRecoil_) : 0.0f;
        const float sc = core::lerp(0.86f, 1.08f, lift) + recoilBoost;

        const float cx = 160.0f + dist * kCardStepX + sxOff;
        const float cy = 108.0f + floatY - 16.0f * lift + syOff;
        if (cx < -30.0f || cx > 350.0f) continue;

        const float ch = state.handCharge01(i);
        const bool ready = (ch >= 0.999f);
        const u32 col = colorForArch(def->archetype);
        const float depth = 0.36f + static_cast<float>(k) * 0.06f;
        const size_t artIdx = cardArtForDef(*def);

        if (isFocused) {
            gfx.drawSpriteCentered(artIdx, cx, cy, depth - 0.005f, sc * 1.07f, sc * 1.07f, rockRad,
                                   ready ? pal::kGoldHi : col, 1.0f);
        }
        gfx.drawSpriteCentered(artIdx, cx, cy, depth, sc, sc, rockRad,
                               ready ? 0xFFFFFFFFu : pal::kBgDeep, ready ? 0.0f : 0.48f);

        font.draw(def->cardTag, cx, cy + 16.0f * sc, 1, ready ? pal::kWhiteHi : pal::kSteelLight,
                  TextAlign::Center, depth + 0.02f);
        font.drawf(cx, cy + 28.0f * sc, 1, ready ? (isFocused ? pal::kGoldHi : col) : pal::kSteelMid,
                   TextAlign::Center, depth + 0.02f, ready ? "READY!" : "%d%%", static_cast<int>(ch * 100.0f));
        drawChargeBar(gfx, cx - 34.0f * sc, cy + 40.0f * sc, 68.0f * sc, 7.0f, ch,
                      ready ? col : pal::kSteelMid, pal::kBgDeep, depth + 0.03f);
    }

    if (focusedCard_ >= 0 && focusedCard_ < count) {
        if (const auto* fdef = data::findItemById(r.handCardIds[focusedCard_])) {
            font.drawf(160.0f, 169.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f,
                       "%d/%d: %s", focusedCard_ + 1, count, fdef->shortDesc);
        }
    }

    prevBtn_.draw(gfx, font, 0.80f);
    nextBtn_.draw(gfx, font, 0.80f);
    wireBtn_.draw(gfx, font, 0.70f);
    setIconBtn_.draw(gfx, font, 0.70f);
    devBtn_.draw(gfx, font, 0.70f);
}

} // namespace plat
