// A battle player: given a battle state where a side must act, pick an action.
//
// What it plays for is set by the OutcomeScorer, which values a finished
// battle from each side's point of view (DESIGN.md 6.3).
#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "engine/battle.h"

namespace bh {

struct SideValues {
    double attacker, defender;
    double of(Side s) const { return s == Side::Attacker ? attacker : defender; }
};

using OutcomeScorer = SideValues (*)(const BattleState& finished);

// Default: own survivors and points gained, minus the opponent's; zero-sum.
// Losing the Titan costs kTitanBonus on top of its counter value.
SideValues material_scorer(const BattleState& finished);
inline constexpr double kTitanBonus = 1000;

struct BattleAiConfig {
    OutcomeScorer scorer = material_scorer;
    int maneuver_orderings = 4;  // unit orders tried when planning a maneuver
    int strike_depth = 2;        // strikes with a real choice searched exactly, per decision
    std::uint64_t seed = 1;
};

class BattleAi {
public:
    explicit BattleAi(const BattleAiConfig& config = {}) : config_(config), rng_(config.seed) {}

    // `state` must have a side (not Chance) to act.
    Action choose(const BattleState& state);

    // Heuristic value of an unfinished position for `me`, in the scorer's units.
    double evaluate(const BattleState& state, Side me) const;

private:
    std::vector<Action> plan_maneuver(const BattleState& start);
    double strike_value(const BattleState& state, Side me, int depth) const;
    double value(const BattleState& state, Side me) const;  // scorer if over, else material

    BattleAiConfig config_;
    std::mt19937_64 rng_;
    // The rest of the maneuver planned at its start, and the state each step expects.
    std::vector<Action> plan_;
    BattleState expected_{};
};

}  // namespace bh
