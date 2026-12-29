// The whole game (RULES.md sections 2-7 and 9).
#include <sstream>
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdlib>
#include <random>

#include "engine/game.h"
#include "engine/state_text.h"
#include "ai/legion_info.h"
#include "ai/master_ai.h"

using namespace bh;

namespace {

using C = Creature;
using Rng = std::mt19937_64;

std::size_t at(C c) { return static_cast<std::size_t>(c); }

bool has(const std::vector<GameAction>& actions, GameAction::Kind kind) {
    return std::any_of(actions.begin(), actions.end(), [&](const GameAction& a) { return a.kind == kind; });
}

GameAction first(const GameState& s, GameAction::Kind kind) {
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    const auto it = std::find_if(actions.begin(), actions.end(), [&](const GameAction& a) { return a.kind == kind; });
    REQUIRE(it != actions.end());
    return *it;  // NOLINT
}

// A game past setup, with player 0 (Tower 600) to roll.
GameState started(int players = 3) {
    std::vector<int> towers;
    for (int p = 0; p < players; ++p) towers.push_back(100 * (p + 1));
    GameState s = new_game(towers);
    while (s.stage == Stage::Setup) apply(s, first(s, GameAction::InitialSplit));
    return s;
}

// Puts a legion on the board, outside the rules.
int place(GameState& s, int owner, int label, std::initializer_list<C> creatures) {
    for (int i = 0; i < kMaxLegions; ++i) {
        if (s.legions[i].owner >= 0) continue;
        Legion& l = s.legions[i];
        l = Legion{};
        l.owner = static_cast<std::int8_t>(owner);
        l.land = l.start_land = static_cast<std::uint8_t>(find_land(label));
        for (C c : creatures) ++l.creatures[at(c)], --s.stock[at(c)];
        --s.players[owner].markers;
        return i;
    }
    return -1;
}

void clear_board(GameState& s) {
    for (Legion& l : s.legions) l = Legion{};
    s.stock = full_stock();
    for (int p = 0; p < s.player_count; ++p) s.players[p].markers = kMarkersEach;
}

void check_invariants(const GameState& s) {
    Counts on_board{};
    int markers = 0;
    for (int p = 0; p < s.player_count; ++p) markers += s.players[p].markers;
    for (const Legion& l : s.legions) {
        if (l.owner < 0) continue;
        ++markers;
        REQUIRE(s.players[l.owner].alive);
        REQUIRE(l.height() >= 1);
        REQUIRE(l.height() <= kMaxLegion);
        for (int c = 0; c < kCreatureCount; ++c) on_board[static_cast<std::size_t>(c)] = static_cast<std::uint8_t>(on_board[static_cast<std::size_t>(c)] + l.creatures[static_cast<std::size_t>(c)]);
    }
    REQUIRE(markers <= kMarkersEach * s.player_count);
    if (s.stage == Stage::Battle) return;  // arrivals are booked when the battle ends
    for (int c = 0; c < kCreatureCount; ++c) {
        const CreatureInfo& info = kCreatures[static_cast<std::size_t>(c)];
        const int total = on_board[static_cast<std::size_t>(c)] + s.stock[static_cast<std::size_t>(c)];
        const bool immortal = (info.lord || info.demilord) && c != static_cast<int>(C::Titan);
        if (immortal) REQUIRE(total == info.count);
        else REQUIRE(total <= info.count);
    }
}

}  // namespace

TEST_CASE("every way into an enemy's land is by an attacker's entry side") {
    for (int from = 0; from < kLandCount; ++from)
        for (int roll = 1; roll <= 6; ++roll) {
            LandMask all;
            all.set();
            const Moves m = legion_moves(from, roll, all, {});
            for (std::size_t d = 0; d < kLands.size(); ++d) {
                CHECK((m.sides[d] & 0b010101) == 0);
                if (kLands[d].terrain == Terrain::Tower) CHECK((m.sides[d] & ~0b001000) == 0);
            }
        }
}

TEST_CASE("setup: two legions of four each, a lord in both, highest tower first") {
    const GameState s = started(3);
    CHECK(s.stage == Stage::Roll);
    CHECK(s.mover == 0);
    CHECK(kLands[s.players[0].tower].label == 300);
    int legions = 0;
    for (const Legion& l : s.legions) {
        if (l.owner < 0) continue;
        ++legions;
        CHECK(l.height() == 4);
        CHECK(l.count(C::Titan) + l.count(C::Angel) == 1);
    }
    CHECK(legions == 6);
    CHECK(s.players[0].markers == 10);
    check_invariants(s);
}

