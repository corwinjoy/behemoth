// Masterboard movement and mustering (RULES.md sections 5 and 6).
#include <random>
#include <doctest/doctest.h>

#include <set>

#include "engine/masterboard.h"

using namespace bh;

namespace {

using C = Creature;

std::set<int> moves(int label, int roll, std::set<int> enemy_labels = {}) {
    LandMask enemy, ends, engagements;
    for (int e : enemy_labels) enemy.set(static_cast<std::size_t>(find_land(e)));
    normal_moves(find_land(label), roll, enemy, ends, engagements);
    std::set<int> out;
    for (std::size_t i = 0; i < kLands.size(); ++i) {
        if (ends[i]) out.insert(kLands[i].label);
        if (engagements[i]) out.insert(-kLands[i].label);  // negative: an attack
    }
    return out;
}

Counts legion(std::initializer_list<C> creatures) {
    Counts c{};
    for (C x : creatures) ++c[static_cast<std::size_t>(x)];
    return c;
}

std::set<C> musters(std::initializer_list<C> creatures, Terrain t, Counts stock = full_stock()) {
    const std::uint32_t mask = muster_options(legion(creatures), t, stock);
    std::set<C> out;
    for (int c = 0; c < kCreatureCount; ++c)
        if (mask & (1u << c)) out.insert(static_cast<C>(c));
    return out;
}

}  // namespace

TEST_CASE("movement follows the signs") {
    using S = std::set<int>;
    // Land 1 (Plains): triple arrow to 2, arch to 1000.
    CHECK(moves(1, 1) == S{2, 1000});
    // From 2 the triple arrow leads to 3; from 1000 either arrow leads on.
    const S two = moves(1, 2);
    CHECK(two.count(3) == 1);
    CHECK(two.size() == 3);
    // Land 4 (Hills) has a Block to 103: it must be taken, whatever else is there.
    CHECK(moves(4, 1) == S{103});
    CHECK(moves(4, 2) == S{102});
    // A Tower may be left by any of its three arrows.
    CHECK(moves(100, 1) == S{3, 41, 101});
    // The inner lands (Block plus two arrows): a legion starting there must leave by the Block.
    CHECK(moves(1000, 1).size() == 1);
}

TEST_CASE("every land has a move for every roll, and enemies stop a legion") {
    for (const Land& l : kLands)
        for (int roll = 1; roll <= 6; ++roll) {
            CAPTURE(l.label);
            CAPTURE(roll);
            CHECK_FALSE(moves(l.label, roll).empty());
        }
    using S = std::set<int>;
    CHECK(moves(1, 2, {2}) .count(-2) == 1);  // attack on 2: the move ends there
    CHECK(moves(1, 2, {2}).count(3) == 0);   // and cannot go on to 3
    CHECK(moves(4, 2, {103}) == S{-103});
}

TEST_CASE("tower teleport reach") {
    const int tower = find_land(100);
    const LandMask reach = tower_teleport_reach(tower);
    CHECK_FALSE(reach[static_cast<std::size_t>(tower)]);
    for (int label : {200, 300, 400, 500, 600, 3, 41, 101})
        CHECK(reach[static_cast<std::size_t>(find_land(label))]);
    CHECK(reach.count() < kLands.size() - 1);  // not the whole board
}

TEST_CASE("mustering: up, same and down the tree") {
    using S = std::set<C>;
    // Rulebook 18.3.
    CHECK(musters({C::Ogre}, Terrain::Marsh) == S{C::Ogre});
    CHECK(musters({C::Troll}, Terrain::Marsh) == S{C::Ogre, C::Troll});
    CHECK(musters({C::Ogre, C::Ogre}, Terrain::Marsh) == S{C::Ogre, C::Troll});
    CHECK(musters({C::Lion, C::Lion}, Terrain::Mountains) == S{C::Lion, C::Minotaur});
    CHECK(musters({C::Minotaur, C::Minotaur}, Terrain::Mountains) == S{C::Lion, C::Minotaur, C::Dragon});
    CHECK(musters({C::Colossus}, Terrain::Mountains) == S{C::Lion, C::Minotaur, C::Dragon, C::Colossus});
    // Down-mustering needs only one, whatever the tree's numbers say.
    CHECK(musters({C::Ranger}, Terrain::Marsh) == S{C::Ogre, C::Troll, C::Ranger});
    CHECK(musters({C::Hydra}, Terrain::Desert) == S{C::Lion, C::Griffon, C::Hydra});
    // The recruiter must be on this terrain's tree.
    CHECK(musters({C::Colossus}, Terrain::Brush).empty());
    CHECK(musters({C::Centaur, C::Centaur, C::Lion, C::Lion}, Terrain::Desert) == S{C::Lion});
    CHECK(musters({C::Titan, C::Angel}, Terrain::Plains).empty());
}

TEST_CASE("mustering in a tower") {
    using S = std::set<C>;
    const S basic{C::Centaur, C::Gargoyle, C::Ogre};
    CHECK(musters({C::Angel}, Terrain::Tower) == basic);
    S with_warlock = basic;
    with_warlock.insert(C::Warlock);
    CHECK(musters({C::Titan, C::Ogre}, Terrain::Tower) == with_warlock);
    CHECK(musters({C::Warlock, C::Ogre}, Terrain::Tower) == with_warlock);
    S with_guardian = basic;
    with_guardian.insert(C::Guardian);
    CHECK(musters({C::Troll, C::Troll, C::Troll}, Terrain::Tower) == with_guardian);
    CHECK(musters({C::Guardian}, Terrain::Tower) == with_guardian);
    CHECK(musters({C::Troll, C::Troll, C::Lion}, Terrain::Tower) == basic);
    CHECK(musters({C::Angel, C::Angel, C::Angel}, Terrain::Tower) == basic);  // lords do not count
}

TEST_CASE("an empty stack cannot be mustered from") {
    Counts stock = full_stock();
    stock[static_cast<std::size_t>(C::Troll)] = 0;
    CHECK(musters({C::Ogre, C::Ogre}, Terrain::Marsh, stock) == std::set<C>{C::Ogre});
}

TEST_CASE("lands entered: a land is entered exactly when, held by an enemy, it would be engaged") {
    std::mt19937_64 rng(11);
    for (int trial = 0; trial < 2000; ++trial) {
        const int from = static_cast<int>(rng() % kLandCount), roll = 1 + static_cast<int>(rng() % 6);
        LandMask enemy;
        for (int k = 0; k < 8; ++k) enemy.set(rng() % kLandCount);
        enemy.reset(static_cast<std::size_t>(from));
        const LandMask entered = lands_entered(from, roll, enemy);
        for (int land = 0; land < kLandCount; ++land) {
            if (land == from) continue;
            LandMask with = enemy;
            with.set(static_cast<std::size_t>(land));
            CHECK(entered[static_cast<std::size_t>(land)] == legion_moves(from, roll, with, {}).engagements[static_cast<std::size_t>(land)]);
        }
    }
}
