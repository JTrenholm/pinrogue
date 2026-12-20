#pragma once

#include <3ds.h>
#include <cstddef>

#include "core/boss_system.h"
#include "core/event_bus.h"
#include "core/game_state.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/save_system.h"
#include "core/tween.h"
#include "data/balls_data.h"
#include "data/items_data.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/ui_kit.h"

namespace plat {

enum class AppScreen : uint8_t {
    Title = 0,
    NamePicker,
    MainHub,
    BallSelect,
    MetaShop,
    FreePlay,
    Logbook,
    Codex,
    Settings,
    Tutorial,
    InRun,
    Pause
};

struct DeckActions {
    bool openDev = false;
    bool toggleWire = false;
    bool toggleCam = false;
    bool settingsChanged = false;
    bool exitApp = false;
};

class DeckUi {
public:
    void init(bool showWireframes, const core::UserSettings& settings);
    void syncWireLabel(bool showWireframes);
    void notifyPhaseChanged();
    void togglePause(core::GameState& state, core::EventBus& bus);
    void scrollCarousel(int delta, const core::GameState& state, core::EventBus& bus);
    bool castFocusedCard(core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, core::EventBus& bus, core::Rng& rng);

    AppScreen screen() const { return screen_; }
    bool isInRun() const { return screen_ == AppScreen::InRun; }
    bool isAttractMode() const {
        if (screen_ == AppScreen::InRun || screen_ == AppScreen::Pause) return false;
        if (screen_ == AppScreen::Settings && settingsReturn_ == AppScreen::Pause) return false;
        return true;
    }
    void fillAttractBanner(char* outBuf, size_t outSize) const;

    DeckActions update(bool touchDown, int tx, int ty, float dtSec,
                       core::GameState& state, core::PinballWorld& world,
                       core::BossSystem& boss, cfg::TuningConfig& tuning,
                       core::UserSettings& settings, core::EventBus& bus, core::Rng& rng,
                       u32 kDown = 0, u32 kHeld = 0);

    void draw(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state,
              const core::UserSettings& settings, float fadeAlpha) const;

private:
    void enterScreen(AppScreen next);
    void resetAllButtonStates();
    void syncDynamicSockets(const core::PinballWorld& world);
    void startNewRunFlow(core::GameState& state, core::PinballWorld& world,
                         core::BossSystem& boss, core::Rng& rng);
    void startFreePlayFlow(data::BiomeId biome, core::GameState& state, core::PinballWorld& world,
                           core::BossSystem& boss, core::Rng& rng);

    void updateTitleAndName(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::EventBus& bus, DeckActions& act);
    void updateMainHub(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                       core::GameState& state, core::PinballWorld& world,
                       core::BossSystem& boss, core::EventBus& bus, core::Rng& rng, DeckActions& act);
    void updateBallSelect(bool touchDown, int tx, int ty, float dtSec, u32 kDown, core::EventBus& bus);
    void updateMetaShop(bool touchDown, int tx, int ty, float dtSec, u32 kDown, core::EventBus& bus);
    void updateFreePlay(bool touchDown, int tx, int ty, float dtSec, u32 kDown, u32 kHeld,
                        core::GameState& state, core::PinballWorld& world,
                        core::BossSystem& boss, core::EventBus& bus, core::Rng& rng);
    void updateLogbook(bool touchDown, int tx, int ty, float dtSec, u32 kDown, u32 kHeld, core::EventBus& bus);
    void updateCodex(bool touchDown, int tx, int ty, float dtSec, u32 kDown, u32 kHeld, core::EventBus& bus);
    void updateTutorial(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                        core::GameState& state, core::PinballWorld& world,
                        core::BossSystem& boss, core::EventBus& bus, core::Rng& rng);
    void updateSettings(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                        core::GameState& state, core::PinballWorld& world,
                        core::BossSystem& boss, cfg::TuningConfig& tuning,
                        core::UserSettings& settings, core::EventBus& bus, DeckActions& act);
    void updatePause(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                     core::GameState& state, core::PinballWorld& world,
                     core::BossSystem& boss, core::EventBus& bus, DeckActions& act);
    void updateInRun(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                     core::GameState& state, core::PinballWorld& world,
                     core::BossSystem& boss, cfg::TuningConfig& tuning,
                     core::EventBus& bus, core::Rng& rng, DeckActions& act);
    void updateCarousel(bool touchDown, int tx, int ty, float dtSec,
                        core::GameState& state, core::PinballWorld& world,
                        core::BossSystem& boss, core::EventBus& bus, core::Rng& rng,
                        bool allowCast = true);

    void drawTitleScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawNamePickerScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawMainHubScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawBallSelectScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawMetaShopScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawFreePlayScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawFreePlayDeck(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state) const;
    void drawLogbookScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawCodexScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawTutorialScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawSettingsScreen(const GfxEngine& gfx, const PixelFont& font,
                            const core::UserSettings& settings) const;
    void drawPauseScreen(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state) const;

