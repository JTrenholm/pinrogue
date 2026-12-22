#pragma once

#include <cstddef>
#include <cstdint>

#include "platform_3ds/gfx_engine.h"

namespace plat {

struct QrMatrix {
    static constexpr int kMaxVersion = 10;
    static constexpr int kMaxSide = 64;
    int size = 0;
    uint8_t modules[kMaxSide * kMaxSide]{};

    bool valid() const { return size >= 21 && size <= kMaxSide; }
    bool get(int x, int y) const {
        return (x >= 0 && y >= 0 && x < size && y < size) && (modules[y * kMaxSide + x] != 0u);
    }
};

struct SavedSeedEntry {
    char code[20]{};
    char label[40]{};
};

bool encodeQrText(const char* text, QrMatrix& out);
bool encodeQrBinary(const uint8_t* data, size_t len, QrMatrix& out);

void drawQrCode(const GfxEngine& gfx, const QrMatrix& qr,
                float cx, float cy, float maxBoxPx, float depth);

bool exportQrBmp(const QrMatrix& qr, const char* filePath, int modulePx = 4, int quietModules = 4,
                 const char* title = nullptr, const char* subtitle = nullptr);

bool saveSeedEntryToSd(const char* seedCode, const char* label);
int listSavedSeedEntries(SavedSeedEntry* outList, int maxCount);

}
