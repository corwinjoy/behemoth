// A battle player: given a battle state where a side must act, pick an action.
//
// What it plays for is set by the OutcomeScorer, which values a finished
// battle from each side's point of view (DESIGN.md 6.3).
#pragma once

#include <cstdint>
#include <random>
#include <array>
#include <vector>

#include "engine/battle.h"
#include "ai/field_net.h"

namespace bh {

// Uniform in [0, 1), identical on every platform (the standard library's
// distributions and shuffle are not).
inline double uniform01(std::mt19937_64& rng) { return static_cast<double>(rng() >> 11) * 0x1.0p-53; }

struct SideValues {
    double attacker, defender;
    double of(Side s) const { return s == Side::Attacker ? attacker : defender; }
};

// A finished battle's worth to each side: own survivors and points gained, minus the opponent's; zero-sum.
// Losing the Titan costs kTitanBonus on top of its counter value.
SideValues material_scorer(const BattleState& finished);
inline constexpr double kTitanBonus = 1000;

// What each unit is worth to its owner beyond the battle, by unit index, in
// the units of power x skill - set by the masterboard AI from what losing
// the creature would do to its owner's standing (DESIGN.md 6.3). Units that
// arrive later, and all units when none are set, are worth power x skill
// (plus kTitanBonus for a Titan).
struct Stakes {
    int count = 0;
    double of[kMaxUnits] = {};
};

// The evaluation's hand-set weights (ai/battle_ai.cpp says what each is).
// Whether unit u is one of the two cheapest of a side of six or more (never the Titan): what its legion would split off next.
// ponytail: by power x skill, not the split chooser's own pair.
inline bool sheds(const Unit* units, int count, int u) {
    if (units[u].type == Creature::Titan) return false;
    int side = 0, cheaper = 0;
    for (int i = 0; i < count; ++i) {
        if (units[i].side != units[u].side) continue;
        ++side;
        cheaper += i != u && units[i].type != Creature::Titan && (units[i].value() < units[u].value() || (units[i].value() == units[u].value() && i < u));
    }
    return side >= 6 && cheaper < 2;
}

struct BattleWeights {
    double healthy = 0;  // was 0.6: +4.4 open, +2.8 hidden in games (DESIGN.md 6.2)
    double kill_points = 0.5;
    double threat = 0.35;
    double elevation = 1.0;
    double native_ground = 2.0;
    double titan_danger = 600;
    double titan_exposure = 3000;
    double depth = 0.25;
    double wounds = 0.3;  // on from 17 December (E066: +1.9 at 0.1, +2.2 at 0.3 in games; level in battles alone): in a playout's score, this share of the value of the hits left on the enemy's survivors, and one placement that goes for most harm - so a side that cannot win goes down fighting
    double clock_titan = 0;  // on trial (E193): see BattleAi::evaluate
    double snipe = 0;  // on trial (E188): > 0, for the side with more rangestrikers, a placement is credited this many times what each of them, free of contact, can expect to shoot off its best target
    double reach_threat = 0;  // E080 (on in MasterAiConfig's battle players and battle_lab's deep): > 0, the threat is worked out from where each enemy can really get to and strike from, one to a hex
};

struct BattleAiConfig {
    BattleWeights weights;
    int maneuver_orderings = 4;  // unit orders tried per style when planning a maneuver
    int strike_depth = 2;        // strikes with a real choice searched exactly, per decision
    // Deep planning: the best `candidates` placements are each judged by
    // `playouts` complete battles played from them, both sides one-ply, and
    // the one with the best mean outcome is kept. Every candidate faces the
    // same dice. playouts = 0 gives the fast one-ply player.
    int candidates = 12;
    int playouts = 0;
    double focus = 1;  // on from 16 December (E050: +1.2% of battles; in games the lone seat 34.4, the lone seat without 30.4); > 0: one more placement for each enemy creature on the field, built to bring
                       // as many as can be to strike that one - each that can counts this share of its worth
    std::uint64_t seed = 1;
    // Deep planning, defending: also weigh taking up a position where the ground lets few
    // strike at once and on bad terms, and standing there (ai/formations.h).
    bool positions = false;
    // Stands its ground: in a maneuver it only musters, summons and brings its creatures
    // on. What a playout's defender does when the plan being judged is to hold a position.
    bool hold = false;
    // Trial (E084). > 0: placements are judged not by playouts but by a minimax search this many
    // maneuvers deep (the placement itself is the first), each side choosing from a small
    // portfolio of whole placements and every strike resolved by its expected hits.
    int tree = 0;
    // On trial (E166, the user's idea, 28 December). > 0: before its first maneuver the player fights the battle through this many
    // quick playouts, and what it expects to lose is written off its cheapest creatures (never the Titan): they cost nothing more
    // to lose, so the loss is steered onto them. (Marsh 140: the defender led with its Angel, a Gargoyle's certain death costing more than the Angel's risk.)
    int sunk = 8;            // on at the user's word, 28 December (E166: wins level over seven suites, losses shift from dear creatures to cheap). A defender that wins all of this many quick playouts writes its mean loss off its cheapest creatures
    int titan_back = 0;      // on trial (E115, E116): a defending Titan's opening is chosen by this many quick playouts on real dice, between the search's own and the Titan
    bool titan_back_attacker = true;  // E118: +2.2 +- 0.86 in games. The same choice for an attacking Titan as it enters (22 December snapshot: a 6-4 Titan sent to the front in round 1)
    int titan_hexes = 4;     // (E116: 4 hexes +1.7 in games, the Titan dying less than with 1 in all four battle sets) entered first on each of this many hexes farthest from where the attacker comes in (E111: the Titan's hex explains three quarters of how often it dies)
    int tree_random = 0;     // on trial (E112): this many random opening placements join the defender's round-1 candidates (E111: some random openings keep a Titan far better than the AI's own)
    const FieldNet* field = nullptr;  // on trial (E100): the tree's leaves are valued by this network - each creature's stake times its chance of being kept, and the points to come
    double explore = 0;  // for recording (E100): this share of the tree player's maneuvers take one of its candidate placements at random
    int tree_defend = 0;     // > 0: the defender searches this deep instead (E090: it defends the Tower far better at 6 than at 4; +2.9 in games at 6 and at 8)
    // titan_kill > 0: in the tree, every blow on a Titan is charged its exact chance of killing it times this price, whatever the mean
    // line shows. E208, 6,000 battles a cell at 1,000: an attacking Titan dead 18.8% -> 14.9% with wins 78.5 -> 80.5; defending, 64.7 ->
    // 59.6 against a flier-hunter, 71.2 -> 72.6 against the AI. E211, mirror games: -0.5 +- 1.5 over two seed sets, so no cost found
    // and no gain: off for the trial player, on in the GUI's (docs/BATTLE_AI_REVIEW.md, Deciding).
    double titan_kill = 0;
    // guard > 0 (docs/BATTLE_AI_REVIEW.md step 3, E220, on trial): one more placement for the search to choose, at the root and
    // among the replies - the Titan where few hexes touch it and its own creatures on those, each empty one charged this much.
    double guard = 0;
    double tree_risk = 0;    // > 0: each blow's chance of a kill the mean line does not show (or of missing one it does) is charged at this many times the creature's worth - so a Titan or a creature the masterboard prizes (stakes) is not put where an unlikely roll loses it

