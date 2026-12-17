// Battle rules (RULES.md section 8). The line-of-fire and carry-over
// scenarios are ported from Colossus' LOSTest and CarryTest.
#include <doctest/doctest.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "engine/battle.h"
#include "engine/names.h"

using namespace bh;

namespace {

using C = Creature;
constexpr Side A = Side::Attacker, D = Side::Defender;

int hex(const char* label) {
    const int h = find_hex(label);
    REQUIRE(h >= 0);
    return h;
}

// A battle with units already placed, described as "name:hex:side ...",
// e.g. "ranger1:D4:A troll2:C3:D". The creature is the name minus digits.
struct Board {
    BattleState s;
    std::map<std::string, int> id;

    Board(Terrain terrain, const std::string& placements, Side to_strike = A) : s(empty_battle(terrain)) {
        std::stringstream in(placements);
        for (std::string item; in >> item;) {
            const auto c1 = item.find(':'), c2 = item.rfind(':');
            const std::string name = item.substr(0, c1);
            std::string kind = name;
            while (std::isdigit(static_cast<unsigned char>(kind.back()))) kind.pop_back();
            const int creature = find_creature(kind);
            REQUIRE(creature >= 0);
            id[name] = add_unit(s, item[c2 + 1] == 'A' ? A : D, static_cast<C>(creature),
                                hex(item.substr(c1 + 1, c2 - c1 - 1).c_str()));
        }
        s.phase = Phase::Strike;
        s.active = to_strike;
    }

    int operator[](const std::string& name) const { return id.at(name); }
    int at(const std::string& name) const { return s.units[id.at(name)].hex; }

    // Melee if in contact, otherwise a rangestrike.
    bool can_strike(const std::string& a, const std::string& b) const {
        std::vector<Action> actions;
        legal_actions(s, actions);
        return std::any_of(actions.begin(), actions.end(), [&](const Action& x) {
            return x.kind == Action::Strike && x.unit == id.at(a) && x.target == id.at(b);
        });
    }
    int strike_options(const std::string& a, const std::string& b) const {
        std::vector<Action> actions;
        legal_actions(s, actions);
        return static_cast<int>(std::count_if(actions.begin(), actions.end(), [&](const Action& x) {
            return x.kind == Action::Strike && x.unit == id.at(a) && x.target == id.at(b);
        }));
    }
    int dice(const std::string& a, const std::string& b) const { return strike_dice(s, id.at(a), id.at(b)); }
    int number(const std::string& a, const std::string& b) const { return strike_number(s, id.at(a), id.at(b)); }
    int carries(const std::string& a, const std::string& b, int d, int n) const {
        return std::popcount(carry_targets(s, id.at(a), id.at(b), d, n));
    }
};

// `expect` is "from>to:flag ..." with flag 1 where the property must hold.
template <class F>
void check_pairs(const std::string& expect, F property) {
    std::stringstream in(expect);
    for (std::string item; in >> item;) {
        const auto gt = item.find('>'), colon = item.find(':');
        const std::string from = item.substr(0, gt), to = item.substr(gt + 1, colon - gt - 1);
        CAPTURE(item);
        CHECK(property(from, to) == (item[colon + 1] == '1'));
    }
}

void check_los(const Board& b, const std::string& blocked) {
    check_pairs(blocked, [&](const std::string& from, const std::string& to) {
        return los_blocked(b.s, b.at(from), b.at(to));
    });
}

bool is_legal(const BattleState& s, const Action& a) {
    std::vector<Action> actions;
    legal_actions(s, actions);
    return std::find(actions.begin(), actions.end(), a) != actions.end();
}

void act(BattleState& s, const Action& a) {
    REQUIRE(is_legal(s, a));
    apply(s, a);
}

void move(BattleState& s, int unit, const char* label) {
    act(s, {Action::Move, static_cast<std::int8_t>(unit), static_cast<std::int8_t>(hex(label))});
}

// Strike with the full dice at the normal strike number, scoring `hits`.
void strike(BattleState& s, int unit, int target, int hits) {
    act(s, {Action::Strike, static_cast<std::int8_t>(unit), static_cast<std::int8_t>(target),
            static_cast<std::uint8_t>(strike_dice(s, unit, target)),
            static_cast<std::uint8_t>(strike_number(s, unit, target))});
    act(s, {Action::Hits, -1, static_cast<std::int8_t>(hits)});
}

// Ends the current maneuver or strike step, whichever it is.
void pass(BattleState& s) {
    act(s, {s.phase == Phase::Maneuver ? Action::DoneManeuver : Action::DoneStrikes});
}

bool offers(const BattleState& s, Action::Kind kind) {
    std::vector<Action> actions;
    legal_actions(s, actions);
    return std::any_of(actions.begin(), actions.end(), [&](const Action& a) { return a.kind == kind; });
}

}  // namespace

// --- strike numbers and dice ---------------------------------------------------

TEST_CASE("rulebook 12.2: ogre strikes lion on 5s, centaur on 6s") {
    Board b(Terrain::Plains, "ogre:D4:A lion:D5:D centaur:C4:D");
    CHECK(b.dice("ogre", "lion") == 6);
    CHECK(b.number("ogre", "lion") == 5);
    CHECK(b.number("ogre", "centaur") == 6);
    CHECK(b.number("lion", "ogre") == 3);
}

TEST_CASE("rulebook 12.4: carry-over needs a strike number at least as hard") {
    Board b(Terrain::Plains, "ogre:D4:A lion:D5:D centaur:C4:D");
    b.s.units[b["lion"]].hits = 3;
    // Striking the lion on 5s cannot carry to the centaur, which needs 6s...
    CHECK(b.carries("ogre", "lion", 6, 5) == 0);
    // ...unless the ogre declares 6s up front.
    CHECK(b.carries("ogre", "lion", 6, 6) == 1);
    CHECK(b.strike_options("ogre", "lion") == 2);
    // Striking the centaur on 6s can always carry to the lion.
    CHECK(b.carries("ogre", "centaur", 6, 6) == 1);

    act(b.s, {Action::Strike, static_cast<std::int8_t>(b["ogre"]), static_cast<std::int8_t>(b["lion"]), 6, 6});
    REQUIRE(to_act(b.s) == Actor::Chance);
    act(b.s, {Action::Hits, -1, 3});  // two kill the lion, one left over
    REQUIRE(b.s.pending == Pending::Carry);
    act(b.s, {Action::Carry, -1, static_cast<std::int8_t>(b["centaur"])});
    CHECK(b.s.units[b["lion"]].slain());
    CHECK(b.s.units[b["centaur"]].hits == 1);
    CHECK(b.s.pending == Pending::None);
}

TEST_CASE("Colossus CarryTest 1: hydra on a dune in the desert") {
    Board b(Terrain::Desert, "centaur1:C5:A centaur2:D6:A lion1:E4:A colossus1:C4:A hydra1:D5:D", D);
    CHECK(b.dice("hydra1", "centaur1") == 10);
    CHECK(b.dice("hydra1", "centaur2") == 10);
    CHECK(b.dice("hydra1", "lion1") == 10);
    CHECK(b.dice("hydra1", "colossus1") == 12);  // native striking down a dune
    CHECK(b.number("hydra1", "centaur1") == 5);
    CHECK(b.number("hydra1", "centaur2") == 5);
    CHECK(b.number("hydra1", "lion1") == 4);
    CHECK(b.number("hydra1", "colossus1") == 5);

    CHECK(b.carries("hydra1", "centaur1", 10, 5) == 3);
    CHECK(b.strike_options("hydra1", "centaur1") == 1);
    CHECK(b.carries("hydra1", "centaur2", 10, 5) == 3);
    CHECK(b.strike_options("hydra1", "centaur2") == 1);
    // The lion is hit on 4s; carrying on needs the strike weakened to 5s.
    CHECK(b.carries("hydra1", "lion1", 10, 4) == 0);
    CHECK(b.strike_options("hydra1", "lion1") == 2);
    CHECK(b.carries("hydra1", "lion1", 10, 5) == 3);
    // Without the dune bonus 10 dice cannot do more than kill the colossus.
    CHECK(b.carries("hydra1", "colossus1", 12, 5) == 0);
    CHECK(b.strike_options("hydra1", "colossus1") == 1);
}

