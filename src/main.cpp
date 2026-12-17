#include <3ds.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

#include "core/config_io.h"
#include "core/event_bus.h"
#include "core/light_show.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/tween.h"
#include "data/assets_dims.h"
#include "data/constants.h"
#include "data/tables_data.h"
#include "data/tuning.h"
#include "platform_3ds/dev_menu.h"
#include "platform_3ds/game_renderer.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/sfx_engine.h"
#include "platform_3ds/ui_kit.h"
#include "platform_3ds/vfx_engine.h"
#include "sprites.h"

namespace {

constexpr int kMaxHandCards = 6;
constexpr int kVisibleSlots = 3;

enum class CardId : uint8_t { Empty = 0, Volt, Split, Magnet };

struct CardMeta {
    const char* name;
    const char* desc;
    size_t spriteIdx;
    u32 color;
};

CardMeta cardMeta(CardId id) {
    switch (id) {
        case CardId::Volt:   return {"VOLT",   "VOLT SURGE", sprites_card_volt_idx,   plat::pal::kCyanBright};
        case CardId::Split:  return {"SPLIT",  "MINI SPLIT", sprites_card_split_idx,  plat::pal::kVioletBright};
        case CardId::Magnet: return {"MAGNET", "MAG FIELD",  sprites_card_magnet_idx, plat::pal::kAmber};
        default:             return {"EMPTY",  "LOCKED",     0,                       plat::pal::kSteelMid};
    }
}

struct HandState {
    CardId ids[kMaxHandCards]{};
    float charge01[kMaxHandCards]{};
    int count = 0;
    int page = 0;

    void resetStarter() {
        for (int i = 0; i < kMaxHandCards; ++i) { ids[i] = CardId::Empty; charge01[i] = 0.0f; }
        ids[0] = CardId::Volt;
        count = 1;
        page = 0;
    }
    bool hasCard(CardId id) const {
        for (int i = 0; i < count; ++i) if (ids[i] == id) return true;
        return false;
    }
    bool unlockCard(CardId id) {
        if (id == CardId::Empty || hasCard(id) || count >= kMaxHandCards) return false;
        ids[count] = id;
        charge01[count] = 0.0f;
        ++count;
        return true;
    }
    void addChargeAll(float delta) {
        for (int i = 0; i < count; ++i) charge01[i] = std::min(1.0f, charge01[i] + delta);
    }
};

const core::BallSnapshot* findPlayfieldBall(const core::PinballWorld& world) {
    const core::BallSnapshot* best = nullptr;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (b.active && b.inPlayfield && !b.captured && (!best || b.yPx > best->yPx)) best = &b;
    }
    return best;
}

void syncWireButton(plat::TouchButton& btn, bool showWireframes) {
    btn.label = showWireframes ? "WIRE*" : "WIRE";
    btn.panelSpriteIdx = showWireframes ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    btn.labelColor = showWireframes ? plat::pal::kGoldHi : plat::pal::kCyanHi;
}

