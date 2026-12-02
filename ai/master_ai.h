// A player of the whole game (DESIGN.md 6.4). Version 1 is a one-turn
// planner: every legal move of every legion is scored for what it could
// muster there, what an attack is expected to bring (by the battle
// estimator), and how exposed it leaves the legion to each enemy's next
// roll; the best is taken until nothing improves. Battles are played by the
// battle AI. It sees every legion's contents (labelled cheating in DESIGN).
//
// With rollouts > 0 the planner only proposes: its best few moves are each
// judged by playing the game on for `horizon` player-turns, every player
// following the one-turn planner and battles settled at once by a draw from
// the outcome model, and the move after which this player stands best on
// average is made. Every candidate faces the same dice.
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <utility>
#include <vector>

#include "ai/battle_ai.h"
#include "ai/estimator.h"
#include "ai/legion_info.h"
#include "engine/game.h"

namespace bh {

struct NetWeights;  // ai/standing_net.h

// The first decisions of a game. -1 leaves a decision to the opening policy
// (opening_policy(), DESIGN.md 6.6); game_sim players marked +o force them,
// drawn at random, to measure them.
struct Opening {
    int split = -1;     // what goes with the Titan: index into kOpeningSplits
    int mulligan = -1;  // bit r-1 set: roll again if the first roll is r
    int six = -1;       // on a first-turn 6: 0 no teleport, 1 Titan's legion to a Tower, 2 Titan's to
                        // another land, 3 Angel's to a Tower, 4 Angel's to another land, each to a land
                        // drawn at random; 5-8 the same four with the AI choosing the land;
                        // 9 Titan's legion to a Tower nobody started in, at random (any Tower if none)
};
// The measured opening (DESIGN.md 6.6) for a game of `players`, drawn with
// `rng`: which pair the Titan takes is left to chance, so that the opening
// does not give it away.
Opening opening_policy(int players, std::mt19937_64& rng);
// Centaurs, Gargoyles, Ogres that start with the Titan; the Angel has the rest.
inline constexpr int kOpeningSplits[7][3] = {{2, 1, 0}, {2, 0, 1}, {1, 2, 0}, {0, 2, 1}, {1, 0, 2}, {0, 1, 2}, {1, 1, 1}};

struct MasterAiConfig {
    BattleAiConfig battle = BattleAiConfig::fast();
    std::uint64_t seed = 1;
    double points = 0.5;       // worth of a point scored, in creature value
    double titan = 1500;       // cost of losing one's own Titan: the game
    double titan_kill = 400;   // worth of killing another player's
    double enemy_loss = 0.5;   // worth of value destroyed in an enemy legion
    double caution = 0.7;      // weight of exposure to enemy attack (tuned by self-play)
    int rollouts = 0;          // simulated continuations per candidate; 0: one-turn planner only
    int candidates = 12;       // moves examined by rollout, besides ending the move (DESIGN.md 6.4)
    int horizon = 3;           // player-turns simulated beyond the current one
    double titan_stake = 50;   // what the Titan is worth in battle beyond its power x skill (measured)
    bool net = true;           // judge positions by the network (ai/standing_net.h); false: the linear estimate
    const NetWeights* net_weights = nullptr;  // which network judges: nullptr, the built-in one
    double doubt = 1;          // standard errors a move must beat the planner's own choice by
    Opening opening;           // forced first decisions; -1: the policy's
    bool hidden = false;       // sees only what the rules show of other legions (observe() must see every action)
    int me = -1;               // the player it plays, when hidden
    bool redraw = true;        // hidden: each rollout on a draw of its own of what cannot be seen (else one a turn; DESIGN.md 6.7)
    bool policy_opening = true;  // false: the opening before the study (Titan with two Centaurs and an Ogre,
                                 // no mulligan, a 6 like any other roll) - for comparison
    int split_height = 7;      // the smallest legion that splits
    int split_off = 2;         // how many creatures it sheds
    bool learned_moves = false;  // moves among the planner's best few chosen by the learned scorer (ai/move_policy.h)
                                 // instead of the planner's own score; with rollouts, by the players in them
    double temperature = 0;    // > 0: the planner draws its move among its best few, weight exp(value / temperature);
                               // with rollouts, the players in them do
    bool experiment = false;   // a change under trial (game_sim, players marked +x)
};

// What the planner knows about one move, for the learned scorer: the parts
// of its own score and a little about the legion and the game. Ending the
// move is a row with only `done` and the game's part set.
inline constexpr int kMoveFeatures = 27;
using MoveFeatures = std::array<float, kMoveFeatures>;
// One candidate of one lookahead decision (game_sim --record-moves): how
// much better than the planner's own choice its rollouts came out.
struct MoveRecord {
    std::uint32_t group;
    float gain, error;
    MoveFeatures f;
};

// What a player's standing is judged from (train/standing_model.py fits the
// weights): its legions' worth, how many it has and how many can still grow,
// its score, how well its Titan is kept, and how far up the muster trees
// its legions are.
inline constexpr int kStandingInputs = 11;
void standing_inputs(const GameState&, int player, double out[kStandingInputs]);
// How `player` stands, 0 to 1: an estimate of its chance of winning.
double standing(const GameState&, int player);

class MasterAi {
public:
    // The estimator may be shared between players and threads.
    MasterAi(const MasterAiConfig& config, std::shared_ptr<BattleEstimator> estimator)
        : config_(config), battle_(config.battle), estimator_(std::move(estimator)), rng_(config.seed), tracker_(config.me) {}

