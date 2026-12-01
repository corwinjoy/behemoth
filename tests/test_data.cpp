// Validation of the generated static data (engine/data_generated.inc).
// Expected values here come from the rulebook, not from Colossus, so these
// tests cross-check one source against the other.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "engine/data.h"

using namespace bh;

namespace {

int opposite(int side) { return (side + 3) % 6; }

bool single_symbol(Gate g) { return g == Gate::Block || g == Gate::Arch || g == Gate::Arrow; }

}  // namespace

TEST_CASE("creatures match the rulebook character chart") {
    struct Row {
        const char* name;
        int power, skill;
        bool rangestrikes, flies;
    };
    // Rulebook 3.5. Titan power is score-dependent, stored as 0.
    const Row chart[] = {
        {"Angel", 6, 4, false, true},     {"Archangel", 9, 4, false, true},
        {"Behemoth", 8, 3, false, false}, {"Centaur", 3, 4, false, false},
        {"Colossus", 10, 4, false, false}, {"Cyclops", 9, 2, false, false},
        {"Dragon", 9, 3, true, true},     {"Gargoyle", 4, 3, false, true},
        {"Giant", 7, 4, true, false},     {"Gorgon", 6, 3, true, true},
        {"Griffon", 5, 4, false, true},   {"Guardian", 12, 2, false, true},
        {"Hydra", 10, 3, true, false},    {"Lion", 5, 3, false, false},
        {"Minotaur", 4, 4, true, false},  {"Ogre", 6, 2, false, false},
        {"Ranger", 4, 4, true, true},     {"Serpent", 18, 2, false, false},
        {"Titan", 0, 4, false, false},    {"Troll", 8, 2, false, false},
        {"Unicorn", 6, 4, false, false},  {"Warbear", 6, 3, false, false},
        {"Warlock", 5, 4, true, false},   {"Wyvern", 7, 3, false, true},
    };
    REQUIRE(std::size(chart) == kCreatures.size());
    for (std::size_t i = 0; i < kCreatures.size(); ++i) {
        const CreatureInfo& c = kCreatures[i];
        CAPTURE(c.name);
        CHECK(std::string(c.name) == chart[i].name);
        CHECK(c.power == chart[i].power);
        CHECK(c.skill == chart[i].skill);
        CHECK(c.rangestrikes == chart[i].rangestrikes);
        CHECK(c.flies == chart[i].flies);
        CHECK(c.count > 0);
        CHECK_FALSE((c.lord && c.demilord));
    }
    CHECK(std::string(info(Creature::Wyvern).name) == "Wyvern");
}

TEST_CASE("lords, demi-lords and special abilities") {
    for (std::size_t i = 0; i < kCreatures.size(); ++i) {
        const CreatureInfo& c = kCreatures[i];
        const Creature id = static_cast<Creature>(i);
        CAPTURE(c.name);
        CHECK(c.lord == (id == Creature::Titan || id == Creature::Angel || id == Creature::Archangel));
        CHECK(c.demilord == (id == Creature::Guardian || id == Creature::Warlock));
        CHECK(c.summonable == (id == Creature::Angel || id == Creature::Archangel));
        CHECK(c.magic_missile == (id == Creature::Warlock));
    }
}

TEST_CASE("hazard natives match the rulebook hazards chart") {
    auto natives = [](auto pred) {
        std::set<std::string> out;
        for (const CreatureInfo& c : kCreatures)
            if (pred(c)) out.insert(c.name);
        return out;
    };
    auto of = [&](HexTerrain t) {
        return natives([t](const CreatureInfo& c) { return (c.native & native_bit(t)) != 0; });
    };
    using S = std::set<std::string>;
    CHECK(of(HexTerrain::Brambles) == S{"Gargoyle", "Cyclops", "Gorgon", "Behemoth", "Serpent"});
    CHECK(of(HexTerrain::Drift) == S{"Troll", "Warbear", "Giant", "Colossus"});
    CHECK(of(HexTerrain::Volcano) == S{"Dragon"});
    CHECK(of(HexTerrain::Bog) == S{"Ogre", "Troll", "Ranger", "Wyvern", "Hydra"});
    CHECK(of(HexTerrain::Sand) == S{"Lion", "Griffon", "Hydra"});
    CHECK(natives([](const CreatureInfo& c) { return c.native_slope; }) ==
          S{"Ogre", "Lion", "Minotaur", "Unicorn", "Dragon", "Colossus"});
}

