#include "platform_3ds/qr_scanner.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
#include "quirc.h"
}

namespace plat {

bool QrScanner::start() {
    if (active_) return true;
    hasFrame_ = false;
    frameCounter_ = 0;
    std::memset(previewLuma_, 18, sizeof(previewLuma_));

    qr_ = quirc_new();
    if (!qr_ || quirc_resize(qr_, kCamW, kCamH) < 0) {
        std::snprintf(status_, sizeof(status_), "QR DECODER INIT FAILED");
        shutdown();
        return false;
    }

    rgbBuf_ = static_cast<uint16_t*>(std::malloc(static_cast<size_t>(kCamW * kCamH) * sizeof(uint16_t)));
    if (!rgbBuf_) {
        std::snprintf(status_, sizeof(status_), "OUT OF MEMORY FOR CAM");
        shutdown();
        return false;
    }

    Result res = camInit();
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "CAMINIT ERR 0x%08X", static_cast<unsigned int>(res));
        shutdown();
        return false;
    }
    camInited_ = true;

    CAMU_SetSize(SELECT_OUT1, SIZE_QVGA, CONTEXT_A);
    CAMU_SetOutputFormat(SELECT_OUT1, OUTPUT_RGB_565, CONTEXT_A);
    CAMU_SetFrameRate(SELECT_OUT1, FRAME_RATE_15);
    CAMU_SetNoiseFilter(SELECT_OUT1, true);
    CAMU_SetAutoExposure(SELECT_OUT1, true);
    CAMU_SetAutoWhiteBalance(SELECT_OUT1, true);
    CAMU_SetTrimming(PORT_CAM1, false);

    res = CAMU_GetMaxBytes(&transferBytes_, kCamW, kCamH);
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "MAXBYTES 0x%08X", static_cast<unsigned int>(res));
        shutdown();
        return false;
    }
    res = CAMU_SetTransferBytes(PORT_CAM1, transferBytes_, kCamW, kCamH);
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "XFERBYTES 0x%08X", static_cast<unsigned int>(res));
        shutdown();
        return false;
    }
    res = CAMU_Activate(SELECT_OUT1);
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "ACTIVATE 0x%08X", static_cast<unsigned int>(res));
        shutdown();
        return false;
    }

    active_ = true;
    if (!armCapture()) {
        shutdown();
        return false;
    }

    std::snprintf(status_, sizeof(status_), "POINT OUTER CAM AT QR CODE");
    return true;
}

bool QrScanner::armCapture() {
    if (!active_ || !rgbBuf_) return false;
    if (recvEvent_) {
        svcCloseHandle(recvEvent_);
        recvEvent_ = 0;
    }
    receiving_ = false;

    CAMU_StopCapture(PORT_CAM1);
    Result res = CAMU_ClearBuffer(PORT_CAM1);
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "CLRBUF 0x%08X", static_cast<unsigned int>(res));
        return false;
    }
    res = CAMU_SetReceiving(&recvEvent_, rgbBuf_, PORT_CAM1,
                            static_cast<u32>(kCamW * kCamH * 2),
                            static_cast<s16>(transferBytes_));
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "SETRECV 0x%08X", static_cast<unsigned int>(res));
        return false;
    }
    res = CAMU_StartCapture(PORT_CAM1);
    if (R_FAILED(res)) {
        std::snprintf(status_, sizeof(status_), "STARTCAP 0x%08X", static_cast<unsigned int>(res));
        svcCloseHandle(recvEvent_);
        recvEvent_ = 0;
        return false;
    }
    receiving_ = true;
    return true;
}

bool QrScanner::resumeCapture() {
    return (active_ && !receiving_) ? armCapture() : active_;
}

void QrScanner::shutdown() {
    if (recvEvent_) {
        svcCloseHandle(recvEvent_);
        recvEvent_ = 0;
    }
    receiving_ = false;
    if (camInited_) {
        CAMU_StopCapture(PORT_CAM1);
        CAMU_Activate(SELECT_NONE);
        camExit();
        camInited_ = false;
    }
    if (rgbBuf_) {
        std::free(rgbBuf_);
        rgbBuf_ = nullptr;
    }
    if (qr_) {
        quirc_destroy(qr_);
        qr_ = nullptr;
    }
    active_ = false;
    hasFrame_ = false;
}

