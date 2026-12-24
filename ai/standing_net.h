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
// markov (E131, "NET3" weights): every terrain reads as the first, and the third extra is not the rolls that end in
// the Mountains or Tundra but muster_value() of the legion where it stands, in 0.6s of a point of worth.
void read_position(const GameState&, NetPosition& out, bool extras = false, bool markov = false);
// What the legion can expect to muster in its next eight turns from `land`, alone on the board, each turn kept with
// chance 0.9 (muster_future() in master_ai.cpp). ponytail: 8 and 0.9 by eye; fit the chance to legions' lives if kept.
double muster_value(const Counts&, int land);
// E132: what a Giant, Colossus, Dragon or Unicorn counts for in muster_value, as a multiple of its worth (`titan`: in
// a Titan's legion), and a Titan's legion's chance of living to its next turn.
// ponytail: process-wide and not stored in a network's file - play a network with the scale it was recorded with
// (game_sim --markov-scale); fix the numbers here if one is kept.
struct MusterScale { double top = 1, titan = 1, titan_keep = 0.9; };
extern MusterScale g_muster_scale;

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
