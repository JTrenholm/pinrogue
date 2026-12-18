#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cstdio>

#include "data/assets_dims.h"
#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

u32 colorForArch(data::Archetype arch) {
    switch (arch) {
        case data::Archetype::Volt:    return pal::kCyanBright;
        case data::Archetype::Swarm:   return pal::kVioletBright;
        case data::Archetype::Kinetic: return pal::kAmber;
        case data::Archetype::Greed:   return pal::kGoldHi;
        default:                       return pal::kSteelLight;
    }
}

} // namespace

void DeckUi::init(bool showWireframes) {
    const float cardXs[kVisibleCards] = {14.0f, 116.0f, 218.0f};
    for (int i = 0; i < kVisibleCards; ++i) {
        cardBtns_[i].init(cardXs[i], 32.0f, static_cast<float>(asset_dims::kCardVoltW),
                          static_cast<float>(asset_dims::kCardVoltH), "", 0, 1, pal::kWhiteHi);
        offerBtns_[i].init(cardXs[i], 46.0f, 88.0f, 122.0f, "", sprites_panel_9slice_idx, 1, pal::kWhiteHi);
    }
    prevPageBtn_.init(10.0f, 6.0f, 24.0f, 18.0f, "<", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    nextPageBtn_.init(286.0f, 6.0f, 24.0f, 18.0f, ">", sprites_panel_9slice_idx, 1, pal::kCyanHi);

    wireBtn_.init(14.0f, 182.0f, 92.0f, 38.0f, "WIRE", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    midActionBtn_.init(114.0f, 182.0f, 92.0f, 38.0f, "BOSS", sprites_panel_9slice_idx, 1, pal::kCrimsonHi);
    devBtn_.init(214.0f, 182.0f, 92.0f, 38.0f, "DEV", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    devBtn_.pressedTint = pal::kAmber;

    primaryBottomBtn_.init(34.0f, 182.0f, 252.0f, 38.0f, "CONTINUE", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    secondaryBottomBtn_.init(14.0f, 182.0f, 140.0f, 38.0f, "+6 DMG (25C)", sprites_panel_9slice_idx, 1, pal::kAmber);

    rouletteBtns_[0].init(14.0f, 50.0f, 140.0f, 118.0f, "", sprites_panel_9slice_idx, 1, pal::kCyanHi);
    rouletteBtns_[1].init(166.0f, 50.0f, 140.0f, 118.0f, "", sprites_panel_9slice_idx, 1, pal::kAmber);

    static constexpr float kSockRects[cfg::kMaxSockets][4] = {
        { 22.0f,  40.0f, 104.0f, 42.0f },
        { 194.0f, 40.0f, 104.0f, 42.0f },
        { 14.0f,  90.0f,  92.0f, 42.0f },
        { 114.0f, 90.0f,  92.0f, 42.0f },
        { 214.0f, 90.0f,  92.0f, 42.0f },
        { 104.0f, 140.0f, 112.0f, 42.0f }
    };
    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        socketBtns_[i].init(kSockRects[i][0], kSockRects[i][1], kSockRects[i][2], kSockRects[i][3],
                            "", sprites_panel_gold_9slice_idx, 1, pal::kGoldHi);
    }
    cancelSocketBtn_.init(60.0f, 190.0f, 200.0f, 34.0f, "CANCEL (REFUND)",
                          sprites_panel_9slice_idx, 1, pal::kCrimsonHi);

    page_ = 0;
    lastPhase_ = core::RunPhase::None;
    lastPlacingSocket_ = false;
    waitTouchRelease_ = false;
    syncWireLabel(showWireframes);
}

void DeckUi::syncWireLabel(bool showWireframes) {
    wireBtn_.label = showWireframes ? "WIRE*" : "WIRE";
    wireBtn_.panelSpriteIdx = showWireframes ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    wireBtn_.labelColor = showWireframes ? pal::kGoldHi : pal::kCyanHi;
}

void DeckUi::notifyPhaseChanged() {
    waitTouchRelease_ = true;
}

DeckActions DeckUi::update(bool touchDown, int tx, int ty, float dtSec,
                           core::GameState& state, core::PinballWorld& world,
                           core::BossSystem& boss, cfg::TuningConfig& tuning,
                           core::EventBus& bus, core::Rng& rng) {
    DeckActions act{};
    const core::RunPhase ph = state.phase();
    const bool placing = state.isPlacingSocketPiece();
    if (ph != lastPhase_ || placing != lastPlacingSocket_) {
        lastPhase_ = ph;
        lastPlacingSocket_ = placing;
        waitTouchRelease_ = true;
    }
    if (waitTouchRelease_) {
        if (!touchDown) waitTouchRelease_ = false;
        return act;
    }

    if (placing) {
        for (int i = 0; i < cfg::kMaxSockets; ++i) {
            if (socketBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.placePendingSocketPiece(i, world, bus, rng);
                return act;
            }
        }
        if (cancelSocketBtn_.update(touchDown, tx, ty, dtSec)) {
            state.cancelPendingSocketPiece(bus);
        }
        return act;
    }

    if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
        midActionBtn_.label = (ph == core::RunPhase::BossBattle) ? "BALL" : "BOSS";
        midActionBtn_.labelColor = (ph == core::RunPhase::BossBattle) ? pal::kWhiteHi : pal::kCrimsonHi;

        if (prevPageBtn_.update(touchDown, tx, ty, dtSec)) {
            page_ = (page_ + 1) % 2;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (nextPageBtn_.update(touchDown, tx, ty, dtSec)) {
            page_ = (page_ + 1) % 2;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        const int base = page_ * kVisibleCards;
        for (int i = 0; i < kVisibleCards; ++i) {
            if (cardBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.castHandCard(base + i, world, boss, bus, rng);
            }
        }
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            tuning.showWireframes = !tuning.showWireframes;
            syncWireLabel(tuning.showWireframes);
            act.toggleWire = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (midActionBtn_.update(touchDown, tx, ty, dtSec)) {
            if (ph == core::RunPhase::PrepBalls) {
                act.jumpBoss = true;
            } else {
                world.clearBalls();
                world.spawnBallInShooter(state.primaryBallType());
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
        }
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            act.openDev = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return act;
    }

    if (ph == core::RunPhase::StarterPick) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickStarterOption(i, world, bus, rng);
                break;
            }
        }
        return act;
    }

    if (ph == core::RunPhase::LevelUpDraft) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.buyDraftOption(i, world, bus, rng);
                return act;
            }
        }
        secondaryBottomBtn_.x = 14.0f;
        secondaryBottomBtn_.w = 132.0f;
        secondaryBottomBtn_.label = "REROLL (15C)";
        secondaryBottomBtn_.labelColor = (state.run().coins >= 15) ? pal::kGoldHi : pal::kSteelMid;
        if (secondaryBottomBtn_.update(touchDown, tx, ty, dtSec)) {
            state.rerollDraftOffers(bus, rng);
        }
        primaryBottomBtn_.x = 154.0f;
        primaryBottomBtn_.w = 152.0f;
        primaryBottomBtn_.label = "SKIP / LAUNCH";
        if (primaryBottomBtn_.update(touchDown, tx, ty, dtSec)) {
            state.finishDraftAndLaunch(world, bus, rng);
        }
        return act;
    }

    if (ph == core::RunPhase::BetweenShop) {
        for (int i = 0; i < 3; ++i) {
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.buyShopOption(i, bus);
                return act;
            }
        }
        secondaryBottomBtn_.x = 14.0f;
        secondaryBottomBtn_.w = 140.0f;
        secondaryBottomBtn_.label = "+6 DMG (25C)";
        secondaryBottomBtn_.labelColor = pal::kAmber;
        if (secondaryBottomBtn_.update(touchDown, tx, ty, dtSec)) {
            state.buyShopBonusUpgrade(bus);
        }
        primaryBottomBtn_.x = 166.0f;
        primaryBottomBtn_.w = 140.0f;
        primaryBottomBtn_.label = "NEXT: ROULETTE";
        if (primaryBottomBtn_.update(touchDown, tx, ty, dtSec)) {
            state.enterBoardRoulette(bus, rng);
        }
        return act;
    }

    if (ph == core::RunPhase::BoardRoulette) {
        for (int i = 0; i < 2; ++i) {
            if (rouletteBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickRouletteOption(i, world, bus, rng);
                break;
            }
        }
        primaryBottomBtn_.x = 34.0f;
        primaryBottomBtn_.w = 252.0f;
        primaryBottomBtn_.label = "FREE RANDOM SPIN!";
        if (primaryBottomBtn_.update(touchDown, tx, ty, dtSec)) {
            state.spinFreeRoulette(world, bus, rng);
        }
        return act;
    }

    if (ph == core::RunPhase::RunSummary) {
        primaryBottomBtn_.x = 34.0f;
        primaryBottomBtn_.w = 252.0f;
        primaryBottomBtn_.label = "NEW RUN / RETRY";
        if (primaryBottomBtn_.update(touchDown, tx, ty, dtSec)) {
            act.startNewRun = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    }
    return act;
}