TEST_CASE("first turn: no split, one mulligan, something must move") {
    GameState s = started(3);
    apply(s, {GameAction::Roll, -1, -1, 2});
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    CHECK(has(actions, GameAction::Mulligan));
    CHECK(has(actions, GameAction::Move));
    CHECK(!has(actions, GameAction::DoneMoving));
    apply(s, first(s, GameAction::Mulligan));
    CHECK(s.stage == Stage::Roll);
    apply(s, {GameAction::Roll, -1, -1, 3});
    legal_actions(s, actions);
    CHECK(!has(actions, GameAction::Mulligan));
    apply(s, first(s, GameAction::Move));
    legal_actions(s, actions);
    CHECK(has(actions, GameAction::DoneMoving));
    apply(s, first(s, GameAction::DoneMoving));
    CHECK(s.stage == Stage::Muster);
    // The legion that moved may muster; the one that stayed may not.
    legal_actions(s, actions);
    for (const GameAction& a : actions)
        if (a.kind == GameAction::Muster) CHECK(s.legions[a.legion].moved);
    apply(s, first(s, GameAction::DoneMustering));
    CHECK(s.mover == 1);
    CHECK(s.stage == Stage::Roll);  // player 1's first turn: no split either
}

TEST_CASE("split legions must separate if they can, and rejoin if they do not") {
    GameState s = started(2);
    clear_board(s);
    s.players[0].turns = 1;
    const int big = place(s, 0, 1, {C::Titan, C::Ogre, C::Ogre, C::Centaur, C::Centaur, C::Lion, C::Lion});
    place(s, 1, 120, {C::Angel, C::Ogre});
    s.stage = Stage::Split;
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    CHECK(has(actions, GameAction::Split));
    for (const GameAction& a : actions)
        if (a.kind == GameAction::Split) CHECK((a.part_size == 2 || a.part_size == 3));
    apply(s, first(s, GameAction::Split));
    CHECK(s.players[0].markers == 10);
    apply(s, {GameAction::DoneSplitting});
    apply(s, {GameAction::Roll, -1, -1, 1});
    legal_actions(s, actions);
    CHECK(!has(actions, GameAction::DoneMoving));
    apply(s, first(s, GameAction::Move));
    legal_actions(s, actions);
    CHECK(has(actions, GameAction::DoneMoving));
    // The other half may not follow to the same land.
    for (const GameAction& a : actions)
        if (a.kind == GameAction::Move) CHECK(legion_at(s, a.land, 0) < 0);
    apply(s, {GameAction::DoneMoving});
    CHECK(s.legions[big].height() < 7);

    SUBCASE("a three-way split where one part moved leaves two legions") {
        GameState t = started(2);
        clear_board(t);
        t.players[0].turns = 1;
        place(t, 0, 1, {C::Titan, C::Ogre, C::Ogre, C::Centaur, C::Centaur, C::Lion, C::Lion});
        place(t, 1, 120, {C::Angel, C::Ogre});
        t.stage = Stage::Split;
        apply(t, first(t, GameAction::Split));
        apply(t, first(t, GameAction::Split));
        CHECK(t.players[0].markers == 9);
        apply(t, {GameAction::DoneSplitting});
        apply(t, {GameAction::Roll, -1, -1, 1});
        apply(t, first(t, GameAction::Move));
        apply(t, {GameAction::DoneMoving});
        CHECK(t.players[0].markers == 10);
        check_invariants(t);
    }
}