TEST_CASE("Colossus CarryTest 2: colossus among wounded defenders") {
    Board b(Terrain::Plains, "warlock1:A3:A warlock2:B4:A colossus1:E3:A gargoyle1:D3:D ogre1:E2:D ogre2:F2:D");
    b.s.units[b["gargoyle1"]].hits = 3;
    b.s.units[b["ogre1"]].hits = 5;
    b.s.units[b["ogre2"]].hits = 5;
    CHECK(b.can_strike("colossus1", "gargoyle1"));
    CHECK(b.can_strike("colossus1", "ogre1"));
    CHECK(b.can_strike("colossus1", "ogre2"));
    CHECK(b.dice("colossus1", "gargoyle1") == 10);
    CHECK(b.number("colossus1", "gargoyle1") == 3);
    CHECK(b.number("colossus1", "ogre1") == 2);
    CHECK(b.number("colossus1", "ogre2") == 2);

    CHECK(b.carries("colossus1", "gargoyle1", 10, 3) == 2);
    CHECK(b.strike_options("colossus1", "gargoyle1") == 1);
    CHECK(b.carries("colossus1", "ogre1", 10, 2) == 1);
    CHECK(b.strike_options("colossus1", "ogre1") == 2);
    CHECK(b.carries("colossus1", "ogre1", 10, 3) == 2);
    CHECK(b.carries("colossus1", "ogre2", 10, 2) == 1);
    CHECK(b.strike_options("colossus1", "ogre2") == 2);
}

TEST_CASE("slopes: natives strike down with an extra die, others strike up at -1 skill") {
    // Find a hilltop with open low ground beside it.
    const Battleland& m = kBattlelands[static_cast<int>(Terrain::Hills)];
    int top = -1, low = -1;
    for (int h = 0; h < kBattleHexCount && top < 0; ++h)
        for (int k = 0; k < 6; ++k) {
            const int n = kBattleHexNeighbor[static_cast<std::size_t>(h)][static_cast<std::size_t>(k)];
            if (m.side[h][k] == Hexside::Slope && m.terrain[n] == HexTerrain::Plains && m.elevation[n] == 0) top = h, low = n;
        }
    REQUIRE(top >= 0);
    BattleState s = empty_battle(Terrain::Hills);
    s.phase = Phase::Strike;
    const int ogre = add_unit(s, A, C::Ogre, top);     // slope native, skill 2
    const int troll = add_unit(s, D, C::Troll, low);   // not native, skill 2
    CHECK(strike_dice(s, ogre, troll) == 6 + 1);
    CHECK(strike_number(s, ogre, troll) == 4);
    CHECK(strike_dice(s, troll, ogre) == 8);
    CHECK(strike_number(s, troll, ogre) == 5);
}

TEST_CASE("brambles protect natives and hamper non-natives") {
    const Battleland& m = kBattlelands[static_cast<int>(Terrain::Brush)];
    int bramble = -1, open = -1;
    for (int h = 0; h < kBattleHexCount && bramble < 0; ++h)
        for (int k = 0; k < 6; ++k) {
            const int n = kBattleHexNeighbor[static_cast<std::size_t>(h)][static_cast<std::size_t>(k)];
            if (m.terrain[h] == HexTerrain::Brambles && n >= 0 && m.terrain[n] == HexTerrain::Plains) bramble = h, open = n;
        }
    REQUIRE(bramble >= 0);
    {
        BattleState s = empty_battle(Terrain::Brush);
        s.phase = Phase::Strike;
        const int gargoyle = add_unit(s, D, C::Gargoyle, bramble);  // native, skill 3
        const int lion = add_unit(s, A, C::Lion, open);             // skill 3
        CHECK(strike_number(s, lion, gargoyle) == 5);  // 4, +1 for the native in brambles
        CHECK(strike_number(s, gargoyle, lion) == 4);
    }
    {
        BattleState s = empty_battle(Terrain::Brush);
        s.phase = Phase::Strike;
        const int lion = add_unit(s, A, C::Lion, bramble);
        const int gargoyle = add_unit(s, D, C::Gargoyle, open);
        CHECK(strike_number(s, lion, gargoyle) == 5);  // skill 3 - 1 striking out of brambles
        CHECK(strike_number(s, gargoyle, lion) == 4);  // the lion is no native: no protection
    }
}

// --- tower walls -----------------------------------------------------------------

TEST_CASE("tower walls: +1 skill striking down, -1 striking up, slow to climb") {
    // D3 is on the outer wall (elevation 1), D2 at its foot, D4 the centre (2).
    Board b(Terrain::Tower, "centaur:D3:D lion:D2:A");
    CHECK(b.number("centaur", "lion") == 2);  // skill 4+1 against skill 3
    CHECK(b.number("lion", "centaur") == 6);  // skill 3-1 against skill 4
    CHECK(b.dice("centaur", "lion") == 3);
    CHECK(b.dice("lion", "centaur") == 5);

    Board flat(Terrain::Plains, "centaur:D3:D lion:D2:A");
    CHECK(flat.number("centaur", "lion") == 3);
    CHECK(flat.number("lion", "centaur") == 5);

    // Centre against outer wall: the centre is higher again.
    Board inner(Terrain::Tower, "centaur:D4:D lion:D3:A");
    CHECK(inner.number("centaur", "lion") == 2);
    CHECK(inner.number("lion", "centaur") == 6);

    // An ogre (skill 2) at the foot of the wall cannot climb it and go on...
    BattleState s = empty_battle(Terrain::Tower);
    const int ogre = add_unit(s, A, C::Ogre, hex("D2"));
    s.active = A;
    CHECK((reachable(s, ogre) & (1u << hex("D3"))) != 0);  // costs both its moves
    CHECK((reachable(s, ogre) & (1u << hex("D4"))) == 0);
}

TEST_CASE("tower walls: moving down costs nothing extra") {
    BattleState s = empty_battle(Terrain::Tower);
    s.active = D;
    const int troll = add_unit(s, D, C::Troll, hex("D4"));  // skill 2
    CHECK((reachable(s, troll) & (1u << hex("D3"))) != 0);
    CHECK((reachable(s, troll) & (1u << hex("D2"))) != 0);
    const int lion = add_unit(s, A, C::Lion, hex("D1"));    // skill 3
    s.active = A;
    CHECK((reachable(s, lion) & (1u << hex("D2"))) != 0);
    CHECK((reachable(s, lion) & (1u << hex("D3"))) != 0);   // 1 + 2
    CHECK((reachable(s, lion) & (1u << hex("D4"))) == 0);
}

TEST_CASE("tower walls: rangestrikes up lose a skill per level and need a clear wall") {
    // Ranger (skill 4) at D1 shoots a centaur on the outer wall at D3: range 3.
    Board b(Terrain::Tower, "ranger:D1:A centaur:D3:D");
    CHECK_FALSE(los_blocked(b.s, b.at("ranger"), b.at("centaur")));
    CHECK(b.can_strike("ranger", "centaur"));
    CHECK(b.dice("ranger", "centaur") == 2);
    CHECK(b.number("ranger", "centaur") == 5);  // 4 - (4-1) + 4

    Board flat(Terrain::Plains, "ranger:D1:A centaur:D3:D");
    CHECK(flat.number("ranger", "centaur") == 4);

    // Shooting down from the wall costs nothing.
    Board down(Terrain::Tower, "ranger:D3:D centaur:D1:A", D);
    CHECK(down.can_strike("ranger", "centaur"));
    CHECK(down.number("ranger", "centaur") == 4);

    // Into the centre from outside: two walls, two levels, range 4.
    Board centre(Terrain::Tower, "ranger:D1:A centaur:D4:D");
    CHECK_FALSE(los_blocked(centre.s, centre.at("ranger"), centre.at("centaur")));
    CHECK(centre.number("ranger", "centaur") == 6);  // skill 4 -1 (range 4) -2 (levels) -> clamped
}

