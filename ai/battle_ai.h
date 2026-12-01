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

// Uniform in [0, 1), identical on every platform (the standard library's
// distributions and shuffle are not).
inline double uniform01(std::mt19937_64& rng) { return static_cast<double>(rng() >> 11) * 0x1.0p-53; }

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
    int maneuver_orderings = 4;  // unit orders tried per style when planning a maneuver
    int strike_depth = 2;        // strikes with a real choice searched exactly, per decision
    // Deep planning: the best `candidates` placements are each played forward
    // `reply_samples` times - dice rolled for the strike phase, then the
    // opponent's best one-ply reply - and the one that holds up best is kept.
    // reply_samples = 0 gives the fast one-ply player.
    int candidates = 6;
    int reply_samples = 0;
    std::uint64_t seed = 1;
    bool experiment = false;  // a change under trial: battle_lab --compare deep+x against deep

    static BattleAiConfig fast() { return {}; }
    static BattleAiConfig deep() {
        BattleAiConfig c;
        c.reply_samples = 6;
        return c;
    }
};

// How a placement is judged while it is being built: 1 is neutral. Planning
// in several styles gives the deep planner genuinely different candidates
// (press forward, hold back) to choose between.
struct Style {
    double close = 1;   // eagerness to close with the enemy
    double threat = 1;  // fear of what the enemy can reach next
};

class BattleAi {
public:
    explicit BattleAi(const BattleAiConfig& config = {}) : config_(config), rng_(config.seed) {}

    // `state` must have a side (not Chance) to act.
    Action choose(const BattleState& state);

    // Heuristic value of an unfinished position for `me`, in the scorer's units.
    double evaluate(const BattleState& state, Side me, const Style& style = {}) const;

private:
    struct Plan {
        std::vector<Action> actions;
        BattleState end;  // after DoneManeuver
        double value;     // one-ply evaluation of `end`
    };
    void one_ply_plans(const BattleState& start, const Style& style, int orderings, std::vector<Plan>& out);
    std::vector<Action> plan_maneuver(const BattleState& start);
    double after_reply(const BattleState& placed, Side me, std::uint64_t dice_seed);
    Action choose_strike(const BattleState& state, int depth) const;
    double strike_value(const BattleState& state, Side me, int depth) const;
    double value(const BattleState& state, Side me) const;  // scorer if over, else material

    BattleAiConfig config_;
    std::mt19937_64 rng_;
    // The rest of the maneuver planned at its start, and the state each step expects.
    std::vector<Action> plan_;
    BattleState expected_{};
};

}  // namespace bh
