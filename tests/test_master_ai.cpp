// The masterboard AI plays complete games and beats random play.
#include <doctest/doctest.h>

#include <algorithm>
#include <memory>

#include "ai/master_ai.h"

using namespace bh;

TEST_CASE("master AI: finishes three-player games and beats two random players") {
    const auto estimator = std::make_shared<BattleEstimator>(4);
    int ai_wins = 0, finished = 0;
    const int games = 8;
    for (int g = 0; g < games; ++g) {
        std::mt19937_64 rng(static_cast<std::uint64_t>(g) + 1);
        MasterAiConfig config;
        config.seed = config.battle.seed = static_cast<std::uint64_t>(g) + 1;
        MasterAi ai(config, estimator);
        const int ai_seat = g % 3;
        GameState s = new_game({100, 300, 500});
        std::vector<GameAction> actions;
        while (s.stage != Stage::Over && s.turn < 600) {
            legal_actions(s, actions);
            REQUIRE(!actions.empty());
            const int actor = to_act(s);
            GameAction a = actions[rng() % actions.size()];
            // Everyone's battles are played by the battle AI; only the
            // masterboard play differs.
            if (actor == ai_seat || s.stage == Stage::Battle || s.stage == Stage::Setup) {
                if (actor != kChance) a = ai.choose(s);
            } else {
                while (a.kind == GameAction::Concede) a = actions[rng() % actions.size()];
            }
            REQUIRE(std::find(actions.begin(), actions.end(), a) != actions.end());
            apply(s, a);
        }
        finished += s.stage == Stage::Over;
        ai_wins += s.stage == Stage::Over && s.winner == ai_seat;
    }
    CHECK(finished == games);
    CHECK(ai_wins >= games / 2);
}