TEST_CASE("muster trees") {
    using C = Creature;
    auto tree = [](Terrain t) {
        const MusterTree& m = kMusterTrees[static_cast<int>(t)];
        std::vector<std::pair<C, int>> out;
        for (int i = 0; i < m.size; ++i) out.emplace_back(m.step[static_cast<std::size_t>(i)].creature, m.step[static_cast<std::size_t>(i)].needed);
        return out;
    };
    using T = std::vector<std::pair<C, int>>;
    CHECK(tree(Terrain::Brush) == T{{C::Gargoyle, 1}, {C::Cyclops, 2}, {C::Gorgon, 2}});
    CHECK(tree(Terrain::Desert) == T{{C::Lion, 1}, {C::Griffon, 3}, {C::Hydra, 2}});
    CHECK(tree(Terrain::Hills) == T{{C::Ogre, 1}, {C::Minotaur, 3}, {C::Unicorn, 2}});
    CHECK(tree(Terrain::Jungle) == T{{C::Gargoyle, 1}, {C::Cyclops, 2}, {C::Behemoth, 3}, {C::Serpent, 2}});
    CHECK(tree(Terrain::Marsh) == T{{C::Ogre, 1}, {C::Troll, 2}, {C::Ranger, 2}});
    CHECK(tree(Terrain::Mountains) == T{{C::Lion, 1}, {C::Minotaur, 2}, {C::Dragon, 2}, {C::Colossus, 2}});
    CHECK(tree(Terrain::Plains) == T{{C::Centaur, 1}, {C::Lion, 2}, {C::Ranger, 2}});
    CHECK(tree(Terrain::Swamp) == T{{C::Troll, 1}, {C::Wyvern, 3}, {C::Hydra, 2}});
    CHECK(tree(Terrain::Tundra) == T{{C::Troll, 1}, {C::Warbear, 2}, {C::Giant, 2}, {C::Colossus, 2}});
    CHECK(tree(Terrain::Woods) == T{{C::Centaur, 1}, {C::Warbear, 3}, {C::Unicorn, 2}});
    CHECK(tree(Terrain::Tower).empty());
}

TEST_CASE("masterboard has 96 lands and six towers") {
    CHECK(kLands.size() == 96);
    std::set<int> labels, towers;
    for (const Land& l : kLands) {
        labels.insert(l.label);
        if (l.terrain == Terrain::Tower) towers.insert(l.label);
        CHECK(l.label_side < 6);
    }
    CHECK(labels.size() == kLands.size());
    CHECK(towers == std::set<int>{100, 200, 300, 400, 500, 600});
}

TEST_CASE("masterboard borders are consistent") {
    for (int i = 0; i < kLandCount; ++i) {
        const Land& l = kLands[static_cast<std::size_t>(i)];
        CAPTURE(l.label);
        int exits = 0, borders = 0;
        for (int k = 0; k < 6; ++k) {
            const auto sk = static_cast<std::size_t>(k);
            const auto ok = static_cast<std::size_t>(opposite(k));
            if (l.neighbor[sk] < 0) {
                CHECK(l.exit[sk] == Gate::None);
                continue;
            }
            ++borders;
            const Land& n = kLands[static_cast<std::size_t>(l.neighbor[sk])];
            CHECK(n.neighbor[ok] == i);
            // A border exists only because a sign crosses it one way or the other.
            CHECK((l.exit[sk] != Gate::None || n.exit[ok] != Gate::None));
            if (l.exit[sk] != Gate::None) ++exits;
            // Rulebook 7.3: single-symbol signs exist only in opposed pairs.
            if (single_symbol(l.exit[sk])) CHECK(single_symbol(n.exit[ok]));
            // ...and a triple arrow is one-way.
            if (l.exit[sk] == Gate::Arrows) CHECK(n.exit[ok] == Gate::None);
        }
        CHECK(exits >= 1);
        CHECK(borders <= 3);  // lands are triangles
    }
}