void renderCommandDeck(const plat::GfxEngine& gfx, const plat::PixelFont& font,
                       const char* statusLine, const HandState& hand,
                       const plat::TouchButton slotBtns[kVisibleSlots],
                       const plat::TouchButton& prevPageBtn, const plat::TouchButton& nextPageBtn,
                       const plat::TouchButton& wireBtn, const plat::TouchButton& ballBtn,
                       const plat::TouchButton& devBtn, float fadeAlpha) {
    plat::drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);
    prevPageBtn.draw(gfx, font, 0.60f);
    nextPageBtn.draw(gfx, font, 0.60f);
    font.draw(statusLine, 160.0f, 12.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.85f);

    const int base = hand.page * kVisibleSlots;
    for (int i = 0; i < kVisibleSlots; ++i) {
        const int idx = base + i;
        const plat::TouchButton& b = slotBtns[i];
        const float cx = b.x + b.w * 0.5f, cy = b.y + b.h * 0.5f;
        const CardId id = (idx < hand.count) ? hand.ids[idx] : CardId::Empty;
        if (id == CardId::Empty) {
            plat::drawNineSlice(gfx, sprites_panel_9slice_idx, b.x, b.y, b.w, b.h, 8, 0.45f);
            font.draw("EMPTY", cx, b.y + 42.0f, 1, plat::pal::kSteelMid, plat::TextAlign::Center, 0.85f);
            font.drawf(cx, b.y + 56.0f, 1, plat::pal::kSteelLight, plat::TextAlign::Center, 0.85f, "SLOT %d", idx + 1);
            plat::drawChargeBar(gfx, b.x + 4.0f, 154.0f, b.w - 8.0f, 10.0f, 0.0f,
                                plat::pal::kSteelMid, plat::pal::kBgDeep, 0.65f);
            continue;
        }
        const CardMeta meta = cardMeta(id);
        const float ch = hand.charge01[idx];
        const bool ready = ch >= 0.999f;
        const float sc = std::max(0.85f, std::min(1.12f, b.scaleSpring.value));
        const bool active = ready && b.pressed && b.hovered;
        gfx.drawSpriteCentered(meta.spriteIdx, cx, cy, 0.45f, sc, sc, 0.0f,
                               ready ? (active ? meta.color : 0xFFFFFFFFu) : plat::pal::kBgDeep,
                               ready ? (active ? 0.22f : 0.0f) : 0.55f);
        font.draw(meta.desc, cx, b.y + 78.0f, 1, ready ? plat::pal::kWhiteHi : plat::pal::kSteelLight,
                  plat::TextAlign::Center, 0.85f);
        font.drawf(cx, b.y + 92.0f, 1, ready ? meta.color : plat::pal::kSteelMid, plat::TextAlign::Center,
                   0.85f, ready ? "READY!" : "%d%%", static_cast<int>(ch * 100.0f));
        font.draw(meta.name, cx, 142.0f, 1, ready ? plat::pal::kGoldHi : plat::pal::kSteelLight,
                  plat::TextAlign::Center, 0.85f);
        plat::drawChargeBar(gfx, b.x + 4.0f, 154.0f, b.w - 8.0f, 10.0f, ch,
                            ready ? meta.color : plat::pal::kSteelMid, plat::pal::kBgDeep, 0.65f);
    }

    font.drawf(160.0f, 167.0f, 1, plat::pal::kCyanHi, plat::TextAlign::Center, 0.85f,
               "HAND %d/%d  PG %d/2", hand.count, kMaxHandCards, hand.page + 1);
    wireBtn.draw(gfx, font, 0.60f);
    ballBtn.draw(gfx, font, 0.60f);
    devBtn.draw(gfx, font, 0.60f);
    plat::drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                          static_cast<float>(cfg::kBottomScreenHeightPx));
}

