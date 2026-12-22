#pragma once

#include <3ds.h>
#include <citro2d.h>
#include <cstddef>

namespace plat {

namespace pal {
    constexpr u32 kBgDeep      = C2D_Color32(11, 14, 22, 255);
    constexpr u32 kBgSlate     = C2D_Color32(20, 25, 38, 255);
    constexpr u32 kBgTile      = C2D_Color32(28, 35, 53, 255);
    constexpr u32 kBgEdge      = C2D_Color32(41, 50, 74, 255);
    constexpr u32 kSteelDark   = C2D_Color32(30, 36, 51, 255);
    constexpr u32 kSteelMid    = C2D_Color32(55, 65, 92, 255);
    constexpr u32 kSteelLight  = C2D_Color32(92, 106, 138, 255);
    constexpr u32 kOutline     = C2D_Color32(7, 9, 15, 255);
    constexpr u32 kShadow      = C2D_Color32(0, 0, 0, 115);
    constexpr u32 kBrassDark   = C2D_Color32(110, 67, 24, 255);
    constexpr u32 kBrassMid    = C2D_Color32(181, 115, 38, 255);
    constexpr u32 kAmber       = C2D_Color32(230, 159, 58, 255);
    constexpr u32 kGoldHi      = C2D_Color32(255, 217, 125, 255);
    constexpr u32 kCyanDark    = C2D_Color32(18, 77, 92, 255);
    constexpr u32 kCyanMid     = C2D_Color32(28, 142, 163, 255);
    constexpr u32 kCyanBright  = C2D_Color32(46, 204, 214, 255);
    constexpr u32 kCyanHi      = C2D_Color32(158, 240, 255, 255);
    constexpr u32 kVioletDark  = C2D_Color32(62, 29, 110, 255);
    constexpr u32 kVioletMid   = C2D_Color32(106, 49, 186, 255);
    constexpr u32 kVioletBright = C2D_Color32(142, 68, 236, 255);
    constexpr u32 kVioletHi    = C2D_Color32(212, 165, 255, 255);
    constexpr u32 kCrimsonDark = C2D_Color32(105, 24, 38, 255);
    constexpr u32 kCrimson     = C2D_Color32(224, 60, 82, 255);
    constexpr u32 kCrimsonHi   = C2D_Color32(255, 138, 153, 255);
    constexpr u32 kWhiteHi     = C2D_Color32(242, 246, 255, 255);
}

class GfxEngine {
public:
    GfxEngine() = default;
    ~GfxEngine();

    GfxEngine(const GfxEngine&) = delete;
    GfxEngine& operator=(const GfxEngine&) = delete;

    bool init();
    void shutdown();

    bool isReady() const { return initialized_ && spriteSheet_ != nullptr && fontSheet_ != nullptr; }

    void beginFrame();
    void beginTop(u32 clearColor = pal::kBgDeep);
    void beginTopRightFrame(u32 clearColor = pal::kBgDeep);
    void beginBottom(u32 clearColor = pal::kBgDeep);
    void endFrame();

    void setStereoOffsetPx(float dx) const { stereoOffsetPx_ = dx; }
    float stereoOffsetPx() const { return stereoOffsetPx_; }
    bool hasCosmeticsSheet() const { return cosmeticsSheet_ != nullptr && cosmeticsCount_ > 0; }

    bool getSpriteSize(size_t idx, float& outW, float& outH) const;
    bool getContentSpriteSize(size_t idx, float& outW, float& outH) const;

    void drawSprite(size_t idx, float x, float y, float depth = 0.5f,
                    float scaleX = 1.0f, float scaleY = 1.0f, float angleRad = 0.0f,
                    u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f) const;

    void drawSpriteCentered(size_t idx, float cx, float cy, float depth = 0.5f,
                            float scaleX = 1.0f, float scaleY = 1.0f, float angleRad = 0.0f,
                            u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f) const;

    void drawContentSprite(size_t idx, float x, float y, float depth = 0.5f,
                           float scaleX = 1.0f, float scaleY = 1.0f, float angleRad = 0.0f,
                           u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f) const;

    void drawContentSpriteCentered(size_t idx, float cx, float cy, float depth = 0.5f,
                                   float scaleX = 1.0f, float scaleY = 1.0f, float angleRad = 0.0f,
                                   u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f) const;

    void drawCosmeticSpriteCentered(size_t idx, float cx, float cy, float depth = 0.5f,
                                    float scaleX = 1.0f, float scaleY = 1.0f, float angleRad = 0.0f,
                                    u32 tintColor = 0xFFFFFFFFu, float tintBlend = 0.0f) const;

    void drawBiome2Sprite(size_t idx, float x, float y, float depth = 0.5f,
                          float scaleX = 1.0f, float scaleY = 1.0f) const;

    void drawFontGlyph(size_t glyphIdx, float x, float y, float depth,
                       float scale, u32 color) const;

    void drawSubImage(size_t sheetIdx, float srcX, float srcY, float srcW, float srcH,
                      float dstX, float dstY, float dstW, float dstH,
                      float depth = 0.5f, u32 tintColor = 0xFFFFFFFFu,
                      float tintBlend = 0.0f) const;

    void drawRectSolid(float x, float y, float w, float h, float depth, u32 color) const;

    void drawLine(float x0, float y0, float x1, float y1,
                  float thickness, float depth, u32 color) const;

    void drawCircleOutline(float cx, float cy, float radius, float thickness,
                           float depth, u32 color, int segments = 24) const;

    void drawCircleSolid(float cx, float cy, float depth, float radius, u32 color) const;

private:
    C3D_RenderTarget* topTarget_ = nullptr;
    C3D_RenderTarget* topRightTarget_ = nullptr;
    C3D_RenderTarget* bottomTarget_ = nullptr;
    C2D_SpriteSheet spriteSheet_ = nullptr;
    C2D_SpriteSheet biome2Sheet_ = nullptr;
    C2D_SpriteSheet contentSheet_ = nullptr;
    C2D_SpriteSheet cosmeticsSheet_ = nullptr;
    C2D_SpriteSheet fontSheet_ = nullptr;
    size_t spriteCount_ = 0;
    size_t biome2Count_ = 0;
    size_t contentCount_ = 0;
    size_t cosmeticsCount_ = 0;
    size_t fontGlyphCount_ = 0;
    mutable float stereoOffsetPx_ = 0.0f;
    bool gfxOk_ = false;
    bool romfsOk_ = false;
    bool c3dOk_ = false;
    bool c2dOk_ = false;
    bool initialized_ = false;
};

}
