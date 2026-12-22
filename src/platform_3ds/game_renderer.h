#pragma once

#include <cstdint>

#include "core/event_bus.h"
#include "core/light_show.h"
#include "core/pinball_world.h"
#include "core/save_system.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/vfx_engine.h"

namespace core {
class BossSystem;
class GameState;
}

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
    bool ignitionActive = false;
    bool overdriveBoardActive = false;
    bool buildPhaseActive = false;
    bool wantPortalRamp = false;
    bool wantPortalDrop = false;
    float diveHold01 = 0.0f;
    int coins = 0;
    float dread01 = 0.0f;
    bool inBossBattle = false;
    bool isRunSummary = false;
    bool inFreePlay = false;
    int32_t freePlayScore = 0;
    int32_t freePlayBest = 0;
    bool inEncounter = false;
    float encounterProg01 = 0.0f;
    char encounterLine1[36]{};
    char encounterLine2[36]{};
    bool inDailyObj = false;
    float dailyProg01 = 0.0f;
    char dailyLine1[36]{};
    char dailyLine2[36]{};
    int bossHullHearts = 3;
    int prepBallsLeft = 3;
    bool attractMode = false;
    core::ColorblindMode colorblind = core::ColorblindMode::Default;
    char attractBanner[36]{};
    bool hasToast = false;
    float toastTimer = 0.0f;
    char toastTitle[28]{};
    char toastDetail[48]{};
    uint8_t equippedPaletteId = 0;
    uint8_t equippedFlipperId = 0;
    uint8_t equippedBumperId = 0;
    uint8_t equippedTrailId = 0;
};

inline u32 cbColor(u32 baseCol, core::ColorblindMode mode) {
    if (mode == core::ColorblindMode::Deuteranopia) {
        if (baseCol == pal::kCrimson) return pal::kAmber;
        if (baseCol == pal::kCrimsonHi) return pal::kGoldHi;
        if (baseCol == pal::kCrimsonDark) return pal::kBrassDark;
        if (baseCol == pal::kVioletBright) return pal::kWhiteHi;
        if (baseCol == pal::kVioletHi) return pal::kCyanHi;
    } else if (mode == core::ColorblindMode::HighContrast) {
        if (baseCol == pal::kCrimson) return pal::kCrimsonHi;
        if (baseCol == pal::kAmber) return pal::kGoldHi;
        if (baseCol == pal::kCyanBright) return pal::kCyanHi;
        if (baseCol == pal::kVioletBright) return pal::kWhiteHi;
        if (baseCol == pal::kSteelLight) return pal::kWhiteHi;
    }
    return baseCol;
}

class GameRenderer {
public:
    void reset();
    void clearTransientState();

    void setCameraMode(CameraMode mode) { mode_ = mode; }
    void toggleCameraMode();
    CameraMode cameraMode() const { return mode_; }
    float cameraY() const { return cameraY_; }

    void consumeEvents(const core::EventBus& bus);
    void triggerCinematicPan(float worldYPx, float durationSec, bool cancelOnLaunch = true);

    void updateCamera(const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                      float dtSec, bool focusSockets = false, bool attractMode = false);

    void renderTop(const GfxEngine& gfx, const PixelFont& font, const VfxEngine& vfx,
                   const core::PinballWorld& world, const core::LightShow& lightShow,
                   const cfg::TuningConfig& tuning, const TopHudInfo& hud, float fadeAlpha,
                   const core::BossSystem* boss = nullptr,
                   const core::GameState* state = nullptr,
                   float stereoBase = 0.0f) const;

private:
    void drawBiomeFloor(const GfxEngine& gfx, data::BiomeId b, int boardH, float boardX, float boardY, float scale) const;
    void drawTableHardware(const GfxEngine& gfx, const core::PinballWorld& world,
                           core::ColorblindMode cb, float boardX, float boardY, float scale,
                           bool overdriveBoardActive = false, uint8_t equippedBumperId = 0) const;
    void drawOverheadWireformAndBalls(const GfxEngine& gfx, const core::PinballWorld& world,
                                      float boardX, float boardY, float scale,
                                      int16_t primaryBallContentIdx, bool isGildedBall,
                                      float stereoBase = 0.0f) const;
    void drawTrailsAndWireframes(const GfxEngine& gfx, const core::PinballWorld& world,
                                 bool showWireframes, core::ColorblindMode cb,
                                 float boardX, float boardY, float scale,
                                 bool ignitionActive = false, uint8_t equippedTrailId = 0,
                                 float stereoBase = 0.0f) const;
    void drawMountedPieces(const GfxEngine& gfx, const core::PinballWorld& world,
                           const core::GameState* state, float boardX, float boardY, float scale) const;
    void drawBossLayer(const GfxEngine& gfx, const PixelFont& font,
                       const core::BossSystem* boss, const TopHudInfo& hud,
                       float boardX, float boardY, float scale, float stereoBase = 0.0f) const;
    void drawEncounterOverlay(const GfxEngine& gfx, const PixelFont& font, const TopHudInfo& hud) const;
    void drawBezelsAndHud(const GfxEngine& gfx, const PixelFont& font,
                          const core::PinballWorld& world, const cfg::TuningConfig& tuning,
                          const TopHudInfo& hud, const core::BossSystem* boss) const;
    void drawAttractOverlay(const GfxEngine& gfx, const PixelFont& font,
                            const TopHudInfo& hud) const;

    float cameraY_ = 0.0f;
    float animTimeSec_ = 0.0f;
    float cinemaTimer_ = 0.0f;
    float cinemaTargetY_ = 128.0f;
    bool cinemaCancelOnLaunch_ = true;
    float arenaRetract01_ = 0.0f;
    CameraMode mode_ = CameraMode::Follow;
};

}