TEST_CASE("Colossus LOSTest 3 and 9: line of fire around the tower") {
    Board b(Terrain::Tower,
            "centaur1:D3:D lion1:E3:D ranger1:C3:D ranger2:D4:D cyclops1:D2:A gorgon1:A3:A gorgon2:A2:A "
            "gorgon3:A1:A gorgon4:C1:A ranger3:F1:A ranger4:B4:A");
    check_los(b,
              "ranger1>cyclops1:0 ranger1>gorgon1:0 ranger1>gorgon2:0 ranger1>gorgon3:0 ranger1>gorgon4:0 "
              "ranger1>ranger3:1 ranger1>ranger4:0 ranger2>cyclops1:1 ranger2>gorgon1:0 ranger2>gorgon2:1 "
              "ranger2>gorgon3:1 ranger2>gorgon4:1 ranger2>ranger3:1 ranger2>ranger4:1 gorgon1>centaur1:1 "
              "gorgon1>lion1:1 gorgon1>ranger1:0 gorgon1>ranger2:0 gorgon2>centaur1:1 gorgon2>lion1:1 "
              "gorgon2>ranger1:0 gorgon2>ranger2:1 gorgon3>centaur1:0 gorgon3>lion1:1 gorgon3>ranger1:0 "
              "gorgon3>ranger2:1 gorgon4>centaur1:0 gorgon4>lion1:1 gorgon4>ranger1:0 gorgon4>ranger2:1 "
              "ranger3>centaur1:0 ranger3>lion1:0 ranger3>ranger1:1 ranger3>ranger2:1 ranger4>centaur1:1 "
              "ranger4>lion1:1 ranger4>ranger1:0 ranger4>ranger2:1");

    // A unit at the foot of an outer wall cannot see the centre, nor be seen from it.
    Board foot(Terrain::Tower, "ranger2:D4:D cyclops1:D2:A gorgon1:C2:A");
    check_los(foot, "ranger2>cyclops1:1 ranger2>gorgon1:1 gorgon1>ranger2:1 cyclops1>ranger2:1");
}

// --- rangestrikes ----------------------------------------------------------------

TEST_CASE("lords are immune to rangestrikes, except from a warlock") {
    Board b(Terrain::Plains, "ranger:D1:A warlock:C1:A titan:D3:D angel:C3:D archangel:E3:D troll:E2:D");
    CHECK_FALSE(b.can_strike("ranger", "titan"));
    CHECK_FALSE(b.can_strike("ranger", "angel"));
    CHECK_FALSE(b.can_strike("ranger", "archangel"));
    CHECK(b.can_strike("ranger", "troll"));
    CHECK(b.can_strike("warlock", "titan"));
    CHECK(b.can_strike("warlock", "angel"));
    CHECK(b.can_strike("warlock", "archangel"));
}

TEST_CASE("rangestrike range, dice and the long-range penalty") {
    // D1..D4 are in a column: ranges 2, 3, 4 from D1.
    Board b(Terrain::Plains, "ranger:D1:A hydra:C1:A troll3:D3:D");
    CHECK(hex_range(hex("D1"), hex("D2")) == 2);
    CHECK(hex_range(hex("D1"), hex("D3")) == 3);
    CHECK(hex_range(hex("D1"), hex("D4")) == 4);
    CHECK(b.dice("ranger", "troll3") == 2);       // half of power 4
    CHECK(b.number("ranger", "troll3") == 2);     // skill 4 against 2
    CHECK(b.dice("hydra", "troll3") == 5);

    Board far(Terrain::Plains, "ranger:D1:A hydra:C1:A troll4:D4:D");
    CHECK(far.can_strike("ranger", "troll4"));
    CHECK(far.number("ranger", "troll4") == 3);   // skill 4-1 at range 4
    CHECK_FALSE(far.can_strike("hydra", "troll4"));  // skill 3: range 3 at most

    // Only the side that just maneuvered may rangestrike.
    Board back(Terrain::Plains, "ranger:D1:A troll3:D3:D");
    back.s.phase = Phase::StrikeBack;
    back.s.active = D;
    CHECK_FALSE(back.can_strike("ranger", "troll3"));
}

TEST_CASE("a unit in contact cannot rangestrike, and no carry-over from a rangestrike") {
    Board b(Terrain::Plains, "ranger:D1:A ogre:D2:D troll:D3:D");
    CHECK(b.can_strike("ranger", "ogre"));
    CHECK_FALSE(b.can_strike("ranger", "troll"));

    Board shot(Terrain::Plains, "hydra:D1:A centaur:D3:D lion:C3:D");
    strike(shot.s, shot["hydra"], shot["centaur"], 5);  // 3 kill it, 2 wasted
    CHECK(shot.s.pending == Pending::None);
    CHECK(shot.s.units[shot["lion"]].hits == 0);
}

TEST_CASE("a warlock's rangestrike ignores units in the way") {
    Board b(Terrain::Plains, "ranger:D1:A warlock:C1:A ogre:D3:D troll:D4:D lion:C3:D cyclops:C4:D");
    CHECK(los_blocked(b.s, b.at("ranger"), b.at("troll")));
    CHECK_FALSE(b.can_strike("ranger", "troll"));
    CHECK(b.can_strike("warlock", "cyclops"));
    CHECK(b.dice("warlock", "cyclops") == 2);
    CHECK(b.number("warlock", "cyclops") == 2);  // no range penalty at range 4
}

