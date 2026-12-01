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

#include <memory>
#include <utility>
#include <vector>

#include "ai/battle_ai.h"
#include "ai/estimator.h"
#include "engine/game.h"

namespace bh {

struct MasterAiConfig {
    BattleAiConfig battle = BattleAiConfig::fast();
    std::uint64_t seed = 1;
    double points = 0.5;       // worth of a point scored, in creature value
    double titan = 1500;       // cost of losing one's own Titan: the game
    double titan_kill = 400;   // worth of killing another player's
    double enemy_loss = 0.5;   // worth of value destroyed in an enemy legion
    double caution = 0.7;      // weight of exposure to enemy attack (tuned by self-play)
    int rollouts = 0;          // simulated continuations per candidate; 0: one-turn planner only
    int candidates = 6;        // moves examined by rollout, besides ending the move
    int horizon = 6;           // player-turns simulated beyond the current one
    double titan_stake = 50;   // what the Titan is worth in battle beyond its power x skill (measured)
    bool net = false;          // judge positions by the network (ai/standing_net.h), not the linear estimate
    double doubt = 1;          // standard errors a move must beat the planner's own choice by
    bool experiment = false;   // a change under trial (game_sim, players marked +x)
};

// What a player's standing is judged from (train/standing_model.py fits the
// weights): its legions' worth, how many it has and how many can still grow,
// its score, how well its Titan is kept, and how far up the muster trees
// its legions are.
inline constexpr int kStandingInputs = 11;
void standing_inputs(const GameState&, int player, double out[kStandingInputs]);
// The worth of all `player`'s creatures (flyers and rangestrikers count for more).
double player_worth(const GameState&, int player);
// How `player` stands, 0 to 1: an estimate of its chance of winning.
double standing(const GameState&, int player);

class MasterAi {
public:
    // The estimator may be shared between players and threads.
    MasterAi(const MasterAiConfig& config, std::shared_ptr<BattleEstimator> estimator)
        : config_(config), battle_(config.battle), estimator_(std::move(estimator)), rng_(config.seed) {}

    // `state` must have a player (not chance) to act.
    GameAction choose(const GameState& state);

private:
    GameAction choose_move(const GameState& s, const std::vector<GameAction>& actions);
    GameAction choose_split(const GameState& s, const std::vector<GameAction>& actions);
    GameAction choose_muster(const GameState& s, const std::vector<GameAction>& actions, bool may_pass);
    bool should_flee(const GameState& s);
    double judge(const GameState& s, int player) const;
    // The planner's moves, best first, with what each gains over staying put.
    void rank_moves(const GameState& s, const std::vector<GameAction>& actions, std::vector<std::pair<double, GameAction>>& out);
    GameAction best_by_rollout(const GameState& s, const std::vector<GameAction>& candidates);
    double rollout(GameState s, int me, std::uint64_t seed);
    Stakes stakes(const GameState& s) const;

    MasterAiConfig config_;
    BattleAi battle_;
    std::shared_ptr<BattleEstimator> estimator_;
    std::mt19937_64 rng_;
    int staked_turn_ = -1, staked_land_ = -1;  // the battle that battle_ has its stakes for
    std::unique_ptr<MasterAi> policy_;  // what every player is taken to do in a rollout
};

}  // namespace bh
