#pragma once

#include <cstdint>

namespace data {

struct ItemLore {
    uint16_t id;
    const char* quipLine1;
    const char* quipLine2;
    const char* detailLine1;
    const char* detailLine2;
    const char* synergyHint;
};

const ItemLore& findItemLore(uint16_t itemId);

}
