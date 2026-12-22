#pragma once

#include <3ds.h>
#include <cstddef>

#include "core/boss_system.h"
#include "core/daily_save.h"
#include "core/event_bus.h"
#include "core/seed_codec.h"
#include "core/game_state.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/save_system.h"
#include "core/tween.h"
#include "data/balls_data.h"
#include "data/custom_table.h"
#include "data/items_data.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/qr_card.h"
#include "platform_3ds/qr_scanner.h"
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
    SeedMenu,
    TableBuilder,
    QrScanner,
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
    void consumeEvents(const core::EventBus& bus, float dtSec);
    void clearTransientHud();
    bool consumeVisualReset() { const bool r = visualResetPending_; visualResetPending_ = false; return r; }

    AppScreen screen() const { return screen_; }
    bool isInRun() const { return screen_ == AppScreen::InRun; }
    bool isBuilderTestPlay() const { return builderTestMode_ && screen_ == AppScreen::InRun; }
    bool isAttractMode() const {
        if (screen_ == AppScreen::InRun || screen_ == AppScreen::Pause ||
            screen_ == AppScreen::TableBuilder || screen_ == AppScreen::QrScanner) return false;
        if (screen_ == AppScreen::Settings && settingsReturn_ == AppScreen::Pause) return false;
        if (screen_ == AppScreen::Tutorial && tutorialReturn_ == AppScreen::Settings &&
            settingsReturn_ == AppScreen::Pause) return false;
        return true;
    }
    void returnToBuilderFromTest(core::GameState& state, core::PinballWorld& world,
                                 core::BossSystem& boss, core::EventBus& bus);
    void drawBuilderTopOverlay(const GfxEngine& gfx, const PixelFont& font,
                               const core::PinballWorld& world) const;
    void drawQrScannerTop(const GfxEngine& gfx, const PixelFont& font) const;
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
    void startSeededRunFlow(const core::SeedSpec& spec, core::GameState& state,
                            core::PinballWorld& world, core::BossSystem& boss, core::Rng& rng);
    void startDailyRunFlow(uint32_t ymd, core::GameState& state,
                           core::PinballWorld& world, core::BossSystem& boss, core::EventBus& bus, core::Rng& rng);
    void refreshCustomTablesList();
    void refreshSavedQrGallery();
    void rebuildGallerySelection();
    void openSavedQrGallery(AppScreen returnTo);
    bool updateAboutModal(bool touchDown, int tx, int ty, float dtSec, u32 kDown, core::EventBus& bus);
    void drawAboutModal(const GfxEngine& gfx, const PixelFont& font) const;
    void startFreePlayFlow(data::BiomeId biome, core::GameState& state, core::PinballWorld& world,
                           core::BossSystem& boss, core::Rng& rng);
    void startCustomFreePlayFlow(const data::CustomTableSpec& spec, bool fromBuilder,
                                 core::GameState& state, core::PinballWorld& world,
                                 core::BossSystem& boss, core::Rng& rng);
    void openTableBuilder(const data::CustomTableSpec& spec, const char* filePath,
                          int initialMode, core::PinballWorld& world);
    void syncBuilderWorld(core::PinballWorld& world);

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
    void updateSeedMenu(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                        core::GameState& state, core::PinballWorld& world,
                        core::BossSystem& boss, core::EventBus& bus, core::Rng& rng);
    void updateTableBuilder(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::PinballWorld& world,
                            core::BossSystem& boss, core::EventBus& bus, core::Rng& rng);
    void openQrScanner(AppScreen returnTo, bool expectTable);
    void updateQrScanner(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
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
    void drawSeedMenuScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawTableBuilderScreen(const GfxEngine& gfx, const PixelFont& font) const;
    void drawQrScannerScreen(const GfxEngine& gfx, const PixelFont& font) const;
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
    void updateForgeOverlay(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                            core::GameState& state, core::EventBus& bus);
    void drawForgeOverlay(const GfxEngine& gfx, const PixelFont& font,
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
    AppScreen tutorialReturn_ = AppScreen::InRun;
    int tutorialPage_ = 0;
    core::RunPhase lastPhase_ = core::RunPhase::None;
    bool lastPlacingSocket_ = false;
    bool lastBoardIntro_ = false;
    bool lastForgeActive_ = false;
    int forgeScroll_ = 0;
    bool lastFreePlayOver_ = false;
    bool visualResetPending_ = false;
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
    int metaCosCat_ = 0;
    int metaCosPage_ = 0;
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

    float relicFlash01(uint16_t itemId) const;
    char dmdMain_[28]{};
    char dmdSub_[32]{};
    u32 dmdColor_ = pal::kGoldHi;
    float dmdTimer_ = 0.0f;
    float dmdDuration_ = 1.0f;
    int dmdPriority_ = 0;
    static constexpr int kMaxRelicFlashes = 8;
    uint16_t relicFlashIds_[kMaxRelicFlashes]{};
    float relicFlashTimers_[kMaxRelicFlashes]{};

    char seedBuf_[9]{};
    int seedLen_ = 0;
    int pressedSeedKey_ = -1;
    char summarySeedStr_[16]{};
    QrMatrix summaryQr_{};
    bool summaryQrReady_ = false;
    bool summaryBmpSaved_ = false;
    core::DailyRecord cachedDaily_{};
    uint32_t cachedDailyYmd_ = 0u;

    static constexpr int kMaxSavedSeeds = 32;
    int seedMenuTab_ = 0;
    SavedSeedEntry savedSeeds_[kMaxSavedSeeds]{};
    int savedSeedCount_ = 0;
    int qrGalleryIdx_ = 0;
    QrMatrix qrGalleryQr_{};
    bool qrGalleryQrReady_ = false;
    bool qrGalleryBmpSaved_ = false;
    data::CustomTableSpec qrGallerySpec_{};
    bool qrGallerySpecValid_ = false;

    bool aboutModalOpen_ = false;
    uint16_t aboutModalItemId_ = 0;

    static constexpr int kMaxCustomList = 24;
    int freePlayTab_ = 0;
    data::CustomTableEntry customList_[kMaxCustomList]{};
    int customListCount_ = 0;
    data::CustomTableSpec builderSpec_{};
    data::TableValidationResult builderVal_{};
    char builderFilePath_[96]{};
    char builderMsg_[44]{};
    int builderMode_ = 0;
    int builderTool_ = 0;
    bool builderHasAnchor_ = false;
    uint8_t builderAnchorX_ = 119;
    uint8_t builderAnchorYHalf_ = 80;
    bool builderTestMode_ = false;
    bool builderCanvasHeld_ = false;
    int pressedBuilderBtn_ = -1;
    int builderNameKey_ = -1;
    QrMatrix builderQr_{};
    size_t builderBinBytes_ = 0;
    bool builderQrReady_ = false;
    bool builderBmpSaved_ = false;
    float builderAnimSec_ = 0.0f;
    QrScanner qrScanner_{};
    AppScreen qrReturnScreen_ = AppScreen::FreePlay;
    AppScreen seedReturnScreen_ = AppScreen::MainHub;
    bool qrExpectTable_ = true;
    char qrResultMsg_[48]{};

    TouchButton menuBtns_[8]{};
    TouchButton setBtns_[9]{};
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

size_t itemIconSpriteForDef(const data::ItemDef& def);
void drawItemIcon(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                  float maxBoxPx, float depth);
void drawStarterBallIcon(const GfxEngine& gfx, const data::StarterBallDef& def,
                         float cx, float cy, float scale, float depth);
void drawCardArt(const GfxEngine& gfx, const data::ItemDef& def, float cx, float cy,
                 float scale, float angleRad, float depth, bool ready, bool isFocused);
void drawFocusOutline(const GfxEngine& gfx, float x, float y, float w, float h, float depth = 0.80f);

}
