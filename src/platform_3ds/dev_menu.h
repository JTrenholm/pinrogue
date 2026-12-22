#pragma once

#include <3ds.h>

#include "core/event_bus.h"
#include "data/tables_data.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/ui_kit.h"

namespace plat {

enum class DevGrantAction : uint8_t {
    None = 0,
    AddCoins200,
    AddLegend500,
    AddShards25,
    ChargeHand,
    UnlockFreePlay,
    UnlockBallsModes,
    UnlockAllItems
};

class DevMenu {
public:
    static constexpr int kRowsPerPage = 5;
    static constexpr int kPageCount = 4;
    static constexpr int kPresetCount = 3;
    static constexpr int kGrantButtonCount = 7;

    void init();
    void setOpen(bool open);
    bool isOpen() const { return open_; }
    void toggle() { setOpen(!open_); }
    bool stereoTestOverride() const { return stereoTestOverride_; }
    void setCurrentBiome(data::BiomeId b);
    bool consumeJumpBoss();
    bool consumeJumpBiome(data::BiomeId& outBiome);
    bool consumeJumpF20(bool& outHard);
    DevGrantAction consumeGrantAction();

    bool update(bool touchDown, int tx, int ty, float dtSec,
                cfg::TuningConfig& tuning, core::EventBus& bus);

    void draw(const GfxEngine& gfx, const PixelFont& font,
              const cfg::TuningConfig& tuning) const;

private:
    void clearButtonStates();
    void syncPresetButtons();
    void syncToggleLabels(const cfg::TuningConfig& tuning);

    bool open_ = false;
    bool waitTouchRelease_ = false;
    bool stereoTestOverride_ = false;
    bool jumpBossRequested_ = false;
    bool jumpBiomeRequested_ = false;
    bool jumpF20Requested_ = false;
    bool jumpF20Hard_ = false;
    DevGrantAction pendingGrant_ = DevGrantAction::None;
    data::BiomeId selectedBiome_ = data::BiomeId::ArcadeCrypt;
    int page_ = 0;
    int activePreset_ = 0;
    const char* hintText_ = nullptr;

    float bannerTimer_ = 0.0f;
    char bannerText_[28]{};

    TouchButton prevBtn_{};
    TouchButton nextBtn_{};
    TouchButton presetBtns_[kPresetCount]{};
    TouchButton minusBtns_[kRowsPerPage]{};
    TouchButton plusBtns_[kRowsPerPage]{};
    TouchButton grantBtns_[kGrantButtonCount]{};

    TouchButton wireBtn_{};
    TouchButton godBtn_{};
    TouchButton sfxBtn_{};
    TouchButton stereoBtn_{};
    TouchButton biomeBtn_{};
    TouchButton bossBtn_{};
    TouchButton f20Btn_{};
    TouchButton h20Btn_{};

    TouchButton saveBtn_{};
    TouchButton resetBtn_{};
    TouchButton backBtn_{};
};

}
