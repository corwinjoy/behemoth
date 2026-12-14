// What a player can know of other legions: never wrong, and as sharp as the
// players' totals allow.
#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <random>

#include "ai/legion_info.h"
#include "ai/master_ai.h"

using namespace bh;

namespace {

int sum(const Counts& c) {
    int n = 0;
    for (std::uint8_t k : c) n += k;
    return n;
}

}  // namespace

TEST_CASE("legion tracker: what it knows always holds, and its draws fit") {
    const auto model = std::make_shared<BattleEstimator>(0);
    long legions_seen = 0, legions_exact = 0, engagements = 0;
    for (std::uint64_t g = 1; g <= 6; ++g) {
        std::vector<std::unique_ptr<MasterAi>> ais;
        for (int p = 0; p < 3; ++p) {
            MasterAiConfig config;
            config.seed = config.battle.seed = g * 10 + static_cast<std::uint64_t>(p);
            ais.push_back(std::make_unique<MasterAi>(config, model));
        }
        LegionTracker onlooker, player0(0);
        std::mt19937_64 dice(g), draw(g + 100);
        GameState s = new_game({100, 300, 500});
        std::vector<GameAction> actions;
        while (s.stage != Stage::Over && s.turn < 300) {
            legal_actions(s, actions);
            const int actor = to_act(s);
            const GameAction a = actor == kChance ? actions[dice() % actions.size()] : ais[static_cast<std::size_t>(actor)]->choose(s);
            const GameState before = s;
            apply(s, a);
            onlooker.observe(before, a, s);
            player0.observe(before, a, s);
            // The two players of an engagement examine each other's legions before the
            // defender decides whether to flee (rulebook 9.1).
            if (s.stage == Stage::Flee && (s.legions[s.attacker].owner == 0 || s.legions[s.defender].owner == 0)) {
                ++engagements;
                REQUIRE(player0.exact(s.attacker));
                REQUIRE(player0.exact(s.defender));
            }
            for (int i = 0; i < kMaxLegions; ++i) {
                const Legion& l = s.legions[i];
                if (l.owner < 0) continue;
                for (int c = 0; c < kCreatureCount; ++c) {
                    INFO("game ", g, " turn ", s.turn, " action ", static_cast<int>(a.kind), " battle kind ", static_cast<int>(a.battle.kind),
                         " stage before ", static_cast<int>(before.stage), " after ", static_cast<int>(s.stage), " legion ", i, " creature ", c,
                         " acting legion ", static_cast<int>(a.legion), " before owner ", static_cast<int>(before.legions[i].owner));
                    REQUIRE(onlooker.least(i)[static_cast<std::size_t>(c)] <= l.creatures[static_cast<std::size_t>(c)]);
                    REQUIRE(onlooker.most(i)[static_cast<std::size_t>(c)] >= l.creatures[static_cast<std::size_t>(c)]);
                }
                if (s.stage == Stage::Split) ++legions_seen, legions_exact += onlooker.exact(i);
            }
            if (s.stage == Stage::Split) {
                // However little is known, a draw gives every player one Titan.
                for (const LegionTracker* t : {&onlooker, &player0}) {
                    const GameState d = t->sample(s, draw);
                    for (int p = 0; p < s.player_count; ++p) {
                        int titans = 0;
                        for (const Legion& l : d.legions)
                            if (l.owner == p) titans += l.count(Creature::Titan);
                        if (s.players[p].alive) CHECK(titans == 1);
                    }
                }
                const GameState b = player0.sample(s, draw);
                for (int i = 0; i < kMaxLegions; ++i) {
                    const Legion& l = s.legions[i];
                    if (l.owner < 0) continue;
                    CHECK(sum(b.legions[i].creatures) == l.height());
                    if (l.owner == 0) CHECK(b.legions[i].creatures == l.creatures);  // its own, as they are
                }
            }
        }
        CHECK(s.stage == Stage::Over);
    }
    // Battles, musters and the players' totals pin down a fair share.
    MESSAGE("legions known exactly at the start of a turn: ", legions_exact, " of ", legions_seen);
    CHECK(legions_exact > 0);
    CHECK(engagements > 0);
}

TEST_CASE("legion tracker: one starting legion seen whole gives the other") {
    LegionTracker t;
    GameState s = new_game({100, 300, 500});
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    const GameState before = s;
    apply(s, actions.front());
    t.observe(before, actions.front(), s);
    int titan = -1, angel = -1;
    for (int i = 0; i < kMaxLegions; ++i)
        if (s.legions[i].owner == 0) (s.legions[i].count(Creature::Titan) ? titan : angel) = i;
    CHECK(!t.exact(titan));
    CHECK(!t.exact(angel));
    // A battle shows the Titan's legion: stage it by hand.
    GameState fight = s;
    fight.stage = Stage::Battle;
    fight.attacker = static_cast<std::int8_t>(titan);
    fight.defender = -1;
    t.observe(s, GameAction{GameAction::Fight}, fight);
    CHECK(t.exact(titan));
    CHECK(t.exact(angel));
    CHECK(t.least(angel) == s.legions[angel].creatures);
}

TEST_CASE("hidden AI: plays a game through on what it can see") {
    const auto model = std::make_shared<BattleEstimator>(0);
    std::vector<std::unique_ptr<MasterAi>> ais;
    for (int p = 0; p < 3; ++p) {
        MasterAiConfig config;
        config.seed = config.battle.seed = 7 + static_cast<std::uint64_t>(p);
        config.hidden = p != 1;  // two that see what the rules show, one that sees all
        config.me = p;
        config.rollouts = p == 0 ? 2 : 0;
        ais.push_back(std::make_unique<MasterAi>(config, model));
    }
    std::mt19937_64 dice(5);
    GameState s = new_game({200, 400, 600});
    std::vector<GameAction> actions;
    while (s.stage != Stage::Over && s.turn < 400) {
        legal_actions(s, actions);
        const int actor = to_act(s);
        const GameAction a = actor == kChance ? actions[dice() % actions.size()] : ais[static_cast<std::size_t>(actor)]->choose(s);
        REQUIRE(std::find(actions.begin(), actions.end(), a) != actions.end());
        const GameState before = s;
        apply(s, a);
        for (auto& ai : ais) ai->observe(before, a, s);
    }
    CHECK(s.stage == Stage::Over);
}
