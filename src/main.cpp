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

struct DeckCard {
    plat::TouchButton btn{};
    size_t spriteIdx = 0;
    u32 barColor = plat::pal::kCyanBright;
    float charge01 = 1.0f;

    void init(float x, size_t sprite, const char* label, u32 color) {
        btn.init(x, 28.0f, static_cast<float>(asset_dims::kCardVoltW),
                 static_cast<float>(asset_dims::kCardVoltH), label, 0, 1, plat::pal::kWhiteHi);
        spriteIdx = sprite;
        barColor = color;
    }
    void resetTouch() {
        btn.pressed = btn.hovered = btn.prevTouchDown = false;
        btn.scaleSpring.target = 1.0f;
    }
    bool update(bool touchDown, int tx, int ty, float dtSec) {
        charge01 = std::min(1.0f, charge01 + dtSec / 1.4f);
        if (!btn.update(touchDown, tx, ty, dtSec)) return false;
        charge01 = 0.0f;
        return true;
    }
};

const core::BallSnapshot* findPrimaryBall(const core::PinballWorld& world) {
    const core::BallSnapshot* best = nullptr;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (b.active && (!best || b.yPx > best->yPx)) best = &b;
    }
    return best;
}

bool hasBallInShooter(const core::PinballWorld& world) {
    const float shooterX = world.table().shooterLaneMinXPx;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const core::BallSnapshot& b = world.ball(i);
        if (b.active && b.xPx >= shooterX) return true;
    }
    return false;
}

void syncWireButton(plat::TouchButton& btn, bool showWireframes) {
    btn.label = showWireframes ? "WIRE*" : "WIRE";
    btn.panelSpriteIdx = showWireframes ? sprites_panel_gold_9slice_idx : sprites_panel_9slice_idx;
    btn.labelColor = showWireframes ? plat::pal::kGoldHi : plat::pal::kCyanHi;
}

void renderCommandDeck(const plat::GfxEngine& gfx, const plat::PixelFont& font,
                       const char* statusLine, const DeckCard cards[3],
                       const plat::TouchButton& wireBtn, const plat::TouchButton& ballBtn,
                       const plat::TouchButton& devBtn, float fadeAlpha) {
    plat::drawNineSlice(gfx, sprites_panel_9slice_idx, 4.0f, 4.0f, 312.0f, 232.0f, 8, 0.20f);
    font.draw(statusLine, 160.0f, 14.0f, 1, plat::pal::kGoldHi, plat::TextAlign::Center, 0.85f);
    for (int i = 0; i < 3; ++i) {
        const DeckCard& c = cards[i];
        const float sc = std::max(0.85f, std::min(1.12f, c.btn.scaleSpring.value));
        const float cx = c.btn.x + c.btn.w * 0.5f, cy = c.btn.y + c.btn.h * 0.5f;
        const bool active = c.btn.pressed && c.btn.hovered;
        gfx.drawSpriteCentered(c.spriteIdx, cx, cy, 0.45f, sc, sc, 0.0f,
                               active ? c.barColor : 0xFFFFFFFFu, active ? 0.20f : 0.0f);
        font.draw(c.btn.label, cx, 142.0f, 1, plat::pal::kWhiteHi, plat::TextAlign::Center, 0.85f);
        plat::drawChargeBar(gfx, c.btn.x + 4.0f, 154.0f, c.btn.w - 8.0f, 10.0f,
                            c.charge01, c.barColor, plat::pal::kBgDeep, 0.65f);
    }
    wireBtn.draw(gfx, font, 0.60f);
    ballBtn.draw(gfx, font, 0.60f);
    devBtn.draw(gfx, font, 0.60f);
    plat::drawFadeCurtain(gfx, fadeAlpha, static_cast<float>(cfg::kBottomScreenWidthPx),
                          static_cast<float>(cfg::kBottomScreenHeightPx));
}

