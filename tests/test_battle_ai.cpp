// The battle AI: tactical puzzles with a known right answer, and sanity
// checks that it beats a random player (DESIGN.md 6.3b).
#include <doctest/doctest.h>

#include <random>
#include <vector>

#include "ai/battle_ai.h"
#include "ai/formations.h"
#include "engine/names.h"

using namespace bh;

namespace {

using C = Creature;
constexpr Side A = Side::Attacker, D = Side::Defender;

int hex(const char* label) { return find_hex(label); }

BattleState striking(Terrain terrain, Side side) {
    BattleState s = empty_battle(terrain);
    s.phase = Phase::Strike;
    s.active = side;
    return s;
}

// Plays one battle; either side may be the AI (true) or uniformly random.
BattleState play(const BattleSetup& setup, bool ai_attacker, bool ai_defender, std::uint64_t seed) {
    std::mt19937_64 rng(seed);
    BattleAi attacker, defender;
    BattleState s = start_battle(setup);
    std::vector<Action> actions;
    while (s.phase != Phase::Over) {
        legal_actions(s, actions);
        const Actor actor = to_act(s);
        if (actor == Actor::Chance) apply(s, chance_outcome(s, uniform01(rng)));
        else if (actor == Actor::Attacker ? ai_attacker : ai_defender) apply(s, (actor == Actor::Attacker ? attacker : defender).choose(s));
        else apply(s, actions[rng() % actions.size()]);
    }
    return s;
}

}  // namespace

TEST_CASE("a Titan defending its Tower takes the centre") {
    REQUIRE(hex("D4") == kTowerStartHexes[0]);
    BattleSetup setup;
    setup.terrain = Terrain::Tower;
    setup.attacker = {C::Hydra, C::Angel, C::Griffon, C::Griffon};
    setup.defender = {C::Gorgon, C::Angel, C::Gorgon, C::Titan, C::Gorgon, C::Warlock};
    BattleState s = start_battle(setup);
    BattleAi ai;
    while (to_act(s) == Actor::Defender && s.phase == Phase::Maneuver) apply(s, ai.choose(s));
    int at = -1;
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].type == C::Titan && s.units[i].side == D) at = s.units[i].hex;
    CHECK(at == hex("D4"));
}

TEST_CASE("puzzle: take the chance to kill the titan") {
    // A sure kill on a nearly dead ogre, or a coin-flip on a wounded titan.
    BattleState s = striking(Terrain::Plains, A);
    const int lion = add_unit(s, A, C::Lion, hex("D3"));
    const int titan = add_unit(s, D, C::Titan, hex("D4"));
    const int ogre = add_unit(s, D, C::Ogre, hex("C3"));
    s.units[titan].hits = 4;
    s.units[ogre].hits = 5;
    BattleAi ai;
    const Action a = ai.choose(s);
    CHECK(a.kind == Action::Strike);
    CHECK(a.unit == lion);
    CHECK(a.target == titan);
}

TEST_CASE("puzzle: accept a harder strike number when the carry-over is worth it") {
    // Colossus with ten dice among three defenders each one hit from death.
    // Hitting an ogre on 2s can carry only to the other ogre; striking on 3s
    // reaches the gargoyle too and should kill all three.
    BattleState s = striking(Terrain::Plains, A);
    const int colossus = add_unit(s, A, C::Colossus, hex("E3"));
    const int gargoyle = add_unit(s, D, C::Gargoyle, hex("D3"));
    const int ogre1 = add_unit(s, D, C::Ogre, hex("E2"));
    const int ogre2 = add_unit(s, D, C::Ogre, hex("F2"));
    s.units[gargoyle].hits = 3;
    s.units[ogre1].hits = 5;
    s.units[ogre2].hits = 5;
    BattleAi ai;
    Action a = ai.choose(s);
    REQUIRE(a.kind == Action::Strike);
    CHECK(a.unit == colossus);
    CHECK(a.strike_number == 3);
    // ...and then it does carry the excess on, twice.
    apply(s, a);
    apply(s, {Action::Hits, -1, 7});
    for (int i = 0; i < 2; ++i) {
        REQUIRE(s.pending == Pending::Carry);
        a = ai.choose(s);
        CHECK(a.kind == Action::Carry);
        apply(s, a);
    }
    CHECK(s.units[gargoyle].slain());
    CHECK(s.units[ogre1].slain());
    CHECK(s.units[ogre2].slain());
}

