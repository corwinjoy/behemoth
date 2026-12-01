// Static game data: creatures, muster trees, the masterboard and the battle
// maps. Types are defined here; the tables themselves are generated from the
// Colossus data files by data/convert_colossus.py.
#pragma once

#include <array>
#include <cstdint>

namespace bh {

// --- masterboard -------------------------------------------------------------

enum class Terrain : std::uint8_t {
    Brush, Desert, Hills, Jungle, Marsh, Mountains, Plains, Swamp, Tower, Tundra, Woods,
};
inline constexpr int kTerrainCount = 11;

// Movement sign on the border of a land, pointing out of it (RULES.md 5.1).
enum class Gate : std::uint8_t { None, Block, Arch, Arrow, Arrows /* triple arrow */ };

// Lands are triangles. Sides are numbered 0..5 on the hexagon the triangle
// sits in (0 = up, then clockwise); a given land only uses three of them.
struct Land {
    std::uint16_t label;      // the number printed on the board
    Terrain terrain;
    std::uint8_t label_side;  // side the label is printed on; orients the battleland
    std::uint8_t x, y;        // grid position, for drawing
    std::array<std::int8_t, 6> neighbor;  // land index across each side, or -1
    std::array<Gate, 6> exit;             // sign leading out across each side
};

// --- battle maps -------------------------------------------------------------

enum class HexTerrain : std::uint8_t {
    Plains, Tree, Brambles, Drift, Volcano, Bog, Sand, Tower,
};

// Hazard on a hexside. Recorded on the *higher* hex only (cliffs may be
// recorded on either); Hexside::None on the other hex's matching side.
enum class Hexside : std::uint8_t { None, Dune, Cliff, Slope, Wall };

inline constexpr int kBattleHexCount = 27;

// Attacker sides are the odd ones (4 hexes wide), defender sides the even.
enum class EntrySide : std::uint8_t {
    TopDefense, Right, RightDefense, Bottom, LeftDefense, Left,
};

struct Battleland {
    HexTerrain terrain[kBattleHexCount];
    std::uint8_t elevation[kBattleHexCount];
    Hexside side[kBattleHexCount][6];
};

// --- creatures ---------------------------------------------------------------

constexpr std::uint8_t native_bit(HexTerrain t) {
    return static_cast<std::uint8_t>(1u << static_cast<unsigned>(t));
}

struct CreatureInfo {
    const char* name;
    std::uint8_t power;   // 0 for the Titan: 6 + score / 100
    std::uint8_t skill;
    std::uint8_t count;   // counters in the caretaker's stack
    std::uint8_t native;  // native_bit() mask; Sand natives are also Dune natives
    bool native_slope;
    bool flies;
    bool rangestrikes;
    bool magic_missile;   // Warlock: rangestrike ignores obstacles and lord immunity
    bool lord;
    bool demilord;
    bool summonable;
};

enum class Creature : std::uint8_t;

struct MusterStep {
    Creature creature;
    std::uint8_t needed;  // how many of the previous step's creature qualify for this one
};

struct MusterTree {
    std::uint8_t size;
    MusterStep step[4];
};

#include "data_generated.inc"

constexpr const CreatureInfo& info(Creature c) { return kCreatures[static_cast<int>(c)]; }

}  // namespace bh
