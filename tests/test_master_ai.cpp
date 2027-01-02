// The masterboard AI plays complete games and beats random play.
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "ai/battle_model.h"
#include "ai/master_ai.h"
#include "ai/standing_net.h"
#include "engine/masterboard.h"
#include "engine/names.h"
#include "engine/state_text.h"
#include "tests/play.h"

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

TEST_CASE("master AI with lookahead plays a game through against two without") {
    const auto model = std::make_shared<BattleEstimator>(0);
    MasterAiConfig deep;
    deep.rollouts = 4;
    MasterAi looking(deep, model), plain(MasterAiConfig{}, model);
    std::mt19937_64 dice(7);
    GameState s = new_game({200, 400, 600});
    play_game(s, 400, dice, [&](int actor, const GameState& now) { return (actor == 0 ? looking : plain).choose(now); },
              [](const GameState&, const GameAction&, const GameState&) {});
    CHECK(s.stage == Stage::Over);
}

TEST_CASE("standing: shares sum to one, and more creatures stand better") {
    GameState s = new_game({100, 300, 500});
    std::vector<GameAction> actions;
    while (s.stage == Stage::Setup) {
        legal_actions(s, actions);
        apply(s, actions.front());
    }
    CHECK(standing(s, 0) + standing(s, 1) + standing(s, 2) == doctest::Approx(1));
    CHECK(standing(s, 0) == doctest::Approx(1.0 / 3).epsilon(0.02));
    for (Legion& l : s.legions)
        if (l.owner == 1) l.creatures[static_cast<std::size_t>(Creature::Lion)] += 2;
    CHECK(standing(s, 1) > standing(s, 0));
}

namespace {
#include "ai/battle_net_generated.inc"
#include "ai/standing_net_generated.inc"
}

TEST_CASE("standing network: the C++ forward pass reproduces the trained network's answers") {
    PositionRow positions[8];
    std::memcpy(positions, kNetCheckPositions, sizeof positions);
    const LegionRow* legions = reinterpret_cast<const LegionRow*>(kNetCheckLegions);
    const unsigned char* reach = kNetCheckReach;
    const unsigned char *land = kNetCheckLand, *fight = kNetCheckFight;  // read only by a network with the extras
    for (int i = 0; i < 8; ++i) {
        double p[kMaxPlayers];
        net_standing(positions[i], legions, reach, p, nullptr, land, fight);
        for (int k = 0; k < 3; ++k) CHECK(p[k] == doctest::Approx(kNetChecks[i][k]).epsilon(0.002));
        legions += positions[i].legions, land += positions[i].legions * kNetExtras;
        reach += positions[i].legions * positions[i].legions, fight += positions[i].legions * positions[i].legions;
    }
}

TEST_CASE("standing network: weights loaded from a file give the built-in network's answers") {
    // The built-in tables written in the order train/standing_net.py --save uses.
    const std::string path = "standing_net_weights_test.bin";
    std::FILE* f = std::fopen(path.c_str(), "wb");
    REQUIRE(f);
    const std::int32_t head[8] = {kNetEdges == 6 ? 0x4e455432 : 0x4e455431, kNetLayers, kNetLegionInputs, kNetHidden, kNetWidth, kNetHeads, kNetFeed, kNetPlayerInputs};
    std::fwrite(head, sizeof head, 1, f);
    const auto put = [&](const auto& table) { std::fwrite(table, sizeof table, 1, f); };
    put(kNetW1), put(kNetB1), put(kNetW2), put(kNetB2), put(kNetWq), put(kNetWk), put(kNetWv), put(kNetWo), put(kNetBo);
    put(kNetEdge), put(kNetWa), put(kNetBa), put(kNetWb), put(kNetBb), put(kNetW3), put(kNetB3), put(kNetW4);
    std::fwrite(&kNetB4, sizeof kNetB4, 1, f);
    std::fclose(f);
    const NetWeights* loaded = load_net_weights(path);
    std::remove(path.c_str());

    PositionRow positions[8];
    std::memcpy(positions, kNetCheckPositions, sizeof positions);
    const LegionRow* legions = reinterpret_cast<const LegionRow*>(kNetCheckLegions);
    const unsigned char* reach = kNetCheckReach;
    const unsigned char *land = kNetCheckLand, *fight = kNetCheckFight;  // read only by a network with the extras
    for (int i = 0; i < 8; ++i) {
        double a[kMaxPlayers], b[kMaxPlayers];
        net_standing(positions[i], legions, reach, a, nullptr, land, fight);
        net_standing(positions[i], legions, reach, b, loaded, land, fight);
        for (int k = 0; k < kMaxPlayers; ++k) CHECK(a[k] == b[k]);
        legions += positions[i].legions, land += positions[i].legions * kNetExtras;
        reach += positions[i].legions * positions[i].legions, fight += positions[i].legions * positions[i].legions;
    }
    CHECK_THROWS(load_net_weights("no such file"));
}

