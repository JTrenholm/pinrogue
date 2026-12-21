#pragma once

#include <3ds.h>
#include <cstddef>
#include <cstdint>

#include "platform_3ds/gfx_engine.h"
#include "platform_3ds/pixel_font.h"

struct quirc;

namespace plat {

struct QrScanResult {
    bool valid = false;
    uint8_t payload[256]{};
    int payloadLen = 0;
};

class QrScanner {
public:
    QrScanner() = default;
    ~QrScanner() { shutdown(); }

    QrScanner(const QrScanner&) = delete;
    QrScanner& operator=(const QrScanner&) = delete;

    bool start();
    bool resumeCapture();
    void shutdown();
    bool isActive() const { return active_; }
    const char* statusText() const { return status_; }

    bool poll(QrScanResult& outResult);

    void drawTopViewfinder(const GfxEngine& gfx, const PixelFont& font, const char* title) const;

private:
    bool armCapture();

    static constexpr int kCamW = 320;
    static constexpr int kCamH = 240;
    static constexpr int kPrevW = 40;
    static constexpr int kPrevH = 30;

    bool active_ = false;
    bool camInited_ = false;
    bool receiving_ = false;
    u32 transferBytes_ = 0;
    Handle recvEvent_ = 0;
    uint16_t* rgbBuf_ = nullptr;
    uint8_t previewLuma_[kPrevW * kPrevH]{};
    bool hasFrame_ = false;
    quirc* qr_ = nullptr;
    int frameCounter_ = 0;
    char status_[48] = "CAMERA IDLE";
};

}
