#include "platform_3ds/pixel_font.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace plat {

namespace {
char normalizeAscii(char raw) {
    if (raw >= 'a' && raw <= 'z') {
        return static_cast<char>(raw - 'a' + 'A');
    }
    int code = static_cast<unsigned char>(raw);
    if (code < PixelFont::kFirstAscii || code > PixelFont::kLastAscii) {
        return ' ';
    }
    return raw;
}

int clampScale(int scale) {
    return (scale < 1) ? 1 : scale;
}
} // namespace

PixelFont::PixelFont(const GfxEngine* gfx)
    : gfx_(gfx) {}

void PixelFont::init(const GfxEngine* gfx) {
    gfx_ = gfx;
}

int PixelFont::measureWidth(const char* text, int scale) const {
    if (text == nullptr) {
        return 0;
    }
    int s = clampScale(scale);
    int len = static_cast<int>(std::strlen(text));
    return len * kGlyphSizePx * s;
}

int PixelFont::lineHeight(int scale) const {
    return kGlyphSizePx * clampScale(scale);
}

void PixelFont::draw(const char* text, float x, float y, int scale,
                     u32 color, TextAlign align, float depth, bool shadow) const {
    if (gfx_ == nullptr || text == nullptr || text[0] == '\0') {
        return;
    }

    int s = clampScale(scale);
    int widthPx = measureWidth(text, s);

    float startX = x;
    if (align == TextAlign::Center) {
        startX -= static_cast<float>(widthPx) * 0.5f;
    } else if (align == TextAlign::Right) {
        startX -= static_cast<float>(widthPx);
    }

    float cursorX = std::floor(startX);
    float drawY = std::floor(y);
    float stepX = static_cast<float>(kGlyphSizePx * s);
    float scaleF = static_cast<float>(s);

    u8 alpha = static_cast<u8>((color >> 24) & 0xFFu);
    u32 shadowColor = C2D_Color32(7, 9, 15, alpha);

    for (const char* p = text; *p != '\0'; ++p) {
        char ch = normalizeAscii(*p);
        if (ch != ' ') {
            size_t glyphIdx = static_cast<size_t>(ch - kFirstAscii);
            if (shadow) {
                gfx_->drawFontGlyph(glyphIdx, cursorX + 1.0f, drawY + 1.0f,
                                    depth, scaleF, shadowColor);
            }
            gfx_->drawFontGlyph(glyphIdx, cursorX, drawY, depth, scaleF, color);
        }
        cursorX += stepX;
    }
}

void PixelFont::drawf(float x, float y, int scale, u32 color, TextAlign align,
                      float depth, const char* fmt, ...) const {
    if (fmt == nullptr) {
        return;
    }
    char buf[128];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    draw(buf, x, y, scale, color, align, depth, true);
}

} // namespace plat
