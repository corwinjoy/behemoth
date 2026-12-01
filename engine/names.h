// Text names for game data, for tools and tests. The rules never use these.
#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

#include "engine/data.h"

namespace bh {

inline constexpr std::array<const char*, kTerrainCount> kTerrainName = {
    "Brush", "Desert", "Hills", "Jungle", "Marsh", "Mountains", "Plains", "Swamp", "Tower", "Tundra", "Woods",
};

inline bool same_name(std::string_view a, std::string_view b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](char x, char y) {
        return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
    });
}

// Each returns -1 when the name is unknown. Case-insensitive.
inline int find_creature(std::string_view name) {
    for (int i = 0; i < kCreatureCount; ++i)
        if (same_name(name, kCreatures[static_cast<std::size_t>(i)].name)) return i;
    return -1;
}

inline int find_terrain(std::string_view name) {
    for (int i = 0; i < kTerrainCount; ++i)
        if (same_name(name, kTerrainName[static_cast<std::size_t>(i)])) return i;
    return -1;
}

inline int find_hex(std::string_view label) {
    for (int i = 0; i < kBattleHexCount; ++i)
        if (same_name(label, kBattleHexLabel[static_cast<std::size_t>(i)])) return i;
    return -1;
}

}  // namespace bh
