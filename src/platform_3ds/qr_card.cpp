#include "platform_3ds/qr_card.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

#include "core/save_system.h"
#include "qrcodegen.h"

namespace plat {
namespace {

constexpr const char* kSavedSeedsPath = "sdmc:/3ds/pinrogue/saved_seeds.txt";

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

struct Glyph5x7 {
    char ch;
    uint8_t rows[7];
};

const uint8_t* findGlyph5x7(char rawCh) {
    const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(rawCh)));
    static constexpr Glyph5x7 kFont[] = {
        { ' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00} },
        { '-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00} },
        { '.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C} },
        { ':', {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00} },
        { '/', {0x01,0x02,0x04,0x08,0x10,0x00,0x00} },
        { '+', {0x00,0x04,0x04,0x1F,0x04,0x04,0x00} },
        { '(', {0x02,0x04,0x08,0x08,0x08,0x04,0x02} },
        { ')', {0x08,0x04,0x02,0x02,0x02,0x04,0x08} },
        { '|', {0x04,0x04,0x04,0x04,0x04,0x04,0x04} },
        { '0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E} },
        { '1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E} },
        { '2', {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F} },
        { '3', {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E} },
        { '4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02} },
        { '5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E} },
        { '6', {0x0E,0x10,0x1E,0x11,0x11,0x11,0x0E} },
        { '7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08} },
        { '8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E} },
        { '9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C} },
        { 'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11} },
        { 'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E} },
        { 'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E} },
        { 'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C} },
        { 'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F} },
        { 'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10} },
        { 'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F} },
        { 'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11} },
        { 'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E} },
        { 'J', {0x07,0x02,0x02,0x02,0x12,0x12,0x0C} },
        { 'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11} },
        { 'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F} },
        { 'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11} },
        { 'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11} },
        { 'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E} },
        { 'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10} },
        { 'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D} },
        { 'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11} },
        { 'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E} },
        { 'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04} },
        { 'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E} },
        { 'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04} },
        { 'W', {0x11,0x11,0x11,0x15,0x15,0x1B,0x11} },
        { 'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11} },
        { 'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04} },
        { 'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F} },
    };
    for (const auto& g : kFont) {
        if (g.ch == ch) return g.rows;
    }
    return kFont[0].rows;
}

void stampTextRow(uint8_t* rowBgr, int imgW, int py, const char* text, int yTop, int scale,
                  uint8_t r, uint8_t g, uint8_t b) {
    if (!text || text[0] == '\0') return;
    const int gr = (py - yTop) / scale;
    if (py < yTop || gr < 0 || gr >= 7) return;
    const int len = static_cast<int>(std::strlen(text));
    const int textW = (len * 6 - 1) * scale;
    const int xStart = (imgW - textW) / 2;
    for (int i = 0; i < len; ++i) {
        const uint8_t mask = findGlyph5x7(text[i])[gr];
        const int gx = xStart + i * 6 * scale;
        for (int col = 0; col < 5; ++col) {
            if ((mask & (0x10u >> col)) == 0u) continue;
            for (int sx = 0; sx < scale; ++sx) {
                const int px = gx + col * scale + sx;
                if (px >= 0 && px < imgW) {
                    rowBgr[px * 3 + 0] = b;
                    rowBgr[px * 3 + 1] = g;
                    rowBgr[px * 3 + 2] = r;
                }
            }
        }
    }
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

bool exportQrBmp(const QrMatrix& qr, const char* filePath, int modulePx, int quietModules,
                 const char* title, const char* subtitle) {
    if (!qr.valid() || !filePath) return false;
    modulePx = std::max(2, std::min(6, modulePx));
    quietModules = std::max(2, std::min(6, quietModules));
    const int side = (qr.size + quietModules * 2) * modulePx;
    const bool hasTitle = (title != nullptr && title[0] != '\0');
    const bool hasSub = (subtitle != nullptr && subtitle[0] != '\0');
    const int hdrH = hasTitle ? (hasSub ? 46 : 28) : 0;
    const int imgW = hasTitle ? std::max(side, 224) : side;
    const int imgH = side + hdrH;
    if (imgW <= 0 || imgW > 420 || imgH <= 0 || imgH > 480) return false;

    mkdir("sdmc:/3ds", 0777);
    mkdir(core::kSaveDirPath, 0777);
    mkdir("sdmc:/3ds/pinrogue/exports", 0777);

    FILE* f = std::fopen(filePath, "wb");
    if (!f) return false;

    const uint32_t rowStride = static_cast<uint32_t>((imgW * 3 + 3) & ~3);
    const uint32_t imgBytes = rowStride * static_cast<uint32_t>(imgH);
    const uint32_t fileBytes = 54u + imgBytes;

    uint8_t hdr[54]{};
    hdr[0] = 'B'; hdr[1] = 'M';
    writeLe32(hdr + 2, fileBytes);
    writeLe32(hdr + 10, 54u);
    writeLe32(hdr + 14, 40u);
    writeLe32(hdr + 18, static_cast<uint32_t>(imgW));
    writeLe32(hdr + 22, static_cast<uint32_t>(imgH));
    writeLe16(hdr + 26, 1u);
    writeLe16(hdr + 28, 24u);
    writeLe32(hdr + 34, imgBytes);
    if (std::fwrite(hdr, 1, sizeof(hdr), f) != sizeof(hdr)) {
        std::fclose(f);
        return false;
    }

    const int qrOffX = (imgW - side) / 2;
    const int titleSc = (hasTitle && static_cast<int>(std::strlen(title)) * 12 <= imgW - 12) ? 2 : 1;
    const int subSc = (hasSub && static_cast<int>(std::strlen(subtitle)) * 12 <= imgW - 12) ? 2 : 1;
    uint8_t row[420 * 3 + 4]{};

    for (int py = imgH - 1; py >= 0; --py) {
        if (py < hdrH) {
            const bool isRule = (py >= hdrH - 2);
            for (int px = 0; px < imgW; ++px) {
                row[px * 3 + 0] = isRule ? 58u : 22u;
                row[px * 3 + 1] = isRule ? 159u : 14u;
                row[px * 3 + 2] = isRule ? 230u : 11u;
            }
            if (hasTitle) {
                const int ty = (titleSc == 2) ? 6 : 9;
                stampTextRow(row, imgW, py, title, ty, titleSc, 255u, 217u, 125u);
            }
            if (hasSub) {
                const int sy = (subSc == 2) ? 25 : 29;
                stampTextRow(row, imgW, py, subtitle, sy, subSc, 158u, 240u, 255u);
            }
        } else {
            std::memset(row, 0xFF, rowStride);
            const int qy = py - hdrH;
            const int my = (qy / modulePx) - quietModules;
            if (my >= 0 && my < qr.size) {
                for (int px = qrOffX; px < qrOffX + side; ++px) {
                    const int mx = ((px - qrOffX) / modulePx) - quietModules;
                    if (mx >= 0 && mx < qr.size && qr.get(mx, my)) {
                        row[px * 3 + 0] = 0x10u;
                        row[px * 3 + 1] = 0x10u;
                        row[px * 3 + 2] = 0x10u;
                    }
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

int listSavedSeedEntries(SavedSeedEntry* outList, int maxCount) {
    if (!outList || maxCount <= 0) return 0;
    FILE* f = std::fopen(kSavedSeedsPath, "r");
    if (!f) return 0;
    int n = 0;
    char line[96]{};
    while (n < maxCount && std::fgets(line, sizeof(line), f)) {
        size_t len = std::strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
        if (len < 6) continue;
        char* sep = std::strchr(line, '|');
        SavedSeedEntry e{};
        if (sep) {
            *sep = '\0';
            std::snprintf(e.code, sizeof(e.code), "%s", line);
            std::snprintf(e.label, sizeof(e.label), "%s", sep + 1);
        } else {
            std::snprintf(e.code, sizeof(e.code), "%s", line);
            std::snprintf(e.label, sizeof(e.label), "SAVED SEED");
        }
        outList[n++] = e;
    }
    std::fclose(f);
    return n;
}

bool saveSeedEntryToSd(const char* seedCode, const char* label) {
    if (!seedCode || seedCode[0] == '\0') return false;
    SavedSeedEntry existing[32]{};
    const int oldN = listSavedSeedEntries(existing, 32);

    mkdir("sdmc:/3ds", 0777);
    mkdir(core::kSaveDirPath, 0777);
    FILE* f = std::fopen(kSavedSeedsPath, "w");
    if (!f) return false;
    std::fprintf(f, "%s|%s\n", seedCode, (label && label[0]) ? label : "RUN SEED");
    int written = 1;
    for (int i = 0; i < oldN && written < 32; ++i) {
        if (std::strcmp(existing[i].code, seedCode) == 0) continue;
        std::fprintf(f, "%s|%s\n", existing[i].code, existing[i].label);
        ++written;
    }
    std::fclose(f);
    return true;
}

}