TEST_CASE("puzzle: do not weaken a strike for a carry-over that is not worth it") {
    // Rulebook 12.4's ogre: lion with 3 hits (5s to hit) and a fresh centaur
    // (6s). Rolling for 6s to reach the centaur throws away the likely kill.
    BattleState s = striking(Terrain::Plains, A);
    const int ogre = add_unit(s, A, C::Ogre, hex("D4"));
    const int lion = add_unit(s, D, C::Lion, hex("D5"));
    add_unit(s, D, C::Centaur, hex("C4"));
    s.units[lion].hits = 3;
    BattleAi ai;
    const Action a = ai.choose(s);
    CHECK(a.unit == ogre);
    CHECK(a.target == lion);
    CHECK(a.strike_number == 5);
}

TEST_CASE("puzzle: strikes with no choice are made first") {
    // The troll can only hit the lion; the ogre must choose between lion and
    // centaur and should wait to see what the troll does.
    BattleState s = striking(Terrain::Plains, A);
    const int ogre = add_unit(s, A, C::Ogre, hex("D4"));
    const int troll = add_unit(s, A, C::Troll, hex("D6"));
    add_unit(s, D, C::Lion, hex("D5"));
    add_unit(s, D, C::Centaur, hex("C4"));
    BattleAi ai;
    const Action a = ai.choose(s);
    CHECK(a.kind == Action::Strike);
    CHECK(a.unit == troll);
    (void)ogre;
}

TEST_CASE("puzzle: a rangestriker shoots when it has a target") {
    BattleState s = striking(Terrain::Plains, A);
    const int ranger = add_unit(s, A, C::Ranger, hex("D1"));
    const int troll = add_unit(s, D, C::Troll, hex("D3"));
    BattleAi ai;
    const Action a = ai.choose(s);
    CHECK(a.kind == Action::Strike);
    CHECK(a.unit == ranger);
    CHECK(a.target == troll);
}

TEST_CASE("puzzle: a crowded entry side is filled from the back") {
    // Desert, defender entering over sand: the trolls can only stand on the
    // three entry hexes, so the lions must go deep first to leave them free.
    BattleSetup setup;
    setup.terrain = Terrain::Desert;
    setup.attacker = {C::Ogre};
    setup.defender = {C::Troll, C::Troll, C::Troll, C::Lion, C::Lion, C::Lion, C::Lion};
    // Whatever move orders the planner happens to try, nobody is left behind.
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        BattleState s = start_battle(setup);
        BattleAiConfig config;
        config.seed = seed;
        BattleAi ai(config);
        while (s.phase == Phase::Maneuver && s.active == D) apply(s, ai.choose(s));
        int alive = 0;
        for (int i = 0; i < s.unit_count; ++i) alive += s.units[i].alive && s.units[i].side == D;
        CHECK(alive == 7);
    }
}

TEST_CASE("the AI beats a random player from either side") {
    BattleSetup setup;
    setup.attacker = {C::Lion, C::Lion, C::Ogre, C::Ogre, C::Centaur, C::Gargoyle};
    setup.defender = setup.attacker;
    int as_attacker = 0, as_defender = 0;
    const int games = 60;
    for (int g = 0; g < games; ++g) {
        const BattleResult a = result(play(setup, true, false, 100 + static_cast<std::uint64_t>(g)));
        as_attacker += a.defender_eliminated && !a.attacker_eliminated;
        const BattleResult d = result(play(setup, false, true, 500 + static_cast<std::uint64_t>(g)));
        as_defender += d.attacker_eliminated && !d.defender_eliminated;  // time loss included
    }
    // Equal legions, so the dice decide some. Measured with the one-ply
    // planner: about 87% and 95%. Raise these as the AI improves.
    CHECK(as_attacker >= games * 3 / 4);
    CHECK(as_defender >= games * 17 / 20);
}