TEST_CASE("fleeing gives half points") {
    GameState s = started(2);
    clear_board(s);
    const int a = place(s, 0, 1, {C::Titan, C::Troll, C::Troll});
    place(s, 1, 2, {C::Ogre, C::Ogre, C::Centaur});  // worth 36
    place(s, 1, 120, {C::Titan});
    s.stage = Stage::Move;
    s.roll = 1;
    GameAction attack{GameAction::Move, static_cast<std::int8_t>(a), static_cast<std::int8_t>(find_land(2))};
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    const auto it = std::find_if(actions.begin(), actions.end(), [&](const GameAction& m) { return m.kind == GameAction::Move && m.land == attack.land; });
    REQUIRE(it != actions.end());
    CHECK(it->value % 2 == 1);
    apply(s, *it);
    apply(s, {GameAction::DoneMoving});
    CHECK(s.stage == Stage::PickEngagement);
    apply(s, first(s, GameAction::Engage));
    CHECK(s.stage == Stage::Flee);
    CHECK(to_act(s) == 1);
    apply(s, {GameAction::Flee});
    CHECK(s.players[0].score == 18);
    CHECK(s.stage == Stage::Muster);
    CHECK(enemy_at(s, find_land(2), 0) < 0);
    check_invariants(s);
}

TEST_CASE("no legion with a lord may flee: Titan, Angel or Archangel, alone or in company") {
    for (const std::vector<C>& defender : {std::vector<C>{C::Titan}, {C::Angel}, {C::Archangel, C::Ogre}, {C::Angel, C::Ogre, C::Ogre}, {C::Ogre, C::Ogre}}) {
        GameState s = started(3);
        clear_board(s);
        const int a = place(s, 0, 1, {C::Titan, C::Troll, C::Troll});
        const int d = place(s, 1, 2, {});
        for (C c : defender) ++s.legions[d].creatures[static_cast<std::size_t>(c)];
        place(s, 1, 121, {C::Titan, C::Lion});
        place(s, 2, 125, {C::Titan});
        s.legions[a].land = s.legions[d].land;
        s.legions[a].moved = true;
        s.legions[a].entry_side = 3;
        s.stage = Stage::PickEngagement;
        apply(s, first(s, GameAction::Engage));
        const bool lord = defender.front() != C::Ogre;
        CHECK((s.stage == Stage::Flee) == !lord);
        // Nor is fleeing on offer at any later step of the engagement.
        while (s.stage == Stage::Flee || s.stage == Stage::AttackerConcede || s.stage == Stage::DefenderConcede) {
            std::vector<GameAction> actions;
            legal_actions(s, actions);
            const bool offered = std::any_of(actions.begin(), actions.end(), [](const GameAction& x) { return x.kind == GameAction::Flee; });
            CHECK(offered == (s.stage == Stage::Flee && !lord));
            apply(s, {GameAction::Fight});
        }
        CHECK(s.stage == Stage::Battle);
    }
}

TEST_CASE("conceding: full points, an angel per hundred, and the Titan's concession ends the player") {
    GameState s = started(3);
    clear_board(s);
    const int a = place(s, 0, 1, {C::Titan, C::Troll, C::Troll});
    const int d = place(s, 1, 2, {C::Titan, C::Colossus, C::Colossus, C::Serpent});  // 24 + 80 + 36 = 140
    place(s, 1, 121, {C::Angel, C::Lion, C::Lion});                                  // 54, half of it to the slayer
    place(s, 2, 125, {C::Titan});
    s.legions[a].land = s.legions[d].land;
    s.legions[a].moved = true;
    s.legions[a].entry_side = 3;
    s.stage = Stage::PickEngagement;
    apply(s, first(s, GameAction::Engage));
    CHECK(s.stage == Stage::AttackerConcede);  // a Titan cannot flee
    apply(s, {GameAction::Fight});
    CHECK(to_act(s) == 1);
    apply(s, {GameAction::Concede});
    CHECK(s.stage == Stage::Acquire);
    CHECK(s.players[0].score == 140);
    apply(s, first(s, GameAction::Acquire));
    CHECK(s.legions[a].count(C::Angel) == 1);
    CHECK(!s.players[1].alive);
    CHECK(s.players[0].score == 140 + 27);
    CHECK(s.players[0].markers == kMarkersEach - 1 + kMarkersEach);
    CHECK(s.stage == Stage::Muster);
    check_invariants(s);
}

