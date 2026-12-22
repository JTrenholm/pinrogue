#pragma once

#include <cstdint>

#include "core/save_system.h"

namespace data {

constexpr uint32_t cosRgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255u) {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(b) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(r);
}

static constexpr int kCosmeticCategoryCount = 4;
static constexpr int kCosmeticsPerCategory = 6;

struct ThemeCosmeticDef {
    const char* name;
    uint8_t tokenCost;
    uint32_t primaryAccent;
    uint32_t secondaryAccent;
    uint32_t dmdTint;
};

struct FlipperCosmeticDef {
    const char* name;
    uint8_t tokenCost;
    int16_t leftSpriteIdx;
    int16_t rightSpriteIdx;
    uint32_t swatchPrimary;
    uint32_t swatchSecondary;
};

struct BumperCosmeticDef {
    const char* name;
    uint8_t tokenCost;
    int16_t offSpriteIdx;
    int16_t onSpriteIdx;
    uint32_t swatchPrimary;
    uint32_t swatchSecondary;
};

struct TrailCosmeticDef {
    const char* name;
    uint8_t tokenCost;
    uint32_t primaryColor;
    uint32_t secondaryColor;
    bool rainbow;
};

static constexpr ThemeCosmeticDef kThemeCosmetics[kCosmeticsPerCategory] = {
    { "DEFAULT",       0, cosRgba(158, 240, 255), cosRgba(255, 217, 125), 0u },
    { "VAULT GOLD",    4, cosRgba(255, 217, 125), cosRgba(230, 159,  58), cosRgba(181, 115,  38) },
    { "CRIMSON DREAD", 5, cosRgba(255, 138, 153), cosRgba(224,  60,  82), cosRgba(105,  24,  38) },
    { "NEON SYNTH",    5, cosRgba( 46, 204, 214), cosRgba(142,  68, 236), cosRgba(106,  49, 186) },
    { "GLACIER ICE",   6, cosRgba(158, 240, 255), cosRgba(242, 246, 255), cosRgba( 28, 142, 163) },
    { "CLASSIC AMBER", 6, cosRgba(230, 159,  58), cosRgba(255, 217, 125), cosRgba(110,  67,  24) }
};

static constexpr FlipperCosmeticDef kFlipperCosmetics[kCosmeticsPerCategory] = {
    { "DEFAULT",      0, -1, -1, cosRgba( 46, 204, 214), cosRgba(230, 159,  58) },
    { "ROYAL BRASS",  5,  0,  1, cosRgba(255, 217, 125), cosRgba(181, 115,  38) },
    { "CURSED BLOOD", 6,  2,  3, cosRgba(255, 138, 153), cosRgba(224,  60,  82) },
    { "CYBER NEON",   6,  4,  5, cosRgba( 46, 204, 214), cosRgba(142,  68, 236) },
    { "TOXIC JADE",   7,  6,  7, cosRgba( 68, 214, 132), cosRgba(168, 255, 196) },
    { "VOID STEEL",   8,  8,  9, cosRgba(142,  68, 236), cosRgba(242, 246, 255) }
};

static constexpr BumperCosmeticDef kBumperCosmetics[kCosmeticsPerCategory] = {
    { "DEFAULT",         0, -1, -1, cosRgba( 46, 204, 214), cosRgba(230, 159,  58) },
    { "VAULT GOLD",      5, 10, 11, cosRgba(255, 217, 125), cosRgba(181, 115,  38) },
    { "INFERNO CORE",    6, 12, 13, cosRgba(224,  60,  82), cosRgba(230, 159,  58) },
    { "VOID PRISM",      6, 14, 15, cosRgba(142,  68, 236), cosRgba(158, 240, 255) },
    { "GLACIER CRYSTAL", 7, 16, 17, cosRgba(158, 240, 255), cosRgba(242, 246, 255) },
    { "BIO REACTOR",     8, 18, 19, cosRgba( 68, 214, 132), cosRgba(168, 255, 196) }
};

static constexpr TrailCosmeticDef kTrailCosmetics[kCosmeticsPerCategory] = {
    { "DEFAULT",       0, cosRgba(158, 240, 255), cosRgba( 46, 204, 214), false },
    { "GOLD SPARKS",   4, cosRgba(255, 217, 125), cosRgba(230, 159,  58), false },
    { "CRIMSON FLAME", 5, cosRgba(255, 138, 153), cosRgba(224,  60,  82), false },
    { "VOID VIOLET",   5, cosRgba(212, 165, 255), cosRgba(142,  68, 236), false },
    { "FROST ICE",     6, cosRgba(242, 246, 255), cosRgba(158, 240, 255), false },
    { "RAINBOW PRISM", 8, cosRgba( 46, 204, 214), cosRgba(255, 217, 125), true }
};