void processBusFeedback(const core::EventBus& bus, core::LightShow& lightShow,
                        const core::PinballWorld& world, HandState& hand,
                        core::SmoothCounter& xpCounter, char* statusLine, size_t statusSize) {
    for (int i = 0; i < bus.size(); ++i) {
        const core::GameEvent& e = bus[i];
        switch (e.type) {
            case core::EventType::BumperHit:
                xpCounter.target += 6 * std::min(std::max(1, e.valueInt), 5);
                hand.addChargeAll(0.10f);
                lightShow.triggerFlash(e.tag ? core::LedColor::Amber : core::LedColor::Cyan, 0.14f);
                std::snprintf(statusLine, statusSize, "BUMPER COMBO %dX!", std::max(1, e.valueInt));
                break;
            case core::EventType::SlingshotHit:
                xpCounter.target += 5;
                if (e.tag == 2) {
                    hand.addChargeAll(0.08f);
                    lightShow.triggerFlash(core::LedColor::Cyan, 0.20f);
                    std::snprintf(statusLine, statusSize, "KICKBACK SAVE!");
                } else {
                    hand.addChargeAll(0.05f);
                    lightShow.triggerFlash(core::LedColor::Amber, 0.12f);
                }
                break;
            case core::EventType::SpinnerTick:
                xpCounter.target += 3;
                hand.addChargeAll(0.03f);
                break;
            case core::EventType::RampCleared:
                xpCounter.target += 60;
                hand.addChargeAll(0.28f);
                if (world.rampClearedCount() >= 2 && hand.unlockCard(CardId::Magnet)) {
                    std::snprintf(statusLine, statusSize, "RAMP +1X! UNLOCKED MAGNET!");
                } else {
                    std::snprintf(statusLine, statusSize, "RAMP +1X! +60 XP");
                }
                break;
            case core::EventType::BarrierHit:
                hand.addChargeAll(0.10f);
                if (e.tag == 1) {
                    xpCounter.target += 15;
                    std::snprintf(statusLine, statusSize, "DROP TARGETS %d/3", e.valueInt);
                } else if (e.tag == 2) {
                    xpCounter.target += 12;
                    std::snprintf(statusLine, statusSize, "TOP LANES %d/3  L/R SHIFT", e.valueInt);
                }
                break;
            case core::EventType::BarrierShattered:
                xpCounter.target += 25;
                std::snprintf(statusLine, statusSize,
                              (e.tag == 0) ? "SHOP ALCOVE OPEN!" : "LOCK READY! RIGHT ALCOVE");
                break;
            case core::EventType::HoleCaptured: {
                hand.addChargeAll(0.20f);
                const bool isShop = (e.tag == static_cast<uint8_t>(data::HoleKind::Shop));
                lightShow.triggerFlash(isShop ? core::LedColor::Amber : core::LedColor::Violet, 0.30f);
                if (isShop) {
                    xpCounter.target += 75;
                    std::snprintf(statusLine, statusSize, "SHOP ALCOVE +75 XP!");
                }
                break;
            }
            case core::EventType::HoleEjected:
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball)) {
                    if (e.valueInt == 1) {
                        xpCounter.target += 75;
                        std::snprintf(statusLine, statusSize, "BALL 1 LOCKED! (1/2)");
                    } else if (e.valueInt == 2) {
                        xpCounter.target += 75;
                        hand.addChargeAll(0.30f);
                        if (hand.unlockCard(CardId::Split)) {
                            std::snprintf(statusLine, statusSize, "MULTIBALL UNLEASHED! +SPLIT");
                        } else {
                            std::snprintf(statusLine, statusSize, "MULTIBALL UNLEASHED!");
                        }
                    }
                }
                break;
            case core::EventType::CardCast:
                lightShow.triggerFlash((e.tag == 0) ? core::LedColor::Cyan
                    : ((e.tag == 1) ? core::LedColor::Violet : core::LedColor::Amber), 0.22f);
                break;
            case core::EventType::BallSaved:
                lightShow.triggerFlash(core::LedColor::Cyan, 0.35f);
                std::snprintf(statusLine, statusSize, "BALL SAVED! LAUNCH!");
                break;
            case core::EventType::BallDrained:
                lightShow.triggerFlash(core::LedColor::Crimson, 0.20f);
                std::snprintf(statusLine, statusSize,
                              (world.activeBallCount() == 0) ? "DRAINED! PRESS A FOR BALL" : "EXTRA BALL LOST (%d LEFT)",
                              world.activeBallCount());
                break;
            case core::EventType::NudgeWarn:
                lightShow.triggerFlash(core::LedColor::Amber, 0.16f);
                std::snprintf(statusLine, statusSize, "NUDGE WARNING!");
                break;
            case core::EventType::TiltTriggered:
                lightShow.triggerFlash(core::LedColor::Crimson, 0.45f);
                std::snprintf(statusLine, statusSize, "TILT! FLIPPERS LOCKED");
                break;
            default: break;
        }
    }
}

} // namespace

extern "C" {
u32 __stacksize__ = 256 * 1024;
}