TEST_CASE("conceding: an attacker that concedes before the battle leaves the defender no reinforcement (rule 14.2)") {
    GameState s = started(3);
    clear_board(s);
    place(s, 0, 1, {C::Titan});
    place(s, 1, 2, {C::Titan});
    place(s, 2, 125, {C::Titan});
    const int a = place(s, 0, 121, {C::Gargoyle});
    const int d = place(s, 1, 140, {C::Ogre, C::Ogre});  // Marsh: two Ogres muster a Troll
    s.legions[a].land = s.legions[d].land;
    s.legions[a].moved = true;
    s.legions[a].entry_side = 3;
    s.stage = Stage::PickEngagement;
    apply(s, first(s, GameAction::Engage));
    CHECK(s.stage == Stage::Flee);
    apply(s, {GameAction::Fight});
    CHECK(s.stage == Stage::AttackerConcede);
    apply(s, {GameAction::Concede});
    CHECK(s.stage != Stage::Reinforce);
    CHECK(s.legions[d].height() == 2);
    check_invariants(s);
}

TEST_CASE("a battle inside the game: survivors, points and the summoned angel are booked") {
    GameState s = started(2);
    clear_board(s);
    const int a = place(s, 0, 1, {C::Titan, C::Serpent, C::Serpent, C::Colossus, C::Colossus});
    const int donor = place(s, 0, 30, {C::Angel, C::Ogre});
    const int d = place(s, 1, 2, {C::Angel, C::Ogre});
    place(s, 1, 120, {C::Titan});
    s.legions[a].land = s.legions[d].land;
    s.legions[a].moved = true;
    s.legions[a].entry_side = 3;
    s.stage = Stage::PickEngagement;
    apply(s, first(s, GameAction::Engage));
    apply(s, {GameAction::Fight});
    apply(s, {GameAction::Fight});
    REQUIRE(s.stage == Stage::Battle);
    Rng rng(5);
    std::vector<GameAction> actions;
    bool summoned = false;
    while (s.stage == Stage::Battle) {
        legal_actions(s, actions);
        // Bring everything on, summon when offered, otherwise anything.
        GameAction pick = actions[rng() % actions.size()];
        for (const GameAction& x : actions) {
            if (x.battle.kind == Action::Summon) pick = x, summoned = true;
        }
        if (pick.battle.kind != Action::Summon)
            for (const GameAction& x : actions)
                if (x.battle.kind == Action::Move && s.battle.units[x.battle.unit].hex < 0) pick = x;
        apply(s, pick);
        check_invariants(s);
    }
    CHECK(s.stage != Stage::Over);
    if (s.legions[a].owner == 0 && enemy_at(s, s.legions[a].land, 0) < 0) {
        CHECK(s.players[0].score == 36);  // an Angel and an Ogre
        if (summoned && s.summoned) CHECK(s.legions[donor].count(C::Angel) == 0);
    }
    check_invariants(s);
}

TEST_CASE("a defender seven high may still be reinforced once it has lost a creature") {
    GameState s = started(2);
    clear_board(s);
    const int a = place(s, 0, 1, {C::Titan, C::Serpent});
    const int d = place(s, 1, 2, {C::Angel, C::Cyclops, C::Cyclops, C::Ogre, C::Ogre, C::Troll, C::Troll});
    s.legions[d].land = s.legions[d].start_land = static_cast<std::uint8_t>(find_land(106));  // Brush
    CHECK((battle_setup(s, a, d, EntrySide::Bottom).reinforcements & creature_bit(C::Cyclops)) != 0);
    s.legions[d].mustered = true;
    CHECK(battle_setup(s, a, d, EntrySide::Bottom).reinforcements == 0);
}

