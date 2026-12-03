// Masterboard rules that need no game state beyond where legions stand:
// movement along the signs, tower teleport reach, and mustering
// (RULES.md sections 5 and 6).
#pragma once

#include <array>
#include <bitset>
#include <cstdint>

#include "engine/data.h"

namespace bh {

using LandMask = std::bitset<kLandCount>;
using Counts = std::array<std::uint8_t, kCreatureCount>;  // creatures by type

int find_land(int label);  // index into kLands, or -1

// Normal movement of exactly `roll` lands from `from`, following the signs.
// A path that enters a land in `enemy` stops there: that land goes into
// `engagements`. Lands where a full-length move ends go into `ends`.
// Friendly legions do not block the way; whether a legion may *end* on a
// friendly land is for the caller to decide.
void normal_moves(int from, int roll, const LandMask& enemy, LandMask& ends, LandMask& engagements);

// The same, with the sides by which each engagement land can be entered
// (bit per EntrySide), and with `closed` lands that may not be entered at all.
struct Moves {
    LandMask ends, engagements;
    std::array<std::uint8_t, kLandCount> sides{};
};
Moves legion_moves(int from, int roll, const LandMask& enemy, const LandMask& closed);

// Every land a normal move of exactly `roll` from `from` passes through or
// stops on, `enemy` lands included (a path stops there). A land L is in it
// exactly when, with L added to `enemy`, L would be among the engagements.
LandMask lands_entered(int from, int roll, const LandMask& enemy);

// Lands a tower teleport from `tower` can reach: any other Tower, and any
// land within six lands by adjacency, ignoring signs. Occupancy is for the
// caller to check.
LandMask tower_teleport_reach(int tower);

// Creatures (bit per Creature) that `legion` may muster on `terrain` with
// `stock` left in the caretaker's stacks. The caller checks that the legion
// is eligible and has room.
std::uint32_t muster_options(const Counts& legion, Terrain terrain, const Counts& stock);

Counts full_stock();  // the caretaker's stacks at the start of the game

}  // namespace bh