int main() {
    cfg::TuningConfig tuning = cfg::defaultTuning();
    core::loadTuningConfig(core::kDefaultTuningPath, tuning);

    plat::GfxEngine gfx;
    if (!gfx.init()) return 1;
    plat::PixelFont font(&gfx);
    plat::SfxEngine sfx;
    const bool sfxReady = sfx.init();
    plat::VfxEngine vfx;
    vfx.reset();
    plat::GameRenderer renderer;
    renderer.reset();
    plat::DevMenu devMenu;
    devMenu.init();

    auto world = std::make_unique<core::PinballWorld>();
    if (!world->init(data::getArcadeCryptTable(), tuning)) {
        sfx.shutdown();
        gfx.shutdown();
        return 1;
    }
    world->spawnBallInShooter(core::BallType::Silver);

    core::EventBus bus;
    core::Rng rng;
    rng.seed(0xC0DE2300u);
    core::LightShow lightShow;
    core::SmoothCounter xpCounter{};
    HandState hand;
    hand.resetStarter();

    plat::TouchButton slotBtns[kVisibleSlots]{};
    const float cardXs[kVisibleSlots] = {14.0f, 116.0f, 218.0f};
    for (int i = 0; i < kVisibleSlots; ++i) {
        slotBtns[i].init(cardXs[i], 28.0f, static_cast<float>(asset_dims::kCardVoltW),
                         static_cast<float>(asset_dims::kCardVoltH), "", 0, 1, plat::pal::kWhiteHi);
    }

    plat::TouchButton prevPageBtn, nextPageBtn, wireBtn, ballBtn, devBtn;
    prevPageBtn.init(10.0f, 7.0f, 24.0f, 18.0f, "<", sprites_panel_9slice_idx, 1, plat::pal::kCyanHi);
    nextPageBtn.init(286.0f, 7.0f, 24.0f, 18.0f, ">", sprites_panel_9slice_idx, 1, plat::pal::kCyanHi);
    wireBtn.init(14.0f, 182.0f, 92.0f, 38.0f, "WIRE", sprites_panel_9slice_idx, 1, plat::pal::kCyanHi);
    ballBtn.init(114.0f, 182.0f, 92.0f, 38.0f, "BALL", sprites_panel_9slice_idx, 1, plat::pal::kWhiteHi);
    devBtn.init(214.0f, 182.0f, 92.0f, 38.0f, "DEV", sprites_panel_gold_9slice_idx, 1, plat::pal::kGoldHi);
    devBtn.pressedTint = plat::pal::kAmber;
    syncWireButton(wireBtn, tuning.showWireframes);

    char statusLine[48] = "HOLD A TO LAUNCH  L/R:FLIP";
    float elapsedSec = 0.0f, prevCpadMag = 0.0f, voltTimer = 0.0f, magnetTimer = 0.0f, diveHold01 = 0.0f;
    bool sandboxGravityDirty = false, waitDeckTouchRelease = false;
    int multiBallCycle = 0;

    while (aptMainLoop()) {
        hidScanInput();
        const u32 kDown = hidKeysDown(), kHeld = hidKeysHeld();
        if (kDown & KEY_START) break;

        touchPosition touch{};
        const bool touchDown = (kHeld & KEY_TOUCH) != 0;
        if (touchDown) hidTouchRead(&touch);

        circlePosition cpad{};
        hidCircleRead(&cpad);
        const float cpadMag = std::hypot(static_cast<float>(cpad.dx), static_cast<float>(cpad.dy));
        const float dt = cfg::kFixedDtSec;
        elapsedSec += dt;
        bus.clear();

        if (kDown & KEY_SELECT) {
            if ((kHeld & KEY_L) && (kHeld & KEY_R)) {
                devMenu.toggle();
                if (!devMenu.isOpen()) waitDeckTouchRelease = true;
            } else {
                renderer.toggleCameraMode();
                std::snprintf(statusLine, sizeof(statusLine),
                              (renderer.cameraMode() == plat::CameraMode::Follow)
                                  ? "CAM: FOLLOW BALL" : "CAM: LOWER LOCK");
            }
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }

        core::PinballInput input{};
        input.leftFlipper = (kHeld & (KEY_L | KEY_ZL)) != 0;
        input.rightFlipper = (kHeld & (KEY_R | KEY_ZR)) != 0;
        if ((kDown & (KEY_A | KEY_DDOWN)) && world->activeBallCount() == 0) {
            world->spawnBallInShooter(core::BallType::Silver);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            std::snprintf(statusLine, sizeof(statusLine), "HOLD A TO LAUNCH");
        } else {
            input.plungerHeld = (kHeld & (KEY_A | KEY_DDOWN)) != 0;
        }
        if (kDown & KEY_DLEFT) input.nudgeX = -1.0f;
        else if (kDown & KEY_DRIGHT) input.nudgeX = 1.0f;
        if (kDown & KEY_DUP) input.nudgeY = -1.0f;
        if (cpadMag >= 95.0f && prevCpadMag < 70.0f) {
            input.nudgeX = static_cast<float>(cpad.dx) / cpadMag;
            input.nudgeY = -static_cast<float>(cpad.dy) / cpadMag;
        }
        prevCpadMag = cpadMag;

        if ((kDown & KEY_X) && world->activeBallCount() < cfg::kMaxBalls) {
            static constexpr core::BallType kTypes[3] = {
                core::BallType::Silver, core::BallType::Volt, core::BallType::Iron
            };
            const auto& kick = world->table().kickoutSpawnPx;
            world->spawnPlayfieldBall(kick.x + rng.rangeFloat(-12.0f, 12.0f), kick.y,
                                      rng.rangeFloat(-2.5f, 2.5f), 4.2f, kTypes[multiBallCycle++ % 3],
                                      world->activeBallCount() == 0);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        if (kDown & KEY_Y) {
            hand.unlockCard(CardId::Split);
            hand.unlockCard(CardId::Magnet);
            hand.addChargeAll(1.0f);
            std::snprintf(statusLine, sizeof(statusLine), "DEV: DECK FILLED + CHARGED");
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }

        if (devMenu.isOpen()) {
            if (devMenu.update(touchDown, touch.px, touch.py, dt, tuning, bus)) {
                voltTimer = magnetTimer = 0.0f;
                sandboxGravityDirty = false;
                world->applyTuning(tuning);
                syncWireButton(wireBtn, tuning.showWireframes);
            }
        } else if (waitDeckTouchRelease) {
            if (!touchDown) waitDeckTouchRelease = false;
        } else {
            if (prevPageBtn.update(touchDown, touch.px, touch.py, dt)) {
                hand.page = (hand.page + 1) % 2;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            if (nextPageBtn.update(touchDown, touch.px, touch.py, dt)) {
                hand.page = (hand.page + 1) % 2;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            const int base = hand.page * kVisibleSlots;
            for (int i = 0; i < kVisibleSlots; ++i) {
                if (!slotBtns[i].update(touchDown, touch.px, touch.py, dt)) continue;
                const int idx = base + i;
                if (idx >= hand.count || hand.charge01[idx] < 0.999f) continue;
                hand.charge01[idx] = 0.0f;
                const CardId id = hand.ids[idx];
                const core::BallSnapshot* primary = findPlayfieldBall(*world);
                const auto& kick = world->table().kickoutSpawnPx;
                const float fx = primary ? primary->xPx : kick.x;
                const float fy = primary ? primary->yPx : kick.y;
                const uint8_t tag = (id == CardId::Volt) ? 0 : ((id == CardId::Split) ? 1 : 2);
                bus.push({core::EventType::CardCast, fx, fy, 1.0f, idx, tag});
                if (id == CardId::Volt) {
                    if (world->activeBallCount() == 0) {
                        world->spawnPlayfieldBall(world->table().centerlineX, 220.0f, 0.0f, -9.0f, core::BallType::Volt);
                    }
                    voltTimer = 0.28f;
                    std::snprintf(statusLine, sizeof(statusLine), "VOLT SURGE!");
                } else if (id == CardId::Split) {
                    if (world->activeBallCount() < cfg::kMaxBalls) {
                        const float sx = primary ? std::max(24.0f, std::min(214.0f, fx + ((fx < 119.0f) ? 12.0f : -12.0f))) : kick.x;
                        const float sy = primary ? std::max(44.0f, fy - 4.0f) : kick.y;
                        world->spawnPlayfieldBall(sx, sy, (fx < 119.0f) ? 2.6f : -2.6f, -4.8f, core::BallType::Mini, false);
                    }
                    std::snprintf(statusLine, sizeof(statusLine), "SPLIT MINI BALL!");
                } else if (id == CardId::Magnet) {
                    magnetTimer = 1.25f;
                    std::snprintf(statusLine, sizeof(statusLine), "MAGNET FIELD ACTIVE!");
                }
            }
            if (wireBtn.update(touchDown, touch.px, touch.py, dt)) {
                tuning.showWireframes = !tuning.showWireframes;
                world->applyTuning(tuning);
                syncWireButton(wireBtn, tuning.showWireframes);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
            if (ballBtn.update(touchDown, touch.px, touch.py, dt)) {
                world->clearBalls();
                world->spawnBallInShooter(core::BallType::Silver);
                diveHold01 = 0.0f;
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
                std::snprintf(statusLine, sizeof(statusLine), "HOLD A TO LAUNCH");
            }
            if (devBtn.update(touchDown, touch.px, touch.py, dt)) {
                devMenu.setOpen(true);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
        }

        const bool canDive = !devMenu.isOpen() &&
                             world->inPlayfieldBallCount() > 0 &&
                             !world->hasBallInShooter() &&
                             world->ballSaveTimer() <= 0.0f &&
                             !world->isBallSaveRescuing();
        if (canDive && (kHeld & (KEY_A | KEY_DDOWN))) {
            diveHold01 = std::min(1.0f, diveHold01 + dt / 1.20f);
            if (diveHold01 >= 1.0f) {
                diveHold01 = 0.0f;
                world->sacrificeActiveBalls(bus);
                const int bonusXp = std::max(15, (xpCounter.target * 15 + 50) / 100);
                xpCounter.target += bonusXp;
                std::snprintf(statusLine, sizeof(statusLine), "TACTICAL DIVE! +%d XP", bonusXp);
            }
        } else {
            diveHold01 = 0.0f;
        }

        if (!vfx.isHitStopped()) {
            if (voltTimer > 0.0f || magnetTimer > 0.0f) {
                cfg::TuningConfig temp = tuning;
                if (voltTimer > 0.0f) { voltTimer = std::max(0.0f, voltTimer - dt); temp.gravityMps2 = -28.0f; }
                if (magnetTimer > 0.0f) {
                    magnetTimer = std::max(0.0f, magnetTimer - dt);
                    const core::BallSnapshot* primary = findPlayfieldBall(*world);
                    const float py = primary ? primary->yPx : 122.0f;
                    temp.ballLinearDamping = std::max(tuning.ballLinearDamping, 2.4f);
                    temp.gravityMps2 = (py > 134.0f) ? -18.0f : ((py < 110.0f) ? 10.0f : 0.0f);
                }
                world->applyTuning(temp);
                sandboxGravityDirty = true;
            } else if (sandboxGravityDirty) {
                world->applyTuning(tuning);
                sandboxGravityDirty = false;
            }
            world->step(dt, input, bus, rng);
        }

        processBusFeedback(bus, lightShow, *world, hand, xpCounter, statusLine, sizeof(statusLine));
        lightShow.update(dt, world->comboCount());
        vfx.consumeEvents(bus, rng, tuning.hitStopFrames, tuning.shakeScale);
        sfx.consumeEvents(bus, tuning.sfxEnabled);
        bus.clear();

        vfx.update(dt);
        xpCounter.step(dt);
        renderer.updateCamera(*world, tuning, dt);

        const plat::TopHudInfo hud{ 1, xpCounter.displayed(), sfxReady, magnetTimer > 0.0f, false, diveHold01 };
        const float fadeAlpha = 1.0f - core::easeOutCubic(elapsedSec / 0.35f);

        gfx.beginFrame();
        gfx.beginTop(plat::pal::kBgDeep);
        renderer.renderTop(gfx, font, vfx, *world, lightShow, tuning, hud, fadeAlpha);
        gfx.beginBottom(plat::pal::kBgDeep);
        if (devMenu.isOpen()) {
            devMenu.draw(gfx, font, tuning);
            plat::drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                                  static_cast<float>(cfg::kBottomScreenHeightPx));
        } else {
            renderCommandDeck(gfx, font, statusLine, hand, slotBtns, prevPageBtn, nextPageBtn,
                              wireBtn, ballBtn, devBtn, fadeAlpha);
        }
        gfx.endFrame();
    }

    world.reset();
    sfx.shutdown();
    gfx.shutdown();
    return 0;
}

