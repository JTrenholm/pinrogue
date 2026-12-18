#pragma once

#include "data/items_types.h"

namespace data {

inline constexpr ItemDef kItemCatalog[] = {
#include "data/items_cards.inc"
#include "data/items_pieces.inc"
#include "data/items_relics_1.inc"
#include "data/items_relics_2.inc"
};

inline constexpr int kItemCatalogCount = static_cast<int>(sizeof(kItemCatalog) / sizeof(kItemCatalog[0]));
static_assert(kItemCatalogCount == 185, "PINROGUE catalog must contain all 185 items");

inline const ItemDef* findItemById(uint16_t id) {
    for (int i = 0; i < kItemCatalogCount; ++i) {
        if (kItemCatalog[i].id == id) return &kItemCatalog[i];
    }
    return nullptr;
}

inline const ItemDef* findItemByPieceKind(TablePieceKind pk) {
    if (pk == TablePieceKind::None) return nullptr;
    for (int i = 0; i < kItemCatalogCount; ++i) {
        if (kItemCatalog[i].pieceKind == pk) return &kItemCatalog[i];
    }
    return nullptr;
}

inline int16_t pieceContentSpriteIdx(TablePieceKind pk) {
    const int v = static_cast<int>(pk);
    if (v >= static_cast<int>(TablePieceKind::Flamethrower) && v < static_cast<int>(TablePieceKind::Count)) {
        return static_cast<int16_t>(27 + (v - static_cast<int>(TablePieceKind::Flamethrower)));
    }
    return -1;
}

struct SynergyBonusDef {
    Archetype archetype = Archetype::None;
    const char* name = "";
    const char* tier2Desc = "";
    const char* tier4Desc = "";
};

inline constexpr SynergyBonusDef kSynergies[4] = {
    { Archetype::Kinetic, "KINETIC", "+25% VEL DMG",     "1-HIT BARRIERS" },
    { Archetype::Swarm,   "SWARM",   "+1 MINI ON LOCK",  "ON-HIT PROCS 2X" },
    { Archetype::Volt,    "VOLT",    "COMBO DECAY -35%", "ARC EVERY 3 HITS" },
    { Archetype::Greed,   "GREED",   "+1% DMG / 5 COIN", "+35% LEGEND CONV" }
};

} // namespace data