void processBusFeedback(const core::EventBus& bus, core::LightShow& lightShow,
                        core::SmoothCounter& xpCounter, char* statusLine, size_t statusSize) {
    for (int i = 0; i < bus.size(); ++i) {
        const core::GameEvent& e = bus[i];
        switch (e.type) {
            case core::EventType::BumperHit:
                xpCounter.target += std::max(1, e.valueInt) * 25;
                lightShow.triggerFlash(e.tag ? core::LedColor::Amber : core::LedColor::Cyan, 0.14f);
                std::snprintf(statusLine, statusSize, "BUMPER COMBO %dX!", std::max(1, e.valueInt));
                break;
            case core::EventType::SlingshotHit:
                xpCounter.target += 15;
                lightShow.triggerFlash(core::LedColor::Amber, 0.12f);
                break;
            case core::EventType::SpinnerTick:
                xpCounter.target += 10;
                lightShow.triggerFlash(core::LedColor::Violet, 0.10f);
                break;
            case core::EventType::HoleCaptured:
                xpCounter.target += 100;
                lightShow.triggerFlash(core::LedColor::Violet, 0.22f);
                std::snprintf(statusLine, statusSize, "HOLE CAPTURED +100 XP!");
                break;
            case core::EventType::CardCast:
                lightShow.triggerFlash((e.tag == 0) ? core::LedColor::Cyan
                    : ((e.tag == 1) ? core::LedColor::Violet : core::LedColor::Amber), 0.22f);
                break;
            case core::EventType::BallSaved:
                lightShow.triggerFlash(core::LedColor::Cyan, 0.22f);
                std::snprintf(statusLine, statusSize, "BALL SAVED! HOLD A");
                break;
            case core::EventType::BallDrained:
                lightShow.triggerFlash(core::LedColor::Crimson, 0.20f);
                std::snprintf(statusLine, statusSize, "BALL DRAINED! TAP A/BALL");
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

    DeckCard cards[3];
    cards[0].init(14.0f, sprites_card_volt_idx, "VOLT", plat::pal::kCyanBright);
    cards[1].init(116.0f, sprites_card_split_idx, "SPLIT", plat::pal::kVioletBright);
    cards[2].init(218.0f, sprites_card_magnet_idx, "MAGNET", plat::pal::kAmber);

    plat::TouchButton wireBtn, ballBtn, devBtn;
    wireBtn.init(14.0f, 178.0f, 92.0f, 42.0f, "WIRE", sprites_panel_9slice_idx, 1, plat::pal::kCyanHi);
    ballBtn.init(114.0f, 178.0f, 92.0f, 42.0f, "BALL", sprites_panel_9slice_idx, 1, plat::pal::kWhiteHi);
    devBtn.init(214.0f, 178.0f, 92.0f, 42.0f, "DEV", sprites_panel_gold_9slice_idx, 1, plat::pal::kGoldHi);
    devBtn.pressedTint = plat::pal::kAmber;
    syncWireButton(wireBtn, tuning.showWireframes);

    char statusLine[48] = "HOLD A:LAUNCH  L/R:FLIP  X:+BALL";
    float elapsedSec = 0.0f, prevCpadMag = 0.0f, voltTimer = 0.0f, magnetTimer = 0.0f;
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
                if (devMenu.isOpen()) { for (int i = 0; i < 3; ++i) cards[i].resetTouch(); }
                else { waitDeckTouchRelease = true; }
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
        if ((kDown & KEY_A) && world->activeBallCount() == 0) {
            world->spawnBallInShooter(core::BallType::Silver);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            std::snprintf(statusLine, sizeof(statusLine), "BALL READY - HOLD A TO LAUNCH");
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
            const core::BallType bType = kTypes[multiBallCycle++ % 3];
            if (!hasBallInShooter(*world)) world->spawnBallInShooter(bType);
            else world->spawnBall(world->table().centerlineX + rng.rangeFloat(-18.0f, 18.0f),
                                  78.0f, bType, rng.rangeFloat(-1.5f, 1.5f), 1.5f);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            std::snprintf(statusLine, sizeof(statusLine), "MULTIBALL %d ACTIVE!", world->activeBallCount());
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
            for (int i = 0; i < 3; ++i) {
                if (!cards[i].update(touchDown, touch.px, touch.py, dt)) continue;
                const core::BallSnapshot* primary = findPrimaryBall(*world);
                const float fx = primary ? primary->xPx : world->table().centerlineX;
                const float fy = primary ? primary->yPx : 180.0f;
                bus.push({core::EventType::CardCast, fx, fy, 1.0f, i, static_cast<uint8_t>(i)});
                if (i == 0) {
                    if (world->activeBallCount() == 0) {
                        world->spawnBall(world->table().centerlineX, 220.0f, core::BallType::Volt, 0.0f, -9.0f);
                    }
                    voltTimer = 0.28f;
                    std::snprintf(statusLine, sizeof(statusLine), "VOLT SURGE!");
                } else if (i == 1) {
                    if (world->activeBallCount() < cfg::kMaxBalls) {
                        const float sx = std::max(22.0f, std::min(216.0f, fx + ((fx < 119.0f) ? 10.0f : -10.0f)));
                        world->spawnBall(sx, std::max(44.0f, fy - 4.0f), core::BallType::Mini,
                                         (fx < 119.0f) ? 2.6f : -2.6f, -5.8f);
                    }
                    std::snprintf(statusLine, sizeof(statusLine), "SPLIT MINI BALL!");
                } else {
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
                if (hasBallInShooter(*world) || world->activeBallCount() >= cfg::kMaxBalls) world->clearBalls();
                world->spawnBallInShooter(core::BallType::Silver);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
                std::snprintf(statusLine, sizeof(statusLine), "FRESH BALL IN SHOOTER");
            }
            if (devBtn.update(touchDown, touch.px, touch.py, dt)) {
                for (int i = 0; i < 3; ++i) cards[i].resetTouch();
                devMenu.setOpen(true);
                bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
            }
        }

        if (!vfx.isHitStopped()) {
            if (voltTimer > 0.0f || magnetTimer > 0.0f) {
                cfg::TuningConfig temp = tuning;
                if (voltTimer > 0.0f) { voltTimer = std::max(0.0f, voltTimer - dt); temp.gravityMps2 = -28.0f; }
                if (magnetTimer > 0.0f) {
                    magnetTimer = std::max(0.0f, magnetTimer - dt);
                    const core::BallSnapshot* primary = findPrimaryBall(*world);
                    const float py = primary ? primary->yPx : 120.0f;
                    temp.ballLinearDamping = std::max(tuning.ballLinearDamping, 2.4f);
                    temp.gravityMps2 = (py > 132.0f) ? -18.0f : ((py < 108.0f) ? 10.0f : 0.0f);
                }
                world->applyTuning(temp);
                sandboxGravityDirty = true;
            } else if (sandboxGravityDirty) {
                world->applyTuning(tuning);
                sandboxGravityDirty = false;
            }
            world->step(dt, input, bus, rng);
        }

        if (world->isTilted()) lightShow.setBaseMode(core::LightMode::Tilt);
        else if (world->activeBallCount() > 1) lightShow.setBaseMode(core::LightMode::Multiball);
        else if (world->comboCount() >= 2) lightShow.setBaseMode(core::LightMode::Combo);
        else lightShow.setBaseMode(core::LightMode::Idle);

        processBusFeedback(bus, lightShow, xpCounter, statusLine, sizeof(statusLine));
        lightShow.update(dt, world->comboCount());
        vfx.consumeEvents(bus, rng, tuning.hitStopFrames, tuning.shakeScale);
        sfx.consumeEvents(bus, tuning.sfxEnabled);
        bus.clear();

        vfx.update(dt);
        xpCounter.step(dt);
        renderer.updateCamera(*world, tuning, dt);

        const plat::TopHudInfo hud{ 1, xpCounter.displayed(), sfxReady, magnetTimer > 0.0f };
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
            renderCommandDeck(gfx, font, statusLine, cards, wireBtn, ballBtn, devBtn, fadeAlpha);
        }
        gfx.endFrame();
    }

    world.reset();
    sfx.shutdown();
    gfx.shutdown();
    return 0;
}
