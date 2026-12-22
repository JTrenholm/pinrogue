#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "data/constants.h"
#include "sprites.h"

namespace plat {
namespace {

void drawRunBox(const GfxEngine& gfx, const PixelFont& font, float x, float y, float w, float h,
                const char* lbl, size_t panelIdx, u32 col) {
    drawNineSlice(gfx, panelIdx, x, y, w, h, 6, 0.50f);
    drawFittedText(font, lbl, x + w * 0.5f, y + (h - 8.0f) * 0.5f, w - 8.0f, 1, col, TextAlign::Center, 0.85f);
}

}

void DeckUi::syncDynamicSockets(const core::PinballWorld& world) {
    const auto& tbl = world.table();
    socketBiomeName_ = tbl.tableName;
    socketMapCount_ = std::max(0, std::min(tbl.socketCount, cfg::kMaxSockets));

    const float playW = std::max(1.0f, tbl.rightPlayfieldXPx - tbl.leftWallXPx);
    const float minY = 64.0f;
    const float maxY = std::max(minY + 40.0f, static_cast<float>(tbl.boardH) - 76.0f);
    constexpr float kMapX = 24.0f, kMapY = 40.0f, kMapW = 272.0f, kMapH = 136.0f;
    constexpr float kBtnW = 58.0f, kBtnH = 26.0f;

    for (int i = 0; i < socketMapCount_; ++i) {
        const float u = std::max(0.05f, std::min(0.95f, (tbl.sockets[i].x - tbl.leftWallXPx) / playW));
        const float v = std::max(0.08f, std::min(0.92f, (tbl.sockets[i].y - minY) / (maxY - minY)));
        socketMapPts_[i] = { kMapX + u * kMapW, kMapY + v * kMapH };
        socketBtns_[i].w = kBtnW;
        socketBtns_[i].h = kBtnH;
        socketBtns_[i].x = std::max(14.0f, std::min(306.0f - kBtnW, socketMapPts_[i].x - kBtnW * 0.5f));
        socketBtns_[i].y = std::max(38.0f, std::min(182.0f - kBtnH, socketMapPts_[i].y - kBtnH * 0.5f));
    }

    for (int pass = 0; pass < 4; ++pass) {
        for (int i = 0; i < socketMapCount_; ++i) {
            for (int j = i + 1; j < socketMapCount_; ++j) {
                const float cix = socketBtns_[i].x + kBtnW * 0.5f, ciy = socketBtns_[i].y + kBtnH * 0.5f;
                const float cjx = socketBtns_[j].x + kBtnW * 0.5f, cjy = socketBtns_[j].y + kBtnH * 0.5f;
                const float ox = (kBtnW + 3.0f) - std::fabs(cjx - cix);
                const float oy = (kBtnH + 3.0f) - std::fabs(cjy - ciy);
                if (ox > 0.0f && oy > 0.0f) {
                    if (ox < oy) {
                        const float push = (cjx >= cix ? 0.5f : -0.5f) * ox;
                        socketBtns_[i].x -= push; socketBtns_[j].x += push;
                    } else {
                        const float push = (cjy >= ciy ? 0.5f : -0.5f) * oy;
                        socketBtns_[i].y -= push; socketBtns_[j].y += push;
                    }
                    socketBtns_[i].x = std::max(14.0f, std::min(306.0f - kBtnW, socketBtns_[i].x));
                    socketBtns_[i].y = std::max(38.0f, std::min(182.0f - kBtnH, socketBtns_[i].y));
                    socketBtns_[j].x = std::max(14.0f, std::min(306.0f - kBtnW, socketBtns_[j].x));
                    socketBtns_[j].y = std::max(38.0f, std::min(182.0f - kBtnH, socketBtns_[j].y));
                }
            }
        }
    }
}

void DeckUi::updateInRun(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                         core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, cfg::TuningConfig& tuning,
                         core::EventBus& bus, core::Rng& rng, DeckActions& act) {
    const core::RunPhase ph = state.phase();
    const bool boardIntro = state.isBoardIntroActive();
    const bool forgeOverlay = !boardIntro && state.isForgeActive();
    const bool sockOverlay = !boardIntro && !forgeOverlay && state.isSocketOverlayActive();
    const bool fpOver = state.isFreePlayGameOver();
    if (ph != lastPhase_ || boardIntro != lastBoardIntro_ || forgeOverlay != lastForgeActive_ ||
        sockOverlay != lastPlacingSocket_ || fpOver != lastFreePlayOver_) {
        lastPhase_ = ph; lastBoardIntro_ = boardIntro; lastForgeActive_ = forgeOverlay;
        lastPlacingSocket_ = sockOverlay; lastFreePlayOver_ = fpOver;
        inspectingDeck_ = false; waitTouchRelease_ = true;
        menuCursor_ = (ph == core::RunPhase::RunSummary) ? 2 : 0;
        forgeScroll_ = 0;
        rouletteSpinning_ = false; rouletteSpinTimer_ = 0.0f;
        if (sockOverlay) syncDynamicSockets(world);
        if (ph == core::RunPhase::RunSummary) {
            state.formatActiveSeedCode(summarySeedStr_);
            summaryQrReady_ = encodeQrText(summarySeedStr_, summaryQr_);
            summaryBmpSaved_ = false;
        }
        return;
    }

    if (boardIntro) {
        if (kDown & (KEY_DLEFT | KEY_DRIGHT)) { menuCursor_ ^= 1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        secondaryBtn_.x = 14.0f; secondaryBtn_.y = 184.0f; secondaryBtn_.w = 138.0f; secondaryBtn_.h = 36.0f;
        primaryBtn_.x = 160.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 146.0f; primaryBtn_.h = 36.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_B) || ((kDown & KEY_A) && menuCursor_ == 1)) {
            state.saveLaunchCheckpointToSlot();
            boss.reset(); world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            return;
        }
        if (primaryBtn_.update(touchDown, tx, ty, dtSec) || ((kDown & KEY_A) && menuCursor_ == 0)) {
            state.dismissBoardIntro(bus);
            return;
        }
        return;
    }