TEST_CASE("Colossus LOSTest: brush, jungle, hills, plains, desert") {
    {
        Board b(Terrain::Brush, "centaur1:B3:D gargoyle1:B4:D hydra1:D4:A");
        check_los(b, "hydra1>centaur1:0 hydra1>gargoyle1:0");
    }
    {
        Board b(Terrain::Jungle,
                "centaur1:D1:D centaur2:E1:D lion1:F1:D lion2:C1:D ranger1:D2:D ranger2:E2:D ranger3:F2:D "
                "gargoyle1:A1:A cyclops1:A2:A cyclops2:C4:A cyclops3:E5:A gorgon1:C3:A gorgon2:D4:A ranger4:E4:A");
        check_los(b,
                  "ranger1>gargoyle1:0 ranger1>cyclops1:0 ranger1>cyclops2:1 ranger1>cyclops3:1 ranger1>gorgon1:0 "
                  "ranger1>gorgon2:1 ranger1>ranger4:1 ranger2>gargoyle1:1 ranger2>cyclops1:1 ranger2>cyclops2:1 "
                  "ranger2>cyclops3:1 ranger2>gorgon1:1 ranger2>gorgon2:0 ranger2>ranger4:0 ranger3>gargoyle1:1 "
                  "ranger3>cyclops1:1 ranger3>cyclops2:1 ranger3>cyclops3:1 ranger3>gorgon1:1 ranger3>gorgon2:0 "
                  "ranger3>ranger4:0 gorgon1>centaur1:1 gorgon1>centaur2:1 gorgon1>lion1:1 gorgon1>lion2:0 "
                  "gorgon1>ranger1:0 gorgon1>ranger2:1 gorgon1>ranger3:1 gorgon2>centaur1:1 gorgon2>centaur2:1 "
                  "gorgon2>lion1:1 gorgon2>lion2:1 gorgon2>ranger1:1 gorgon2>ranger2:0 gorgon2>ranger3:0 "
                  "ranger4>centaur1:1 ranger4>centaur2:1 ranger4>lion1:1 ranger4>lion2:1 ranger4>ranger1:1 "
                  "ranger4>ranger2:0 ranger4>ranger3:0");
    }
    {
        Board b(Terrain::Hills,
                "centaur1:D4:D centaur2:B1:D lion1:C5:D lion2:B2:D ranger1:D6:D ranger2:E3:D gorgon1:D2:A "
                "gorgon2:D3:A ranger3:B3:A ranger4:F1:A");
        check_los(b,
                  "ranger1>gorgon1:0 ranger1>gorgon2:1 ranger1>ranger3:1 ranger1>ranger4:1 ranger2>gorgon1:0 "
                  "ranger2>gorgon2:0 ranger2>ranger3:0 ranger2>ranger4:0 gorgon1>centaur1:1 gorgon1>centaur2:0 "
                  "gorgon1>lion1:1 gorgon1>lion2:1 gorgon1>ranger1:0 gorgon1>ranger2:0 gorgon2>centaur1:0 "
                  "gorgon2>centaur2:1 gorgon2>lion1:1 gorgon2>lion2:0 gorgon2>ranger1:1 gorgon2>ranger2:0 "
                  "ranger3>centaur1:0 ranger3>centaur2:0 ranger3>lion1:0 ranger3>lion2:0 ranger3>ranger1:1 "
                  "ranger3>ranger2:0 ranger4>centaur1:1 ranger4>centaur2:1 ranger4>lion1:1 ranger4>lion2:1 "
                  "ranger4>ranger1:1 ranger4>ranger2:0");
    }
    {
        Board b(Terrain::Plains,
                "troll1:D6:D troll2:B3:D troll3:C3:D troll4:E4:D wyvern1:E3:D ranger1:E1:A ranger2:E2:A ranger3:F2:A");
        check_los(b,
                  "ranger1>troll1:1 ranger1>troll2:1 ranger1>troll3:0 ranger1>troll4:1 ranger1>wyvern1:1 "
                  "ranger2>troll1:1 ranger2>troll2:1 ranger2>troll3:0 ranger2>troll4:1 ranger2>wyvern1:0 "
                  "ranger3>troll1:1 ranger3>troll2:1 ranger3>troll3:1 ranger3>troll4:0 ranger3>wyvern1:0");
        check_pairs("ranger1>troll1:0 ranger1>troll2:0 ranger1>troll3:1 ranger1>troll4:0 ranger1>wyvern1:0 "
                    "ranger2>troll1:0 ranger2>troll2:0 ranger2>troll3:0 ranger2>troll4:0 ranger2>wyvern1:1 "
                    "ranger3>troll1:0 ranger3>troll2:0 ranger3>troll3:0 ranger3>troll4:0 ranger3>wyvern1:1",
                    [&](const std::string& from, const std::string& to) { return b.can_strike(from, to); });
    }
    {
        // Shooting through jungle brambles: one skill lost for the bramble hex between.
        Board b(Terrain::Jungle, "hydra1:D5:D hydra2:E3:A guardian1:E4:A");
        check_los(b, "hydra1>hydra2:0");
        CHECK(b.number("hydra2", "hydra1") == 5);
    }
    {
        Board b(Terrain::Desert, "ranger:D4:A hydra:A1:D");
        check_los(b, "ranger>hydra:1");
    }
}

// --- movement --------------------------------------------------------------------

TEST_CASE("movement: allowance, blocking, flying and contact") {
    BattleState s = empty_battle(Terrain::Plains);
    s.active = A;
    const int ogre = add_unit(s, A, C::Ogre, hex("D1"));        // skill 2
    add_unit(s, A, C::Troll, hex("D2"));
    const int gargoyle = add_unit(s, A, C::Gargoyle, hex("C1"));  // flies, skill 3
    const auto can = [&](int unit, const char* label) { return (reachable(s, unit) & (1u << hex(label))) != 0; };

    CHECK(can(ogre, "E1"));
    CHECK(can(ogre, "E2"));        // two hexes
    CHECK_FALSE(can(ogre, "D2"));  // occupied
    CHECK_FALSE(can(ogre, "D3"));  // straight through a friend: no
    CHECK_FALSE(can(ogre, "D1"));  // not back to its own hex

    // Box the gargoyle in (C1 touches C2, B1, D1, D2): it flies out over the top.
    add_unit(s, A, C::Troll, hex("C2"));
    add_unit(s, A, C::Troll, hex("B1"));
    CHECK(can(gargoyle, "C3"));
    CHECK(can(gargoyle, "C4"));
    CHECK_FALSE(can(gargoyle, "C5"));
    CHECK_FALSE(can(gargoyle, "C2"));

    // Contact pins a unit; an enemy merely nearby does not.
    BattleState t = empty_battle(Terrain::Plains);
    t.active = A;
    const int lion = add_unit(t, A, C::Lion, hex("D2"));
    add_unit(t, D, C::Ogre, hex("D4"));
    CHECK(reachable(t, lion) != 0);
    CHECK((reachable(t, lion) & (1u << hex("D3"))) != 0);  // may move adjacent
    add_unit(t, D, C::Ogre, hex("D3"));
    CHECK(reachable(t, lion) == 0);
}

TEST_CASE("movement: hazards") {
    const auto map = [](Terrain t) -> const Battleland& { return kBattlelands[static_cast<int>(t)]; };
    const auto find = [&](Terrain t, HexTerrain ht) {
        for (int h = 0; h < kBattleHexCount; ++h)
            if (map(t).terrain[h] == ht) return h;
        return -1;
    };
    // Something standing next to `target`, on plain ground.
    const auto beside = [&](Terrain t, int target, bool any_hexside = false) {
        for (int k = 0; k < 6; ++k) {
            const int n = kBattleHexNeighbor[static_cast<std::size_t>(target)][static_cast<std::size_t>(k)];
            if (n >= 0 && map(t).terrain[n] == HexTerrain::Plains &&
                (any_hexside || (map(t).side[n][(k + 3) % 6] == Hexside::None && map(t).side[target][k] == Hexside::None)))
                return n;
        }
        return -1;
    };
    const auto enters = [&](Terrain t, HexTerrain ht, C creature) {
        const int target = find(t, ht);
        const int from = beside(t, target, info(creature).flies);  // hexsides do not hinder flyers
        REQUIRE(target >= 0);
        REQUIRE(from >= 0);
        BattleState s = empty_battle(t);
        s.active = A;
        const int u = add_unit(s, A, creature, from);
        return (reachable(s, u) & (1u << target)) != 0;
    };

    CHECK_FALSE(enters(Terrain::Woods, HexTerrain::Tree, C::Centaur));
    CHECK_FALSE(enters(Terrain::Woods, HexTerrain::Tree, C::Gargoyle));  // flyers cannot land in trees
    CHECK(enters(Terrain::Marsh, HexTerrain::Bog, C::Ogre));             // native
    CHECK_FALSE(enters(Terrain::Marsh, HexTerrain::Bog, C::Centaur));
    CHECK_FALSE(enters(Terrain::Marsh, HexTerrain::Bog, C::Gargoyle));   // nor may it land there
    CHECK(enters(Terrain::Marsh, HexTerrain::Bog, C::Ranger));           // native flyer
    CHECK(enters(Terrain::Mountains, HexTerrain::Volcano, C::Dragon));
    CHECK_FALSE(enters(Terrain::Mountains, HexTerrain::Volcano, C::Angel));
    CHECK(enters(Terrain::Brush, HexTerrain::Brambles, C::Ogre));        // skill 2: just enough

    // Slowed: a hex that costs two is out of reach with one move left.
    const int bramble = find(Terrain::Brush, HexTerrain::Brambles);
    const int next = beside(Terrain::Brush, bramble);
    int two_away = -1;
    for (int k = 0; k < 6 && two_away < 0; ++k) {
        const int n = kBattleHexNeighbor[static_cast<std::size_t>(next)][static_cast<std::size_t>(k)];
        if (n >= 0 && n != bramble && map(Terrain::Brush).terrain[n] == HexTerrain::Plains &&
            hex_range(n, bramble) == 3)
            two_away = n;
    }
    REQUIRE(two_away >= 0);
    BattleState s = empty_battle(Terrain::Brush);
    s.active = A;
    const int ogre = add_unit(s, A, C::Ogre, two_away);          // skill 2, not native
    CHECK((reachable(s, ogre) & (1u << bramble)) == 0);
    BattleState s2 = empty_battle(Terrain::Brush);
    s2.active = A;
    const int native = add_unit(s2, A, C::Cyclops, two_away);
    CHECK((reachable(s2, native) & (1u << bramble)) != 0);
}

