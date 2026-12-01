// The network that judges a whole position (DESIGN.md 6.5): every legion is
// read by the same small network - its creatures, where it stands, what it
// could muster there - the results are summed by player, and a second
// network turns a player's sum, the others' sum and its score into that
// player's chance of winning. Trained by train/standing_net.py on positions
// recorded by game_sim; the weights are generated tables, run here by hand.
#pragma once

#include <cstdint>

#include "engine/game.h"

namespace bh {

// What is recorded of a legion, and what the network reads of it.
struct LegionRow {
    std::uint8_t owner, terrain, titan_power;  // titan_power: 0 unless the Titan is in it
    std::uint8_t counts[kCreatureCount];
    std::uint8_t musters[kCreatureCount];      // 1: could muster this creature where it stands, now
};
LegionRow legion_row(const GameState&, const Legion&);

// The start of a recorded position; its LegionRows follow in the other file.
struct PositionRow {
    std::uint32_t game;
    std::uint16_t turn;
    std::uint8_t winner, players, mover, alive;  // alive: bit per player
    std::uint16_t legions;
    std::uint16_t score[kMaxPlayers];
    std::uint16_t future[kMaxPlayers];  // each player's creature worth three rounds on; 0 if gone
};
PositionRow position_row(const GameState&);

// `player`'s chance of winning, 0 to 1.
double net_standing(const GameState&, int player);
// The network itself: every player's chance from a recorded position (winner unused).
void net_standing(const PositionRow&, const LegionRow* legions, double out[kMaxPlayers]);

}  // namespace bh
