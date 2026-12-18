#pragma once

#include <3ds.h>

#include "core/event_bus.h"
#include "data/tables_data.h"
#include "data/tuning.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"
#include "platform_3ds/ui_kit.h"

namespace plat {

/**
 * @brief Bottom-screen 9-slice live physics tuner overlay with presets and hints.
 */
class DevMenu {
public:
    static constexpr int kRowsPerPage = 5;
    static constexpr int kPageCount = 3;
    static constexpr int kPresetCount = 3;

    void init();
    void setOpen(bool open);
    bool isOpen() const { return open_; }
    void toggle() { setOpen(!open_); }
    void setCurrentBiome(data::BiomeId b);
    bool consumeJumpBoss();
    bool consumeJumpBiome(data::BiomeId& outBiome);
    bool consumeJumpF20(bool& outHard);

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
    bool jumpBossRequested_ = false;
    bool jumpBiomeRequested_ = false;
    bool jumpF20Requested_ = false;
    bool jumpF20Hard_ = false;
    data::BiomeId selectedBiome_ = data::BiomeId::ArcadeCrypt;
    int page_ = 0;
    int activePreset_ = 0;
    const char* hintText_ = nullptr;

    float bannerTimer_ = 0.0f;
    char bannerText_[24]{};

    TouchButton prevBtn_{};
    TouchButton nextBtn_{};
    TouchButton presetBtns_[kPresetCount]{};
    TouchButton minusBtns_[kRowsPerPage]{};
    TouchButton plusBtns_[kRowsPerPage]{};

    TouchButton wireBtn_{};
    TouchButton godBtn_{};
    TouchButton sfxBtn_{};
    TouchButton biomeBtn_{};
    TouchButton bossBtn_{};
    TouchButton f20Btn_{};
    TouchButton h20Btn_{};

    TouchButton saveBtn_{};
    TouchButton resetBtn_{};
    TouchButton backBtn_{};
};

} // namespace plat