TEST_CASE("cliffs stop walkers, strikes and contact, but not flyers") {
    const Battleland& m = kBattlelands[static_cast<int>(Terrain::Desert)];
    int top = -1, base = -1;
    for (int h = 0; h < kBattleHexCount && top < 0; ++h)
        for (int k = 0; k < 6; ++k)
            if (m.side[h][k] == Hexside::Cliff) top = h, base = kBattleHexNeighbor[static_cast<std::size_t>(h)][static_cast<std::size_t>(k)];
    REQUIRE(top >= 0);
    BattleState s = empty_battle(Terrain::Desert);
    s.active = A;
    const int lion = add_unit(s, A, C::Lion, base);
    const int ogre = add_unit(s, D, C::Ogre, top);
    CHECK_FALSE(in_contact(s, lion, true));
    CHECK_FALSE(in_contact(s, ogre, true));
    CHECK(reachable(s, lion) != 0);  // not pinned
    s.phase = Phase::Strike;
    std::vector<Action> actions;
    legal_actions(s, actions);
    CHECK(actions.size() == 1);
    CHECK(actions[0].kind == Action::DoneStrikes);

    // Hemmed in by friends on every other side, a walker at the foot of the
    // cliff is stuck; a flyer goes straight up.
    for (C mover : {C::Lion, C::Griffon}) {
        BattleState t = empty_battle(Terrain::Desert);
        t.active = A;
        const int u = add_unit(t, A, mover, base);
        for (std::size_t k = 0; k < 6; ++k) {
            const int n = kBattleHexNeighbor[static_cast<std::size_t>(base)][k];
            if (n >= 0 && n != top) add_unit(t, A, C::Troll, n);
        }
        CHECK(((reachable(t, u) & (1u << top)) != 0) == info(mover).flies);
    }
}

// --- battle structure ------------------------------------------------------------

TEST_CASE("defender moves first; units enter on their own sides") {
    BattleSetup setup;
    setup.attacker = {C::Ogre};
    setup.defender = {C::Centaur};
    BattleState s = start_battle(setup);
    CHECK(to_act(s) == Actor::Defender);
    const std::uint32_t d = reachable(s, 1);
    CHECK((d & (1u << hex("D6"))) != 0);
    CHECK((d & (1u << hex("E5"))) != 0);
    CHECK((d & (1u << hex("F4"))) != 0);
    CHECK((d & (1u << hex("D3"))) != 0);  // skill 4: four hexes in
    CHECK((d & (1u << hex("D2"))) == 0);
    move(s, 1, "D6");
    pass(s);
    pass(s);
    pass(s);
    CHECK(to_act(s) == Actor::Attacker);
    const std::uint32_t a = reachable(s, 0);
    CHECK((a & (1u << hex("D1"))) != 0);
    CHECK((a & (1u << hex("A1"))) != 0);
    CHECK((a & (1u << hex("D2"))) != 0);
    CHECK((a & (1u << hex("D3"))) == 0);  // skill 2
}

TEST_CASE("tower: the defender deploys inside the walls") {
    BattleSetup setup;
    setup.terrain = Terrain::Tower;
    setup.attacker_side = EntrySide::Left;  // ignored: always from the bottom
    setup.attacker = {C::Ogre};
    setup.defender = {C::Centaur, C::Ogre};
    BattleState s = start_battle(setup);
    CHECK(s.attacker_side == EntrySide::Bottom);
    std::uint32_t expected = 0;
    for (int h : kTowerStartHexes) expected |= 1u << h;
    CHECK(reachable(s, 1) == expected);
    move(s, 1, "D4");
    CHECK(reachable(s, 1) == 0);
    CHECK(reachable(s, 2) == (expected & ~(1u << hex("D4"))));
}

TEST_CASE("units that do not enter in the first maneuver are eliminated") {
    BattleSetup setup;
    setup.attacker = {C::Ogre, C::Lion};
    setup.defender = {C::Centaur};
    BattleState s = start_battle(setup);
    move(s, 2, "D6");
    pass(s);  // defender maneuver
    pass(s);
    pass(s);
    pass(s);  // attacker brings nothing on
    CHECK(s.phase == Phase::Over);
    const BattleResult r = result(s);
    CHECK(r.attacker_eliminated);
    CHECK_FALSE(r.defender_eliminated);
    CHECK(r.defender_points == 12 + 15);
    CHECK(r.attacker_points == 0);
}

TEST_CASE("slow legions can be too big for their entry side") {
    // Desert, attacker from the bottom: the defender's three entry hexes
    // (D6, E5, F4) are all sand. A skill-2 non-native spends both moves
    // getting onto one, so only three such creatures ever make it on.
    BattleSetup setup;
    setup.terrain = Terrain::Desert;
    setup.attacker = {C::Lion};
    setup.defender = {C::Troll, C::Troll, C::Troll, C::Troll, C::Troll, C::Troll, C::Troll};
    setup.summon_angel = true;
    BattleState s = start_battle(setup);
    const std::uint32_t entry = (1u << hex("D6")) | (1u << hex("E5")) | (1u << hex("F4"));
    for (int u = 1; u <= 7; ++u) CHECK(reachable(s, u) == entry);
    move(s, 1, "D6");
    move(s, 2, "E5");
    move(s, 3, "F4");
    for (int u = 4; u <= 7; ++u) CHECK(reachable(s, u) == 0);
    CHECK_FALSE(offers(s, Action::Move));
    pass(s);
    int alive = 0;
    for (int u = 1; u <= 7; ++u) alive += s.units[u].alive;
    CHECK(alive == 3);
    // Creatures lost this way are not "slain in a strike phase": they do
    // not open the attacker's chance to summon...
    CHECK_FALSE(s.defender_lost_unit);
    // ...but they do score if the attacker goes on to win.
    for (int u = 1; u <= 3; ++u) s.units[u].hits = s.units[u].power;
    pass(s), pass(s);
    REQUIRE(s.phase == Phase::Over);
    CHECK(result(s).attacker_points == 7 * 16);

    // Sand natives walk straight in and leave room behind them.
    setup.defender.assign(7, C::Lion);
    BattleState lions = start_battle(setup);
    CHECK(std::popcount(reachable(lions, 1)) >= 7);

    // On open ground seven slow creatures fit.
    setup.terrain = Terrain::Plains;
    setup.defender.assign(7, C::Troll);
    BattleState plains = start_battle(setup);
    CHECK(std::popcount(reachable(plains, 1)) >= 7);
}

TEST_CASE("time loss after seven rounds: attacker eliminated, nobody scores") {
    BattleSetup setup;
    setup.attacker = {C::Ogre};
    setup.defender = {C::Centaur};
    BattleState s = start_battle(setup);
    move(s, 1, "D6");
    pass(s), pass(s), pass(s);
    move(s, 0, "D1");
    pass(s), pass(s), pass(s);
    for (int round = 2; round <= 7; ++round) {
        CHECK(s.round == round);
        REQUIRE(s.phase == Phase::Maneuver);
        for (int i = 0; i < 6; ++i) pass(s);
    }
    CHECK(s.phase == Phase::Over);
    const BattleResult r = result(s);
    CHECK(r.time_loss);
    CHECK(r.attacker_eliminated);
    CHECK_FALSE(r.defender_eliminated);
    CHECK(r.attacker_points == 0);
    CHECK(r.defender_points == 0);
}

