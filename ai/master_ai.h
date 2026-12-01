// A player of the whole game (DESIGN.md 6.4). Version 1 is a one-turn
// planner: every legal move of every legion is scored for what it could
// muster there, what an attack is expected to bring (by the battle
// estimator), and how exposed it leaves the legion to each enemy's next
// roll; the best is taken until nothing improves. Battles are played by the
// battle AI. It sees every legion's contents (labelled cheating in DESIGN).
#pragma once

#include <memory>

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
    bool experiment = false;   // a change under trial (game_sim --compare)
};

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

    MasterAiConfig config_;
    BattleAi battle_;
    std::shared_ptr<BattleEstimator> estimator_;
    std::mt19937_64 rng_;
};

}  // namespace bh
