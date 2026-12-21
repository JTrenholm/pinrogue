#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ctime>

#include "data/balls_data.h"

namespace core {

inline constexpr uint8_t kModeFlagHard   = 0x01u;
inline constexpr uint8_t kModeFlagInf    = 0x02u;
inline constexpr uint8_t kModeFlagDaily  = 0x08u;
inline constexpr uint8_t kModeFlagSeeded = 0x40u;

struct SeedSpec {
    uint32_t runSeed = 0x050494Eu;
    uint8_t starterBallId = 0u;
    uint8_t modeBits = 0u;
};

inline uint16_t crc16Pnrg(const uint8_t* data, size_t len) {
    uint16_t crc = 0xA55Au;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x8000u) ? static_cast<uint16_t>((crc << 1) ^ 0x1021u)
                                  : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

inline uint8_t seedModeBitsFromFlags(uint8_t modeFlags) {
    if ((modeFlags & kModeFlagDaily) != 0u) return 3u;
    if ((modeFlags & kModeFlagInf) != 0u) return 2u;
    if ((modeFlags & kModeFlagHard) != 0u) return 1u;
    return 0u;
}

inline uint8_t modeFlagsFromSeedBits(uint8_t modeBits) {
    if (modeBits == 3u) return static_cast<uint8_t>(kModeFlagDaily | kModeFlagSeeded);
    if (modeBits == 2u) return static_cast<uint8_t>(kModeFlagInf | kModeFlagSeeded);
    if (modeBits == 1u) return static_cast<uint8_t>(kModeFlagHard | kModeFlagSeeded);
    return kModeFlagSeeded;
}

inline void formatPnrgSeedCode(const SeedSpec& in, char outBuf[16]) {
    static constexpr char kAlpha[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    uint32_t seed28 = in.runSeed & 0x0FFFFFFFu;
    if (seed28 == 0u) seed28 = 0x050494Eu;
    const uint8_t ball5 = static_cast<uint8_t>(in.starterBallId & 0x1Fu);
    const uint8_t mode2 = static_cast<uint8_t>(in.modeBits & 0x03u);

    const uint64_t payload35 = (static_cast<uint64_t>(seed28) << 7) |
                               (static_cast<uint64_t>(ball5) << 2) |
                               static_cast<uint64_t>(mode2);
    uint8_t raw[5]{
        static_cast<uint8_t>((payload35 >> 32) & 0xFFu),
        static_cast<uint8_t>((payload35 >> 24) & 0xFFu),
        static_cast<uint8_t>((payload35 >> 16) & 0xFFu),
        static_cast<uint8_t>((payload35 >> 8) & 0xFFu),
        static_cast<uint8_t>(payload35 & 0xFFu)
    };
    const uint8_t chk5 = static_cast<uint8_t>(crc16Pnrg(raw, sizeof(raw)) & 0x1Fu);
    const uint64_t bits40 = (payload35 << 5) | chk5;

    char chars[8]{};
    for (int i = 0; i < 8; ++i) {
        const unsigned shift = static_cast<unsigned>((7 - i) * 5);
        chars[i] = kAlpha[(bits40 >> shift) & 0x1Fu];
    }
    std::snprintf(outBuf, 16, "PNRG-%.4s-%.4s", chars, chars + 4);
}

inline bool parsePnrgSeedCode(const char* code, SeedSpec& out) {
    if (!code) return false;
    static constexpr char kAlpha[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    char clean[16]{};
    int len = 0;
    for (const char* p = code; *p && len < 15; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (c == '-' || c == ' ') continue;
        clean[len++] = static_cast<char>(std::toupper(c));
    }
    const char* body = clean;
    if (len == 12 && clean[0] == 'P' && clean[1] == 'N' && clean[2] == 'R' && clean[3] == 'G') {
        body = clean + 4;
        len = 8;
    }
    if (len != 8) return false;

    uint64_t bits40 = 0;
    for (int i = 0; i < 8; ++i) {
        int val = -1;
        for (int k = 0; k < 32; ++k) {
            if (kAlpha[k] == body[i]) { val = k; break; }
        }
        if (val < 0) return false;
        bits40 = (bits40 << 5) | static_cast<uint64_t>(val);
    }

    const uint64_t payload35 = bits40 >> 5;
    const uint8_t gotChk = static_cast<uint8_t>(bits40 & 0x1Fu);
    uint8_t raw[5]{
        static_cast<uint8_t>((payload35 >> 32) & 0xFFu),
        static_cast<uint8_t>((payload35 >> 24) & 0xFFu),
        static_cast<uint8_t>((payload35 >> 16) & 0xFFu),
        static_cast<uint8_t>((payload35 >> 8) & 0xFFu),
        static_cast<uint8_t>(payload35 & 0xFFu)
    };
    const uint8_t expChk = static_cast<uint8_t>(crc16Pnrg(raw, sizeof(raw)) & 0x1Fu);
    if (gotChk != expChk) return false;

    const uint32_t seed28 = static_cast<uint32_t>((payload35 >> 7) & 0x0FFFFFFFu);
    const uint8_t ball5 = static_cast<uint8_t>((payload35 >> 2) & 0x1Fu);
    const uint8_t mode2 = static_cast<uint8_t>(payload35 & 0x03u);
    if (seed28 == 0u || ball5 >= data::kStarterBallCount) return false;

    out.runSeed = seed28;
    out.starterBallId = ball5;
    out.modeBits = mode2;
    return true;
}

inline uint32_t currentLocalYmd() {
    const std::time_t now = std::time(nullptr);
    const std::tm* lt = std::localtime(&now);
    if (!lt) return 20261220u;
    const int y = lt->tm_year + 1900;
    const int m = lt->tm_mon + 1;
    const int d = lt->tm_mday;
    return static_cast<uint32_t>(y * 10000 + m * 100 + d);
}

inline SeedSpec dailySpecForYmd(uint32_t ymd) {
    uint32_t x = ymd ^ 0x504E5247u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    x &= 0x0FFFFFFFu;
    if (x == 0u) x = 0x050494Eu;

    SeedSpec spec{};
    spec.runSeed = x;
    spec.starterBallId = static_cast<uint8_t>((x >> 8) % static_cast<uint32_t>(data::kStarterBallCount));
    spec.modeBits = 3u;
    return spec;
}

}