TEST_CASE("random games keep their books straight") {
    const char* env = std::getenv("BEHEMOTH_FUZZ_GAMES");
    const int games = env ? std::atoi(env) : 20;
    int finished = 0;
    for (int g = 0; g < games; ++g) {
        Rng rng(static_cast<std::uint64_t>(g) + 1);
        std::vector<int> towers = {100, 200, 300, 400, 500, 600};
        towers.resize(2 + static_cast<std::size_t>(g) % 5);
        GameState s = new_game(towers);
        std::vector<GameAction> actions;
        for (long step = 0; s.stage != Stage::Over && s.turn < 400; ++step) {
            legal_actions(s, actions);
            REQUIRE(!actions.empty());
            REQUIRE(to_act(s) != kNobody);
            GameAction pick = actions[rng() % actions.size()];
            // Random players that at least turn up for their battles.
            if (s.stage == Stage::Battle)
                for (const GameAction& x : actions)
                    if (x.battle.kind == Action::Move && s.battle.units[x.battle.unit].hex < 0) pick = x;
            if (pick.kind == GameAction::Concede) pick = actions.front();
            const Stage before = s.stage;
            apply(s, pick);
            // Half the battles are settled the way a simulation does it: one
            // side wiped out, the other losing whatever it loses.
            if (before != Stage::Battle && s.stage == Stage::Battle && rng() % 2) {
                const Side loser = rng() % 2 ? Side::Attacker : Side::Defender;
                for (int i = 0; i < s.battle.unit_count; ++i)
                    if (s.battle.units[i].side == loser || rng() % 3 == 0) s.battle.units[i].alive = false;
                end_battle(s, false);
            }
            CAPTURE(static_cast<int>(before));
            CAPTURE(static_cast<int>(pick.kind));
            CAPTURE(static_cast<int>(s.stage));
            CAPTURE(g);
            if (s.stage != Stage::Battle || step % 16 == 0) check_invariants(s);
        }
        finished += s.stage == Stage::Over;
        if (s.stage == Stage::Over) {
            int alive = 0;
            for (int p = 0; p < s.player_count; ++p) alive += s.players[p].alive;
            CHECK(alive <= 1);
            CHECK((alive == 1) == (s.winner >= 0));
        }
    }
    MESSAGE("random games finished within 400 turns: " << finished << " of " << games);
}

TEST_CASE("a game written as text reads back as the same game") {
    // A copy read back from text every 37 steps is played alongside the game: it must
    // offer the same actions and stay the same game, at every stage, battles included.
    for (int g = 0; g < 12; ++g) {
        Rng rng(static_cast<std::uint64_t>(g) + 77);
        std::vector<int> towers = {100, 200, 300, 400, 500, 600};
        towers.resize(2 + static_cast<std::size_t>(g) % 5);
        GameState s = new_game(towers), copy = s;
        std::vector<GameAction> actions, others;
        for (long step = 0; s.stage != Stage::Over && s.turn < 150; ++step) {
            const std::string text = to_text(s);
            CAPTURE(text);
            GameState read;
            REQUIRE(from_text(text, read) == "");
            REQUIRE(to_text(read) == text);
            if (step % 37 == 0) copy = read;
            REQUIRE(to_text(copy) == text);
            legal_actions(s, actions);
            legal_actions(copy, others);
            REQUIRE(actions == others);
            REQUIRE(to_act(s) == to_act(copy));
            GameAction pick = actions[rng() % actions.size()];
            if (s.stage == Stage::Battle)
                for (const GameAction& x : actions)
                    if (x.battle.kind == Action::Move && s.battle.units[x.battle.unit].hex < 0) pick = x;
            if (pick.kind == GameAction::Concede) pick = actions.front();
            apply(s, pick);
            apply(copy, pick);
        }
    }
}

TEST_CASE("a game written by hand: what is left out follows from the rest, and mistakes are named") {
    GameState s;
    REQUIRE(from_text("behemoth 1\n# a scenario\ngame turn=21 stage=Move mover=Green roll=3\n"
                      "player Red tower=600 score=24\nplayer Blue tower=400\nplayer Green tower=200\n"
                      "legion Red 100: Titan Ogre Ogre\nlegion Blue 142: Titan Ogre Ogre Troll Troll\nlegion Green 3: Titan Ogre Ogre Troll\n", s) == "");
    CHECK(s.player_count == 3);
    CHECK(s.players[0].score == 24);
    CHECK(s.players[2].markers == kMarkersEach - 1);
    CHECK(s.players[2].turns == 6);  // Green has moved six times before turn 21
    CHECK(s.stock[static_cast<std::size_t>(C::Ogre)] == full_stock()[static_cast<std::size_t>(C::Ogre)] - 6);
    CHECK(s.legions[2].count(C::Troll) == 1);
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    CHECK(!actions.empty());
    check_invariants(s);
    CHECK(from_text("behemoth 1\nplayer Red tower=600\nplayer Blue tower=400\nlegion Red 100: Titan Ogr\n", s).find("line 4") != std::string::npos);
    CHECK(from_text("behemoth 1\nplayer Red tower=7\n", s).find("not a Tower") != std::string::npos);
    CHECK(from_text("behemoth 1\nplayer Red tower=600\n", s).find("two players") != std::string::npos);
    CHECK(from_text("game turn=3\n", s).find("behemoth 1") != std::string::npos);
    CHECK(from_text("behemoth 1\nplayer Red tower=600\nplayer Blue tower=400\nlegion Red 999: Titan\n", s).find("not a land") != std::string::npos);
}