TEST_CASE("stakes: of two like targets, the one worth more to its owner is struck") {
    // A Lion between two Centaurs. To the masterboard AI one of them matters
    // (say it completes a muster) and the other hardly does.
    BattleState s = striking(Terrain::Plains, A);
    add_unit(s, A, C::Lion, hex("D3"));
    const int plain = add_unit(s, D, C::Centaur, hex("D4"));
    const int prized = add_unit(s, D, C::Centaur, hex("E3"));
    for (const int target : {plain, prized}) {
        Stakes stakes;
        stakes.count = 3;
        stakes.of[0] = 15, stakes.of[plain] = stakes.of[prized] = 5;
        stakes.of[target] = 30;
        BattleAi ai;
        ai.set_stakes(stakes);
        const Action strike = ai.choose(s);
        REQUIRE(strike.kind == Action::Strike);
        CHECK(strike.target == target);
    }
}

TEST_CASE("a strong legion keeps its Titan from a weak attacker that can summon an Angel") {
    // The Angel flies, and beside a power-6 Titan it kills it more often
    // than not: the Titan must leave it no hex to land on. Before the AI
    // guarded for this the Titan survived 3 of these battles in 10. (Since
    // wounds count fully against a unit's worth, the attacker commits
    // instead of waiting for the clock and the Titan survives 85-89 in
    // 100; with the old weights 99, nearly all of them time losses.)
    BattleSetup setup;
    setup.attacker_side = EntrySide::Left;
    setup.attacker = {C::Lion, C::Lion, C::Centaur, C::Centaur, C::Ogre};
    setup.defender = {C::Titan, C::Troll, C::Troll, C::Lion, C::Lion, C::Ogre, C::Ogre};
    setup.summon_angel = true;
    int survived = 0;
    const int games = 100;
    for (int g = 0; g < games; ++g) survived += !result(play(setup, true, true, 900 + static_cast<std::uint64_t>(g))).defender_eliminated;
    CHECK(survived >= games * 8 / 10);
}

TEST_CASE("AI against itself always finishes, on every terrain") {
    for (int t = 0; t < kTerrainCount; ++t) {
        BattleSetup setup;
        setup.terrain = static_cast<Terrain>(t);
        setup.attacker = {C::Titan, C::Lion, C::Ranger, C::Troll, C::Gargoyle};
        setup.defender = {C::Angel, C::Cyclops, C::Minotaur, C::Warbear, C::Centaur};
        setup.summon_angel = true;
        setup.reinforcements = creature_bit(C::Ogre);
        const BattleState s = play(setup, true, true, static_cast<std::uint64_t>(t));
        CHECK(s.phase == Phase::Over);  // play() returns only then: what is tested is that it returns
    }
}

namespace {

// A defender that only comes on, to the corner furthest from the attacker, and waits there
// (mustering if it can) against an attacker played by `config`. Whether it mustered.
bool wait_for_muster(const BattleSetup& setup, BattleAiConfig config, std::uint64_t seed, BattleState* end = nullptr, int* first_blow = nullptr,
                     const std::vector<int>& corner = {}) {
    config.seed = seed;
    std::mt19937_64 rng(seed);
    BattleAi attacker(config), striker;
    BattleState s = start_battle(setup);
    std::vector<Action> actions;
    bool mustered = false;
    while (s.phase != Phase::Over) {
        legal_actions(s, actions);
        const Actor actor = to_act(s);
        if (actor == Actor::Chance) apply(s, chance_outcome(s, uniform01(rng)));
        else if (actor == Actor::Attacker) {
            const Action a = attacker.choose(s);
            if (a.kind == Action::Strike && first_blow && *first_blow == 0) *first_blow = s.round;  // the round of its first strike
            apply(s, a);
        } else if (s.phase != Phase::Maneuver) apply(s, striker.choose(s));
        else {
            Action pick{Action::DoneManeuver};
            for (const Action& a : actions) {
                if (a.kind == Action::Reinforce) pick = a, mustered = true;
                // Only creatures off the field move: on to the far corner, hexes F1 and F2 first.
                if (a.kind == Action::Move && s.units[a.unit].hex < 0 && pick.kind != Action::Reinforce &&
                    (pick.kind != Action::Move || a.target > pick.target))
                    pick = a;
                // Or to the hexes named, if any is free.
                if (a.kind == Action::Move && s.units[a.unit].hex < 0 && pick.kind != Action::Reinforce &&
                    std::find(corner.begin(), corner.end(), a.target) != corner.end()) {
                    pick = a;
                    break;
                }
            }
            apply(s, pick);
        }
    }
    if (end) *end = s;
    return mustered;
}

}  // namespace

