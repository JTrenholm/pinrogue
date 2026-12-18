#pragma once

#include <3ds.h>

#include "core/boss_system.h"
#include "core/event_bus.h"
#include "core/game_state.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/ui_kit.h"

namespace plat {

struct DeckActions {
    bool openDev = false;
    bool toggleWire = false;
    bool jumpBoss = false;
    bool startNewRun = false;
};

/**
 * @brief Bottom-screen touch UI covering live Command Deck and all roguelite run phases.
 */
class DeckUi {
public:
    static constexpr int kVisibleCards = 3;

    void init(bool showWireframes);
    void syncWireLabel(bool showWireframes);
    void notifyPhaseChanged();

    DeckActions update(bool touchDown, int tx, int ty, float dtSec,
                       core::GameState& state, core::PinballWorld& world,
                       core::BossSystem& boss, cfg::TuningConfig& tuning,
                       core::EventBus& bus, core::Rng& rng);

    void draw(const GfxEngine& gfx, const PixelFont& font,
              const core::GameState& state, float fadeAlpha) const;

private:
    void drawPlayDeck(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state) const;
    void drawOffersScreen(const GfxEngine& gfx, const PixelFont& font,
                          const core::GameState& state, const char* title,
                          const char* subLine, bool isCoins, bool isFree) const;
    void drawRouletteScreen(const GfxEngine& gfx, const PixelFont& font,
                            const core::GameState& state) const;
    void drawSummaryScreen(const GfxEngine& gfx, const PixelFont& font,
                           const core::GameState& state) const;
    void drawSocketBlueprintScreen(const GfxEngine& gfx, const PixelFont& font,
                                   const core::GameState& state) const;

    TouchButton cardBtns_[kVisibleCards]{};
    TouchButton prevPageBtn_{};
    TouchButton nextPageBtn_{};
    TouchButton wireBtn_{};
    TouchButton midActionBtn_{};
    TouchButton devBtn_{};

    TouchButton offerBtns_[3]{};
    TouchButton primaryBottomBtn_{};
    TouchButton secondaryBottomBtn_{};
    TouchButton rouletteBtns_[2]{};
    TouchButton socketBtns_[cfg::kMaxSockets]{};
    TouchButton cancelSocketBtn_{};

    int page_ = 0;
    core::RunPhase lastPhase_ = core::RunPhase::None;
    bool lastPlacingSocket_ = false;
    bool waitTouchRelease_ = false;
};

} // namespace plat
