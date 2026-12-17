#include "platform_3ds/ui_kit.h"

#include <algorithm>
#include <cmath>

namespace plat {

void drawNineSlice(const GfxEngine& gfx, size_t sheetIdx, float x, float y, float w, float h,
                   int cornerPx, float depth, u32 tintColor, float tintBlend) {
    if (w <= 0.0f || h <= 0.0f || cornerPx <= 0) {
        return;
    }

    float srcW = 0.0f;
    float srcH = 0.0f;
    if (!gfx.getSpriteSize(sheetIdx, srcW, srcH) || srcW <= 0.0f || srcH <= 0.0f) {
        return;
    }

    float c = static_cast<float>(cornerPx);
    float srcC = std::min(c, std::min(srcW * 0.5f, srcH * 0.5f));
    float dstCX = std::min(c, w * 0.5f);
    float dstCY = std::min(c, h * 0.5f);

    float sx[3] = { 0.0f, srcC, srcW - srcC };
    float sw[3] = { srcC, std::max(0.0f, srcW - 2.0f * srcC), srcC };
    float sy[3] = { 0.0f, srcC, srcH - srcC };
    float sh[3] = { srcC, std::max(0.0f, srcH - 2.0f * srcC), srcC };

    float dx[3] = { x, x + dstCX, x + w - dstCX };
    float dw[3] = { dstCX, std::max(0.0f, w - 2.0f * dstCX), dstCX };
    float dy[3] = { y, y + dstCY, y + h - dstCY };
    float dh[3] = { dstCY, std::max(0.0f, h - 2.0f * dstCY), dstCY };

    for (int row = 0; row < 3; ++row) {
        if (dh[row] <= 0.0f || sh[row] <= 0.0f) {
            continue;
        }
        for (int col = 0; col < 3; ++col) {
            if (dw[col] <= 0.0f || sw[col] <= 0.0f) {
                continue;
            }
            gfx.drawSubImage(sheetIdx, sx[col], sy[row], sw[col], sh[row],
                             dx[col], dy[row], dw[col], dh[row],
                             depth, tintColor, tintBlend);
        }
    }
}

void TouchButton::init(float bx, float by, float bw, float bh, const char* text,
                       size_t panelIdx, int scale, u32 textColor) {
    x = bx;
    y = by;
    w = bw;
    h = bh;
    label = (text != nullptr) ? text : "";
    panelSpriteIdx = panelIdx;
    labelScale = (scale < 1) ? 1 : scale;
    labelColor = textColor;
    pressedTint = pal::kCyanBright;
    scaleSpring = core::SpringFloat{1.0f, 1.0f, 0.0f, 340.0f, 18.0f};
    pressed = false;
    hovered = false;
    prevTouchDown = false;
}

bool TouchButton::contains(int tx, int ty) const {
    float fx = static_cast<float>(tx);
    float fy = static_cast<float>(ty);
    return fx >= x && fx < (x + w) && fy >= y && fy < (y + h);
}

bool TouchButton::update(bool touchDown, int tx, int ty, float dtSec) {
    bool triggered = false;

    if (touchDown) {
        if (!prevTouchDown) {
            if (contains(tx, ty)) {
                pressed = true;
                hovered = true;
            }
        } else if (pressed) {
            hovered = contains(tx, ty);
        }
        scaleSpring.target = (pressed && hovered) ? 0.93f : 1.0f;
    } else {
        if (prevTouchDown && pressed && hovered) {
            triggered = true;
            scaleSpring.impulse(2.8f);
        }
        pressed = false;
        hovered = false;
        scaleSpring.target = 1.0f;
    }

    prevTouchDown = touchDown;
    scaleSpring.step(dtSec);
    return triggered;
}

void TouchButton::draw(const GfxEngine& gfx, const PixelFont& font, float depth) const {
    float scale = std::max(0.8f, std::min(1.15f, scaleSpring.value));
    float sw = w * scale;
    float sh = h * scale;
    float sx = x + (w - sw) * 0.5f;
    float sy = y + (h - sh) * 0.5f;

    bool activePress = pressed && hovered;
    u32 tint = activePress ? pressedTint : 0xFFFFFFFFu;
    float blend = activePress ? 0.22f : 0.0f;

    drawNineSlice(gfx, panelSpriteIdx, sx, sy, sw, sh, 8, depth, tint, blend);

    float textX = x + w * 0.5f;
    float textY = y + (h - static_cast<float>(font.lineHeight(labelScale))) * 0.5f
                  + (activePress ? 1.0f : 0.0f);
    font.draw(label, textX, textY, labelScale, labelColor, TextAlign::Center, depth + 0.02f, true);
}

void drawChargeBar(const GfxEngine& gfx, float x, float y, float w, float h,
                   float ratio01, u32 fillColor, u32 bgColor, float depth) {
    if (w <= 2.0f || h <= 2.0f) {
        return;
    }
    gfx.drawRectSolid(x, y, w, h, depth, pal::kOutline);
    gfx.drawRectSolid(x + 1.0f, y + 1.0f, w - 2.0f, h - 2.0f, depth + 0.01f, bgColor);

    float fillW = std::floor((w - 2.0f) * core::clamp01(ratio01) + 0.5f);
    if (fillW > 0.0f) {
        gfx.drawRectSolid(x + 1.0f, y + 1.0f, fillW, h - 2.0f, depth + 0.02f, fillColor);
        if (h >= 5.0f) {
            gfx.drawRectSolid(x + 1.0f, y + 1.0f, fillW, 1.0f,
                              depth + 0.03f, C2D_Color32(255, 255, 255, 64));
        }
    }
}

void drawFadeCurtain(const GfxEngine& gfx, float alpha01, float screenW, float screenH,
                     u32 rgbColor, float depth) {
    float a = core::clamp01(alpha01);
    if (a <= 0.001f) {
        return;
    }
    u8 alphaByte = static_cast<u8>(std::lround(a * 255.0f));
    u32 fadeColor = (rgbColor & 0x00FFFFFFu) | (static_cast<u32>(alphaByte) << 24);
    gfx.drawRectSolid(0.0f, 0.0f, screenW, screenH, depth, fadeColor);
}

} // namespace plat
