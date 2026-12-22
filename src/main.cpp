#include <3ds.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include "core/boss_system.h"
#include "core/config_io.h"
#include "core/event_bus.h"
#include "core/game_state.h"
#include "core/light_show.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/save_system.h"
#include "core/tween.h"
#include "data/constants.h"
#include "data/tables_data.h"
#include "data/tuning.h"
#include "platform_3ds/deck_ui.h"
#include "platform_3ds/dev_menu.h"
#include "platform_3ds/game_renderer.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/sfx_engine.h"
#include "platform_3ds/ui_kit.h"
#include "platform_3ds/vfx_engine.h"

namespace {

void syncLightShowFromBus(const core::EventBus& bus, core::LightShow& lightShow) {
    for (int i = 0; i < bus.size(); ++i) {
        const core::GameEvent& e = bus[i];
        switch (e.type) {
            case core::EventType::BumperHit:
                lightShow.triggerFlash(e.tag ? core::LedColor::Amber : core::LedColor::Cyan, 0.14f);
                break;
            case core::EventType::SlingshotHit:
                lightShow.triggerFlash((e.tag == 2) ? core::LedColor::Cyan : core::LedColor::Amber,
                                       (e.tag == 2) ? 0.20f : 0.12f);
                break;
            case core::EventType::HoleCaptured: {
                const auto hk = static_cast<data::HoleKind>(e.tag);
                const core::LedColor lc = (hk == data::HoleKind::Overcharge || hk == data::HoleKind::Warp)
                    ? core::LedColor::Cyan
                    : ((hk == data::HoleKind::Shop || hk == data::HoleKind::Bounty)
                       ? core::LedColor::Amber : core::LedColor::Violet);
                lightShow.triggerFlash(lc, 0.30f);
                break;
            }
            case core::EventType::CardCast:
                lightShow.triggerFlash((e.tag == 0 || e.tag == 3 || e.tag == 4) ? core::LedColor::Cyan
                    : ((e.tag == 1) ? core::LedColor::Violet : core::LedColor::Amber), 0.22f);
                break;
            case core::EventType::BossDamaged:
                lightShow.triggerFlash(core::LedColor::Crimson, 0.18f);
                break;
            case core::EventType::BossDefeated:
                lightShow.triggerFlash(core::LedColor::Amber, 0.65f);
                break;
            case core::EventType::BarrierShattered:
                lightShow.triggerFlash(core::LedColor::Violet, 0.30f);
                break;
            case core::EventType::BallSaved:
                lightShow.triggerFlash(core::LedColor::Cyan, 0.35f);
                break;
            case core::EventType::BallDrained:
                lightShow.triggerFlash(core::LedColor::Crimson, 0.20f);
                break;
            case core::EventType::NudgeWarn:
                lightShow.triggerFlash(core::LedColor::Amber, 0.16f);
                break;
            case core::EventType::TiltTriggered:
                lightShow.triggerFlash(core::LedColor::Crimson, 0.45f);
                break;
            default:
                break;
        }
    }
}

float nudgeScaleFor(core::NudgeSens sens) {
    if (sens == core::NudgeSens::Low) return 0.65f;
    if (sens == core::NudgeSens::High) return 1.40f;
    return 1.00f;
}

}

extern "C" {
u32 __stacksize__ = 256 * 1024;
}

