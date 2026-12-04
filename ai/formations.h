// Where a side can stand and be attacked on good terms: the choke points of
// a battlefield (DESIGN.md 6.3). Worked out from the ground and from who is
// fighting - a bog shuts out everyone not native to it, a cliff cannot be
// struck across, a slope or a dune favours whoever stands above - with the
// engine's own rules for movement and strikes, so that it holds for every
// terrain and every pairing of creatures without a table of its own.
#pragma once

#include <vector>

#include "engine/battle.h"

namespace bh {

struct Formation {
    // The side's units (index into BattleState::units) and the hex for each.
    std::vector<int> units, hexes;
    // The hexes from which enemies that can get there would strike it.
    std::vector<int> slots;
    int engaged = 0;       // enemy creatures that can be striking it at once
    double exchange = 0;   // a round of blows with those in place: points dealt less points taken
    double arrival = 0;    // rounds the enemy needs to get there, on average
    double score = 0;      // the three together; higher is better for the side standing
};

// The best `count` formations `side` could take up in the maneuver now open
// to it (each of its units on a hex it can reach now, or staying), best
// first. The side to move must be `side`.
std::vector<Formation> defensive_formations(const BattleState& s, Side side, int count);

// The same judgement of where the side's units stand now.
Formation standing_formation(const BattleState& s, Side side);

}  // namespace bh
