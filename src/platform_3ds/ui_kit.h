#pragma once

#include <3ds.h>
#include <algorithm>
#include <cstddef>
#include <cstring>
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
}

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

namespace detail {

inline int splitWrappedLines(const char* text, int maxChars, int maxLines, char outLines[4][64]) {
    if (!text) return 0;
    if (maxChars < 1) maxChars = 1;
    if (maxLines < 1) maxLines = 1;
    if (maxLines > 4) maxLines = 4;
    const char* cur = text;
    int lineCount = 0;
    while (*cur != '\0' && lineCount < maxLines) {
        while (*cur == ' ') ++cur;
        if (*cur == '\0') break;
        const size_t remLen = std::strlen(cur);
        if (static_cast<int>(remLen) <= maxChars) {
            const size_t cp = std::min<size_t>(remLen, 63);
            std::memcpy(outLines[lineCount], cur, cp);
            outLines[lineCount][cp] = '\0';
            ++lineCount;
            break;
        }
        if (lineCount == maxLines - 1) {
            const size_t cp = std::min<size_t>(remLen, 63);
            std::memcpy(outLines[lineCount], cur, cp);
            outLines[lineCount][cp] = '\0';
            ++lineCount;
            break;
        }
        int sp = -1;
        for (int k = maxChars; k >= 1; --k) {
            if (cur[k] == ' ') {
                sp = k;
                break;
            }
        }
        int split = maxChars;
        if (sp > 0) {
            const char* after = cur + sp;
            while (*after == ' ') ++after;
            const int afterLen = static_cast<int>(std::strlen(after));
            if (afterLen <= (maxLines - 1 - lineCount) * maxChars) {
                split = sp;
            }
        } else {
            bool hasSpace = false;
            for (size_t i = 0; i < remLen; ++i) {
                if (cur[i] == ' ') {
                    hasSpace = true;
                    break;
                }
            }
            if (!hasSpace && static_cast<int>(remLen) <= (maxLines - lineCount) * maxChars) {
                split = static_cast<int>((remLen + 1) / 2);
            }
        }
        if (split > 63) split = 63;
        std::memcpy(outLines[lineCount], cur, static_cast<size_t>(split));
        outLines[lineCount][split] = '\0';
        ++lineCount;
        cur += split;
    }
    return lineCount;
}

}

inline void drawWrappedCenteredText(const PixelFont& font, const char* text, float cx, float topY,
                                    float maxW, float lineStepY, u32 col, float depth,
                                    int maxLines = 2) {
    if (!text) return;
    const int maxChars = std::max(1, static_cast<int>(maxW) / PixelFont::kGlyphSizePx);
    char lines[4][64]{};
    const int lineCount = detail::splitWrappedLines(text, maxChars, maxLines, lines);
    if (lineCount <= 0) return;
    if (lineCount == 1 && maxLines >= 2) {
        drawFittedText(font, lines[0], cx, topY + lineStepY * 0.5f, maxW, 1, col, TextAlign::Center, depth);
        return;
    }
    for (int i = 0; i < lineCount; ++i) {
        drawFittedText(font, lines[i], cx, topY + static_cast<float>(i) * lineStepY,
                       maxW, 1, col, TextAlign::Center, depth);
    }
}

inline void drawWrappedLeftText(const PixelFont& font, const char* text, float leftX, float topY,
                                float maxW, float lineStepY, u32 col, float depth,
                                int maxLines = 2) {
    if (!text) return;
    const int maxChars = std::max(1, static_cast<int>(maxW) / PixelFont::kGlyphSizePx);
    char lines[4][64]{};
    const int lineCount = detail::splitWrappedLines(text, maxChars, maxLines, lines);
    for (int i = 0; i < lineCount; ++i) {
        drawFittedText(font, lines[i], leftX, topY + static_cast<float>(i) * lineStepY,
                       maxW, 1, col, TextAlign::Left, depth);
    }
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

}