TEST_CASE("a game record plays over to the same position") {
    std::mt19937_64 rng(11);
    GameState s = new_game({600, 400, 200});
    const std::string start = to_text(s);
    std::vector<std::string> moves;
    std::vector<GameAction> actions;
    for (int i = 0; i < 3000 && s.stage != Stage::Over; ++i) {  // any legal action, the dice likewise
        legal_actions(s, actions);
        const std::size_t k = rng() % actions.size();
        const GameAction a = actions[k];
        moves.push_back(action_lines(s, actions)[k]);
        apply(s, a);
    }
    std::string start_read;
    std::vector<std::string> read;
    bool seen = true;
    const std::string file = to_text(s) + record_text(start, moves, false) + "humans none\nlog\nrecord\n";
    REQUIRE(read_record(file, start_read, read, seen));
    CHECK((start_read == start && read.size() == moves.size() && !seen));
    GameState again, end;
    REQUIRE(from_text(start_read, again) == "");
    for (const std::string& line : read) {
        GameAction a;
        CAPTURE(line);
        REQUIRE(find_action(again, line, a));
        apply(again, a);
    }
    CHECK(to_text(again) == to_text(s));
    // A game loaded and saved again: the lines as read carry their numbers and must not get a second one; a file
    // written that way before the fix ("1. 1. Red: ...") reads back as the same moves.
    CHECK(record_text(start, read, false) == record_text(start, moves, false));
    std::string doubled = "record\n" + start + "moves\n";
    for (std::size_t i = 0; i < read.size(); ++i) doubled += std::to_string(i + 1) + ". " + read[i] + "\n";
    std::vector<std::string> mended;
    REQUIRE(read_record(doubled + "end record\n", start_read, mended, seen));
    CHECK(mended == read);
    REQUIRE(from_text(file, end) == "");  // the record is passed over when the position is read
    CHECK(to_text(end) == to_text(s));
}