TEST_CASE("battle network: the C++ forward pass reproduces the trained network's answers") {
    // The check rows hold the network's raw inputs; rebuild a setup that gives the same ones.
    constexpr int sides = 17, context = kTerrainCount + 3 + 2;
    for (int r = 0; r < 8; ++r) {
        const float* x = kBnetCheckInputs + r * kBnetInputs;
        BattleSetup setup;
        for (int t = 0; t < kTerrainCount; ++t)
            if (x[2 * sides + t] > 0.5f) setup.terrain = static_cast<Terrain>(t);
        for (int k = 0; k < 3; ++k)
            if (x[2 * sides + kTerrainCount + k] > 0.5f) setup.attacker_side = static_cast<EntrySide>(2 * k + 1);
        setup.summon_angel = x[2 * sides + kTerrainCount + 3] > 0.5f;
        for (int k = 0; k < static_cast<int>(x[2 * sides + kTerrainCount + 4] + 0.5f); ++k) setup.reinforcements |= 1u << k;
        for (int c = 0; c < kCreatureCount; ++c) {
            for (int k = 0; k < static_cast<int>(x[2 * sides + context + c] + 0.5f); ++k) setup.attacker.push_back(static_cast<Creature>(c));
            for (int k = 0; k < static_cast<int>(x[2 * sides + context + kCreatureCount + c] + 0.5f); ++k) setup.defender.push_back(static_cast<Creature>(c));
        }
        // The Titan's extra power is input 15 of each side: score / 100 * 0.4.
        setup.attacker_score = static_cast<int>(x[15] / 0.4f * 100 + 0.5f);
        setup.defender_score = static_cast<int>(x[sides + 15] / 0.4f * 100 + 0.5f);
        double p[kOutcomeClasses];
        battle_outcome_distribution(setup, p);
        for (int c = 0; c < kOutcomeClasses; ++c) CHECK(p[c] == doctest::Approx(kBnetCheckP[r * kOutcomeClasses + c]).epsilon(0.002));
    }
}

TEST_CASE("battle model: natives at home and the Tower's walls show in the estimate") {
    {
        BattleSetup setup;
        setup.attacker = {Creature::Lion, Creature::Lion, Creature::Lion, Creature::Centaur};
        setup.defender = {Creature::Cyclops, Creature::Cyclops, Creature::Gargoyle, Creature::Gargoyle};
        setup.terrain = Terrain::Plains;
        const double plains = model_estimate(setup).attacker_wins;
        setup.terrain = Terrain::Brush;  // Cyclops and Gargoyles are at home in brambles
        CHECK(model_estimate(setup).attacker_wins < plains - 0.1);
        setup.defender = setup.attacker;
        setup.terrain = Terrain::Plains;
        const double open_ground = model_estimate(setup).attacker_wins;
        setup.terrain = Terrain::Tower;
        CHECK(model_estimate(setup).attacker_wins < open_ground);
    }
}