int main() {
    cfg::TuningConfig tuning = cfg::defaultTuning();
    core::loadTuningConfig(core::kDefaultTuningPath, tuning);

    core::UserSettings settings = core::defaultSettings();
    if (core::loadSettings(core::kSettingsPath, settings)) {
        tuning.sfxEnabled = settings.sfxEnabled;
        tuning.shakeScale = settings.shakeScale;
    }

    plat::GfxEngine gfx;
    if (!gfx.init()) return 1;
    plat::PixelFont font(&gfx);
    plat::SfxEngine sfx;
    const bool sfxReady = sfx.init();
    sfx.setMasterVolume(settings.sfxVolume01);
    plat::VfxEngine vfx;
    vfx.reset();
    plat::GameRenderer renderer;
    renderer.reset();
    renderer.setCameraMode((settings.defaultCameraMode != 0) ? plat::CameraMode::LowerLock
                                                           : plat::CameraMode::Follow);

    plat::DevMenu devMenu;
    devMenu.init();
    auto deckUi = std::make_unique<plat::DeckUi>();
    deckUi->init(tuning.showWireframes, settings);

    auto world = std::make_unique<core::PinballWorld>();
    if (!world->init(data::getArcadeCryptTable(), tuning)) {
        sfx.shutdown();
        gfx.shutdown();
        return 1;
    }

    core::EventBus bus;
    core::Rng rng;
    rng.seed(0xC0DE3300u);
    core::LightShow lightShow;
    core::SmoothCounter xpCounter{};
    core::BossSystem bossSystem;
    bossSystem.reset();
    core::GameState gameState;

    float elapsedSec = 0.0f;
    float prevCpadMag = 0.0f;
    int prevCpadCardDir = 0;
    float diveHold01 = 0.0f;

    while (aptMainLoop()) {
        hidScanInput();
        const u32 kDown = hidKeysDown();
        const u32 kHeld = hidKeysHeld();

        touchPosition touch{};
        const bool touchDown = (kHeld & KEY_TOUCH) != 0;
        if (touchDown) hidTouchRead(&touch);

        circlePosition cpad{};
        hidCircleRead(&cpad);
        const float cpadMag = std::hypot(static_cast<float>(cpad.dx), static_cast<float>(cpad.dy));
        const float dt = cfg::kFixedDtSec;
        elapsedSec += dt;
        bus.clear();

        if (kDown & KEY_START) {
            if (devMenu.isOpen()) {
                devMenu.setOpen(false);
                deckUi->notifyPhaseChanged();
            } else if (deckUi->isBuilderTestPlay()) {
                deckUi->returnToBuilderFromTest(gameState, *world, bossSystem, bus);
            } else if (deckUi->isInRun() || deckUi->screen() == plat::AppScreen::Pause) {
                gameState.flushPendingSave();
                deckUi->togglePause(gameState, bus);
            }
        }

        if (kDown & KEY_SELECT) {
            constexpr u32 kDevChord = KEY_L | KEY_R | KEY_ZL | KEY_ZR;
            if ((kHeld & kDevChord) == kDevChord) {
                devMenu.toggle();
                if (devMenu.isOpen()) devMenu.setCurrentBiome(world->table().biomeId);
                else deckUi->notifyPhaseChanged();
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            } else if (deckUi->isInRun() && !devMenu.isOpen()) {
                renderer.toggleCameraMode();
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
        }

        const bool activePlay = deckUi->isInRun() && gameState.isPlayablePhase() && !devMenu.isOpen() && !gameState.isFloorOverlayActive();
        core::PinballInput input{};
        if (settings.flipperMap == core::FlipperMap::DpadAndFace) {
            input.leftFlipper = (kHeld & (KEY_DLEFT | KEY_L | KEY_ZL)) != 0;
            input.rightFlipper = (kHeld & (KEY_A | KEY_B | KEY_R | KEY_ZR)) != 0;
            if (activePlay && cpadMag >= 95.0f && prevCpadMag < 70.0f) {
                input.nudgeX = static_cast<float>(cpad.dx) / cpadMag;
                input.nudgeY = -static_cast<float>(cpad.dy) / cpadMag;
            }
            prevCpadCardDir = 0;
        } else {
            input.leftFlipper = (kHeld & (KEY_L | KEY_ZL)) != 0;
            input.rightFlipper = (kHeld & (KEY_R | KEY_ZR)) != 0;

            if (activePlay) {
                if (kDown & KEY_DLEFT)       { input.nudgeX = -1.0f; input.nudgeY = -0.22f; }
                else if (kDown & KEY_DRIGHT) { input.nudgeX =  1.0f; input.nudgeY = -0.22f; }
                else if (kDown & KEY_DUP)    { input.nudgeX =  0.0f; input.nudgeY = -1.00f; }

                if (!gameState.isFreePlay()) {
                    const int cdx = static_cast<int>(cpad.dx);
                    if (cdx <= -75 && prevCpadCardDir != -1) {
                        deckUi->scrollCarousel(-1, gameState, bus);
                        prevCpadCardDir = -1;
                    } else if (cdx >= 75 && prevCpadCardDir != 1) {
                        deckUi->scrollCarousel(1, gameState, bus);
                        prevCpadCardDir = 1;
                    } else if (std::abs(cdx) < 40) {
                        prevCpadCardDir = 0;
                    }
                }
            } else {
                prevCpadCardDir = 0;
            }
        }
        prevCpadMag = cpadMag;

        static bool waitPlungerRelease = true;
        static bool prevActivePlay = false;
        static bool prevShooterBall = false;
        const bool curShooterBall = world->hasBallInShooter();
        const bool rawPlungerKey = ((kHeld & KEY_A) != 0) || (curShooterBall && ((kHeld & KEY_DDOWN) != 0));
        if (!activePlay) {
            waitPlungerRelease = true;
        } else {
            if ((!prevActivePlay || (!prevShooterBall && curShooterBall)) && rawPlungerKey) {
                waitPlungerRelease = true;
            }
            if (waitPlungerRelease && !rawPlungerKey) {
                waitPlungerRelease = false;
            }
            input.plungerHeld = !waitPlungerRelease && rawPlungerKey;
            if (!gameState.isFreePlay() && !gameState.isInBonusRoom() && !curShooterBall &&
                (kDown & (KEY_X | KEY_Y))) {
                deckUi->castFocusedCard(gameState, *world, bossSystem, bus, rng);
            }
        }
        prevActivePlay = activePlay;
        prevShooterBall = curShooterBall;

        cfg::TuningConfig effectiveBase = tuning;
        effectiveBase.nudgeImpulseNs = tuning.nudgeImpulseNs * nudgeScaleFor(settings.nudgeSens);

        if (devMenu.isOpen()) {
            if (devMenu.update(touchDown, touch.px, touch.py, dt, tuning, bus)) {
                effectiveBase = tuning;
                effectiveBase.nudgeImpulseNs = tuning.nudgeImpulseNs * nudgeScaleFor(settings.nudgeSens);
                world->applyTuning(gameState.effectiveTuning(effectiveBase, *world));
                deckUi->syncWireLabel(tuning.showWireframes);
            }
            const plat::DevGrantAction grant = devMenu.consumeGrantAction();
            if (grant != plat::DevGrantAction::None) {
                gameState.devApplyGrant(static_cast<int>(grant), bus);
            }
            data::BiomeId nextBiome = data::BiomeId::ArcadeCrypt;
            if (devMenu.consumeJumpBiome(nextBiome)) {
                if (deckUi->isInRun()) {
                    gameState.debugJumpToBiome(nextBiome, *world, bossSystem, effectiveBase, bus);
                } else {
                    bossSystem.reset();
                    world->init(data::getTableForBiome(nextBiome), effectiveBase);
                }
                vfx.reset();
                renderer.clearTransientState();
                diveHold01 = 0.0f;
                xpCounter.setImmediate(gameState.run().xp);
            }
            if (devMenu.consumeJumpBoss() && deckUi->isInRun()) {
                gameState.debugJumpToBoss(*world, bossSystem, bus);
                deckUi->notifyPhaseChanged();
                vfx.reset();
                renderer.clearTransientState();
                diveHold01 = 0.0f;
                xpCounter.setImmediate(gameState.run().xp);
            } else {
                bool hardF20 = false;
                if (devMenu.consumeJumpF20(hardF20) && deckUi->isInRun()) {
                    gameState.debugJumpToFinalBoss(hardF20, *world, bossSystem, effectiveBase, bus);
                    deckUi->notifyPhaseChanged();
                    vfx.reset();
                    renderer.clearTransientState();
                    diveHold01 = 0.0f;
                    xpCounter.setImmediate(gameState.run().xp);
                } else if (!devMenu.isOpen()) {
                    deckUi->notifyPhaseChanged();
                }
            }
        } else {
            const plat::DeckActions act = deckUi->update(touchDown, touch.px, touch.py, dt,
                                                         gameState, *world, bossSystem, tuning,
                                                         settings, bus, rng, kDown, kHeld);
            if (act.exitApp) {
                gameState.flushPendingSave();
                break;
            }
            if (act.openDev) {
                devMenu.setOpen(true);
                devMenu.setCurrentBiome(world->table().biomeId);
            }
            if (act.toggleCam) {
                renderer.toggleCameraMode();
            }
            if (act.settingsChanged) {
                sfx.setMasterVolume(settings.sfxVolume01);
                renderer.setCameraMode((settings.defaultCameraMode != 0) ? plat::CameraMode::LowerLock
                                                                       : plat::CameraMode::Follow);
            }
            if (act.toggleWire || act.settingsChanged) {
                effectiveBase = tuning;
                effectiveBase.nudgeImpulseNs = tuning.nudgeImpulseNs * nudgeScaleFor(settings.nudgeSens);
                world->applyTuning(gameState.effectiveTuning(effectiveBase, *world));
            }
        }

        if (deckUi->consumeVisualReset()) {
            vfx.reset();
            renderer.clearTransientState();
            diveHold01 = 0.0f;
            xpCounter.setImmediate(gameState.run().xp);
        }

        const bool canDive = activePlay && !gameState.isFreePlay() &&
                             !gameState.isDailyObjectiveActive() &&
                             gameState.phase() == core::RunPhase::PrepBalls &&
                             !gameState.isInBonusRoom() &&
                             world->inPlayfieldBallCount() > 0 &&
                             !world->hasBallInShooter() &&
                             world->ballSaveTimer() <= 0.0f &&
                             !world->isBallSaveRescuing();
        const u32 diveKey = (settings.flipperMap == core::FlipperMap::DpadAndFace) ? KEY_DDOWN : KEY_A;
        if (canDive && (kHeld & diveKey)) {
            diveHold01 = std::min(1.0f, diveHold01 + dt / 1.20f);
            if (diveHold01 >= 1.0f) {
                diveHold01 = 0.0f;
                gameState.handleDiveSacrifice(*world, bossSystem, bus, rng);
            }
        } else {
            diveHold01 = 0.0f;
        }

        if (activePlay && !vfx.isHitStopped()) {
            const float physDt = dt * gameState.physicsTimeScale();
            world->step(physDt, input, bus, rng);
            gameState.stepPlay(dt, *world, bossSystem, effectiveBase, bus, rng);
        }
        gameState.updateToasts(dt);

        const bool attract = deckUi->isAttractMode();
        lightShow.setBaseMode(attract ? core::LightMode::Victory : core::LightMode::Idle);
        syncLightShowFromBus(bus, lightShow);
        lightShow.update(dt, world->comboCount());
        plat::setVfxFeedbackContext(gameState.isFreePlay(), gameState.lastBumperXp(), gameState.lastFreePlayBumperPts());
        if (deckUi->isInRun()) {
            vfx.consumeEvents(bus, rng, settings.hitStopFlash ? tuning.hitStopFrames : 0, tuning.shakeScale);
        }
        renderer.consumeEvents(bus);
        deckUi->consumeEvents(bus, dt);
        sfx.consumeEvents(bus, tuning.sfxEnabled);
        plat::BgmTrack desiredBgm = plat::BgmTrack::Menu;
        if (!attract) {
            const auto ph = gameState.phase();
            if (ph == core::RunPhase::RunSummary || gameState.isFreePlayGameOver()) {
                desiredBgm = plat::BgmTrack::Menu;
            } else if (gameState.isInBonusRoom()) {
                desiredBgm = plat::BgmTrack::Shop;
            } else if (ph == core::RunPhase::BetweenShop || ph == core::RunPhase::BoardRoulette) {
                desiredBgm = plat::BgmTrack::Shop;
            } else if (ph == core::RunPhase::BossBattle && !gameState.isNonBossEncounterActive()) {
                desiredBgm = plat::BgmTrack::Boss;
            } else {
                desiredBgm = plat::BgmTrack::Play;
            }
        }
        const bool bgmOn = settings.sfxEnabled && settings.bgmEnabled;
        const bool bgmDuck = (deckUi->screen() == plat::AppScreen::Pause) ||
                             (deckUi->screen() == plat::AppScreen::Settings && !attract) ||
                             devMenu.isOpen();
        const bool bgmIntense = !attract && activePlay && (
            world->inPlayfieldBallCount() > 1 ||
            gameState.dread01() >= 0.75f ||
            (gameState.phase() == core::RunPhase::BossBattle && !gameState.isNonBossEncounterActive() && world->comboCount() >= 8));
        sfx.setBgmState(desiredBgm, bgmOn, bgmDuck, bgmIntense);

        float maxBallSpdMps = 0.0f;
        bool anyBallOnRail = false;
        if (activePlay) {
            for (int bi = 0; bi < world->maxBalls(); ++bi) {
                const auto& b = world->ball(bi);
                if (!b.active || b.captured || b.rescuing) continue;
                if (b.onRail) { anyBallOnRail = true; continue; }
                if (b.inPlayfield) {
                    const float spd = cfg::pxToM(std::hypot(b.vxPx, b.vyPx));
                    if (spd > maxBallSpdMps) maxBallSpdMps = spd;
                }
            }
        }
        sfx.updateFoley(dt, activePlay, maxBallSpdMps, anyBallOnRail, world->plungerCharge01(), tuning.sfxEnabled);
        bus.clear();

        vfx.update(dt);
        if (gameState.run().xp < xpCounter.displayed()) xpCounter.setImmediate(gameState.run().xp);
        xpCounter.target = gameState.run().xp;
        xpCounter.step(dt);
        renderer.updateCamera(*world, tuning, dt, deckUi->isInRun() && gameState.isFloorOverlayActive(), attract);

        plat::TopHudInfo hud{};
        hud.floorNum = attract ? 1 : gameState.run().floorNum;
        hud.displayedXp = attract ? 0 : xpCounter.displayed();
        hud.sfxReady = sfxReady;
        hud.magnetActive = !attract && gameState.isMagnetActive();
        hud.ignitionActive = !attract && gameState.isIgnitionActive();
        hud.overdriveBoardActive = !attract && gameState.isOverdriveBoardActive();
        hud.buildPhaseActive = deckUi->isInRun() && gameState.isFloorOverlayActive();
        hud.wantPortalRamp = !attract && gameState.wantPortalRampSightline();
        hud.wantPortalDrop = !attract && gameState.wantPortalDropSightline();
        hud.diveHold01 = diveHold01;
        hud.coins = attract ? 0 : gameState.run().coins;
        hud.dread01 = attract ? 0.0f : gameState.dread01();
        hud.inBossBattle = !attract && !gameState.isFreePlay() && (gameState.phase() == core::RunPhase::BossBattle) && bossSystem.hasActiveBossHull();
        hud.isRunSummary = !attract && (gameState.phase() == core::RunPhase::RunSummary);
        hud.inFreePlay = !attract && gameState.isFreePlay();
        if (hud.inFreePlay) {
            hud.freePlayScore = gameState.freePlayScore();
            const int bIdx = static_cast<int>(gameState.run().currentBiomeId);
            hud.freePlayBest = (gameState.slot() && bIdx >= 0 && bIdx < core::kMaxFreePlayBoards)
                ? gameState.slot()->freePlayHighScores[bIdx] : 0;
        }
        hud.inEncounter = !attract && gameState.isNonBossEncounterActive();
        if (hud.inEncounter) {
            hud.encounterProg01 = gameState.encounterProgress01();
            gameState.formatEncounterHud(hud.encounterLine1, sizeof(hud.encounterLine1),
                                         hud.encounterLine2, sizeof(hud.encounterLine2));
        }
        hud.inDailyObj = !attract && gameState.isDailyObjectiveActive();
        if (hud.inDailyObj) {
            hud.dailyProg01 = gameState.dailyProgress01();
            gameState.formatDailyHud(hud.dailyLine1, sizeof(hud.dailyLine1),
                                     hud.dailyLine2, sizeof(hud.dailyLine2));
        }
        hud.bossHullHearts = gameState.run().bossHullHearts;
        hud.prepBallsLeft = gameState.run().prepBallsLeft;
        hud.attractMode = attract;
        hud.colorblind = settings.colorblind;
        if (const core::SaveSlot* activeSlot = gameState.slot()) {
            hud.equippedPaletteId = activeSlot->v3.equippedPaletteId;
            hud.equippedFlipperId = activeSlot->v3.equippedFlipperId;
            hud.equippedBumperId = activeSlot->v3.equippedBumperId;
            hud.equippedTrailId = activeSlot->v3.equippedTrailId;
        }
        deckUi->fillAttractBanner(hud.attractBanner, sizeof(hud.attractBanner));
        if (!attract && gameState.toasts().hasActive()) {
            const auto& ct = gameState.toasts().current();
            hud.hasToast = true;
            hud.toastTimer = gameState.toasts().activeTimer();
            std::snprintf(hud.toastTitle, sizeof(hud.toastTitle), "%s", ct.title);
            std::snprintf(hud.toastDetail, sizeof(hud.toastDetail), "%s", ct.detail);
        }

        const bool inBuilder = (deckUi->screen() == plat::AppScreen::TableBuilder);
        static bool wasInBuilder = false;
        if (inBuilder) renderer.setCameraMode(plat::CameraMode::LowerLock);
        else if (wasInBuilder) renderer.setCameraMode((settings.defaultCameraMode != 0) ? plat::CameraMode::LowerLock : plat::CameraMode::Follow);
        wasInBuilder = inBuilder;

        const float fadeAlpha = 1.0f - core::easeOutCubic(elapsedSec / 0.35f);

        const bool inScanner = (deckUi->screen() == plat::AppScreen::QrScanner);
        const float rawSlider = osGet3DSliderState();
        const float effSlider = settings.stereo3dEnabled
            ? (devMenu.stereoTestOverride() ? 0.50f : rawSlider)
            : 0.0f;
        static bool active3dMode = false;
        const bool want3dMode = (effSlider > 0.01f);
        if (want3dMode != active3dMode) {
            gfxSet3D(want3dMode);
            active3dMode = want3dMode;
        }

        auto renderTopEye = [&](float stereoBase) {
            if (inScanner) {
                gfx.setStereoOffsetPx(0.0f);
                deckUi->drawQrScannerTop(gfx, font);
            } else {
                renderer.renderTop(gfx, font, vfx, *world, lightShow, tuning, hud, fadeAlpha,
                                   (attract || inBuilder) ? nullptr : &bossSystem,
                                   (attract || inBuilder) ? nullptr : &gameState,
                                   stereoBase);
                if (inBuilder) {
                    gfx.setStereoOffsetPx(0.0f);
                    deckUi->drawBuilderTopOverlay(gfx, font, *world);
                }
            }
        };

        gfx.beginFrame();
        if (effSlider <= 0.01f) {
            gfx.beginTop(plat::pal::kBgDeep);
            renderTopEye(0.0f);
        } else {
            gfx.beginTop(plat::pal::kBgDeep);
            renderTopEye(-effSlider);
            gfx.beginTopRightFrame(plat::pal::kBgDeep);
            renderTopEye(+effSlider);
        }
        gfx.beginBottom(plat::pal::kBgDeep);
        if (devMenu.isOpen()) {
            devMenu.draw(gfx, font, tuning);
            plat::drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                                  static_cast<float>(cfg::kBottomScreenHeightPx));
        } else {
            deckUi->draw(gfx, font, gameState, settings, fadeAlpha);
        }
        gfx.endFrame();
    }

    gameState.flushPendingSave();
    world.reset();
    sfx.shutdown();
    gfx.shutdown();
    return 0;
}