TEST_CASE("a player takes the others' unseen lords to be in their tallest legions") {
    // A game from the GUI, by its record, to Green's move in turn 12. Red has split a pair off each of
    // its legions; Green has seen neither lord. They are in the six and the five, not in the pairs.
    const char* moves = R"(
Red: Titan with Centaur Centaur Gargoyle
Blue: Titan with Centaur Centaur Gargoyle
Green: Titan with Centaur Centaur Gargoyle
dice: Roll 2
Red: Mulligan: roll again
dice: Roll 3
Red 600 (Centaur Centaur Gargoyle Titan): Move to 134
Red 600 (Angel Gargoyle Ogre Ogre): Move to 36
Red: Done moving
Red: Muster a Troll in 36
Red: Muster a Gargoyle in 134
Red: Done mustering
dice: Roll 4
Blue 300 (Centaur Centaur Gargoyle Titan): Move to 20
Blue 300 (Angel Gargoyle Ogre Ogre): Move to 112
Blue: Done moving
Blue: Muster a Troll in 112
Blue: Muster a Lion in 20
Blue: Done mustering
dice: Roll 1
Green 200 (Angel Gargoyle Ogre Ogre): Move to 108
Green 200 (Centaur Centaur Gargoyle Titan): Move to 6
Green: Done moving
Green: Muster a Troll in 108
Green: Muster a Lion in 6
Green: Done mustering
Red: Done splitting
dice: Roll 6
Red 134 (Centaur Centaur Gargoyle Gargoyle Titan): Move to 38
Red 36 (Angel Gargoyle Ogre Ogre Troll): Move to 42
Red: Done moving
Red: Muster a Cyclops in 38
Red: Muster a Troll in 42
Red: Done mustering
Blue: Done splitting
dice: Roll 2
Blue 20 (Centaur Centaur Gargoyle Lion Titan): Move to 24
Blue 112 (Angel Gargoyle Ogre Ogre Troll): Move to 110
Blue: Done moving
Blue: Muster a Gargoyle in 24
Blue: Done mustering
Green: Done splitting
dice: Roll 1
Green 6 (Centaur Centaur Gargoyle Lion Titan): Move to 200
Green: Done moving
Green: Muster a Warlock in 200
Green: Done mustering
Red: Done splitting
dice: Roll 6
Red 38 (Centaur Centaur Cyclops Gargoyle Gargoyle Titan): Move to 38
Red 42 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 42
Red: Done moving
Red: Muster a Cyclops in 38
Red: Muster a Troll in 42
Red: Done mustering
Blue: Done splitting
dice: Roll 4
Blue 110 (Angel Gargoyle Ogre Ogre Troll): Move to 14
Blue 24 (Centaur Centaur Gargoyle Gargoyle Lion Titan): Move to 120
Blue: Done moving
Blue: Muster a Cyclops in 120
Blue: Muster a Troll in 14
Blue: Done mustering
Green: Done splitting
dice: Roll 3
Green 200 (Centaur Centaur Gargoyle Lion Titan Warlock): Move to 106
Green: Done moving
Green: Muster a Gargoyle in 106
Green: Done mustering
Red 42 (Angel Gargoyle Ogre Ogre Troll Troll Troll): Split off Ogre Ogre
Red 38 (Centaur Centaur Cyclops Cyclops Gargoyle Gargoyle Titan): Split off Gargoyle Gargoyle
Red: Done splitting
dice: Roll 6
Red 38 (Gargoyle Gargoyle): Move to 132
Red 42 (Angel Gargoyle Troll Troll Troll): Move to 6
Red 38 (Centaur Centaur Cyclops Cyclops Titan): Move to 38
Red: Done moving
Red: Muster a Gorgon in 38
Red: Done mustering
Blue 120 (Centaur Centaur Cyclops Gargoyle Gargoyle Lion Titan): Split off Gargoyle Gargoyle
Blue: Done splitting
dice: Roll 1
Blue 120 (Centaur Centaur Cyclops Lion Titan): Move to 119
Blue 120 (Gargoyle Gargoyle): Move to 19
Blue 14 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 9
Blue: Done moving
Blue: Muster a Cyclops in 19
Blue: Muster a Lion in 119
Blue: Muster an Ogre in 9
Blue: Done mustering
Green 106 (Centaur Centaur Gargoyle Gargoyle Lion Titan Warlock): Split off Centaur Centaur
Green: Done splitting
dice: Roll 5
Green 106 (Centaur Centaur): Move to 101
Green 108 (Angel Gargoyle Ogre Ogre Troll): Move to 13
)";
    GameState s = new_game({600, 300, 200});
    LegionTracker green(2);
    std::istringstream lines(moves);
    for (std::string line; std::getline(lines, line);) {
        if (line.empty()) continue;
        GameAction a;
        CAPTURE(line);
        REQUIRE(find_action(s, line, a));
        const GameState before = s;
        apply(s, a);
        green.observe(before, a, s);
    }
    std::mt19937_64 rng(3);
    for (int d = 0; d < 50; ++d) {
        const GameState b = green.sample(s, rng);
        int lords = 0;
        for (int i = 0; i < kMaxLegions; ++i)
            if (b.legions[i].owner == 0 && b.legions[i].height() >= 5) lords += b.legions[i].count(C::Titan) + b.legions[i].count(C::Angel);
        CHECK(lords == 2);
    }
}

TEST_CASE("which battle first: the Angel to the one with most at stake, else the lesser ones, a hundred's first") {
    GameState s = started(2);
    clear_board(s);
    // The Titan's legion comes first in the list: the first battle offered is its own.
    const int titan = place(s, 0, 1, {C::Titan, C::Serpent, C::Serpent});
    const int small = place(s, 0, 30, {C::Serpent, C::Serpent});
    const int large = place(s, 0, 40, {C::Serpent, C::Serpent, C::Serpent});
    const int foes[] = {place(s, 1, 2, {C::Ogre, C::Ogre}), place(s, 1, 31, {C::Ogre}), place(s, 1, 41, {C::Troll, C::Troll, C::Troll, C::Troll})};
    place(s, 1, 120, {C::Titan});
    const int mine[] = {titan, small, large};
    for (int k = 0; k < 3; ++k) {
        s.legions[mine[k]].land = s.legions[foes[k]].land;
        s.legions[mine[k]].moved = true;
        s.legions[mine[k]].entry_side = 3;
    }
    s.stage = Stage::PickEngagement;
    const auto first_fought = [&] { return MasterAi(MasterAiConfig{}, std::make_shared<BattleEstimator>(0)).choose(s).land; };
    // No Angel to summon, and no hundred in reach: the least at stake first, the Titan's last.
    CHECK(first_fought() == s.legions[small].land);
    // The four Trolls' 64 points would pass 100, and that is an Angel: they come first.
    s.players[0].score = 50;
    CHECK(first_fought() == s.legions[large].land);
    // With an Angel to summon, it goes where the most is at stake, and that battle is fought now.
    place(s, 0, 100, {C::Angel, C::Centaur});
    CHECK(first_fought() == s.legions[titan].land);
}