TEST_CASE("strikes are simultaneous: the slain still strike back, then leave") {
    Board b(Terrain::Plains, "serpent:D3:A centaur:D4:D");
    strike(b.s, b["serpent"], b["centaur"], 3);
    CHECK(b.s.units[b["centaur"]].slain());
    CHECK_FALSE(offers(b.s, Action::Strike));  // nothing left alive to hit
    pass(b.s);
    REQUIRE(to_act(b.s) == Actor::Defender);
    CHECK_FALSE(offers(b.s, Action::DoneStrikes));  // the dead centaur must strike
    strike(b.s, b["centaur"], b["serpent"], 2);
    pass(b.s);
    CHECK(b.s.phase == Phase::Over);
    CHECK_FALSE(b.s.units[b["centaur"]].alive);
    CHECK(b.s.units[b["serpent"]].hits == 2);
    const BattleResult r = result(b.s);
    CHECK(r.defender_eliminated);
    CHECK(r.attacker_points == 12);
}

TEST_CASE("a titan's death ends the battle; its survivors are not scored") {
    BattleState s = empty_battle(Terrain::Plains);
    s.phase = Phase::Strike;
    s.active = A;
    const int serpent = add_unit(s, A, C::Serpent, hex("D3"));
    const int titan = add_unit(s, D, C::Titan, hex("D4"), 250);  // power 8
    add_unit(s, D, C::Colossus, hex("A1"));
    CHECK(s.units[titan].power == 8);
    strike(s, serpent, titan, 9);
    pass(s);
    strike(s, titan, serpent, 0);
    pass(s);
    CHECK(s.phase == Phase::Over);
    const BattleResult r = result(s);
    CHECK(r.defender_eliminated);
    CHECK(r.defender_titan_dead);
    CHECK_FALSE(r.attacker_eliminated);
    CHECK(r.attacker_points == 32);  // the titan only: 8 x 4
}

TEST_CASE("mutual elimination scores nothing") {
    Board b(Terrain::Plains, "centaur1:D3:A centaur2:D4:D");
    strike(b.s, b["centaur1"], b["centaur2"], 3);
    pass(b.s);
    strike(b.s, b["centaur2"], b["centaur1"], 3);
    pass(b.s);
    CHECK(b.s.phase == Phase::Over);
    const BattleResult r = result(b.s);
    CHECK(r.attacker_eliminated);
    CHECK(r.defender_eliminated);
    CHECK(r.attacker_points == 0);
    CHECK(r.defender_points == 0);
}

TEST_CASE("non-natives in drift take a hit at the start of each strike phase") {
    const Battleland& m = kBattlelands[static_cast<int>(Terrain::Tundra)];
    int drift = -1, other_drift = -1;
    for (int h = 0; h < kBattleHexCount; ++h)
        if (m.terrain[h] == HexTerrain::Drift) (drift < 0 ? drift : other_drift) = h;
    REQUIRE(other_drift >= 0);
    BattleState s = empty_battle(Terrain::Tundra);
    s.active = D;
    const int lion = add_unit(s, D, C::Lion, drift);
    const int troll = add_unit(s, A, C::Troll, other_drift);  // native
    pass(s);
    CHECK(s.units[lion].hits == 1);
    CHECK(s.units[troll].hits == 0);
}

TEST_CASE("reinforcement: defender's fourth maneuver only, once, if there is room") {
    BattleSetup setup;
    setup.attacker = {C::Ogre};
    setup.defender = {C::Centaur};
    setup.reinforcements = creature_bit(C::Centaur) | creature_bit(C::Lion);
    BattleState s = start_battle(setup);
    move(s, 1, "D6");
    pass(s), pass(s), pass(s);
    move(s, 0, "D1");
    pass(s), pass(s), pass(s);
    for (int round = 2; round <= 3; ++round) {
        CHECK_FALSE(offers(s, Action::Reinforce));
        for (int i = 0; i < 6; ++i) pass(s);
    }
    REQUIRE(s.round == 4);
    REQUIRE(to_act(s) == Actor::Defender);
    CHECK(offers(s, Action::Reinforce));
    CHECK_FALSE(is_legal(s, {Action::Reinforce, -1, static_cast<std::int8_t>(C::Lion)}));  // one Centaur alive musters no Lion, whatever the legion could at the start
    act(s, {Action::Reinforce, -1, static_cast<std::int8_t>(C::Centaur)});
    CHECK_FALSE(offers(s, Action::Reinforce));
    CHECK(s.unit_count == 3);
    CHECK(s.units[2].type == C::Centaur);
    CHECK((reachable(s, 2) & (1u << hex("E5"))) != 0);  // enters on the defender's side
    move(s, 2, "E5");
    for (int i = 0; i < 6; ++i) pass(s);
    CHECK(s.round == 5);
    CHECK_FALSE(offers(s, Action::Reinforce));
}

TEST_CASE("summoning: the attacker's first maneuver after a defender dies, and only then") {
    BattleSetup setup;
    setup.attacker = {C::Serpent};
    setup.defender = {C::Centaur, C::Ogre};
    setup.summon_angel = true;
    BattleState s = start_battle(setup);
    move(s, 1, "D3");
    move(s, 2, "F4");
    pass(s), pass(s), pass(s);
    CHECK_FALSE(offers(s, Action::Summon));  // nobody has died yet
    move(s, 0, "D2");
    pass(s);
    strike(s, 0, 1, 3);  // kills the centaur
    pass(s);
    strike(s, 1, 0, 0);
    pass(s);
    REQUIRE(s.round == 2);
    pass(s), pass(s), pass(s);  // defender's half
    REQUIRE(to_act(s) == Actor::Attacker);
    CHECK(offers(s, Action::Summon));
    act(s, {Action::Summon, -1, static_cast<std::int8_t>(C::Angel)});
    CHECK_FALSE(offers(s, Action::Summon));
    CHECK(s.units[3].type == C::Angel);
    CHECK((reachable(s, 3) & (1u << hex("D1"))) != 0);  // attacker's side
    move(s, 3, "D1");
    pass(s), pass(s), pass(s);
    pass(s), pass(s), pass(s);
    REQUIRE(to_act(s) == Actor::Attacker);
    CHECK_FALSE(offers(s, Action::Summon));
}

TEST_CASE("a reinforcement that is not brought on was never mustered") {
    BattleSetup setup;
    setup.attacker = {C::Ogre};
    setup.defender = {C::Centaur};
    setup.reinforcements = creature_bit(C::Centaur);
    BattleState s = start_battle(setup);
    move(s, 1, "D6");
    pass(s), pass(s), pass(s);
    move(s, 0, "D1");
    pass(s), pass(s), pass(s);
    for (int i = 0; i < 12; ++i) pass(s);
    REQUIRE(s.round == 4);
    act(s, {Action::Reinforce, -1, static_cast<std::int8_t>(C::Centaur)});
    CHECK(s.unit_count == 3);
    pass(s);  // ends the maneuver with the troll still off the board
    CHECK(s.unit_count == 2);
    CHECK_FALSE(s.reinforced);  // so the defender may still muster after winning
    CHECK(s.phase == Phase::Strike);
}

