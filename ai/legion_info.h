// What one player can know of the other players' legions (DESIGN.md 6.7),
// after the idea of Colossus' PredictSplits.
//
// Contents are hidden except where the rules show them: what qualifies a
// muster, and what is mustered; the lord that teleports; an acquired or
// summoned angel; both legions whole once a battle is fought. Heights are
// public. A split shows nothing of who went where.
//
// For each legion the tracker keeps, per creature, a lower bound (seen to be
// there) and an upper bound (could be there). Beyond that it uses one fact
// a split cannot hide: the creatures in a player's legions that have not
// been revealed since their last split add up to a known total - what that
// player started with, plus every public gain, less every public loss, less
// what revealed legions are known to hold. So a reveal of one legion tells
// about the others; with two legions left unrevealed, revealing one gives
// the other exactly.
//
// Not yet: what a player's split habits say (Colossus weighs splits by
// likelihood), and a legion lost by fleeing or conceding before battle,
// which only the two players involved see; everyone else then knows the
// player's total no longer.
#pragma once

#include <array>
#include <random>

#include "engine/game.h"

namespace bh {

// What a legion must show to muster `creature` on `terrain`: the creature
// shown and how many of it (0: nothing - any legion may take a Tower's
// Centaur, Gargoyle or Ogre). Where there is a choice, the least telling:
// one of the same kind, else one further up the tree, else the number of
// the creature before; and in a Tower a Warlock or Guardian before a Titan
// or three of a kind.
std::pair<int, int> shown_to_muster(const Legion& l, Terrain terrain, int creature);

class LegionTracker {
public:
    // `observer` sees its own legions whole; -1: an onlooker.
    explicit LegionTracker(int observer = -1) : observer_(observer) {}

    // Learn from one action: `before` and `after` are the states either side of it.
    void observe(const GameState& before, const GameAction& a, const GameState& after);

    const Counts& least(int legion) const { return least_[static_cast<std::size_t>(legion)]; }
    const Counts& most(int legion) const { return most_[static_cast<std::size_t>(legion)]; }
    bool exact(int legion) const;

    // `actual` as the observer might believe it: every legion it cannot see
    // filled in at random, consistently with all it knows.
    GameState sample(const GameState& actual, std::mt19937_64& rng) const;

private:
    void reveal(const GameState& s, int legion);          // seen whole
    void change(int legion, int owner, int creature, int by);  // a public gain or loss
    void tighten(const GameState& s);                    // bounds from heights and the players' totals

    int observer_;
    std::array<Counts, kMaxLegions> least_{}, most_{};
    std::array<bool, kMaxLegions> pooled_{};  // counted in its owner's total (not seen whole since its split)
    std::array<std::array<int, kCreatureCount>, kMaxPlayers> total_{};  // what the pooled legions hold
    std::array<bool, kMaxPlayers> total_known_{};
};

}  // namespace bh
