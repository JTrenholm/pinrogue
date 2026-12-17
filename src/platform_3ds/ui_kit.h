#pragma once

#include <3ds.h>
#include <cstddef>
#include "core/tween.h"
#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"

namespace plat {

/**
 * @brief Draws a 9-slice beveled panel without stretching corner caps.
 */
void drawNineSlice(const GfxEngine& gfx, size_t sheetIdx, float x, float y, float w, float h,
                   int cornerPx = 8, float depth = 0.5f,
                   u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f);

/**
 * @brief Touch-enabled 9-slice button with spring-animated press/release bounce.
 */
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

/**
 * @brief Draws an outlined pixel progress/charge bar with a subtle top highlight.
 */
void drawChargeBar(const GfxEngine& gfx, float x, float y, float w, float h,
                   float ratio01, u32 fillColor, u32 bgColor = pal::kBgDeep,
                   float depth = 0.65f);

/**
 * @brief Draws a full-screen fade curtain at the requested opacity [0..1].
 */
void drawFadeCurtain(const GfxEngine& gfx, float alpha01, float screenW, float screenH,
                     u32 rgbColor = pal::kOutline, float depth = 0.98f);

} // namespace plat
