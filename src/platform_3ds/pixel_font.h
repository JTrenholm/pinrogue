#pragma once

#include <3ds.h>
#include "platform_3ds/gfx_engine.h"

namespace plat {

enum class TextAlign {
    Left,
    Center,
    Right
};

/**
 * @brief Crisp 8x8 bitmap pixel font renderer backed by font.t3x (ASCII 32..95).
 */
class PixelFont {
public:
    static constexpr int kGlyphSizePx = 8;
    static constexpr int kFirstAscii = 32;
    static constexpr int kLastAscii = 95;

    explicit PixelFont(const GfxEngine* gfx = nullptr);

    void init(const GfxEngine* gfx);

    int measureWidth(const char* text, int scale = 1) const;
    int lineHeight(int scale = 1) const;

    void draw(const char* text, float x, float y, int scale = 1,
              u32 color = pal::kWhiteHi, TextAlign align = TextAlign::Left,
              float depth = 0.85f, bool shadow = true) const;

    void drawf(float x, float y, int scale, u32 color, TextAlign align,
               float depth, const char* fmt, ...) const;

private:
    const GfxEngine* gfx_ = nullptr;
};

} // namespace plat
