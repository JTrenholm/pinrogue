#pragma once

#include <cstdint>

#include "core/light_show.h"
#include "core/pinball_world.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/vfx_engine.h"

namespace core {
class BossSystem;
class GameState;
} // namespace core

namespace plat {

enum class CameraMode : uint8_t {
    Follow = 0,
    LowerLock
};

struct TopHudInfo {
    int floorNum = 1;
    int displayedXp = 0;
    bool sfxReady = false;
    bool magnetActive = false;
    bool buildPhaseActive = false;
    float diveHold01 = 0.0f;
    int coins = 0;
    float dread01 = 0.0f;
    bool inBossBattle = false;
    bool isRunSummary = false;
    int bossHullHearts = 3;
    int prepBallsLeft = 3;
};

/**
 * @brief 6-layer top-screen pinball renderer with damped follow-cam, end-pivoted flippers, and wireframes.
 */
class GameRenderer {
public:
    void reset();

    void setCameraMode(CameraMode mode) { mode_ = mode; }
    void toggleCameraMode();
    CameraMode cameraMode() const { return mode_; }
    float cameraY() const { return cameraY_; }

    void updateCamera(const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                      float dtSec, bool focusSockets = false);

    void renderTop(const GfxEngine& gfx, const PixelFont& font, const VfxEngine& vfx,
                   const core::PinballWorld& world, const core::LightShow& lightShow,
                   const cfg::TuningConfig& tuning, const TopHudInfo& hud, float fadeAlpha,
                   const core::BossSystem* boss = nullptr,
                   const core::GameState* state = nullptr) const;

private:
    void drawMountedPieces(const GfxEngine& gfx, const core::PinballWorld& world,
                           const core::GameState* state, float boardX, float boardY) const;
    void drawBossLayer(const GfxEngine& gfx, const PixelFont& font,
                       const core::BossSystem* boss, float boardX, float boardY) const;
    float cameraY_ = 0.0f;
    float animTimeSec_ = 0.0f;
    CameraMode mode_ = CameraMode::Follow;
};

} // namespace plat
