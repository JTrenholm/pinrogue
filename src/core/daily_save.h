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
    uint8_t goalKind = 0u;
    uint8_t goalCompleted = 0u;
    uint8_t version = 3u;
    int32_t bestGoalValue = 0;
    int32_t streak = 0;
};

inline constexpr size_t kDailyRecordV2Bytes = 24;

inline bool readLastDailyRecordRaw(DailyRecord& out) {
    out = DailyRecord{};
    FILE* f = std::fopen(kDailySavePath, "rb");
    if (!f) return false;
    DailyRecord tmp{};
    const size_t n = std::fread(&tmp, 1, sizeof(tmp), f);
    std::fclose(f);
    const bool okSize = (n == sizeof(tmp)) || (n == kDailyRecordV2Bytes);
    if (!okSize || tmp.magic != 0x444E5250u) return false;
    if (n == kDailyRecordV2Bytes) {
        tmp.goalKind = 0u;
        tmp.goalCompleted = tmp.cleared;
        tmp.version = 3u;
        tmp.bestGoalValue = 0;
        tmp.streak = 0;
    }
    out = tmp;
    return true;
}

inline bool loadDailyRecord(uint32_t ymd, DailyRecord& out) {
    out = DailyRecord{};
    out.ymd = ymd;
    DailyRecord tmp{};
    if (!readLastDailyRecordRaw(tmp) || tmp.ymd != ymd) return false;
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
