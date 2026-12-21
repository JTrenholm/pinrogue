#pragma once

#include <cstdint>
#include <cstdio>
#include <sys/stat.h>

#include "core/save_system.h"

namespace core {

inline constexpr const char* kDailySavePath = "sdmc:/3ds/pinrogue/daily.bin";

struct DailyRecord {
    uint32_t magic = 0x444E5250u;
    uint32_t ymd = 0u;
    int32_t bestFloor = 0;
    int32_t bestBossDmg = 0;
    int32_t attempts = 0;
    uint8_t cleared = 0u;
};

inline bool loadDailyRecord(uint32_t ymd, DailyRecord& out) {
    out = DailyRecord{};
    out.ymd = ymd;
    FILE* f = std::fopen(kDailySavePath, "rb");
    if (!f) return false;
    DailyRecord tmp{};
    const size_t n = std::fread(&tmp, 1, sizeof(tmp), f);
    std::fclose(f);
    if (n != sizeof(tmp) || tmp.magic != 0x444E5250u || tmp.ymd != ymd) return false;
    out = tmp;
    return true;
}

inline bool saveDailyRecord(const DailyRecord& rec) {
    mkdir("sdmc:/3ds", 0777);
    mkdir(kSaveDirPath, 0777);
    FILE* f = std::fopen(kDailySavePath, "wb");
    if (!f) return false;
    DailyRecord tmp = rec;
    tmp.magic = 0x444E5250u;
    const size_t n = std::fwrite(&tmp, 1, sizeof(tmp), f);
    std::fclose(f);
    return n == sizeof(tmp);
}

}