TEST_CASE("every land can reach every other land") {
    for (int start = 0; start < kLandCount; ++start) {
        std::vector<bool> seen(kLandCount, false);
        std::vector<int> todo{start};
        seen[static_cast<std::size_t>(start)] = true;
        int count = 1;
        while (!todo.empty()) {
            const Land& l = kLands[static_cast<std::size_t>(todo.back())];
            todo.pop_back();
            for (std::size_t k = 0; k < 6; ++k) {
                if (l.exit[k] == Gate::None) continue;
                const auto n = static_cast<std::size_t>(l.neighbor[k]);
                if (!seen[n]) {
                    seen[n] = true;
                    ++count;
                    todo.push_back(static_cast<int>(n));
                }
            }
        }
        CHECK(count == kLandCount);
    }
}

TEST_CASE("battle hex geometry") {
    std::set<std::string> labels(kBattleHexLabel.begin(), kBattleHexLabel.end());
    CHECK(labels.size() == 27);
    for (int h = 0; h < kBattleHexCount; ++h) {
        for (int k = 0; k < 6; ++k) {
            const int n = kBattleHexNeighbor[static_cast<std::size_t>(h)][static_cast<std::size_t>(k)];
            if (n >= 0) CHECK(kBattleHexNeighbor[static_cast<std::size_t>(n)][static_cast<std::size_t>(opposite(k))] == h);
        }
    }
    // Attacker sides (odd) are four hexes wide, defender sides (even) three.
    for (std::size_t s = 0; s < 6; ++s) {
        int n = 0;
        for (int h : kEntryHexes[s]) n += h >= 0;
        CHECK(n == (s % 2 == 1 ? 4 : 3));
    }
}

TEST_CASE("battle maps") {
    for (int t = 0; t < kTerrainCount; ++t) {
        const Battleland& map = kBattlelands[static_cast<std::size_t>(t)];
        CAPTURE(t);
        for (std::size_t h = 0; h < kBattleHexCount; ++h) {
            CAPTURE(std::string(kBattleHexLabel[h]));
            for (std::size_t k = 0; k < 6; ++k) {
                const Hexside side = map.side[h][k];
                if (side == Hexside::None) continue;
                const int n = kBattleHexNeighbor[h][k];
                REQUIRE(n >= 0);
                const auto sn = static_cast<std::size_t>(n);
                // Slopes and walls are recorded on the higher hex. Tree hexes
                // carry elevation 1 (they block line of fire), so a hill may
                // slope down to a tree at its own nominal height.
                if (side == Hexside::Slope || side == Hexside::Wall)
                    CHECK((map.elevation[h] > map.elevation[sn] || map.terrain[sn] == HexTerrain::Tree));
                // No hexside is described from both of its hexes.
                CHECK(map.side[sn][static_cast<std::size_t>(opposite(static_cast<int>(k)))] == Hexside::None);
            }
        }
    }

    auto count = [](Terrain t, HexTerrain ht) {
        int n = 0;
        for (HexTerrain x : kBattlelands[static_cast<std::size_t>(t)].terrain) n += x == ht;
        return n;
    };
    CHECK(count(Terrain::Plains, HexTerrain::Plains) == 27);
    CHECK(count(Terrain::Mountains, HexTerrain::Volcano) == 1);
    CHECK(count(Terrain::Tower, HexTerrain::Tower) == 7);
    CHECK(kTowerStartHexes.size() == 7);
    for (int h : kTowerStartHexes)
        CHECK(kBattlelands[static_cast<std::size_t>(Terrain::Tower)].terrain[static_cast<std::size_t>(h)] == HexTerrain::Tower);
}