bool QrScanner::poll(QrScanResult& outResult) {
    outResult = {};
    if (!active_ || !receiving_ || !recvEvent_) return false;
    if (svcWaitSynchronization(recvEvent_, 0) != 0) return false;

    CAMU_StopCapture(PORT_CAM1);
    svcCloseHandle(recvEvent_);
    recvEvent_ = 0;
    receiving_ = false;
    hasFrame_ = true;
    ++frameCounter_;

    int qw = 0, qh = 0;
    uint8_t* gray = quirc_begin(qr_, &qw, &qh);
    if (gray && qw == kCamW && qh == kCamH) {
        const int total = kCamW * kCamH;
        for (int i = 0; i < total; ++i) {
            const uint16_t p = rgbBuf_[i];
            const int r = ((p >> 11) & 0x1F) * 255 / 31;
            const int g = ((p >> 5)  & 0x3F) * 255 / 63;
            const int b = (p & 0x1F) * 255 / 31;
            gray[i] = static_cast<uint8_t>((r * 77 + g * 150 + b * 29) >> 8);
        }

        for (int py = 0; py < kPrevH; ++py) {
            const int sy = py * 8 + 4;
            for (int px = 0; px < kPrevW; ++px) {
                previewLuma_[py * kPrevW + px] = gray[sy * kCamW + px * 8 + 4];
            }
        }
        quirc_end(qr_);

        const int count = quirc_count(qr_);
        for (int i = 0; i < count; ++i) {
            struct quirc_code code{};
            struct quirc_data data{};
            quirc_extract(qr_, i, &code);
            if (quirc_decode(&code, &data) == QUIRC_SUCCESS && data.payload_len > 0) {
                const int copyLen = (data.payload_len < 255) ? data.payload_len : 255;
                std::memcpy(outResult.payload, data.payload, static_cast<size_t>(copyLen));
                outResult.payload[copyLen] = 0;
                outResult.payloadLen = copyLen;
                outResult.valid = true;
                std::snprintf(status_, sizeof(status_), "QR DECODED! (%d BYTES)", copyLen);
                return true;
            }
        }
    }

    armCapture();
    return false;
}

void QrScanner::drawTopViewfinder(const GfxEngine& gfx, const PixelFont& font, const char* title) const {
    gfx.drawRectSolid(0.0f, 0.0f, 400.0f, 240.0f, 0.10f, pal::kBgDeep);
    font.draw(title ? title : "QR CAMERA SCANNER", 200.0f, 8.0f, 1, pal::kGoldHi, TextAlign::Center, 0.90f);

    const float vx = 80.0f, vy = 28.0f, cell = 6.0f;
    gfx.drawRectSolid(vx - 3.0f, vy - 3.0f, kPrevW * cell + 6.0f, kPrevH * cell + 6.0f, 0.20f, pal::kSteelLight);
    gfx.drawRectSolid(vx, vy, kPrevW * cell, kPrevH * cell, 0.25f, pal::kOutline);

    if (hasFrame_) {
        for (int py = 0; py < kPrevH; ++py) {
            for (int px = 0; px < kPrevW; ++px) {
                const u8 v = previewLuma_[py * kPrevW + px];
                gfx.drawRectSolid(vx + static_cast<float>(px) * cell,
                                  vy + static_cast<float>(py) * cell,
                                  cell, cell, 0.40f, C2D_Color32(v, v, v, 255));
            }
        }
    } else {
        font.draw(status_, 200.0f, 114.0f, 1, pal::kCrimsonHi, TextAlign::Center, 0.85f);
    }

    const float rx0 = 132.0f, ry0 = 56.0f, rx1 = 268.0f, ry1 = 180.0f, len = 18.0f;
    gfx.drawLine(rx0, ry0, rx0 + len, ry0, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx0, ry0, rx0, ry0 + len, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx1, ry0, rx1 - len, ry0, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx1, ry0, rx1, ry0 + len, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx0, ry1, rx0 + len, ry1, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx0, ry1, rx0, ry1 - len, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx1, ry1, rx1 - len, ry1, 2.0f, 0.70f, pal::kCyanBright);
    gfx.drawLine(rx1, ry1, rx1, ry1 - len, 2.0f, 0.70f, pal::kCyanBright);

    font.draw(status_, 200.0f, 218.0f, 1, pal::kCyanHi, TextAlign::Center, 0.90f);
}

}