void DeckUi::drawPlayDeck(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state) const {
    const auto& r = state.run();
    const auto syn = state.synergies();
    prevPageBtn_.draw(gfx, font, 0.60f);
    nextPageBtn_.draw(gfx, font, 0.60f);
    font.draw(state.statusLine(), 160.0f, 11.0f, 1, pal::kGoldHi, TextAlign::Center, 0.85f);
    font.drawf(160.0f, 22.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f,
               "KIN:%d SWM:%d VLT:%d GRD:%d  SHD:%d/3",
               syn.kinetic, syn.swarm, syn.volt, syn.greed, state.cardShards());

    const int base = page_ * kVisibleCards;
    for (int i = 0; i < kVisibleCards; ++i) {
        const int idx = base + i;
        const TouchButton& b = cardBtns_[i];
        const float cx = b.x + b.w * 0.5f;
        const float cy = b.y + b.h * 0.5f;
        if (idx >= r.handCardCount || r.handCardIds[idx] == 0) {
            drawNineSlice(gfx, sprites_panel_9slice_idx, b.x, b.y, b.w, b.h, 8, 0.45f);
            font.draw("EMPTY", cx, b.y + 42.0f, 1, pal::kSteelMid, TextAlign::Center, 0.85f);
            font.drawf(cx, b.y + 56.0f, 1, pal::kSteelLight, TextAlign::Center, 0.85f, "SLOT %d", idx + 1);
            drawChargeBar(gfx, b.x + 4.0f, 154.0f, b.w - 8.0f, 10.0f, 0.0f,
                          pal::kSteelMid, pal::kBgDeep, 0.65f);
            continue;
        }
        const data::ItemDef* def = data::findItemById(r.handCardIds[idx]);
        if (!def) continue;
        const float ch = state.handCharge01(idx);
        const bool ready = (ch >= 0.999f);
        const u32 col = colorForArch(def->archetype);
        const float sc = std::max(0.85f, std::min(1.12f, b.scaleSpring.value));
        const bool active = ready && b.pressed && b.hovered;

        size_t frameIdx = sprites_card_volt_idx;
        if (def->id == 2 || def->archetype == data::Archetype::Swarm) frameIdx = sprites_card_split_idx;
        else if (def->id == 3 || def->archetype == data::Archetype::Kinetic || def->archetype == data::Archetype::Greed) {
            frameIdx = sprites_card_magnet_idx;
        }

        gfx.drawSpriteCentered(frameIdx, cx, cy, 0.45f, sc, sc, 0.0f,
                               ready ? (active ? col : 0xFFFFFFFFu) : pal::kBgDeep,
                               ready ? (active ? 0.22f : 0.0f) : 0.55f);
        font.draw(def->cardTag, cx, b.y + 78.0f, 1, ready ? pal::kWhiteHi : pal::kSteelLight,
                  TextAlign::Center, 0.85f);
        font.drawf(cx, b.y + 92.0f, 1, ready ? col : pal::kSteelMid, TextAlign::Center, 0.85f,
                   ready ? "READY!" : "%d%%", static_cast<int>(ch * 100.0f));
        font.draw(def->name, cx, 142.0f, 1, ready ? pal::kGoldHi : pal::kSteelLight,
                  TextAlign::Center, 0.85f);
        drawChargeBar(gfx, b.x + 4.0f, 154.0f, b.w - 8.0f, 10.0f, ch,
                      ready ? col : pal::kSteelMid, pal::kBgDeep, 0.65f);
    }

    font.drawf(160.0f, 167.0f, 1, pal::kCyanHi, TextAlign::Center, 0.85f,
               "HAND %d/%d  PG %d/2", static_cast<int>(r.handCardCount), data::kMaxHandCards, page_ + 1);
    wireBtn_.draw(gfx, font, 0.60f);
    midActionBtn_.draw(gfx, font, 0.60f);
    devBtn_.draw(gfx, font, 0.60f);
}

} // namespace plat
