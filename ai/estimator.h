// What a battle is expected to come to, for the masterboard AI: the battle
// is played out a number of times by the one-ply battle AI and the results
// averaged (DESIGN.md 6.3). Results are cached by setup.
#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

#include "engine/battle.h"

namespace bh {

// Which fitted model answers (ai/battle_model.h): the projected regression,
// fitted to sampled match-ups; or a small network fitted to the battles of
// real games (train/battle_net.py, ai/battle_net_generated.inc).
enum class BattleModel { Regression, Network };

struct BattleEstimate {
    double attacker_wins = 0, defender_wins = 0;      // probabilities; the rest is mutual or time loss
    double attacker_points = 0, defender_points = 0;  // mean points scored
    double attacker_left = 0, defender_left = 0;      // mean value (power x skill) of the legion afterwards
    double attacker_titan_dies = 0, defender_titan_dies = 0;
};

BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed = 1);

// Thread-safe. Two setups that differ only in the order of their creatures
// are the same battle. With playouts = 0 the fitted model answers instead
// (ai/battle_model.h): instant, and nothing is cached.
class BattleEstimator {
public:
    explicit BattleEstimator(int playouts = 16, BattleModel model = BattleModel::Regression) : playouts_(playouts), model_(model) {}
    BattleEstimate operator()(const BattleSetup& setup);
    std::size_t size() const { return cache_.size(); }

private:
    int playouts_;
    BattleModel model_;
    std::mutex mutex_;
    std::unordered_map<std::string, BattleEstimate> cache_;
};

}  // namespace bh