    if (forgeOverlay) {
        updateForgeOverlay(touchDown, tx, ty, dtSec, kDown, state, bus);
        return;
    }

    if (sockOverlay) {
        syncDynamicSockets(world);
        const bool reloc = state.isRelocatingSockets();
        const int n = std::max(1, socketMapCount_);
        const int total = reloc ? (n + 2) : (n + 1);
        menuCursor_ = std::max(0, std::min(total - 1, menuCursor_));
        if (kDown & KEY_B) {
            if (reloc) state.finishRelocateSockets(bus);
            else state.cancelPendingSocketPiece(bus);
            return;
        }
        if (reloc && (kDown & KEY_X)) {
            state.deleteRelocateSocket(menuCursor_, bus);
            return;
        }
        if (kDown & (KEY_DLEFT | KEY_DUP)) {
            menuCursor_ = (menuCursor_ + total - 1) % total;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        } else if (kDown & (KEY_DRIGHT | KEY_DDOWN)) {
            menuCursor_ = (menuCursor_ + 1) % total;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        }
        if (kDown & KEY_A) {
            if (menuCursor_ < n) {
                if (reloc) state.selectRelocateSocket(menuCursor_, world, bus);
                else state.placePendingSocketPiece(menuCursor_, world, boss, bus, rng);
            } else if (reloc && menuCursor_ == n) {
                state.deleteRelocateSocket(state.relocateSelectedSocket(), bus);
            } else if (reloc) {
                state.finishRelocateSockets(bus);
            } else {
                state.cancelPendingSocketPiece(bus);
            }
            return;
        }
        for (int i = 0; i < n; ++i) {
            if (socketBtns_[i].update(touchDown, tx, ty, dtSec)) {
                menuCursor_ = i;
                if (reloc) state.selectRelocateSocket(i, world, bus);
                else state.placePendingSocketPiece(i, world, boss, bus, rng);
                return;
            }
        }
        if (reloc) {
            secondaryBtn_.x = 14.0f; secondaryBtn_.y = 190.0f; secondaryBtn_.w = 138.0f; secondaryBtn_.h = 34.0f;
            primaryBtn_.x = 160.0f; primaryBtn_.y = 190.0f; primaryBtn_.w = 146.0f; primaryBtn_.h = 34.0f;
            if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) state.deleteRelocateSocket(menuCursor_, bus);
            else if (primaryBtn_.update(touchDown, tx, ty, dtSec)) state.finishRelocateSockets(bus);
        } else if (cancelSocketBtn_.update(touchDown, tx, ty, dtSec)) {
            state.cancelPendingSocketPiece(bus);
        }
        return;
    }

    if (state.isFreePlay()) {
        if (state.isFreePlayGameOver()) {
            menuCursor_ &= 1;
            if (kDown & (KEY_DLEFT | KEY_DRIGHT)) { menuCursor_ ^= 1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
            secondaryBtn_.x = 14.0f; secondaryBtn_.y = 184.0f; secondaryBtn_.w = 142.0f; secondaryBtn_.h = 36.0f;
            primaryBtn_.x = 164.0f; primaryBtn_.y = 184.0f; primaryBtn_.w = 142.0f; primaryBtn_.h = 36.0f;
            if (secondaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_B) || ((kDown & KEY_A) && menuCursor_ == 1)) {
                if (builderTestMode_) {
                    returnToBuilderFromTest(state, world, boss, bus);
                } else {
                    state.exitFreePlay(); boss.reset(); world.reset();
                    freePlayScrollY_ = 0.0f; enterScreen(AppScreen::FreePlay);
                    bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
                }
            } else if (primaryBtn_.update(touchDown, tx, ty, dtSec) || ((kDown & KEY_A) && menuCursor_ == 0)) {
                if (state.isCustomFreePlay()) {
                    startCustomFreePlayFlow(builderSpec_, builderTestMode_, state, world, boss, rng);
                } else {
                    startFreePlayFlow(static_cast<data::BiomeId>(state.run().currentBiomeId), state, world, boss, rng);
                }
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            return;
        }
        (void)tuning;
        wireBtn_.x = 14.0f;  wireBtn_.y = 186.0f;  wireBtn_.w = 92.0f;  wireBtn_.h = 34.0f;
        pauseBtn_.x = 114.0f; pauseBtn_.y = 186.0f; pauseBtn_.w = 92.0f; pauseBtn_.h = 34.0f;
        devBtn_.x = 214.0f;  devBtn_.y = 186.0f;  devBtn_.w = 92.0f;  devBtn_.h = 34.0f;
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            act.toggleCam = true; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (pauseBtn_.update(touchDown, tx, ty, dtSec)) { togglePause(state, bus); return; }
        if (devBtn_.update(touchDown, tx, ty, dtSec)) {
            state.exitFreePlay(); boss.reset(); world.reset();
            freePlayScrollY_ = 0.0f; enterScreen(AppScreen::FreePlay);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
        (void)tuning;
        const bool canCastNow = !state.isInBonusRoom() && !world.hasBallInShooter() && world.inPlayfieldBallCount() > 0;
        updateCarousel(touchDown, tx, ty, dtSec, state, world, boss, bus, rng, canCastNow);
        wireBtn_.x = 14.0f;  wireBtn_.y = 186.0f;  wireBtn_.w = 142.0f; wireBtn_.h = 34.0f;
        pauseBtn_.x = 164.0f; pauseBtn_.y = 186.0f; pauseBtn_.w = 142.0f; pauseBtn_.h = 34.0f;
        if (wireBtn_.update(touchDown, tx, ty, dtSec)) {
            act.toggleCam = true; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (!state.isInBonusRoom() && pauseBtn_.update(touchDown, tx, ty, dtSec)) { togglePause(state, bus); return; }
        return;
    }

    if (ph == core::RunPhase::StarterPick) {
        menuCursor_ = std::max(0, std::min(2, menuCursor_));
        if (kDown & KEY_DLEFT)  { menuCursor_ = (menuCursor_ + 2) % 3; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        if (kDown & KEY_DRIGHT) { menuCursor_ = (menuCursor_ + 1) % 3; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        if (kDown & KEY_A) { state.pickStarterOption(menuCursor_, world, bus, rng); return; }
        for (int i = 0; i < 3; ++i) {
            offerBtns_[i].x = 14.0f + static_cast<float>(i) * 102.0f;
            offerBtns_[i].y = 40.0f; offerBtns_[i].w = 88.0f; offerBtns_[i].h = 110.0f;
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                menuCursor_ = i;
                state.pickStarterOption(i, world, bus, rng); return;
            }
        }
        return;
    }

    if (ph == core::RunPhase::LevelUpDraft || ph == core::RunPhase::BetweenShop) {
        const bool isDraft = (ph == core::RunPhase::LevelUpDraft);
        if (inspectingDeck_) {
            if (kDown & KEY_DLEFT) scrollCarousel(-1, state, bus);
            if (kDown & KEY_DRIGHT) scrollCarousel(1, state, bus);
            updateCarousel(touchDown, tx, ty, dtSec, state, world, boss, bus, rng, false);
            primaryBtn_.x = 34.0f; primaryBtn_.y = 186.0f; primaryBtn_.w = 252.0f; primaryBtn_.h = 34.0f;
            if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & (KEY_B | KEY_Y | KEY_A))) {
                inspectingDeck_ = false; waitTouchRelease_ = true;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            return;
        }
        if (isDraft) { deckPeekBtn_.x = 222.0f; deckPeekBtn_.y = 8.0f; deckPeekBtn_.w = 84.0f; deckPeekBtn_.h = 24.0f; }
        else         { deckPeekBtn_.x = 232.0f; deckPeekBtn_.y = 8.0f; deckPeekBtn_.w = 76.0f; deckPeekBtn_.h = 18.0f; }
        if (deckPeekBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_Y)) {
            inspectingDeck_ = true; waitTouchRelease_ = true;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }

        if (isDraft) {

            menuCursor_ = std::max(0, std::min(4, menuCursor_));
            if (kDown & KEY_DLEFT) {
                menuCursor_ = (menuCursor_ < 3) ? ((menuCursor_ + 2) % 3) : ((menuCursor_ == 3) ? 4 : 3);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            } else if (kDown & KEY_DRIGHT) {
                menuCursor_ = (menuCursor_ < 3) ? ((menuCursor_ + 1) % 3) : ((menuCursor_ == 3) ? 4 : 3);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            } else if (kDown & (KEY_DUP | KEY_DDOWN)) {
                menuCursor_ = (menuCursor_ < 3) ? ((menuCursor_ == 0) ? 3 : 4) : ((menuCursor_ == 3) ? 0 : 2);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            }
            if (kDown & KEY_B) { state.finishDraftAndLaunch(world, boss, bus, rng); return; }
            if (kDown & KEY_A) {
                if (menuCursor_ < 3) state.buyDraftOption(menuCursor_, world, boss, bus, rng);
                else if (menuCursor_ == 3) state.rerollDraftOffers(bus, rng);
                else state.finishDraftAndLaunch(world, boss, bus, rng);
                return;
            }
        } else {

            menuCursor_ = std::max(0, std::min(8, menuCursor_));
            if (kDown & KEY_DLEFT) {
                if (menuCursor_ < 4) menuCursor_ = (menuCursor_ + 3) % 4;
                else if (menuCursor_ < 7) menuCursor_ = 4 + ((menuCursor_ - 4 + 2) % 3);
                else menuCursor_ = (menuCursor_ == 7) ? 8 : 7;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            } else if (kDown & KEY_DRIGHT) {
                if (menuCursor_ < 4) menuCursor_ = (menuCursor_ + 1) % 4;
                else if (menuCursor_ < 7) menuCursor_ = 4 + ((menuCursor_ - 4 + 1) % 3);
                else menuCursor_ = (menuCursor_ == 7) ? 8 : 7;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            } else if (kDown & KEY_DDOWN) {
                if (menuCursor_ < 4) menuCursor_ = (menuCursor_ == 0) ? 4 : ((menuCursor_ <= 2) ? 5 : 6);
                else if (menuCursor_ < 7) menuCursor_ = (menuCursor_ == 4) ? 7 : 8;
                else menuCursor_ = (menuCursor_ == 7) ? 0 : 3;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            } else if (kDown & KEY_DUP) {
                if (menuCursor_ < 4) menuCursor_ = (menuCursor_ < 2) ? 7 : 8;
                else if (menuCursor_ < 7) menuCursor_ = (menuCursor_ == 4) ? 0 : ((menuCursor_ == 5) ? 1 : 3);
                else menuCursor_ = (menuCursor_ == 7) ? 4 : 6;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
            }
            if (kDown & KEY_B) { menuCursor_ = 8; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
            if (kDown & KEY_A) {
                if (menuCursor_ < 4) state.buyShopOption(menuCursor_, bus);
                else if (menuCursor_ == 4) state.rerollShopOffers(bus, rng);
                else if (menuCursor_ == 5) state.buyShopHullPatch(bus);
                else if (menuCursor_ == 6) state.buyShopKickbackUpgrade(bus);
                else if (menuCursor_ == 7) state.buyShopBonusUpgrade(bus);
                else state.enterBoardRoulette(bus, rng);
                return;
            }
        }

        const int nOffers = isDraft ? 3 : 4;
        for (int i = 0; i < nOffers; ++i) {
            if (isDraft) {
                offerBtns_[i].x = 14.0f + static_cast<float>(i) * 102.0f;
                offerBtns_[i].y = 38.0f; offerBtns_[i].w = 88.0f; offerBtns_[i].h = 108.0f;
            } else {
                offerBtns_[i].x = 10.0f + static_cast<float>(i) * 76.0f;
                offerBtns_[i].y = 44.0f; offerBtns_[i].w = 72.0f; offerBtns_[i].h = 90.0f;
            }
            if (offerBtns_[i].update(touchDown, tx, ty, dtSec)) {
                menuCursor_ = i;
                if (isDraft) state.buyDraftOption(i, world, boss, bus, rng);
                else state.buyShopOption(i, bus);
                return;
            }
        }
        if (!isDraft) {
            for (int u = 0; u < 3; ++u) {
                shopUtilBtns_[u].x = 10.0f + static_cast<float>(u) * 102.0f;
                shopUtilBtns_[u].y = 156.0f; shopUtilBtns_[u].w = 96.0f; shopUtilBtns_[u].h = 26.0f;
                if (shopUtilBtns_[u].update(touchDown, tx, ty, dtSec)) {
                    menuCursor_ = 4 + u;
                    if (u == 0) state.rerollShopOffers(bus, rng);
                    else if (u == 1) state.buyShopHullPatch(bus);
                    else state.buyShopKickbackUpgrade(bus);
                    return;
                }
            }
        }
        secondaryBtn_.x = isDraft ? 14.0f : 10.0f; secondaryBtn_.y = isDraft ? 182.0f : 187.0f;
        secondaryBtn_.w = isDraft ? 132.0f : 146.0f; secondaryBtn_.h = isDraft ? 38.0f : 34.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (isDraft) state.rerollDraftOffers(bus, rng);
            else state.buyShopBonusUpgrade(bus);
        }
        primaryBtn_.x = isDraft ? 154.0f : 164.0f; primaryBtn_.y = isDraft ? 182.0f : 187.0f;
        primaryBtn_.w = isDraft ? 152.0f : 146.0f; primaryBtn_.h = isDraft ? 38.0f : 34.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (isDraft) state.finishDraftAndLaunch(world, boss, bus, rng);
            else state.enterBoardRoulette(bus, rng);
        }
        return;
    }

    if (ph == core::RunPhase::BoardRoulette) {
        if (rouletteSpinning_) {
            const float prevT = rouletteSpinTimer_;
            rouletteSpinTimer_ += dtSec;
            if (rouletteSpinTimer_ < 1.25f) {
                rouletteTickAccum_ += dtSec;
                const float interval = 0.055f + 0.165f * (rouletteSpinTimer_ / 1.25f);
                if (rouletteTickAccum_ >= interval) {
                    rouletteTickAccum_ = 0.0f;
                    rouletteVisualPick_ ^= 1;
                    bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.85f, rouletteVisualPick_, 0});
                }
            } else {
                rouletteVisualPick_ = rouletteFinalPick_;
                if (prevT < 1.25f) {
                    bus.push({core::EventType::CardCast, 119.0f, 180.0f, 1.1f, rouletteFinalPick_, 5});
                }
                if (rouletteSpinTimer_ >= 1.65f) {
                    rouletteSpinning_ = false;
                    state.applyFreeRoulettePick(rouletteFinalPick_, world, boss, bus);
                }
            }
            return;
        }
        auto beginSpin = [&]() {
            rouletteSpinning_ = true;
            rouletteSpinTimer_ = 0.0f;
            rouletteTickAccum_ = 0.0f;
            rouletteFinalPick_ = rng.chance(0.5f) ? 0 : 1;
            rouletteVisualPick_ = rouletteFinalPick_ ^ 1;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        };
        menuCursor_ = std::max(0, std::min(2, menuCursor_));
        if (kDown & (KEY_DLEFT | KEY_DRIGHT)) {
            if (menuCursor_ < 2) menuCursor_ ^= 1;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        } else if (kDown & (KEY_DUP | KEY_DDOWN)) {
            menuCursor_ = (menuCursor_ < 2) ? 2 : 0;
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0});
        }
        if (kDown & KEY_A) {
            if (menuCursor_ < 2) state.pickRouletteOption(menuCursor_, world, boss, bus, rng);
            else beginSpin();
            return;
        }
        for (int i = 0; i < 2; ++i) {
            if (rouletteBtns_[i].update(touchDown, tx, ty, dtSec)) {
                state.pickRouletteOption(i, world, boss, bus, rng); return;
            }
        }
        primaryBtn_.x = 34.0f; primaryBtn_.y = 182.0f; primaryBtn_.w = 252.0f; primaryBtn_.h = 38.0f;
        if (primaryBtn_.update(touchDown, tx, ty, dtSec)) beginSpin();
        return;
    }

    if (ph == core::RunPhase::RunSummary) {
        menuCursor_ = std::max(0, std::min(2, menuCursor_));
        if (kDown & KEY_DLEFT)  { menuCursor_ = (menuCursor_ + 2) % 3; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        if (kDown & KEY_DRIGHT) { menuCursor_ = (menuCursor_ + 1) % 3; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.8f, 0, 0}); }
        secondaryBtn_.x = 14.0f;  secondaryBtn_.y = 184.0f; secondaryBtn_.w = 90.0f; secondaryBtn_.h = 36.0f;
        devBtn_.x       = 112.0f; devBtn_.y       = 184.0f; devBtn_.w       = 96.0f; devBtn_.h       = 36.0f;
        primaryBtn_.x   = 216.0f; primaryBtn_.y   = 184.0f; primaryBtn_.w   = 90.0f; primaryBtn_.h   = 36.0f;
        if (secondaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_B) || ((kDown & KEY_A) && menuCursor_ == 0)) {
            boss.reset(); world.reset();
            enterScreen(activeSlotIdx_ >= 0 ? AppScreen::MainHub : AppScreen::Title);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        } else if (devBtn_.update(touchDown, tx, ty, dtSec) || ((kDown & KEY_A) && menuCursor_ == 1)) {
            if (summaryQrReady_) {
                char path[72]{};
                std::snprintf(path, sizeof(path), "sdmc:/3ds/pinrogue/exports/%s.bmp", summarySeedStr_);
                char qrSub[48]{};
                const auto& sb = data::getStarterBallDef(static_cast<data::StarterBallId>(state.run().starterBallId));
                std::snprintf(qrSub, sizeof(qrSub), "%s (%s F%d)", summarySeedStr_, sb.name, static_cast<int>(state.run().floorNum));
                summaryBmpSaved_ = exportQrBmp(summaryQr_, path, 4, 4,
                                               state.isDailyMode() ? "PINROGUE DAILY" : "PINROGUE SEED", qrSub);
                char logLbl[40]{};
                std::snprintf(logLbl, sizeof(logLbl), "%s %s F%d",
                              state.isDailyMode() ? "DAILY" : "SEED", sb.name, static_cast<int>(state.run().floorNum));
                saveSeedEntryToSd(summarySeedStr_, logLbl);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, 0, static_cast<uint8_t>(summaryBmpSaved_ ? 5u : 8u)});
            }
        } else if (primaryBtn_.update(touchDown, tx, ty, dtSec) || ((kDown & KEY_A) && menuCursor_ == 2)) {
            if (state.isDailyMode()) {
                startDailyRunFlow(core::currentLocalYmd(), state, world, boss, bus, rng);
            } else {
                startNewRunFlow(state, world, boss, rng);
            }
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
    }
}