TEST_CASE("summoning: the chance is lost if not taken") {
    BattleSetup setup;
    setup.attacker = {C::Serpent};
    setup.defender = {C::Centaur, C::Ogre};
    setup.summon_archangel = true;
    BattleState s = start_battle(setup);
    move(s, 1, "D3");
    move(s, 2, "F4");
    pass(s), pass(s), pass(s);
    move(s, 0, "D2");
    pass(s);
    strike(s, 0, 1, 3);
    pass(s);
    strike(s, 1, 0, 0);
    pass(s);
    pass(s), pass(s), pass(s);
    CHECK(offers(s, Action::Summon));
    pass(s), pass(s), pass(s);  // declined
    pass(s), pass(s), pass(s);
    REQUIRE(to_act(s) == Actor::Attacker);
    CHECK_FALSE(offers(s, Action::Summon));
}

TEST_CASE("hit probabilities are a binomial distribution") {
    Board b(Terrain::Plains, "ogre:D4:A lion:D5:D");
    act(b.s, {Action::Strike, static_cast<std::int8_t>(b["ogre"]), static_cast<std::int8_t>(b["lion"]), 6, 5});
    std::vector<Action> outcomes;
    legal_actions(b.s, outcomes);
    REQUIRE(outcomes.size() == 7);
    double total = 0, mean = 0;
    for (const Action& a : outcomes) {
        total += probability(b.s, a);
        mean += a.target * probability(b.s, a);
    }
    CHECK(total == doctest::Approx(1.0));
    CHECK(mean == doctest::Approx(6 * 2.0 / 6));
    CHECK(probability(b.s, outcomes[0]) == doctest::Approx(std::pow(4.0 / 6, 6)));
}

// --- fuzzing ---------------------------------------------------------------------

namespace {

void check_invariants(const BattleState& s) {
    int on_board = 0;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        REQUIRE(u.hits <= u.power);
        if (u.hex >= 0) {
            REQUIRE(u.alive);
            REQUIRE(s.occupant[u.hex] == i);
            ++on_board;
        }
    }
    int occupied = 0;
    for (int h = 0; h < kBattleHexCount; ++h) {
        occupied += s.occupant[h] >= 0;
        if (s.occupant[h] >= 0) {
            const HexTerrain t = s.map().terrain[h];
            const CreatureInfo& c = info(s.units[s.occupant[h]].type);
            REQUIRE(t != HexTerrain::Tree);
            if (t == HexTerrain::Volcano || t == HexTerrain::Bog) REQUIRE((c.native & native_bit(t)) != 0);
        }
    }
    REQUIRE(occupied == on_board);
    REQUIRE(s.round >= 1);
    REQUIRE(s.round <= kBattleRounds);
}

BattleSetup random_setup(std::mt19937_64& rng) {
    const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    BattleSetup setup;
    setup.terrain = static_cast<Terrain>(pick(kTerrainCount));
    setup.attacker_side = static_cast<EntrySide>(1 + 2 * pick(3));
    const auto legion = [&](std::vector<C>& out) {
        if (pick(4) == 0) out.push_back(C::Titan);
        const int n = 1 + pick(kMaxLegion - static_cast<int>(out.size()));
        for (int i = 0; i < n; ++i) {
            C c = static_cast<C>(pick(kCreatureCount));
            if (c == C::Titan) c = C::Angel;
            out.push_back(c);
        }
    };
    legion(setup.attacker);
    legion(setup.defender);
    setup.attacker_score = pick(900);
    setup.defender_score = pick(900);
    setup.summon_angel = pick(2) == 0;
    setup.summon_archangel = pick(4) == 0;
    if (pick(2)) setup.reinforcements = creature_bit(static_cast<C>(pick(kCreatureCount))) | creature_bit(C::Ogre);
    setup.reinforcements &= ~creature_bit(C::Titan);
    return setup;
}

}  // namespace

TEST_CASE("random battles keep their invariants and always end") {
    std::mt19937_64 rng(12345);
    std::vector<Action> actions;
    int decided[4] = {};
    // BEHEMOTH_FUZZ_GAMES=1000000 for a soak run.
    const char* env = std::getenv("BEHEMOTH_FUZZ_GAMES");
    const long games = env ? std::atol(env) : 3000;
    for (long game = 0; game < games; ++game) {
        BattleState s = start_battle(random_setup(rng));
        const bool eager = game % 2;  // half the games bring every unit on first
        int steps = 0;
        while (s.phase != Phase::Over) {
            REQUIRE(++steps < 5000);
            legal_actions(s, actions);
            REQUIRE_FALSE(actions.empty());
            Action a = actions[rng() % actions.size()];
            if (to_act(s) == Actor::Chance) {
                double total = 0;
                for (const Action& x : actions) total += probability(s, x);
                REQUIRE(total == doctest::Approx(1.0));
            } else if (eager) {
                std::vector<Action> entering;
                for (const Action& x : actions)
                    if (x.kind == Action::Move && s.units[x.unit].hex < 0) entering.push_back(x);
                if (!entering.empty()) a = entering[rng() % entering.size()];
            }
            apply(s, a);
            check_invariants(s);
        }
        REQUIRE(to_act(s) == Actor::Nobody);
        legal_actions(s, actions);
        REQUIRE(actions.empty());
        const BattleResult r = result(s);
        REQUIRE((r.attacker_eliminated || r.defender_eliminated));
        if (r.attacker_eliminated && r.defender_eliminated) REQUIRE(r.attacker_points + r.defender_points == 0);
        ++decided[r.time_loss ? 3 : r.attacker_eliminated && r.defender_eliminated ? 2 : r.defender_eliminated ? 0 : 1];
    }
    // Every kind of ending should turn up.
    for (int n : decided) CHECK(n > 0);
}

TEST_CASE("line of fire in the Mountains: slopes, cliffs, height and the volcano") {
    // The map: D4 is the volcano (height 2, slopes on five sides, a cliff
    // towards C3); D3 and D5 are height 1, D2 height 0, D6 and B1 height 2.
    // Checked against Colossus (the same algorithm) and against a separate
    // reading of the rulebook's hazard chart over every pair of hexes.
    BattleState s = empty_battle(Terrain::Mountains);
    const auto h = [](const char* label) { return find_hex(label); };
    // Down two slopes from the top of the first: clear. And back up, the target atop the last.
    CHECK(!los_blocked(s, h("D4"), h("D2")));
    CHECK(!los_blocked(s, h("D2"), h("D4")));
    // Across the volcano's peak - three slopes, only one end atop one: blocked.
    CHECK(los_blocked(s, h("D6"), h("D3")));
    // Two slopes with neither end atop one: blocked (over the shoulder at D3).
    CHECK(los_blocked(s, h("D2"), h("C4")));
    // A cliff is crossed only from or to the hex atop it: here both ends are atop one.
    CHECK(!los_blocked(s, h("B1"), h("D4")));
    // From the foot of the volcano's cliff nothing is fired across it.
    CHECK(los_blocked(s, h("C3"), h("E4")));

    // A creature in the way blocks unless it is lower than both shooter and target.
    add_unit(s, Side::Defender, Creature::Lion, h("D5"));
    CHECK(!los_blocked(s, h("D4"), h("D6")));  // D5 is lower than both
    add_unit(s, Side::Defender, Creature::Lion, h("D3"));
    CHECK(los_blocked(s, h("D4"), h("D2")));   // D3 is higher than the target
    CHECK(los_blocked(s, h("D2"), h("D4")));

    // A Dragon in the volcano: two more dice, and shots at it need one more.
    BattleState t = empty_battle(Terrain::Mountains);
    const int dragon = add_unit(t, Side::Defender, Creature::Dragon, h("D4"));
    const int ranger = add_unit(t, Side::Attacker, Creature::Ranger, h("D2"));
    t.active = Side::Defender;
    CHECK(can_rangestrike(t, dragon, ranger));
    CHECK(strike_dice(t, dragon, ranger) == 9 / 2 + 2);
    CHECK(strike_number(t, dragon, ranger) == 4 - 3 + 4);
    CHECK(can_rangestrike(t, ranger, dragon));
    CHECK(strike_dice(t, ranger, dragon) == 4 / 2);
    CHECK(strike_number(t, ranger, dragon) == 4 - (4 - 1) + 3);
}