    static BattleAiConfig fast() { return {}; }
    // Deep planning on a budget: four playouts per candidate. Kept most of the
    // deep player's gain in whole games (+27 points against the one-ply
    // player's +36 for full deep; DESIGN.md 6.4) for 1.4 times the time per
    // game against 2.3. What the masterboard AI fights with by default.
    static BattleAiConfig light() {
        BattleAiConfig c;
        c.playouts = 4;
        return c;
    }
    static BattleAiConfig deep() {
        BattleAiConfig c;
        c.playouts = 16;
        c.positions = true;
        return c;
    }
};

// How a placement is judged while it is being built: 1 is neutral. Planning
// in several styles gives the deep planner genuinely different candidates
// (press forward, hold back) to choose between.
struct Style {
    double close = 1;   // eagerness to close with the enemy
    double threat = 1;  // fear of what the enemy can reach next
    int focus = -1;     // an enemy unit to gang up on: each of mine that can strike it counts for more (BattleAiConfig::focus)
    double guard = 0;   // charged for every empty hex my Titan can be struck from (BattleAiConfig::guard)
};

class BattleAi {
public:
    explicit BattleAi(const BattleAiConfig& config = {}) : config_(config), rng_(config.seed) {}

    // `state` must have a side (not Chance) to act.
    Action choose(const BattleState& state);

    // For the battle about to be played. With stakes set, a finished battle
    // is valued by the stakes of the survivors and the points scored, not
    // by material_scorer.
    void set_stakes(const Stakes& stakes) { stakes_ = stakes, sunk_done_ = false; }

    // The whole maneuver last planned by choose(), in order (for hints).
    const std::vector<Action>& maneuver() const { return maneuver_; }
    // Whether that maneuver takes up or keeps a position to be held (ai/formations.h).
    bool holding() const { return holding_; }

    // Diagnostic (game_sim --maneuvers): when set, the tree's next maneuver values every candidate in full
    // (no pruning at the root) and leaves each end position and value here; `also`, a position a person
    // ended the same maneuver in, is valued the same way and comes last.
    struct Audit {
        const BattleState* also = nullptr;
        std::vector<std::pair<BattleState, double>> rated;
    };
    Audit* audit = nullptr;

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
    double playout(const BattleState& placed, Side me, std::uint64_t dice_seed, bool hold = false, BattleState* end = nullptr) const;
    Action hold_step(const BattleState& state) const;
    Action choose_strike(const BattleState& state, int depth, bool fewest_first = false) const;
    Plan stand_plan(const BattleState& start) const;
    void portfolio(const BattleState& start, std::vector<Plan>& out);
    double tree_value(BattleState state, std::array<double, kMaxUnits> owed, Side me, int depth, double alpha, double beta, double tail = 0);
    double strike_value(const BattleState& state, Side me, int depth) const;
    double value(const BattleState& state, Side me) const;  // scorer if over, else material
    double finished(const BattleState& state, Side me) const;

    BattleAiConfig config_;
    Stakes stakes_;
    bool sunk_done_ = false;
    std::mt19937_64 rng_;
    // The rest of the maneuver planned at its start, and the state each step expects.
    std::vector<Action> plan_;
    std::vector<Action> maneuver_;
    bool holding_ = false;
    BattleState expected_{};
};

// Plays a battle to its end: each side's AI chooses, `dice` rolls.
void play_out(BattleState& s, BattleAi& attacker, BattleAi& defender, std::mt19937_64& dice);

}  // namespace bh