void DeckUi::draw(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state,
                  const core::UserSettings& settings, float fadeAlpha) const {
    drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);
    switch (screen_) {
        case AppScreen::Title:      drawTitleScreen(gfx, font); break;
        case AppScreen::NamePicker: drawNamePickerScreen(gfx, font); break;
        case AppScreen::MainHub:    drawMainHubScreen(gfx, font); break;
        case AppScreen::BallSelect: drawBallSelectScreen(gfx, font); break;
        case AppScreen::MetaShop:   drawMetaShopScreen(gfx, font); break;
        case AppScreen::FreePlay:   drawFreePlayScreen(gfx, font); break;
        case AppScreen::Logbook:    drawLogbookScreen(gfx, font); break;
        case AppScreen::Codex:      drawCodexScreen(gfx, font); break;
        case AppScreen::Tutorial:   drawTutorialScreen(gfx, font); break;
        case AppScreen::SeedMenu:   drawSeedMenuScreen(gfx, font); break;
        case AppScreen::TableBuilder: drawTableBuilderScreen(gfx, font); break;
        case AppScreen::QrScanner:    drawQrScannerScreen(gfx, font); break;
        case AppScreen::Settings:   drawSettingsScreen(gfx, font, settings); break;
        case AppScreen::Pause:      drawPauseScreen(gfx, font, state); break;
        case AppScreen::InRun: {
            if (state.isBoardIntroActive()) { drawBoardOverviewScreen(gfx, font, state); break; }
            if (state.isForgeActive()) { drawForgeOverlay(gfx, font, state); break; }
            if (state.isSocketOverlayActive()) { drawSocketBlueprintScreen(gfx, font, state); break; }
            if (state.isFreePlay()) { drawFreePlayDeck(gfx, font, state); break; }
            const core::RunPhase ph = state.phase();
            const auto& r = state.run();
            char sub[48]{};
            if (ph == core::RunPhase::PrepBalls || ph == core::RunPhase::BossBattle) {
                drawPlayDeck(gfx, font, state, settings);
            } else if (ph == core::RunPhase::StarterPick) {
                drawOffersScreen(gfx, font, state, "CHOOSE STARTER BONUS", "PICK 1 STARTER ITEM", false, true);
            } else if (ph == core::RunPhase::LevelUpDraft) {
                if (inspectingDeck_) drawPlayDeck(gfx, font, state, settings, true);
                else {
                    if (state.isPreBossDraft() && state.carryoverBallCount() > 0) {
                        std::snprintf(sub, sizeof(sub), "XP:%d  C:%d  +%d CARRY",
                                      static_cast<int>(r.xp), static_cast<int>(r.coins), state.carryoverBallCount());
                    } else {
                        std::snprintf(sub, sizeof(sub), "XP:%d  C:%d  BALLS:%d",
                                      static_cast<int>(r.xp), static_cast<int>(r.coins), static_cast<int>(r.prepBallsLeft));
                    }
                    drawOffersScreen(gfx, font, state,
                                     state.isPreBossDraft() ? "PRE-BOSS XP DRAFT" : "LEVEL UP DRAFT",
                                     sub, false, false, true);
                    drawRunBox(gfx, font, 14.0f, 182.0f, 132.0f, 38.0f, "REROLL (15C)",
                               (r.coins >= 15) ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx,
                               (r.coins >= 15) ? pal::kGoldHi : pal::kSteelMid);
                    drawRunBox(gfx, font, 154.0f, 182.0f, 152.0f, 38.0f,
                               state.isPreBossDraft() ? "FIGHT BOSS!" : "LAUNCH BALL",
                               sprites_panel_gold_9slice_idx, pal::kGoldHi);
                    if (menuCursor_ == 3) drawFocusOutline(gfx, 14.0f, 182.0f, 132.0f, 38.0f, 0.80f);
                    else if (menuCursor_ == 4) drawFocusOutline(gfx, 154.0f, 182.0f, 152.0f, 38.0f, 0.80f);
                }
            } else if (ph == core::RunPhase::BetweenShop) {
                if (inspectingDeck_) drawPlayDeck(gfx, font, state, settings, true);
                else {
                    std::snprintf(sub, sizeof(sub), "COINS:%d  HULL:%d",
                                  static_cast<int>(r.coins), static_cast<int>(r.bossHullHearts));
                    drawOffersScreen(gfx, font, state, state.shopMerchantTitle(), sub, true, false, true);
                    char rrLbl[24]{}, kbLbl[32]{}, dmgLbl[24]{};
                    const int rrCost = state.shopRerollCost();
                    std::snprintf(rrLbl, sizeof(rrLbl), "REROLL %dC", rrCost);
                    drawRunBox(gfx, font, 10.0f, 156.0f, 96.0f, 26.0f, rrLbl,
                               sprites_panel_9slice_idx, (r.coins >= rrCost) ? pal::kCyanHi : pal::kSteelMid);
                    drawRunBox(gfx, font, 112.0f, 156.0f, 96.0f, 26.0f, "HULL +1 75C",
                               sprites_panel_9slice_idx, (r.coins >= 75) ? pal::kGoldHi : pal::kSteelMid);
                    const int kbCost = state.shopKickbackCost();
                    const bool kbOk = state.canBuyShopKickback() && (r.coins >= kbCost);
                    if (state.canBuyShopKickback()) std::snprintf(kbLbl, sizeof(kbLbl), "KICK%d %dC", state.shopKickbackLevel() + 2, kbCost);
                    else std::snprintf(kbLbl, sizeof(kbLbl), "KICK MAX");
                    drawRunBox(gfx, font, 214.0f, 156.0f, 96.0f, 26.0f, kbLbl,
                               sprites_panel_9slice_idx, kbOk ? pal::kCyanBright : pal::kSteelMid);
                    std::snprintf(dmgLbl, sizeof(dmgLbl), "+6 DMG (%dC)", state.shopDmgCost());
                    drawRunBox(gfx, font, 10.0f, 187.0f, 146.0f, 34.0f, dmgLbl, sprites_panel_9slice_idx, pal::kAmber);
                    drawRunBox(gfx, font, 164.0f, 187.0f, 146.0f, 34.0f, "NEXT: ROULETTE",
                               sprites_panel_gold_9slice_idx, pal::kGoldHi);
                    if (menuCursor_ >= 4 && menuCursor_ <= 6) {
                        drawFocusOutline(gfx, 10.0f + static_cast<float>(menuCursor_ - 4) * 102.0f, 156.0f, 96.0f, 26.0f, 0.80f);
                    } else if (menuCursor_ == 7) {
                        drawFocusOutline(gfx, 10.0f, 187.0f, 146.0f, 34.0f, 0.80f);
                    } else if (menuCursor_ == 8) {
                        drawFocusOutline(gfx, 164.0f, 187.0f, 146.0f, 34.0f, 0.80f);
                    }
                }
            } else if (ph == core::RunPhase::BoardRoulette) drawRouletteScreen(gfx, font, state);
            else if (ph == core::RunPhase::RunSummary) drawSummaryScreen(gfx, font, state);
            break;
        }
    }
    drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                    static_cast<float>(cfg::kBottomScreenHeightPx));
}

}