// --- line of fire against the rulebook, everywhere ------------------------------
//
// The engine's line of fire is Colossus' algorithm. What follows is a second,
// separate reading of the rulebook's hazard chart (11.7) and of 13.3, written
// from the text and sharing no code with the engine: the shot's path is found
// by walking the straight line between hex centres, and the chart's sentences
// are applied to the hexsides it crosses. The two must agree for every pair
// of hexes on every battleland but the Tower (walls have their own rules,
// tested elsewhere).
namespace {

struct Point {
    double x, y;
};

Point centre_of(int h) {
    const int c = kBattleHexXY[static_cast<std::size_t>(h)][0], r = kBattleHexXY[static_cast<std::size_t>(h)][1];
    return {c * 1.5, (r + 0.5 * (c & 1)) * std::sqrt(3.0)};
}

int hex_under(Point p) {
    int best = -1;
    double nearest = 1.01;
    for (int h = 0; h < kBattleHexCount; ++h) {
        const Point c = centre_of(h);
        const double d = std::hypot(c.x - p.x, c.y - p.y);
        if (d < nearest) nearest = d, best = h;
    }
    return best;
}

// The side of `a` that faces its neighbour `b`: 0 north, then clockwise.
int side_facing(int a, int b) {
    const Point p = centre_of(a), q = centre_of(b);
    double degrees = std::atan2(q.x - p.x, -(q.y - p.y)) * 180 / 3.14159265358979323846;
    if (degrees < 0) degrees += 360;
    return static_cast<int>(std::lround(degrees / 60)) % 6;
}

// The hexes the line passes through; `nudge` picks a side where it runs along a hexside (13.3).
std::vector<int> straight_path(int from, int to, double nudge) {
    const Point a = centre_of(from), b = centre_of(to);
    const double length = std::hypot(b.x - a.x, b.y - a.y);
    const double nx = -(b.y - a.y) / length, ny = (b.x - a.x) / length;
    std::vector<int> hexes = {from};
    for (int i = 1; i < 400; ++i) {
        const double t = i / 400.0;
        const int h = hex_under({a.x + (b.x - a.x) * t + nx * nudge, a.y + (b.y - a.y) * t + ny * nudge});
        if (h >= 0 && h != hexes.back()) hexes.push_back(h);
    }
    if (hexes.back() != to) hexes.push_back(to);
    return hexes;
}

// The hazard chart, for a path with nobody on it.
bool chart_blocks(const Battleland& m, const std::vector<int>& path) {
    const int shooter = path.front(), target = path.back();
    int slopes = 0, cliffs = 0, dunes = 0;
    bool s_slope = false, t_slope = false, s_steep = false, t_steep = false, s_dune = false, t_dune = false, stray = false;
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        if (hex_range(path[i], path[i + 1]) != 2) return true;                      // off the board
        if (i > 0 && m.terrain[path[i]] == HexTerrain::Tree) return true;           // "may not pass through a Tree hex"
        for (int pass = 0; pass < 2; ++pass) {  // a hexside belongs to the hex atop it
            const int high = path[i + static_cast<std::size_t>(pass)], low = path[i + 1 - static_cast<std::size_t>(pass)];
            const Hexside h = m.side[high][side_facing(high, low)];
            if (h == Hexside::None) continue;
            if (h == Hexside::Slope) {
                ++slopes;
                s_slope |= high == shooter, t_slope |= high == target;
            } else {  // Cliff: "only if the rangestriker is atop that Cliff ... (and vice versa)"; Dune: "only if the
                      // rangestriker or target occupies the hex to which the Dune is connected"
                ++(h == Hexside::Cliff ? cliffs : dunes);
                if (high == shooter) s_steep = true, s_dune |= h == Hexside::Dune;
                else if (high == target) t_steep = true, t_dune |= h == Hexside::Dune;
                else stray = true;
            }
        }
    }
    if (stray || cliffs + dunes > 2) return true;
    if (cliffs + dunes == 2) return !(s_steep && t_steep);  // two Dunes, or a Cliff and a Dune: one at each end
    if (cliffs == 1) return false;                           // "before or after any number of Slopes"
    const int crossed = slopes + dunes;
    const bool s_atop = s_slope || s_dune, t_atop = t_slope || t_dune;
    if (crossed == 0) return false;
    if (crossed <= 2) return !(s_atop || t_atop);            // "one or two Slopes only if the hex ... is occupied by either"
    // "three slopes if the rangestriker or the target is directly atop the third": read as Colossus reads it,
    // both ends atop one. The looser reading (either end) lets shots through the Mountains' volcano peak.
    if (crossed == 3) return !(s_atop && t_atop);
    return true;
}

}  // namespace

TEST_CASE("line of fire agrees with the hazard chart for every pair of hexes on every battleland") {
    int pairs = 0;
    for (int ti = 0; ti < kTerrainCount; ++ti) {
        const auto terrain = static_cast<Terrain>(ti);
        if (terrain == Terrain::Tower) continue;
        const BattleState s = empty_battle(terrain);
        const Battleland& m = s.map();
        for (int from = 0; from < kBattleHexCount; ++from)
            for (int to = 0; to < kBattleHexCount; ++to) {
                const int range = hex_range(from, to);
                if (range < 3 || range > 4 || m.terrain[from] == HexTerrain::Tree || m.terrain[to] == HexTerrain::Tree) continue;
                CAPTURE(kTerrainName[static_cast<std::size_t>(ti)]);
                CAPTURE(kBattleHexLabel[static_cast<std::size_t>(from)]);
                CAPTURE(kBattleHexLabel[static_cast<std::size_t>(to)]);
                // Along a hexside the shooter chooses the path: blocked only if both are.
                const bool chart = chart_blocks(m, straight_path(from, to, 0.05)) && chart_blocks(m, straight_path(from, to, -0.05));
                CHECK(los_blocked(s, from, to) == chart);
                ++pairs;
            }
    }
    CHECK(pairs > 3000);
}

TEST_CASE("a creature in the way blocks a shot unless it is lower than both ends or at the foot of an end's cliff") {
    // Every shot of range 3 with a single path, on every battleland, with a creature put in the hex between.
    int shots = 0, let_through = 0;
    for (int ti = 0; ti < kTerrainCount; ++ti) {
        const auto terrain = static_cast<Terrain>(ti);
        if (terrain == Terrain::Tower) continue;
        const BattleState clear = empty_battle(terrain);
        const Battleland& m = clear.map();
        for (int from = 0; from < kBattleHexCount; ++from)
            for (int to = 0; to < kBattleHexCount; ++to) {
                if (hex_range(from, to) != 3 || los_blocked(clear, from, to)) continue;
                const std::vector<int> path = straight_path(from, to, 0.05);
                if (path != straight_path(from, to, -0.05) || path.size() != 3) continue;
                const int between = path[1];
                if (m.terrain[between] == HexTerrain::Tree || m.terrain[between] == HexTerrain::Volcano) continue;
                BattleState s = clear;
                add_unit(s, Side::Defender, Creature::Ogre, between);
                const bool lower = m.elevation[between] < std::min(m.elevation[from], m.elevation[to]);
                const bool foot = m.side[from][side_facing(from, between)] == Hexside::Cliff || m.side[to][side_facing(to, between)] == Hexside::Cliff;
                CAPTURE(kTerrainName[static_cast<std::size_t>(ti)]);
                CAPTURE(kBattleHexLabel[static_cast<std::size_t>(from)]);
                CAPTURE(kBattleHexLabel[static_cast<std::size_t>(to)]);
                CHECK(los_blocked(s, from, to) == !(lower || foot));
                ++shots;
                let_through += lower || foot;
            }
    }
    CHECK(shots > 500);
    CHECK(let_through > 10);  // the exceptions do occur
}