// From a game: two Gargoyles in the Jungle stayed in the far corner, and the
// attacker (a Cyclops and two Gargoyles) kept its distance for three rounds and
// let them muster a Cyclops. The deep planner used to allow that in half its
// battles (13 of 20 light, 10 of 20 deep): its playouts always charge on the
// next turn, so waiting never looked worse.
TEST_CASE("the attacker presses a defender that waits for its reinforcement") {
    int mustered = 0, won = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        BattleState s;
        BattleSetup setup;
        setup.terrain = Terrain::Jungle;
        setup.attacker_side = EntrySide::Left;
        setup.attacker = {C::Cyclops, C::Gargoyle, C::Gargoyle};
        setup.defender = {C::Gargoyle, C::Gargoyle};
        setup.reinforcements = 1u << static_cast<int>(C::Cyclops);
        mustered += wait_for_muster(setup, BattleAiConfig::light(), seed, &s);
        const BattleResult r = result(s);
        won += r.defender_eliminated && !r.attacker_eliminated;
    }
    MESSAGE("reinforcement mustered in " << mustered << " of 20, attacker won " << won);
    CHECK(mustered <= 6);
    CHECK(won >= 15);
}

// From a game: two Ogres in a Swamp, with nothing to muster, stayed by their edge, and
// the attacker's two Ogres (an Angel to summon after a kill) had not struck a blow by
// round 5 (first blow after round 3 in 16 battles of 20 for the deep player, 12 for
// the light one). The attacker loses a battle that runs out of time: waiting is never free.
TEST_CASE("the attacker comes to a defender that waits, with or without a muster to stop") {
    for (const BattleAiConfig& config : {BattleAiConfig::light(), BattleAiConfig::deep()}) {
        int timed_out = 0, won = 0, late = 0, rounds = 0;
        for (std::uint64_t seed = 1; seed <= 20; ++seed) {
            BattleSetup setup;
            setup.terrain = Terrain::Swamp;
            setup.attacker_side = EntrySide::Right;
            setup.attacker = {C::Ogre, C::Ogre};
            setup.defender = {C::Ogre, C::Ogre};
            setup.summon_angel = true;
            BattleState s;
            int first_blow = 0;
            wait_for_muster(setup, config, seed, &s, &first_blow, {hex("A1"), hex("B1")});  // where they stood in that game
            late += first_blow == 0 || first_blow > 3;
            rounds += first_blow;
            const BattleResult r = result(s);
            timed_out += s.time_loss;
            won += r.defender_eliminated && !r.attacker_eliminated;
        }
        MESSAGE("out of time in " << timed_out << " of 20, attacker won " << won << ", first blow after round 3 in " << late << ", mean round " << rounds / 20.0);
        CHECK(timed_out <= 2);
        CHECK(late <= 9);  // measured 6 (light) and 0 (deep); 12 and 16 before the attacker pressed
    }
}

// --- choke points (ai/formations.h) --------------------------------------------

namespace {
BattleState opening(Terrain terrain, EntrySide side, std::vector<C> attacker, std::vector<C> defender) {
    BattleSetup setup;
    setup.terrain = terrain;
    setup.attacker_side = side;
    setup.attacker = std::move(attacker);
    setup.defender = std::move(defender);
    return start_battle(setup);
}
}  // namespace

