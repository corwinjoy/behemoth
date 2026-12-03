// What a battle is expected to come to, for the masterboard AI: the battle
// is played out a number of times by the one-ply battle AI and the results
// averaged (DESIGN.md 6.3). Results are cached by setup.
#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

#include "ai/battle_ai.h"
#include "engine/battle.h"

namespace bh {

struct BattleEstimate {
    double attacker_wins = 0, defender_wins = 0;      // probabilities; the rest is mutual or time loss
    double attacker_points = 0, defender_points = 0;  // mean points scored
    double attacker_left = 0, defender_left = 0;      // mean value (power x skill) of the legion afterwards; the
                                                      // attacker's less the Angel it summoned from another legion
    double attacker_titan_dies = 0, defender_titan_dies = 0;
};

BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed = 1);
// The same, with both sides played by the given player rather than the quick
// one: slower, and truer where care matters - the quick attacker loses far
// more to a hopeless defence than a careful one does.
BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed, BattleAiConfig player);

// Thread-safe. Two setups that differ only in the order of their creatures
// are the same battle. With playouts = 0 the fitted model answers instead
// (ai/battle_model.h): instant, and nothing is cached.
class BattleEstimator {
public:
    explicit BattleEstimator(int playouts = 16) : playouts_(playouts) {}
    BattleEstimate operator()(const BattleSetup& setup);
    std::size_t size() const { return cache_.size(); }

private:
    int playouts_;
    std::mutex mutex_;
    std::unordered_map<std::string, BattleEstimate> cache_;
};

}  // namespace bh