// Plays one AI for every seat until player 0 has had its first turn; player
// 0's rolls on that turn are `rolls` in order.
static GameState first_turn(MasterAi& ai, std::vector<int> rolls) {
    std::mt19937_64 dice(3);
    GameState s = new_game({100, 300, 500});
    std::vector<GameAction> actions;
    while (s.players[0].turns == 0) {
        legal_actions(s, actions);
        GameAction a = actions[dice() % actions.size()];
        if (to_act(s) != kChance) a = ai.choose(s);
        else if (s.mover == 0 && a.kind == GameAction::Roll && !rolls.empty()) {
            for (const GameAction& r : actions)
                if (r.value == rolls.front()) a = r;
            rolls.erase(rolls.begin());
        }
        apply(s, a);
    }
    return s;
}

TEST_CASE("muster: a third of a kind before a first Gargoyle") {
    GameState s;
    REQUIRE(from_text("behemoth 1\ngame turn=32 stage=Muster mover=Blue roll=1\nplayer Red tower=400\nplayer Blue tower=300\n"
                      "legion Red 120: Titan Troll Troll\nlegion Blue 130: Titan Lion Lion\nlegion Blue 500: Ogre Ogre Troll moved from=129\n", s) == "");
    MasterAi ai(MasterAiConfig{}, std::make_shared<BattleEstimator>(0));
    const GameAction a = ai.choose(s);
    REQUIRE(a.kind == GameAction::Muster);
    CHECK(a.value == static_cast<int>(Creature::Ogre));
}

TEST_CASE("opening policy: gargoyles split, a 2 rolled again, a 1 kept, a 6 takes the Titan to an empty Tower") {
    const auto model = std::make_shared<BattleEstimator>(0);
    int with_centaurs = 0, titan_teleports = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        MasterAiConfig config;
        config.seed = config.battle.seed = seed;
        MasterAi ai(config, model);
        const GameState s = first_turn(ai, {2, 6});
        CHECK(s.players[0].mulligan_used);
        for (const Legion& l : s.legions) {
            if (l.owner != 0) continue;
            CHECK(l.count(Creature::Gargoyle) <= 1 + (l.height() > 4));  // one each at the start
            with_centaurs += l.count(Creature::Titan) && l.count(Creature::Centaur) == 2;
            // The Titan's legion teleports to the Tower of a player who is not
            // in the game, for a Warlock.
            const int label = kLands[static_cast<std::size_t>(l.land)].label;
            if (label == 200 || label == 400 || label == 600) {
                CHECK(l.count(Creature::Warlock) == 1);
                titan_teleports += l.count(Creature::Titan);
            }
        }
    }
    CHECK(with_centaurs == 40);  // from Tower 100 the Titan goes with the Centaurs (E018)
    CHECK(titan_teleports == 40);

    MasterAiConfig old;
    old.policy_opening = false;
    MasterAi before(old, model);
    CHECK(!first_turn(before, {2, 6}).players[0].mulligan_used);
    MasterAiConfig config;
    MasterAi keeps(config, model);
    CHECK(!first_turn(keeps, {1}).players[0].mulligan_used);
}

TEST_CASE("muster_third: a third Cyclops before a Gorgon, unless a strong enemy is within two moves") {
    const auto muster = [](const char* red, bool third) {
        GameState s;
        REQUIRE(from_text(std::string("behemoth 1\ngame turn=32 stage=Muster mover=Blue roll=1\nplayer Red tower=400\nplayer Blue tower=300\n") + red +
                          "legion Blue 130: Titan Lion Lion\nlegion Blue 31: Cyclops Cyclops Ogre moved from=30\n", s) == "");
        MasterAiConfig config;
        config.muster_third = third;
        return MasterAi(config, std::make_shared<BattleEstimator>(0)).choose(s).value;
    };
    CHECK(muster("legion Red 120: Titan\n", false) == static_cast<int>(Creature::Gorgon));
    CHECK(muster("legion Red 120: Titan\n", true) == static_cast<int>(Creature::Cyclops));
    CHECK(muster("legion Red 30: Titan Troll Troll\n", true) == static_cast<int>(Creature::Gorgon));
    CHECK(muster("legion Red 30: Centaur\n", true) == static_cast<int>(Creature::Cyclops));
}