TEST_CASE("a position is judged by who can reach it and how the blows would go there") {
    // Natives of the bog against creatures that cannot enter it: there is ground in a Swamp
    // where three stand and only two can come at them, and get the worse of it.
    const BattleState swamp = opening(Terrain::Swamp, EntrySide::Right, {C::Centaur, C::Centaur, C::Lion}, {C::Ogre, C::Ogre, C::Troll});
    const std::vector<Formation> found = defensive_formations(swamp, Side::Defender, 3);
    REQUIRE(!found.empty());
    CHECK(found.front().units.size() == 3);
    CHECK(found.front().engaged <= 2);
    CHECK(found.front().exchange > 0);
    CHECK(found.front().score >= found.back().score);
    for (int h : found.front().slots) CHECK(swamp.map().terrain[h] != HexTerrain::Bog);  // no Centaur or Lion stands in a bog
    for (std::size_t k = 0; k < found.front().units.size(); ++k) CHECK((reachable(swamp, found.front().units[k]) & (1u << found.front().hexes[k])) != 0);

    // Two Lions against three in a Desert: outnumbered wherever they stand - nowhere gives them the exchange.
    const BattleState desert = opening(Terrain::Desert, EntrySide::Left, {C::Troll, C::Troll, C::Ogre}, {C::Lion, C::Lion});
    for (const Formation& f : defensive_formations(desert, Side::Defender, 3)) CHECK(f.exchange <= 0);
}

// From a game: Ogre, Troll, Troll defending a Swamp against Ogre, Ogre, Troll with an Angel
// to come, and a Troll to muster in round 4. Holding a position there wins the defender one
// battle in ten more (battle_lab, 150 each way); here, that the deep player takes it up.
TEST_CASE("the deep defender takes up a position where the ground offers one") {
    BattleSetup setup;
    setup.terrain = Terrain::Swamp;
    setup.attacker_side = EntrySide::Right;
    setup.attacker = {C::Ogre, C::Ogre, C::Troll};
    setup.defender = {C::Ogre, C::Troll, C::Troll};
    setup.summon_angel = true;
    setup.reinforcements = 1u << static_cast<int>(C::Troll);
    int held = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        BattleAiConfig config = BattleAiConfig::deep();
        config.seed = seed;
        BattleAi defender(config);
        defender.choose(start_battle(setup));
        held += defender.holding();
    }
    MESSAGE("holds a position in its first maneuver in " << held << " of 6");
    CHECK(held >= 3);
    BattleAi plain(BattleAiConfig::light());  // not asked of the light player
    plain.choose(start_battle(setup));
    CHECK(!plain.holding());
}

TEST_CASE("a hopeless defender still brings its Titan on (22 December game, land 127)") {
    BattleSetup setup;
    setup.attacker = {C::Angel, C::Angel, C::Archangel, C::Centaur, C::Centaur, C::Titan, C::Warlock};
    setup.defender = {C::Angel, C::Titan};
    for (int terrain = 0; terrain < kTerrainCount; ++terrain) {
        setup.terrain = static_cast<Terrain>(terrain);
        BattleState s = start_battle(setup);
        BattleAiConfig config = BattleAiConfig::light();  // the game's player
        config.weights.reach_threat = 1, config.tree = 4, config.tree_defend = 6, config.tree_risk = 0.5;
        BattleAi ai(config);
        Stakes stakes;  // as in a game: a Titan is worth its points and 50
        for (; stakes.count < s.unit_count; ++stakes.count) stakes.of[stakes.count] = s.units[stakes.count].value() + (s.units[stakes.count].type == C::Titan ? 50 : 0);
        ai.set_stakes(stakes);
        while (s.phase == Phase::Maneuver && s.active == D) apply(s, ai.choose(s));
        bool titan = false;
        for (int i = 0; i < s.unit_count; ++i) titan |= s.units[i].alive && s.units[i].side == D && s.units[i].type == C::Titan;
        CHECK_MESSAGE(titan, "terrain ", terrain);
    }
}
