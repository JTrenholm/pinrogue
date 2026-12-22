#include "core/save_system.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

#if defined(_WIN32)
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace core {

static_assert(std::is_trivially_copyable<SaveSlot>::value, "SaveSlot must stay trivially copyable");

namespace {

constexpr uint32_t kSaveMagic = 0x50525356u;
constexpr uint16_t kSaveVersionV4 = 4;
constexpr uint16_t kSaveVersion = 5;
constexpr size_t kSaveV4PayloadBytes = offsetof(SaveSlot, v3);
static_assert(kSaveV4PayloadBytes < sizeof(SaveSlot), "V3Ext must append after V4 layout");

struct SaveFileHeader {
    uint32_t magic = kSaveMagic;
    uint16_t version = kSaveVersion;
    uint16_t payloadBytes = static_cast<uint16_t>(sizeof(SaveSlot));
    uint32_t checksum = 0;
};

uint32_t fnv1a32(const void* data, size_t len) {
    const auto* bytes = static_cast<const uint8_t*>(data);
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint32_t>(bytes[i]);
        h *= 16777619u;
    }
    return h;
}

void ensureSaveDir() {
#if defined(_WIN32)
    _mkdir("sdmc:/3ds");
    _mkdir(kSaveDirPath);
#else
    mkdir("sdmc:/3ds", 0777);
    mkdir(kSaveDirPath, 0777);
#endif
}

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

int clampi(int v, int lo, int hi) {
    return std::max(lo, std::min(hi, v));
}

void trimLine(char* s) {
    size_t len = std::strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

}

UserSettings defaultSettings() {
    return UserSettings{};
}

bool loadSettings(const char* path, UserSettings& out) {
    out = defaultSettings();
    if (!path) return false;
    FILE* f = std::fopen(path, "r");
    if (!f) return false;

    char line[128]{};
    while (std::fgets(line, sizeof(line), f)) {
        trimLine(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        char* eq = std::strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        const char* key = line;
        const char* val = eq + 1;

        if (std::strcmp(key, "sfxEnabled") == 0) {
            out.sfxEnabled = (std::atoi(val) != 0);
        } else if (std::strcmp(key, "bgmEnabled") == 0) {
            out.bgmEnabled = (std::atoi(val) != 0);
        } else if (std::strcmp(key, "sfxVolume01") == 0) {
            out.sfxVolume01 = clampf(std::strtof(val, nullptr), 0.0f, 1.0f);
        } else if (std::strcmp(key, "shakeScale") == 0) {
            out.shakeScale = clampf(std::strtof(val, nullptr), 0.0f, 1.5f);
        } else if (std::strcmp(key, "hitStopFlash") == 0) {
            out.hitStopFlash = (std::atoi(val) != 0);
        } else if (std::strcmp(key, "colorblind") == 0) {
            out.colorblind = static_cast<ColorblindMode>(clampi(std::atoi(val), 0, 2));
        } else if (std::strcmp(key, "defaultCameraMode") == 0) {
            out.defaultCameraMode = static_cast<uint8_t>(clampi(std::atoi(val), 0, 1));
        } else if (std::strcmp(key, "flipperMap") == 0) {
            out.flipperMap = static_cast<FlipperMap>(clampi(std::atoi(val), 0, 1));
        } else if (std::strcmp(key, "nudgeSens") == 0) {
            out.nudgeSens = static_cast<NudgeSens>(clampi(std::atoi(val), 0, 2));
        } else if (std::strcmp(key, "stereo3dEnabled") == 0) {
            out.stereo3dEnabled = (std::atoi(val) != 0);
        }
    }
    std::fclose(f);
    return true;
}

bool saveSettings(const char* path, const UserSettings& in) {
    if (!path) return false;
    ensureSaveDir();
    FILE* f = std::fopen(path, "w");
    if (!f) return false;

    std::fprintf(f, "# PINROGUE Settings\n");
    std::fprintf(f, "sfxEnabled=%d\n", in.sfxEnabled ? 1 : 0);
    std::fprintf(f, "bgmEnabled=%d\n", in.bgmEnabled ? 1 : 0);
    std::fprintf(f, "sfxVolume01=%.2f\n", clampf(in.sfxVolume01, 0.0f, 1.0f));
    std::fprintf(f, "shakeScale=%.2f\n", clampf(in.shakeScale, 0.0f, 1.5f));
    std::fprintf(f, "hitStopFlash=%d\n", in.hitStopFlash ? 1 : 0);
    std::fprintf(f, "colorblind=%d\n", static_cast<int>(in.colorblind));
    std::fprintf(f, "defaultCameraMode=%d\n", static_cast<int>(in.defaultCameraMode));
    std::fprintf(f, "flipperMap=%d\n", static_cast<int>(in.flipperMap));
    std::fprintf(f, "nudgeSens=%d\n", static_cast<int>(in.nudgeSens));
    std::fprintf(f, "stereo3dEnabled=%d\n", in.stereo3dEnabled ? 1 : 0);
    std::fclose(f);
    return true;
}

SaveSlot defaultSaveSlot() {
    SaveSlot s{};
    s.unlockedBallsMask = 0x1u;
    s.unlockedCosmeticsMask = 0x1u;
    s.freePlayBoardsMask = 0x1u;
    return s;
}

void sanitizePlayerName(const char* src, char dst[kPlayerNameMax]) {
    std::memset(dst, 0, kPlayerNameMax);
    if (!src) {
        std::snprintf(dst, kPlayerNameMax, "PLAYER");
        return;
    }
    int outIdx = 0;
    for (int i = 0; src[i] != '\0' && outIdx < kPlayerNameMax - 1; ++i) {
        const unsigned char ch = static_cast<unsigned char>(src[i]);
        if (std::isalnum(ch) || ch == ' ' || ch == '-' || ch == '_') {
            dst[outIdx++] = static_cast<char>(std::toupper(ch));
        }
    }
    while (outIdx > 0 && dst[outIdx - 1] == ' ') dst[--outIdx] = '\0';
    if (outIdx == 0) std::snprintf(dst, kPlayerNameMax, "PLAYER");
}

void initNewProfile(SaveSlot& slot, const char* name) {
    slot = defaultSaveSlot();
    slot.occupied = 1;
    sanitizePlayerName(name, slot.playerName);
}

void clearActiveRun(SaveSlot& slot) {
    slot.run = ActiveRunSave{};
}

bool isBallUnlocked(const SaveSlot& slot, data::StarterBallId id) {
    return isBallIndexUnlocked(slot, static_cast<int>(id));
}

void unlockBall(SaveSlot& slot, data::StarterBallId id) {
    unlockBallIndex(slot, static_cast<int>(id));
}

bool isBallIndexUnlocked(const SaveSlot& slot, int idx) {
    if (idx <= 0) return true;
    if (idx >= 32) return false;
    return (slot.unlockedBallsMask & (1u << idx)) != 0u;
}

void unlockBallIndex(SaveSlot& slot, int idx) {
    if (idx >= 0 && idx < 32) {
        slot.unlockedBallsMask |= (1u << idx);
    }
}

bool isItemUnlocked(const SaveSlot& slot, uint16_t itemId) {
    if (itemId < 32u && (slot.unlockedItemsMask & (1u << itemId)) != 0u) return true;
    if (itemId >= 256u) return false;
    const uint64_t word = slot.unlockedItemsExt[itemId >> 6];
    return (word & (1ull << (itemId & 63u))) != 0ull;
}

void unlockItem(SaveSlot& slot, uint16_t itemId) {
    if (itemId >= 256u) return;
    if (itemId < 32u) slot.unlockedItemsMask |= (1u << itemId);
    slot.unlockedItemsExt[itemId >> 6] |= (1ull << (itemId & 63u));
}

bool isItemEncountered(const SaveSlot& slot, uint16_t itemId) {
    if (itemId >= 256u) return false;
    return (slot.reservedFuture[itemId >> 3] & static_cast<uint8_t>(1u << (itemId & 7u))) != 0u;
}

void markItemEncountered(SaveSlot& slot, uint16_t itemId) {
    if (itemId >= 256u) return;
    slot.reservedFuture[itemId >> 3] |= static_cast<uint8_t>(1u << (itemId & 7u));
}

int countEncounteredItems(const SaveSlot& slot) {
    int c = 0;
    for (int i = 0; i < data::kItemCatalogCount; ++i) {
        if (isItemEncountered(slot, data::kItemCatalog[i].id)) ++c;
    }
    return c;
}

bool isSynergyDiscovered(const SaveSlot& slot, int archIdx, bool tier4) {
    if (archIdx < 0 || archIdx >= 4) return false;
    const uint8_t bit = static_cast<uint8_t>(1u << (archIdx + (tier4 ? 4 : 0)));
    return (slot.reservedFuture[32] & bit) != 0u;
}

void markSynergyDiscovered(SaveSlot& slot, int archIdx, bool tier4) {
    if (archIdx < 0 || archIdx >= 4) return;
    const uint8_t bit = static_cast<uint8_t>(1u << (archIdx + (tier4 ? 4 : 0)));
    slot.reservedFuture[32] |= bit;
}

int countDiscoveredSynergies(const SaveSlot& slot) {
    return countSetBits32(static_cast<uint32_t>(slot.reservedFuture[32]));
}

bool isChallengeDone(const SaveSlot& slot, int id) {
    if (id < 0 || id >= 64) return false;
    return (slot.challengesMask & (1ull << id)) != 0ull;
}

void setChallengeDone(SaveSlot& slot, int id) {
    if (id >= 0 && id < 64) {
        slot.challengesMask |= (1ull << id);
    }
}

bool hasBallMark(const SaveSlot& slot, int ballIdx, uint8_t markBit) {
    if (ballIdx < 0 || ballIdx >= kMaxBallMarkSlots || markBit >= 4u) return false;
    return (slot.ballMarks[ballIdx] & (1u << markBit)) != 0u;
}

void setBallMark(SaveSlot& slot, int ballIdx, uint8_t markBit) {
    if (ballIdx >= 0 && ballIdx < kMaxBallMarkSlots && markBit < 4u) {
        slot.ballMarks[ballIdx] |= static_cast<uint8_t>(1u << markBit);
    }
}

int countSetBits32(uint32_t mask) {
    int c = 0;
    while (mask) { mask &= (mask - 1u); ++c; }
    return c;
}

int countSetBits64(uint64_t mask) {
    int c = 0;
    while (mask) { mask &= (mask - 1ull); ++c; }
    return c;
}

int countTotalBallMarks(const SaveSlot& slot) {
    int total = 0;
    for (int i = 0; i < kMaxBallMarkSlots; ++i) {
        total += countSetBits32(slot.ballMarks[i] & 0x0Fu);
    }
    return total;
}

int freePlayBoardCost(data::BiomeId biome) {
    switch (biome) {
        case data::BiomeId::ArcadeCrypt:      return 0;
        case data::BiomeId::ClockworkFoundry: return 5;
        case data::BiomeId::NeonCasino:       return 6;
        case data::BiomeId::VoidObservatory:  return 8;
        case data::BiomeId::CosmicCore:       return 14;
        case data::BiomeId::SunkenReactor:    return 6;
        case data::BiomeId::ObsidianVault:    return 7;
        case data::BiomeId::PlagueWarren:     return 7;
        case data::BiomeId::FrostSpire:       return 9;
        case data::BiomeId::EmberFurnace:     return 11;
        default:                              return 8;
    }
}

bool isFreePlayBoardUnlocked(const SaveSlot& slot, data::BiomeId biome) {
    const int idx = static_cast<int>(biome);
    if (idx <= 0) return true;
    if (idx >= kMaxFreePlayBoards) return false;
    return (slot.freePlayBoardsMask & static_cast<uint16_t>(1u << idx)) != 0u;
}

void unlockFreePlayBoard(SaveSlot& slot, data::BiomeId biome) {
    const int idx = static_cast<int>(biome);
    if (idx >= 0 && idx < kMaxFreePlayBoards) {
        slot.freePlayBoardsMask |= static_cast<uint16_t>(1u << idx);
    }
}

bool recordFreePlayHighScore(SaveSlot& slot, data::BiomeId biome, int32_t score) {
    const int idx = static_cast<int>(biome);
    if (idx < 0 || idx >= kMaxFreePlayBoards) return false;
    if (score > slot.freePlayHighScores[idx]) {
        slot.freePlayHighScores[idx] = score;
        return true;
    }
    return false;
}

void formatSlotPath(int slotIndex, char* outBuf, size_t outSize) {
    const int idx = clampi(slotIndex, 0, kMaxSaveSlots - 1);
    std::snprintf(outBuf, outSize, "%s/slot_%d.sav", kSaveDirPath, idx);
}

bool loadSaveSlot(int slotIndex, SaveSlot& out) {
    out = defaultSaveSlot();
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) return false;

    char path[96]{};
    formatSlotPath(slotIndex, path, sizeof(path));
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;

    SaveFileHeader hdr{};
    if (std::fread(&hdr, sizeof(hdr), 1, f) != 1 || hdr.magic != kSaveMagic) {
        std::fclose(f);
        return false;
    }
    SaveSlot loaded = defaultSaveSlot();
    size_t readLen = 0;
    if (hdr.version == kSaveVersion && hdr.payloadBytes == sizeof(SaveSlot)) {
        readLen = sizeof(SaveSlot);
    } else if (hdr.version == kSaveVersionV4 && hdr.payloadBytes == kSaveV4PayloadBytes) {
        readLen = kSaveV4PayloadBytes;
    } else {
        std::fclose(f);
        return false;
    }
    const bool okBody = (std::fread(&loaded, 1, readLen, f) == readLen);
    std::fclose(f);
    if (!okBody || fnv1a32(&loaded, readLen) != hdr.checksum) {
        return false;
    }
    if (hdr.version == kSaveVersionV4) {
        loaded.v3 = SaveSlot::V3Ext{};
    }
    loaded.v3.unlockedPalettesMask |= 0x1u;
    loaded.v3.unlockedFlippersMask |= 0x1u;
    loaded.v3.unlockedBumpersMask |= 0x1u;
    loaded.v3.unlockedTrailsMask |= 0x1u;
    loaded.unlockedBallsMask |= 0x1u;
    loaded.unlockedCosmeticsMask |= 0x1u;
    loaded.freePlayBoardsMask |= 0x1u;
    loaded.unlockedItemsExt[0] |= static_cast<uint64_t>(loaded.unlockedItemsMask);
    loaded.playerName[kPlayerNameMax - 1] = '\0';
    loaded.run.handCardCount = clampi(loaded.run.handCardCount, 0, data::kMaxHandCards);
    loaded.run.relicCount = clampi(loaded.run.relicCount, 0, data::kMaxRunRelics);
    if (loaded.run.currentBiomeId >= static_cast<uint8_t>(data::kBiomeCount)) loaded.run.currentBiomeId = 0u;
    if (loaded.run.starterBallId >= static_cast<uint8_t>(data::kStarterBallCount)) loaded.run.starterBallId = 0u;
    loaded.run.floorNum = std::max<int32_t>(1, loaded.run.floorNum);
    out = loaded;
    return true;
}

bool saveSaveSlot(int slotIndex, const SaveSlot& in) {
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) return false;
    ensureSaveDir();

    char path[96]{};
    formatSlotPath(slotIndex, path, sizeof(path));
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;

    SaveFileHeader hdr{};
    hdr.magic = kSaveMagic;
    hdr.version = kSaveVersion;
    hdr.payloadBytes = static_cast<uint16_t>(sizeof(SaveSlot));
    hdr.checksum = fnv1a32(&in, sizeof(in));

    const bool okWrite = (std::fwrite(&hdr, sizeof(hdr), 1, f) == 1) &&
                         (std::fwrite(&in, sizeof(in), 1, f) == 1);
    std::fclose(f);
    return okWrite;
}

bool deleteSaveSlot(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) return false;
    char path[96]{};
    formatSlotPath(slotIndex, path, sizeof(path));
    return std::remove(path) == 0;
}

void loadAllSaveSlots(SaveSlot slots[kMaxSaveSlots]) {
    for (int i = 0; i < kMaxSaveSlots; ++i) {
        if (!loadSaveSlot(i, slots[i])) {
            slots[i] = defaultSaveSlot();
        }
    }
}

}
