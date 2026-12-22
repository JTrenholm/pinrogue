#include "platform_3ds/gfx_engine.h"

#include <algorithm>
#include <cmath>

namespace plat {

namespace {
constexpr float kTwoPi = 6.28318530718f;

const C2D_ImageTint* buildTint(C2D_ImageTint& outTint, u32 tintColor, float tintBlend) {
    u8 alpha = static_cast<u8>((tintColor >> 24) & 0xFFu);
    if (tintBlend <= 0.0f && alpha == 255u) {
        return nullptr;
    }
    C2D_PlainImageTint(&outTint, tintColor, C2D_Clamp(tintBlend, 0.0f, 1.0f));
    return &outTint;
}

void setAtlasNearestFilter(C2D_SpriteSheet sheet, size_t count) {
    if (sheet == nullptr || count == 0) {
        return;
    }
    C2D_Image first = C2D_SpriteSheetGetImage(sheet, 0);
    if (first.tex != nullptr) {
        C3D_TexSetFilter(first.tex, GPU_NEAREST, GPU_NEAREST);
    }
}

bool getSheetSpriteSize(C2D_SpriteSheet sheet, size_t count, size_t idx, float& outW, float& outH) {
    if (sheet == nullptr || idx >= count) {
        outW = 0.0f;
        outH = 0.0f;
        return false;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(sheet, idx);
    if (img.subtex == nullptr) {
        outW = 0.0f;
        outH = 0.0f;
        return false;
    }
    outW = static_cast<float>(img.subtex->width);
    outH = static_cast<float>(img.subtex->height);
    return true;
}

void drawSheetSprite(C2D_SpriteSheet sheet, size_t count, size_t idx, float x, float y, float depth,
                     float scaleX, float scaleY, float angleRad, u32 tintColor, float tintBlend) {
    if (sheet == nullptr || idx >= count) {
        return;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(sheet, idx);
    if (img.tex == nullptr || img.subtex == nullptr) {
        return;
    }

    float drawW = scaleX * static_cast<float>(img.subtex->width);
    float drawH = scaleY * static_cast<float>(img.subtex->height);
    C2D_DrawParams params{};
    if (angleRad != 0.0f) {
        params.pos = { x + drawW * 0.5f, y + drawH * 0.5f, drawW, drawH };
        params.center = { drawW * 0.5f, drawH * 0.5f };
    } else {
        params.pos = { x, y, drawW, drawH };
        params.center = { 0.0f, 0.0f };
    }
    params.depth = depth;
    params.angle = angleRad;

    C2D_ImageTint tint{};
    C2D_DrawImage(img, &params, buildTint(tint, tintColor, tintBlend));
}

void drawSheetSpriteCentered(C2D_SpriteSheet sheet, size_t count, size_t idx, float cx, float cy,
                             float depth, float scaleX, float scaleY, float angleRad,
                             u32 tintColor, float tintBlend) {
    if (sheet == nullptr || idx >= count) {
        return;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(sheet, idx);
    if (img.tex == nullptr || img.subtex == nullptr) {
        return;
    }

    float drawW = scaleX * static_cast<float>(img.subtex->width);
    float drawH = scaleY * static_cast<float>(img.subtex->height);
    C2D_DrawParams params = {
        { cx, cy, drawW, drawH },
        { drawW * 0.5f, drawH * 0.5f },
        depth,
        angleRad
    };

    C2D_ImageTint tint{};
    C2D_DrawImage(img, &params, buildTint(tint, tintColor, tintBlend));
}
}

GfxEngine::~GfxEngine() {
    shutdown();
}

bool GfxEngine::init() {
    if (initialized_) {
        return isReady();
    }

    gfxInitDefault();
    gfxSet3D(false);
    gfxOk_ = true;
    romfsOk_ = R_SUCCEEDED(romfsInit());
    if (!romfsOk_) {
        shutdown();
        return false;
    }

    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        shutdown();
        return false;
    }
    c3dOk_ = true;

    if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) {
        shutdown();
        return false;
    }
    c2dOk_ = true;
    C2D_Prepare();

    topTarget_ = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    topRightTarget_ = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
    bottomTarget_ = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    if (topTarget_ == nullptr || topRightTarget_ == nullptr || bottomTarget_ == nullptr) {
        shutdown();
        return false;
    }

    spriteSheet_ = C2D_SpriteSheetLoad("romfs:/gfx/sprites.t3x");
    biome2Sheet_ = C2D_SpriteSheetLoad("romfs:/gfx/biomes2.t3x");
    contentSheet_ = C2D_SpriteSheetLoad("romfs:/gfx/content.t3x");
    cosmeticsSheet_ = C2D_SpriteSheetLoad("romfs:/gfx/cosmetics.t3x");
    fontSheet_ = C2D_SpriteSheetLoad("romfs:/gfx/font.t3x");
    if (spriteSheet_ == nullptr || fontSheet_ == nullptr) {
        shutdown();
        return false;
    }

    spriteCount_ = C2D_SpriteSheetCount(spriteSheet_);
    fontGlyphCount_ = C2D_SpriteSheetCount(fontSheet_);
    setAtlasNearestFilter(spriteSheet_, spriteCount_);
    setAtlasNearestFilter(fontSheet_, fontGlyphCount_);
    if (biome2Sheet_ != nullptr) {
        biome2Count_ = C2D_SpriteSheetCount(biome2Sheet_);
        setAtlasNearestFilter(biome2Sheet_, biome2Count_);
    }
    if (contentSheet_ != nullptr) {
        contentCount_ = C2D_SpriteSheetCount(contentSheet_);
        setAtlasNearestFilter(contentSheet_, contentCount_);
    }
    if (cosmeticsSheet_ != nullptr) {
        cosmeticsCount_ = C2D_SpriteSheetCount(cosmeticsSheet_);
        setAtlasNearestFilter(cosmeticsSheet_, cosmeticsCount_);
    }

    initialized_ = true;
    return true;
}

void GfxEngine::shutdown() {
    if (fontSheet_ != nullptr) {
        C2D_SpriteSheetFree(fontSheet_);
        fontSheet_ = nullptr;
    }
    if (cosmeticsSheet_ != nullptr) {
        C2D_SpriteSheetFree(cosmeticsSheet_);
        cosmeticsSheet_ = nullptr;
    }
    if (contentSheet_ != nullptr) {
        C2D_SpriteSheetFree(contentSheet_);
        contentSheet_ = nullptr;
    }
    if (biome2Sheet_ != nullptr) {
        C2D_SpriteSheetFree(biome2Sheet_);
        biome2Sheet_ = nullptr;
    }
    if (spriteSheet_ != nullptr) {
        C2D_SpriteSheetFree(spriteSheet_);
        spriteSheet_ = nullptr;
    }
    spriteCount_ = 0;
    biome2Count_ = 0;
    contentCount_ = 0;
    cosmeticsCount_ = 0;
    fontGlyphCount_ = 0;
    stereoOffsetPx_ = 0.0f;
    topTarget_ = nullptr;
    topRightTarget_ = nullptr;
    bottomTarget_ = nullptr;

    if (c2dOk_) {
        C2D_Fini();
        c2dOk_ = false;
    }
    if (c3dOk_) {
        C3D_Fini();
        c3dOk_ = false;
    }
    if (romfsOk_) {
        romfsExit();
        romfsOk_ = false;
    }
    if (gfxOk_) {
        gfxExit();
        gfxOk_ = false;
    }
    initialized_ = false;
}

void GfxEngine::beginFrame() {
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
}

void GfxEngine::beginTop(u32 clearColor) {
    stereoOffsetPx_ = 0.0f;
    if (topTarget_ == nullptr) {
        return;
    }
    C2D_TargetClear(topTarget_, clearColor);
    C2D_SceneBegin(topTarget_);
}

void GfxEngine::beginTopRightFrame(u32 clearColor) {
    stereoOffsetPx_ = 0.0f;
    if (topRightTarget_ == nullptr) {
        return;
    }
    C2D_TargetClear(topRightTarget_, clearColor);
    C2D_SceneBegin(topRightTarget_);
}

void GfxEngine::beginBottom(u32 clearColor) {
    stereoOffsetPx_ = 0.0f;
    if (bottomTarget_ == nullptr) {
        return;
    }
    C2D_TargetClear(bottomTarget_, clearColor);
    C2D_SceneBegin(bottomTarget_);
}

void GfxEngine::endFrame() {
    C3D_FrameEnd(0);
}

bool GfxEngine::getSpriteSize(size_t idx, float& outW, float& outH) const {
    return getSheetSpriteSize(spriteSheet_, spriteCount_, idx, outW, outH);
}

bool GfxEngine::getContentSpriteSize(size_t idx, float& outW, float& outH) const {
    return getSheetSpriteSize(contentSheet_, contentCount_, idx, outW, outH);
}

void GfxEngine::drawSprite(size_t idx, float x, float y, float depth,
                           float scaleX, float scaleY, float angleRad,
                           u32 tintColor, float tintBlend) const {
    drawSheetSprite(spriteSheet_, spriteCount_, idx, x + stereoOffsetPx_, y, depth, scaleX, scaleY, angleRad, tintColor, tintBlend);
}

void GfxEngine::drawSpriteCentered(size_t idx, float cx, float cy, float depth,
                                   float scaleX, float scaleY, float angleRad,
                                   u32 tintColor, float tintBlend) const {
    drawSheetSpriteCentered(spriteSheet_, spriteCount_, idx, cx + stereoOffsetPx_, cy, depth, scaleX, scaleY, angleRad, tintColor, tintBlend);
}

void GfxEngine::drawContentSprite(size_t idx, float x, float y, float depth,
                                  float scaleX, float scaleY, float angleRad,
                                  u32 tintColor, float tintBlend) const {
    drawSheetSprite(contentSheet_, contentCount_, idx, x + stereoOffsetPx_, y, depth, scaleX, scaleY, angleRad, tintColor, tintBlend);
}

void GfxEngine::drawContentSpriteCentered(size_t idx, float cx, float cy, float depth,
                                          float scaleX, float scaleY, float angleRad,
                                          u32 tintColor, float tintBlend) const {
    drawSheetSpriteCentered(contentSheet_, contentCount_, idx, cx + stereoOffsetPx_, cy, depth, scaleX, scaleY, angleRad, tintColor, tintBlend);
}

void GfxEngine::drawCosmeticSpriteCentered(size_t idx, float cx, float cy, float depth,
                                           float scaleX, float scaleY, float angleRad,
                                           u32 tintColor, float tintBlend) const {
    drawSheetSpriteCentered(cosmeticsSheet_, cosmeticsCount_, idx, cx + stereoOffsetPx_, cy, depth, scaleX, scaleY, angleRad, tintColor, tintBlend);
}

void GfxEngine::drawBiome2Sprite(size_t idx, float x, float y, float depth,
                                 float scaleX, float scaleY) const {
    if (biome2Sheet_ == nullptr || idx >= biome2Count_) {
        return;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(biome2Sheet_, idx);
    if (img.tex == nullptr || img.subtex == nullptr) {
        return;
    }
    const float drawW = scaleX * static_cast<float>(img.subtex->width);
    const float drawH = scaleY * static_cast<float>(img.subtex->height);
    C2D_DrawParams params{};
    params.pos = { x + stereoOffsetPx_, y, drawW, drawH };
    params.center = { 0.0f, 0.0f };
    params.depth = depth;
    params.angle = 0.0f;
    C2D_DrawImage(img, &params, nullptr);
}

void GfxEngine::drawFontGlyph(size_t glyphIdx, float x, float y, float depth,
                              float scale, u32 color) const {
    if (fontSheet_ == nullptr || glyphIdx >= fontGlyphCount_) {
        return;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(fontSheet_, glyphIdx);
    if (img.tex == nullptr || img.subtex == nullptr) {
        return;
    }

    C2D_DrawParams params = {
        { x + stereoOffsetPx_, y, scale * static_cast<float>(img.subtex->width),
          scale * static_cast<float>(img.subtex->height) },
        { 0.0f, 0.0f },
        depth,
        0.0f
    };

    C2D_ImageTint tint{};
    C2D_PlainImageTint(&tint, color, 1.0f);
    C2D_DrawImage(img, &params, &tint);
}

void GfxEngine::drawSubImage(size_t sheetIdx, float srcX, float srcY, float srcW, float srcH,
                             float dstX, float dstY, float dstW, float dstH,
                             float depth, u32 tintColor, float tintBlend) const {
    if (spriteSheet_ == nullptr || sheetIdx >= spriteCount_ || srcW <= 0.0f || srcH <= 0.0f) {
        return;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(spriteSheet_, sheetIdx);
    const Tex3DS_SubTexture* orig = img.subtex;
    if (img.tex == nullptr || orig == nullptr || orig->width == 0 || orig->height == 0) {
        return;
    }

    float origW = static_cast<float>(orig->width);
    float origH = static_cast<float>(orig->height);
    float u0 = C2D_Clamp(srcX / origW, 0.0f, 1.0f);
    float u1 = C2D_Clamp((srcX + srcW) / origW, 0.0f, 1.0f);
    float v0 = C2D_Clamp(srcY / origH, 0.0f, 1.0f);
    float v1 = C2D_Clamp((srcY + srcH) / origH, 0.0f, 1.0f);
    if (u1 <= u0 || v1 <= v0) {
        return;
    }

    Tex3DS_SubTexture sub{};
    sub.width = static_cast<u16>(std::max(1.0f, std::round(srcW)));
    sub.height = static_cast<u16>(std::max(1.0f, std::round(srcH)));
    sub.left = orig->left + (orig->right - orig->left) * u0;
    sub.right = orig->left + (orig->right - orig->left) * u1;
    sub.top = orig->top + (orig->bottom - orig->top) * v0;
    sub.bottom = orig->top + (orig->bottom - orig->top) * v1;

    C2D_Image subImg = { img.tex, &sub };
    C2D_DrawParams params = {
        { dstX + stereoOffsetPx_, dstY, dstW, dstH },
        { 0.0f, 0.0f },
        depth,
        0.0f
    };

    C2D_ImageTint tint{};
    C2D_DrawImage(subImg, &params, buildTint(tint, tintColor, tintBlend));
}

void GfxEngine::drawRectSolid(float x, float y, float w, float h, float depth, u32 color) const {
    C2D_DrawRectSolid(x + stereoOffsetPx_, y, depth, w, h, color);
}

void GfxEngine::drawLine(float x0, float y0, float x1, float y1,
                         float thickness, float depth, u32 color) const {
    C2D_DrawLine(x0 + stereoOffsetPx_, y0, color, x1 + stereoOffsetPx_, y1, color, thickness, depth);
}

void GfxEngine::drawCircleOutline(float cx, float cy, float radius, float thickness,
                                  float depth, u32 color, int segments) const {
    if (radius <= 0.0f || segments < 3) {
        return;
    }
    if (radius < 14.0f && segments > 12) {
        segments = 12;
    }
    const float scx = cx + stereoOffsetPx_;
    const float step = kTwoPi / static_cast<float>(segments);
    const float cs = std::cos(step);
    const float sn = std::sin(step);
    float rx = radius;
    float ry = 0.0f;
    float prevX = scx + rx;
    float prevY = cy;
    for (int i = 1; i <= segments; ++i) {
        const float nrx = (i == segments) ? radius : (rx * cs - ry * sn);
        const float nry = (i == segments) ? 0.0f : (rx * sn + ry * cs);
        const float nextX = scx + nrx;
        const float nextY = cy + nry;
        C2D_DrawLine(prevX, prevY, color, nextX, nextY, color, thickness, depth);
        rx = nrx;
        ry = nry;
        prevX = nextX;
        prevY = nextY;
    }
}

void GfxEngine::drawCircleSolid(float cx, float cy, float depth, float radius, u32 color) const {
    C2D_DrawCircleSolid(cx + stereoOffsetPx_, cy, depth, radius, color);
}

}
