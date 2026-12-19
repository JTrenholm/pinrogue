#pragma once

#include <3ds.h>
#include <algorithm>
#include <cstddef>
#include "core/tween.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"

namespace plat {

namespace ui {
inline constexpr u32 kHeader         = pal::kGoldHi;
inline constexpr u32 kSubheader      = pal::kCyanHi;
inline constexpr u32 kActionPrimary  = pal::kGoldHi;
inline constexpr u32 kActionNav      = pal::kCyanHi;
inline constexpr u32 kActionShop     = pal::kAmber;
inline constexpr u32 kActionUtil     = pal::kWhiteHi;
inline constexpr u32 kActionMuted    = pal::kSteelLight;
inline constexpr u32 kActionDanger   = pal::kCrimsonHi;
inline constexpr u32 kCurrencyCoin   = pal::kGoldHi;
inline constexpr u32 kCurrencyLegend = pal::kCyanBright;
inline constexpr u32 kFocusOutline   = pal::kCyanBright;
} // namespace ui

void drawNineSlice(const GfxEngine& gfx, size_t sheetIdx, float x, float y, float w, float h,
                   int cornerPx = 8, float depth = 0.5f,
                   u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f);

inline void drawFittedText(const PixelFont& font, const char* text, float x, float y,
                           float maxWidthPx, int scale, u32 color, TextAlign align,
                           float depth = 0.85f) {
    if (!text) return;
    if (font.measureWidth(text, scale) <= static_cast<int>(maxWidthPx)) {
        font.draw(text, x, y, scale, color, align, depth);
        return;
    }
    const int charW = std::max(1, PixelFont::kGlyphSizePx * scale);
    const int maxChars = std::max(1, static_cast<int>(maxWidthPx) / charW);
    char buf[64]{};
    const int lim = std::min(maxChars, static_cast<int>(sizeof(buf)) - 1);
    int len = 0;
    while (text[len] != '\0' && len < lim) {
        buf[len] = text[len];
        ++len;
    }
    if (text[len] != '\0' && lim >= 3) {
        buf[lim - 2] = '.';
        buf[lim - 1] = '.';
        buf[lim] = '\0';
    } else {
        buf[len] = '\0';
    }
    font.draw(buf, x, y, scale, color, align, depth);
}

struct TouchButton {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    const char* label = "";
    size_t panelSpriteIdx = 0;
    u32 labelColor = pal::kWhiteHi;
    u32 pressedTint = pal::kCyanBright;
    int labelScale = 1;
    core::SpringFloat scaleSpring{1.0f, 1.0f, 0.0f, 340.0f, 18.0f};
    bool pressed = false;
    bool hovered = false;
    bool prevTouchDown = false;

    void init(float bx, float by, float bw, float bh, const char* text,
              size_t panelIdx, int scale = 1, u32 textColor = pal::kWhiteHi);

    bool contains(int tx, int ty) const;
    bool update(bool touchDown, int tx, int ty, float dtSec);
    void draw(const GfxEngine& gfx, const PixelFont& font, float depth = 0.6f) const;
};

void drawChargeBar(const GfxEngine& gfx, float x, float y, float w, float h,
                   float ratio01, u32 fillColor, u32 bgColor = pal::kBgDeep,
                   float depth = 0.65f);

void drawFadeCurtain(const GfxEngine& gfx, float alpha01, float screenW, float screenH,
                     u32 rgbColor = pal::kOutline, float depth = 0.98f);

} // namespace plat