TEST_CASE("entry_near: 1 on the six lands the centre is entered from, less everywhere else") {
    int entries = 0;
    for (int i = 0; i < static_cast<int>(kLandCount); ++i) {
        const double v = entry_near(i);
        CHECK(v > 0);
        CHECK(v <= 1);
        if (v < 1) continue;
        ++entries;
        CHECK(kLands[static_cast<std::size_t>(i)].label % 7 == 1);
        CHECK(kLands[static_cast<std::size_t>(i)].label <= 36);
    }
    CHECK(entries == 6);
}

TEST_CASE("planned_growth: more musters ahead are worth more, and the centre line shows from an entry land") {
    Counts stock, lions{}, cyclops{};
    stock.fill(99);
    lions[static_cast<std::size_t>(find_creature("Lion"))] = 3;
    cyclops[static_cast<std::size_t>(find_creature("Cyclops"))] = 3;
    int entry = -1, far = -1;
    for (int i = 0; i < static_cast<int>(kLandCount); ++i) {
        if (kLands[static_cast<std::size_t>(i)].label == 1) entry = i;
        if (kLands[static_cast<std::size_t>(i)].label == 118) far = i;
    }
    REQUIRE(entry >= 0);
    REQUIRE(far >= 0);
    const double one = planned_growth(lions, entry, false, 1, stock, 100), three = planned_growth(lions, entry, false, 3, stock, 100);
    CHECK(one > 0);
    CHECK(three > one);
    CHECK(planned_growth(lions, entry, false, 0, stock, 100) == 0);
    const double full = planned_growth(cyclops, far, false, 3, stock, 100);
    CHECK(full > 0);
    stock[static_cast<std::size_t>(find_creature("Behemoth"))] = stock[static_cast<std::size_t>(find_creature("Gorgon"))] = stock[static_cast<std::size_t>(find_creature("Cyclops"))] = 0;
    CHECK(planned_growth(cyclops, far, false, 3, stock, 100) < full);  // only the Tower's creatures are left to three Cyclops
}

// The user's game of 1 January: a Titan's legion on 8 attacked 9 with an enemy seven on 7, whose only way to 9 is through 8
// (as is the way of Red's Titan legion on 106).
TEST_CASE("risk: the land a legion moves off no longer blocks the enemy's way to where it goes") {
    const auto gap = [](bool vacate, const char* more) {  // the planner's score of running to the Tundra over attacking 9
        GameState s;
        REQUIRE(from_text(std::string("behemoth 1\ngame turn=67 stage=Move mover=Blue roll=5\nplayer Red tower=600 score=487\nplayer Blue tower=200 score=392\n"
                                      "legion Red 106: Angel Behemoth Behemoth Ranger Serpent Serpent Titan\nlegion Red 7: Griffon Lion Lion Lion Lion Warbear Warbear\nlegion Red 9: Angel Ranger\n"
                                      "legion Blue 8: Cyclops Cyclops Gorgon Ranger Ranger Titan Warlock\n") + more, s) == "");
        MasterAiConfig c = MasterAiConfig::strong();  // the GUI's Planner AI
        c.rollouts = 0, c.risk_model = c.risk_titan = true, c.risk_vacate = vacate;
        MasterAi ai(c, std::make_shared<BattleEstimator>(0));
        std::vector<GameAction> actions;
        legal_actions(s, actions);
        std::vector<std::pair<double, GameAction>> ranked;
        ai.rank_moves(s, actions, ranked);
        double attack = 0, tundra = 0;
        bool saw_attack = false, saw_tundra = false;
        for (const auto& [score, a] : ranked) {
            if (kLands[static_cast<std::size_t>(a.land)].label == 9) attack = score, saw_attack = true;
            if (kLands[static_cast<std::size_t>(a.land)].label == 4000) tundra = score, saw_tundra = true;
        }
        REQUIRE(saw_attack);
        REQUIRE(saw_tundra);
        return tundra - attack;
    };
    CHECK(gap(true, "") > gap(false, "") + 50);  // on 9 the seven reaches it once 8 is empty
    // A half left behind on 8 by a split still stands in the seven's way.
    CHECK(gap(true, "legion Blue 8: Gargoyle Gargoyle\n") == doctest::Approx(gap(false, "legion Blue 8: Gargoyle Gargoyle\n")));
}
