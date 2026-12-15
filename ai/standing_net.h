// The network that judges a whole position (DESIGN.md 6.5). Every legion is
// a token: its creatures, where it stands, what it could muster there. The
// legions then look at one another - attention, steered by how many of the
// six rolls would carry one legion onto another - so that a legion's token
// comes to say not only what it is but what threatens it and what it
// threatens. Tokens are summed by player, and a last network turns a
// player's sum, the others' sum and its score into its chance of winning.
// Trained by train/standing_net.py on positions recorded by game_sim; the
// weights are generated tables, run here by hand.
#pragma once

#include <cstdint>
#include <string>

#include "engine/game.h"

namespace bh {

// What is recorded of a legion, and what the network reads of it.
struct LegionRow {
    std::uint8_t owner, terrain, titan_power;  // titan_power: 0 unless the Titan is in it
    std::uint8_t counts[kCreatureCount];
    std::uint8_t musters[kCreatureCount];      // 1: could muster this creature where it stands, now
};

// The start of a recorded position; its LegionRows follow in a second file
// and its reach matrix in a third.
struct PositionRow {
    std::uint32_t game;
    std::uint16_t turn;
    std::uint8_t winner, players, mover, alive;  // alive: bit per player
    std::uint16_t legions;
    std::uint16_t score[kMaxPlayers];
};

// What a network fitted with --extras reads of a legion beyond its LegionRow, each summed over the
// six rolls: lands it could go to, rolls that end where it could muster, rolls that end in the
// Mountains or Tundra.
inline constexpr int kNetExtras = 3;

// A position as the network sees it. reach[i * legions + j]: how many of the
// six rolls would let legion i attack legion j where it stands (0 for its own side's).
struct NetPosition {
    PositionRow row;
    LegionRow legions[kMaxLegions];
    std::uint8_t reach[kMaxLegions * kMaxLegions];
    // With extras: land[i * kNetExtras + e] as above; fight[i * legions + j]: where reach is not 0,
    // the battle model's chance (1 to 255) that i wins attacking j.
    std::uint8_t land[kMaxLegions * kNetExtras];
    std::uint8_t fight[kMaxLegions * kMaxLegions];
};
void read_position(const GameState&, NetPosition& out, bool extras = false);

// A set of the network's weights. nullptr everywhere below: the built-in
// ones (ai/standing_net_generated.inc).
struct NetWeights;
// Weights from a file written by `train/standing_net.py --save FILE`, to
// measure a network against the built-in one; throws if the file is not one.
const NetWeights* load_net_weights(const std::string& path);

// `player`'s chance of winning, 0 to 1.
double net_standing(const GameState&, int player, const NetWeights* = nullptr);
// The network itself: every player's chance from a recorded position (winner unused).
void net_standing(const PositionRow&, const LegionRow* legions, const std::uint8_t* reach, double out[kMaxPlayers],
                  const NetWeights* = nullptr, const std::uint8_t* land = nullptr, const std::uint8_t* fight = nullptr);

}  // namespace bh
