#include "platform_3ds/qr_card.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

#include "core/save_system.h"
#include "qrcodegen.h"

namespace plat {
namespace {

void copyQrToMatrix(const uint8_t* qrBuf, QrMatrix& out) {
    out.size = qrcodegen_getSize(qrBuf);
    std::memset(out.modules, 0, sizeof(out.modules));
    if (out.size <= 0 || out.size > QrMatrix::kMaxSide) {
        out.size = 0;
        return;
    }
    for (int y = 0; y < out.size; ++y) {
        for (int x = 0; x < out.size; ++x) {
            out.modules[y * QrMatrix::kMaxSide + x] = qrcodegen_getModule(qrBuf, x, y) ? 1u : 0u;
        }
    }
}

void writeLe16(uint8_t* p, uint16_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
}

void writeLe32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

}

bool encodeQrText(const char* text, QrMatrix& out) {
    out.size = 0;
    if (!text || text[0] == '\0') return false;
    uint8_t qrBuf[qrcodegen_BUFFER_LEN_FOR_VERSION(QrMatrix::kMaxVersion)]{};
    uint8_t tmpBuf[qrcodegen_BUFFER_LEN_FOR_VERSION(QrMatrix::kMaxVersion)]{};
    if (!qrcodegen_encodeText(text, tmpBuf, qrBuf, qrcodegen_Ecc_MEDIUM,
                              qrcodegen_VERSION_MIN, QrMatrix::kMaxVersion,
                              qrcodegen_Mask_AUTO, true)) {
        return false;
    }
    copyQrToMatrix(qrBuf, out);
    return out.valid();
}

bool encodeQrBinary(const uint8_t* data, size_t len, QrMatrix& out) {
    out.size = 0;
    if (!data || len == 0 || len > 271) return false;
    uint8_t qrBuf[qrcodegen_BUFFER_LEN_FOR_VERSION(QrMatrix::kMaxVersion)]{};
    uint8_t tmpBuf[qrcodegen_BUFFER_LEN_FOR_VERSION(QrMatrix::kMaxVersion)]{};
    std::memcpy(tmpBuf, data, len);
    const enum qrcodegen_Ecc ecc = (len <= 213) ? qrcodegen_Ecc_MEDIUM : qrcodegen_Ecc_LOW;
    if (!qrcodegen_encodeBinary(tmpBuf, len, qrBuf, ecc,
                                qrcodegen_VERSION_MIN, QrMatrix::kMaxVersion,
                                qrcodegen_Mask_AUTO, true)) {
        return false;
    }
    copyQrToMatrix(qrBuf, out);
    return out.valid();
}

void drawQrCode(const GfxEngine& gfx, const QrMatrix& qr,
                float cx, float cy, float maxBoxPx, float depth) {
    if (!qr.valid() || maxBoxPx <= 16.0f) return;
    constexpr int kQuiet = 2;
    const int totalMods = qr.size + kQuiet * 2;
    const float modPx = std::max(1.0f, std::floor(maxBoxPx / static_cast<float>(totalMods)));
    const float boxPx = modPx * static_cast<float>(totalMods);
    const float x0 = std::floor(cx - boxPx * 0.5f);
    const float y0 = std::floor(cy - boxPx * 0.5f);

    gfx.drawRectSolid(x0, y0, boxPx, boxPx, depth, 0xFFFFFFFFu);
    const float ox = x0 + static_cast<float>(kQuiet) * modPx;
    const float oy = y0 + static_cast<float>(kQuiet) * modPx;
    for (int y = 0; y < qr.size; ++y) {
        int runStart = -1;
        for (int x = 0; x <= qr.size; ++x) {
            const bool dark = (x < qr.size) && qr.get(x, y);
            if (dark && runStart < 0) {
                runStart = x;
            } else if (!dark && runStart >= 0) {
                gfx.drawRectSolid(ox + static_cast<float>(runStart) * modPx,
                                  oy + static_cast<float>(y) * modPx,
                                  static_cast<float>(x - runStart) * modPx,
                                  modPx, depth + 0.01f, 0xFF000000u);
                runStart = -1;
            }
        }
    }
}

bool exportQrBmp(const QrMatrix& qr, const char* filePath, int modulePx, int quietModules) {
    if (!qr.valid() || !filePath) return false;
    modulePx = std::max(2, std::min(6, modulePx));
    quietModules = std::max(2, std::min(6, quietModules));
    const int side = (qr.size + quietModules * 2) * modulePx;
    if (side <= 0 || side > 420) return false;

    mkdir("sdmc:/3ds", 0777);
    mkdir(core::kSaveDirPath, 0777);
    mkdir("sdmc:/3ds/pinrogue/exports", 0777);

    FILE* f = std::fopen(filePath, "wb");
    if (!f) return false;

    const uint32_t rowStride = static_cast<uint32_t>((side * 3 + 3) & ~3);
    const uint32_t imgBytes = rowStride * static_cast<uint32_t>(side);
    const uint32_t fileBytes = 54u + imgBytes;

    uint8_t hdr[54]{};
    hdr[0] = 'B'; hdr[1] = 'M';
    writeLe32(hdr + 2, fileBytes);
    writeLe32(hdr + 10, 54u);
    writeLe32(hdr + 14, 40u);
    writeLe32(hdr + 18, static_cast<uint32_t>(side));
    writeLe32(hdr + 22, static_cast<uint32_t>(side));
    writeLe16(hdr + 26, 1u);
    writeLe16(hdr + 28, 24u);
    writeLe32(hdr + 34, imgBytes);
    if (std::fwrite(hdr, 1, sizeof(hdr), f) != sizeof(hdr)) {
        std::fclose(f);
        return false;
    }

    uint8_t row[420 * 3 + 4]{};

    for (int py = side - 1; py >= 0; --py) {
        std::memset(row, 0xFF, rowStride);
        const int my = (py / modulePx) - quietModules;
        if (my >= 0 && my < qr.size) {
            for (int px = 0; px < side; ++px) {
                const int mx = (px / modulePx) - quietModules;
                if (mx >= 0 && mx < qr.size && qr.get(mx, my)) {
                    row[px * 3 + 0] = 0x10u;
                    row[px * 3 + 1] = 0x10u;
                    row[px * 3 + 2] = 0x10u;
                }
            }
        }
        if (std::fwrite(row, 1, rowStride, f) != rowStride) {
            std::fclose(f);
            return false;
        }
    }

    std::fclose(f);
    return true;
}

}
