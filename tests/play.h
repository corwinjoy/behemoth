// Plays a game on for the tests, to its end or to turn `turns`: `dice` rolls,
// choose(actor, s) plays each seat, and seen(before, action, s) is told of
// every action made. Every action chosen must be a legal one.
#pragma once

#include <doctest/doctest.h>

#include <algorithm>
#include <random>
#include <vector>

#include "engine/game.h"

template <class Choose, class Seen>
void play_game(bh::GameState& s, int turns, std::mt19937_64& dice, Choose&& choose, Seen&& seen) {
    std::vector<bh::GameAction> actions;
    while (s.stage != bh::Stage::Over && s.turn < turns) {
        bh::legal_actions(s, actions);
        const int actor = bh::to_act(s);
        const bh::GameAction a = actor == bh::kChance ? actions[dice() % actions.size()] : choose(actor, s);
        REQUIRE(std::find(actions.begin(), actions.end(), a) != actions.end());
        const bh::GameState before = s;
        bh::apply(s, a);
        seen(before, a, s);
    }
}