inline const ThemeCosmeticDef& getThemeCosmetic(int id) {
    return (id >= 0 && id < kCosmeticsPerCategory) ? kThemeCosmetics[id] : kThemeCosmetics[0];
}

inline const FlipperCosmeticDef& getFlipperCosmetic(int id) {
    return (id >= 0 && id < kCosmeticsPerCategory) ? kFlipperCosmetics[id] : kFlipperCosmetics[0];
}

inline const BumperCosmeticDef& getBumperCosmetic(int id) {
    return (id >= 0 && id < kCosmeticsPerCategory) ? kBumperCosmetics[id] : kBumperCosmetics[0];
}

inline const TrailCosmeticDef& getTrailCosmetic(int id) {
    return (id >= 0 && id < kCosmeticsPerCategory) ? kTrailCosmetics[id] : kTrailCosmetics[0];
}

inline const char* cosmeticCategoryName(int cat) {
    static constexpr const char* kNames[kCosmeticCategoryCount] = {
        "THEME", "FLIPPERS", "BUMPERS", "TRAILS"
    };
    return (cat >= 0 && cat < kCosmeticCategoryCount) ? kNames[cat] : "THEME";
}

inline const char* cosmeticName(int cat, int id) {
    if (id < 0 || id >= kCosmeticsPerCategory) return "DEFAULT";
    switch (cat) {
        case 0: return kThemeCosmetics[id].name;
        case 1: return kFlipperCosmetics[id].name;
        case 2: return kBumperCosmetics[id].name;
        case 3: return kTrailCosmetics[id].name;
        default: return "DEFAULT";
    }
}

inline uint8_t cosmeticTokenCost(int cat, int id) {
    if (id < 0 || id >= kCosmeticsPerCategory) return 0;
    switch (cat) {
        case 0: return kThemeCosmetics[id].tokenCost;
        case 1: return kFlipperCosmetics[id].tokenCost;
        case 2: return kBumperCosmetics[id].tokenCost;
        case 3: return kTrailCosmetics[id].tokenCost;
        default: return 0;
    }
}

inline bool isCosmeticUnlocked(const core::SaveSlot& slot, int cat, int id) {
    if (id == 0) return true;
    if (id < 0 || id >= kCosmeticsPerCategory) return false;
    const uint32_t bit = 1u << static_cast<uint32_t>(id);
    switch (cat) {
        case 0: return (slot.v3.unlockedPalettesMask & bit) != 0u;
        case 1: return (slot.v3.unlockedFlippersMask & bit) != 0u;
        case 2: return (slot.v3.unlockedBumpersMask & bit) != 0u;
        case 3: return (slot.v3.unlockedTrailsMask & bit) != 0u;
        default: return false;
    }
}

inline void unlockCosmetic(core::SaveSlot& slot, int cat, int id) {
    if (id < 0 || id >= kCosmeticsPerCategory) return;
    const uint32_t bit = 1u << static_cast<uint32_t>(id);
    switch (cat) {
        case 0: slot.v3.unlockedPalettesMask |= bit; break;
        case 1: slot.v3.unlockedFlippersMask |= bit; break;
        case 2: slot.v3.unlockedBumpersMask |= bit; break;
        case 3: slot.v3.unlockedTrailsMask |= bit; break;
        default: break;
    }
}

inline uint8_t equippedCosmeticId(const core::SaveSlot& slot, int cat) {
    switch (cat) {
        case 0: return slot.v3.equippedPaletteId;
        case 1: return slot.v3.equippedFlipperId;
        case 2: return slot.v3.equippedBumperId;
        case 3: return slot.v3.equippedTrailId;
        default: return 0u;
    }
}

inline void setEquippedCosmeticId(core::SaveSlot& slot, int cat, uint8_t id) {
    if (id >= static_cast<uint8_t>(kCosmeticsPerCategory)) id = 0u;
    switch (cat) {
        case 0: slot.v3.equippedPaletteId = id; break;
        case 1: slot.v3.equippedFlipperId = id; break;
        case 2: slot.v3.equippedBumperId = id; break;
        case 3: slot.v3.equippedTrailId = id; break;
        default: break;
    }
}

}
