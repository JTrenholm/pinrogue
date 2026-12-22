#pragma once

#include <cstddef>
#include <cstdint>

#include "data/tables_data.h"

namespace data {

inline constexpr const char* kCustomTablesDir = "sdmc:/3ds/pinrogue/tables";
inline constexpr int kMaxCustomNameLen = 12;
inline constexpr int kMaxCustomBumpers = 5;
inline constexpr int kMaxCustomGears = 3;
inline constexpr int kMaxCustomMovers = 2;
inline constexpr int kMaxCustomDrops = 3;
inline constexpr int kMaxCustomWalls = 6;
inline constexpr int kMaxCustomSockets = 6;
inline constexpr int kMaxValidationWarnings = 16;

inline constexpr uint8_t kCustomFlagLeftRamp  = 0x01u;
inline constexpr uint8_t kCustomFlagRightRamp = 0x02u;
inline constexpr uint8_t kCustomFlagLeftPkt   = 0x04u;
inline constexpr uint8_t kCustomFlagRightPkt  = 0x08u;
inline constexpr uint8_t kCustomFlagWarpPair  = 0x10u;

struct CustomBumper {
    uint8_t x = 119;
    uint8_t yHalf = 70;
    uint8_t isAmber = 0;
};

struct CustomGear {
    uint8_t x = 119;
    uint8_t yHalf = 90;
    uint8_t cw = 1;
};

struct CustomMover {
    uint8_t x0 = 76;
    uint8_t y0Half = 96;
    uint8_t x1 = 162;
    uint8_t y1Half = 96;
};

struct CustomDrop {
    uint8_t x = 44;
    uint8_t yHalf = 96;
    uint8_t orient = 0;
};

struct CustomWallSeg {
    uint8_t x0 = 40;
    uint8_t y0Half = 90;
    uint8_t x1 = 64;
    uint8_t y1Half = 110;
};

struct CustomSocketPt {
    uint8_t x = 119;
    uint8_t yHalf = 100;
};

struct CustomTableSpec {
    char name[kMaxCustomNameLen + 1] = "MY TABLE";
    uint8_t biomeId = static_cast<uint8_t>(BiomeId::ArcadeCrypt);
    uint8_t heightMode = 1;
    uint8_t flags = static_cast<uint8_t>(kCustomFlagLeftRamp | kCustomFlagRightRamp | kCustomFlagLeftPkt | kCustomFlagRightPkt);

    uint8_t bumperCount = 0;
    CustomBumper bumpers[kMaxCustomBumpers]{};

    uint8_t gearCount = 0;
    CustomGear gears[kMaxCustomGears]{};

    uint8_t moverCount = 0;
    CustomMover movers[kMaxCustomMovers]{};

    uint8_t dropCount = 0;
    CustomDrop drops[kMaxCustomDrops]{};

    uint8_t wallCount = 0;
    CustomWallSeg walls[kMaxCustomWalls]{};

    uint8_t socketCount = 0;
    CustomSocketPt sockets[kMaxCustomSockets]{};

    uint8_t warpAX = 46;
    uint8_t warpAYHalf = 74;
    uint8_t warpBX = 192;
    uint8_t warpBYHalf = 74;

    uint8_t leftPocketKind = static_cast<uint8_t>(HoleKind::Shop);
    uint8_t rightPocketKind = static_cast<uint8_t>(HoleKind::Multiball);
};

struct TableValidationResult {
    int issueCount = 0;
    int warnCount = 0;
    Vec2 warnPts[kMaxValidationWarnings]{};
    char firstIssue[48]{};

    bool ok() const { return issueCount == 0; }
};

struct CustomTableEntry {
    char filePath[96]{};
    char name[kMaxCustomNameLen + 1]{};
    uint8_t biomeId = 0;
    uint8_t heightMode = 1;
};

int customBoardHeightPx(uint8_t heightMode);
void sanitizeCustomTableName(const char* src, char dst[kMaxCustomNameLen + 1]);
CustomTableSpec makeDefaultCustomTable();
TableDef buildCustomTableDef(const CustomTableSpec& spec);
TableValidationResult validateCustomTable(const TableDef& tbl);

size_t encodeCustomTableBinary(const CustomTableSpec& spec, uint8_t* outBuf, size_t maxBytes);
bool decodeCustomTableBinary(const uint8_t* data, size_t len, CustomTableSpec& out);

bool saveCustomTableFile(const CustomTableSpec& spec, char* outPath = nullptr, size_t outPathSize = 0);
bool loadCustomTableFile(const char* filePath, CustomTableSpec& out);
int listCustomTableFiles(CustomTableEntry* outList, int maxEntries);
bool deleteCustomTableFile(const char* filePath);

}