    // `state` must have a player (not chance) to act. A hidden AI decides on
    // a position drawn from what it knows (LegionTracker::sample), the same
    // draw throughout a turn.
    GameAction choose(const GameState& state);
    // A hidden AI learns from every action taken in the game, by anyone.
    void observe(const GameState& before, const GameAction& a, const GameState& after) {
        if (config_.hidden) tracker_.observe(before, a, after);
    }

    // The planner's view of the moves on offer, best first, with what each
    // gains over the legion staying put (for hints; choose() may look further).
    // `features`, if given, gets each ranked move's features, in the same order.
    void rank_moves(const GameState& s, const std::vector<GameAction>& actions, std::vector<std::pair<double, GameAction>>& out,
                    std::vector<MoveFeatures>* features = nullptr);
    const BattleAi& battle_ai() const { return battle_; }
    // For hints, in the movement phase: the best move for one legion, by the
    // same lookahead as choose(). False if it is best left where it is.
    bool best_move_for(const GameState& s, int legion, GameAction& out);
    // If set, every move decision made by rollout is appended here.
    std::vector<MoveRecord>* move_log = nullptr;

private:
    GameAction choose_move(const GameState& s, const std::vector<GameAction>& actions);
    GameAction choose_first_move(const GameState& s, std::vector<GameAction> actions);
    Opening opening_for(const GameState& s, int player) const;
    GameAction choose_split(const GameState& s, const std::vector<GameAction>& actions);
    GameAction choose_muster(const GameState& s, const std::vector<GameAction>& actions, bool may_pass);
    bool should_flee(const GameState& s);
    double judge(const GameState& s, int player) const;
    GameAction best_by_rollout(const GameState& s, const std::vector<GameAction>& candidates);
    // `gains`, if given, gets each position's mean gain over the first and its standard error.
    std::size_t best_position(const std::vector<GameState>& afters, int me, std::vector<std::pair<double, double>>* gains = nullptr);
    double rollout(GameState s, int me, std::uint64_t seed);
    Stakes stakes(const GameState& s) const;

    MasterAiConfig config_;
    BattleAi battle_;
    std::shared_ptr<BattleEstimator> estimator_;
    std::mt19937_64 rng_;
    int staked_turn_ = -1, staked_land_ = -1;  // the battle that battle_ has its stakes for
    std::unique_ptr<MasterAi> policy_;
    const GameState* actual_ = nullptr;  // during choose(), when hidden: the position as it is
    LegionTracker tracker_;  // what every player is taken to do in a rollout
    std::uint32_t logged_ = 0;  // decisions in move_log
};

}  // namespace bh