TEST_CASE("the flee formula counts the hundreds the attacker's score would pass") {
    GameState s = started(2);
    clear_board(s);
    const int a = place(s, 0, 127, {C::Cyclops, C::Cyclops, C::Gargoyle, C::Gorgon, C::Gorgon});  // Brush: all at home
    place(s, 0, 100, {C::Titan});
    const int d = place(s, 1, 127, {C::Guardian, C::Lion, C::Lion, C::Lion, C::Warbear, C::Warbear});  // worth 105
    place(s, 1, 400, {C::Titan});
    s.attacker = static_cast<std::int8_t>(a), s.defender = static_cast<std::int8_t>(d);
    s.legions[a].entry_side = static_cast<std::uint8_t>(EntrySide::Left);
    const auto flees = [&](int score, double line) {
        s.players[0].score = score;
        MasterAiConfig c;
        c.line = line;
        return MasterAi(c, std::make_shared<BattleEstimator>(12)).should_flee(s);
    };
    CHECK(flees(114, 1000));                 // 219 by a fight, 166 by a flight: the flight keeps it under 200
    CHECK(flees(150, 1000) == flees(150, 0));  // 255 or 202: the line is passed either way
}

TEST_CASE("the lookahead player flees a hopeless defence, and stands in an even one") {
    for (const bool hopeless : {true, false}) {
        GameState s = started(3);
        clear_board(s);
        const int a = place(s, 0, 1, {C::Cyclops, C::Gargoyle, C::Gargoyle, C::Lion, C::Lion, C::Centaur});
        place(s, 0, 100, {C::Titan});
        if (hopeless) place(s, 1, 2, {C::Ogre, C::Ogre});
        else place(s, 1, 2, {C::Troll, C::Troll, C::Troll, C::Ogre, C::Ogre, C::Ogre, C::Ranger});
        place(s, 1, 120, {C::Titan, C::Centaur, C::Centaur});
        place(s, 2, 400, {C::Titan, C::Centaur, C::Centaur});
        s.stage = Stage::Move;
        s.roll = 1;
        std::vector<GameAction> actions;
        legal_actions(s, actions);
        const auto it = std::find_if(actions.begin(), actions.end(), [&](const GameAction& m) { return m.kind == GameAction::Move && m.legion == a && m.land == find_land(2); });
        REQUIRE(it != actions.end());
        apply(s, *it);
        apply(s, {GameAction::DoneMoving});
        if (s.stage == Stage::PickEngagement) apply(s, first(s, GameAction::Engage));
        REQUIRE(s.stage == Stage::Flee);
        for (int seed = 1; seed <= 3; ++seed) {
            MasterAiConfig c;
            c.rollouts = 8, c.seed = static_cast<std::uint64_t>(seed);
            MasterAi ai(c, std::make_shared<BattleEstimator>(12));
            CHECK((ai.choose(s).kind == GameAction::Flee) == hopeless);
            // With the lookahead deciding (the GUI's player): a defence without a chance is still fled.
            c.flee_battle = 2;
            if (hopeless) CHECK(MasterAi(c, std::make_shared<BattleEstimator>(12)).choose(s).kind == GameAction::Flee);
            // And with the lookahead asked wherever the defence would take creatures with it: two Ogres take none.
            c.flee_battle = 1, c.hopeless_dent = 0.25;
            if (hopeless) CHECK(MasterAi(c, std::make_shared<BattleEstimator>(12)).choose(s).kind == GameAction::Flee);
        }
    }
}