    void drawPlayDeck(const GfxEngine& gfx, const PixelFont& font, const core::GameState& state,
                      const core::UserSettings& settings, bool inspectMode = false) const;
    void drawOffersScreen(const GfxEngine& gfx, const PixelFont& font,
                          const core::GameState& state, const char* title,
                          const char* subLine, bool isCoins, bool isFree, bool showDeckBtn = false) const;
    void drawRouletteScreen(const GfxEngine& gfx, const PixelFont& font,
                            const core::GameState& state) const;
    void drawSummaryScreen(const GfxEngine& gfx, const PixelFont& font,
                           const core::GameState& state) const;
    void drawSocketBlueprintScreen(const GfxEngine& gfx, const PixelFont& font,
                                   const core::GameState& state) const;
    void drawBoardOverviewScreen(const GfxEngine& gfx, const PixelFont& font,
                                 const core::GameState& state) const;

    core::SaveSlot slots_[core::kMaxSaveSlots]{};
    int activeSlotIdx_ = -1;
    int pendingSlotIdx_ = 0;
    data::StarterBallId selectedBall_ = data::StarterBallId::Steel;

    AppScreen screen_ = AppScreen::Title;
    AppScreen settingsReturn_ = AppScreen::Title;
    core::RunPhase lastPhase_ = core::RunPhase::None;
    bool lastPlacingSocket_ = false;
    bool lastBoardIntro_ = false;
    bool lastFreePlayOver_ = false;
    bool waitTouchRelease_ = false;
    bool confirmAbandon_ = false;
    bool inspectingDeck_ = false;
    int menuCursor_ = 0;

    char nameBuf_[13]{};
    int nameLen_ = 0;
    int pressedKeyIdx_ = -1;
    int ballBrowseIdx_ = 0;
    int metaTab_ = 0;
    int metaPoolPage_ = 0;
    uint8_t selectedModeFlags_ = 0;
    int codexTab_ = 0;
    int codexCursor_ = 0;
    int codexScrollIdx_ = 0;
    bool rouletteSpinning_ = false;
    float rouletteSpinTimer_ = 0.0f;
    float rouletteTickAccum_ = 0.0f;
    int rouletteVisualPick_ = 0;
    int rouletteFinalPick_ = 0;
    int logbookTab_ = 0;
    float logbookScrollY_ = 0.0f;
    bool draggingLogbook_ = false;
    int logbookLastY_ = 0;
    float freePlayScrollY_ = 0.0f;
    bool draggingFreePlay_ = false;
    int freePlayLastY_ = 0;
    float deleteHoldSec_ = 0.0f;

    data::Vec2 socketMapPts_[cfg::kMaxSockets]{};
    int socketMapCount_ = cfg::kMaxSockets;
    const char* socketBiomeName_ = "ARCADE CRYPT";

    core::SpringFloat carouselScroll_{0.0f, 0.0f, 0.0f, 220.0f, 20.0f};
    core::SpringFloat cardFocus_[data::kMaxHandCards]{};
    int focusedCard_ = 0;
    int lastSnappedCard_ = 0;
    float carouselTimeSec_ = 0.0f;
    float deckShake_ = 0.0f;
    float castRecoil_ = 0.0f;
    bool draggingCarousel_ = false;
    bool dragMoved_ = false;
    int dragStartX_ = 0;
    int dragLastX_ = 0;
    int dragLastY_ = 0;
    float dragStartScroll_ = 0.0f;
    float dragVelIdx_ = 0.0f;

    TouchButton menuBtns_[8]{};
    TouchButton setBtns_[8]{};
    TouchButton prevBtn_{};
    TouchButton nextBtn_{};
    TouchButton wireBtn_{};
    TouchButton pauseBtn_{};
    TouchButton deckPeekBtn_{};
    TouchButton devBtn_{};
    TouchButton primaryBtn_{};
    TouchButton secondaryBtn_{};
    TouchButton backBtn_{};
    TouchButton deleteBtn_{};
    TouchButton offerBtns_[4]{};
    TouchButton shopUtilBtns_[4]{};
    TouchButton rouletteBtns_[2]{};
    TouchButton socketBtns_[cfg::kMaxSockets]{};
    TouchButton cancelSocketBtn_{};
};

bool hasDedicatedCardSprite(const data::ItemDef& def, size_t& outSpriteIdx);
size_t itemIconSpriteForDef(const data::ItemDef& def);
void drawItemIcon(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                  float maxBoxPx, float depth);
void drawStarterBallIcon(const GfxEngine& gfx, const data::StarterBallDef& def,
                         float cx, float cy, float scale, float depth);
void drawCardArt(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                 float scale, float angleRad, float depth, bool ready, bool isFocused);
void drawFocusOutline(const GfxEngine& gfx, float x, float y, float w, float h, float depth = 0.80f);

} // namespace plat









