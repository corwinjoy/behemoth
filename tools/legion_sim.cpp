// Legion growth simulator: what legions exist, where, and when, if nobody fights.
//
// Two players start from fixed opening legions on random towers and play
// turns on the real masterboard - movement rolls, signs, tower teleports,
// mustering, splitting - simply avoiding each other. Every legion standing
// at the end of each player-turn is recorded, giving a rough distribution of
// the stacks that meet in early battles. That distribution seeds the battle
// simulations a battle-outcome model is fitted to (DESIGN.md 6.3).
//
//   legion_sim [--games N] [--turns T] [--lookahead D] [--seed S] [--out FILE]
//   legion_sim --ask "centaur centaur lion" [--lookahead D]
//       what that legion would muster on arriving at each land, and why
//
// The players are simple heuristics, not the master AI:
//   move and muster, with --lookahead D (default 3): each legion picks the
//            destination and the creature that maximise its expected total
//            value D turns from now, over all rolls and its own best play.
//            This is what makes a legion take a third Centaur instead of a
//            Lion when Woods (and a Warbear) are within reach.
//            With --lookahead 0: go where the most valuable creature can be
//            mustered now, and take it.
//   split    a full legion sheds its weakest pair (a matching pair if it can)
//   mulligan the first roll, if it musters less than an average roll would
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/masterboard.h"
#include "engine/names.h"

using namespace bh;

namespace {

using C = Creature;
using Rng = std::mt19937_64;

constexpr int kMaxLegionSize = 7;
constexpr int kMarkers = 12;
constexpr double kFuture = 0.35;  // weight of next turn's muster against this turn's

struct Legion {
    int land;
    Counts creatures{};
    bool moved = false;
    int planned = -1;  // creature it moved in order to muster

    int size() const {
        int n = 0;
        for (std::uint8_t c : creatures) n += c;
        return n;
    }
    bool has_lord() const {
        for (std::size_t c = 0; c < creatures.size(); ++c)
            if (creatures[c] && kCreatures[c].lord) return true;
        return false;
    }
};

struct Game {
    std::vector<Legion> legions[2];
    Counts stock = full_stock();
};

// What a creature is worth to its legion: its points, plus a quarter each
// for flying and rangestriking. Points alone rate a Ranger no higher than a
// Troll, and the legions then stop taking them.
double value(C c) {
    const CreatureInfo& i = info(c);
    const double points = i.power == 0 ? 24 : i.power * i.skill;  // Titan: 6 x 4
    return points * (1 + (i.flies ? 0.25 : 0) + (i.rangestrikes ? 0.25 : 0));
}
Terrain terrain_of(int land) { return kLands[static_cast<std::size_t>(land)].terrain; }

Legion make_legion(int land, std::initializer_list<C> creatures) {
    Legion l{land};
    for (C c : creatures) ++l.creatures[static_cast<std::size_t>(c)];
    return l;
}

LandMask occupied(const std::vector<Legion>& legions) {
    LandMask m;
    for (const Legion& l : legions) m.set(static_cast<std::size_t>(l.land));
    return m;
}

// Best creature the legion could muster on this terrain, or -1.
int best_muster(const Legion& l, Terrain t, const Counts& stock) {
    if (l.size() >= kMaxLegionSize) return -1;
    const std::uint32_t options = muster_options(l.creatures, t, stock);
    int best = -1;
    for (int c = 0; c < kCreatureCount; ++c)
        if ((options & (1u << c)) && (best < 0 || value(static_cast<C>(c)) > value(static_cast<C>(best)))) best = c;
    return best;
}

double muster_value(const Legion& l, Terrain t, const Counts& stock) {
    const int c = best_muster(l, t, stock);
    return c < 0 ? 0 : value(static_cast<C>(c));
}

// Average, over the next roll, of the best muster reachable from `land`.
double potential(const Legion& l, int land, const Counts& stock) {
    double total = 0;
    LandMask ends, engagements;
    for (int roll = 1; roll <= 6; ++roll) {
        normal_moves(land, roll, {}, ends, engagements);
        double best = 0;
        for (int d = 0; d < kLandCount; ++d)
            if (ends[static_cast<std::size_t>(d)]) best = std::max(best, muster_value(l, terrain_of(d), stock));
        total += best;
    }
    return total / 6;
}

int g_lookahead = 3;
std::map<std::string, long> g_passed_over;  // "took X over Y in Terrain" -> times

double total_value(const Counts& c) {
    double v = 0;
    for (int k = 0; k < kCreatureCount; ++k) v += c[static_cast<std::size_t>(k)] * value(static_cast<C>(k));
    return v;
}

// Expected total value of a legion `depth` turns from now if it plays as
// well as it can on its own: each turn it sees the roll, then stays or moves
// and musters. Other legions, the stacks and the seven-creature limit are
// ignored (a legion that outgrows seven would split and keep both halves).
double future(const Counts& c, int land, int depth) {
    if (depth == 0) return total_value(c);
    static std::unordered_map<std::string, double> memo;
    std::string key(reinterpret_cast<const char*>(c.data()), c.size());
    key += static_cast<char>(land);
    key += static_cast<char>(depth);
    if (const auto it = memo.find(key); it != memo.end()) return it->second;

    static const Counts plenty = [] {
        Counts s;
        s.fill(99);
        return s;
    }();
    double total = 0;
    LandMask ends, engagements;
    for (int roll = 1; roll <= 6; ++roll) {
        normal_moves(land, roll, {}, ends, engagements);
        double best = future(c, land, depth - 1);  // stay
        for (int d = 0; d < kLandCount; ++d) {
            if (!ends[static_cast<std::size_t>(d)]) continue;
            best = std::max(best, future(c, d, depth - 1));  // move without mustering
            const std::uint32_t options = muster_options(c, terrain_of(d), plenty);
            for (int m = 0; m < kCreatureCount; ++m) {
                if (!(options & (1u << m))) continue;
                Counts grown = c;
                ++grown[static_cast<std::size_t>(m)];
                best = std::max(best, future(grown, d, depth - 1));
            }
        }
        total += best;
    }
    return memo[key] = total / 6;
}

struct Option {
    int legion = -1, land = -1;
    double gain = 0;    // over staying put
    int creature = -1;  // what it means to muster there
};

// What a legion gets from ending its move on `land`: the creature to take
// (or -1) and the score of doing so.
std::pair<int, double> arrival(const Legion& l, int land, const Counts& stock) {
    if (g_lookahead == 0) return {best_muster(l, terrain_of(land), stock), muster_value(l, terrain_of(land), stock) + kFuture * potential(l, land, stock)};
    int best = -1;
    double best_score = future(l.creatures, land, g_lookahead - 1);
    if (l.size() < kMaxLegionSize) {
        const std::uint32_t options = muster_options(l.creatures, terrain_of(land), stock);
        for (int m = 0; m < kCreatureCount; ++m) {
            if (!(options & (1u << m))) continue;
            Counts grown = l.creatures;
            ++grown[static_cast<std::size_t>(m)];
            const double score = future(grown, land, g_lookahead - 1);
            if (score > best_score) best_score = score, best = m;
        }
    }
    return {best, best_score};
}

// The best single move available to any legion that has not moved yet.
// With `forced_from` >= 0, only legions standing on that land are considered
// and a move is returned even if it is worse than staying.
Option best_move(const Game& g, int p, int roll, bool teleport_left, int forced_from) {
    const std::vector<Legion>& mine = g.legions[p];
    const LandMask own = occupied(mine), enemy = occupied(g.legions[1 - p]);
    Option best;
    bool found = false;
    LandMask ends, engagements;
    for (std::size_t i = 0; i < mine.size(); ++i) {
        const Legion& l = mine[i];
        if (l.moved || (forced_from >= 0 && l.land != forced_from)) continue;
        normal_moves(l.land, roll, enemy, ends, engagements);  // attacks are simply not taken
        if (roll == 6 && teleport_left && terrain_of(l.land) == Terrain::Tower && l.has_lord())
            ends |= tower_teleport_reach(l.land) & ~enemy;
        const double stay = g_lookahead == 0 ? kFuture * potential(l, l.land, g.stock)
                                             : future(l.creatures, l.land, g_lookahead - 1);
        for (int d = 0; d < kLandCount; ++d) {
            if (!ends[static_cast<std::size_t>(d)] || own[static_cast<std::size_t>(d)]) continue;
            const auto [creature, score] = arrival(l, d, g.stock);
            if (!found || score - stay > best.gain) best = {static_cast<int>(i), d, score - stay, creature}, found = true;
        }
    }
    return found ? best : Option{};
}

// A full legion sheds two creatures: its cheapest matching pair of
// non-lords if it has one, otherwise its two cheapest.
bool split(Game& g, int p, std::size_t index) {
    Legion& l = g.legions[p][index];
    if (l.size() < kMaxLegionSize || g.legions[p].size() >= kMarkers) return false;
    Legion off{l.land};
    int pair = -1;
    for (int c = 0; c < kCreatureCount; ++c) {
        const std::size_t sc = static_cast<std::size_t>(c);
        if (l.creatures[sc] >= 2 && !kCreatures[sc].lord && (pair < 0 || value(static_cast<C>(c)) < value(static_cast<C>(pair)))) pair = c;
    }
    for (int taken = 0; taken < 2;) {
        int c = pair;
        if (c < 0 || l.creatures[static_cast<std::size_t>(c)] == 0) {
            c = -1;
            for (int k = 0; k < kCreatureCount; ++k) {
                const std::size_t sk = static_cast<std::size_t>(k);
                if (l.creatures[sk] && !kCreatures[sk].lord && (c < 0 || value(static_cast<C>(k)) < value(static_cast<C>(c)))) c = k;
            }
        }
        if (c < 0) break;  // nothing but lords left to give
        --l.creatures[static_cast<std::size_t>(c)];
        ++off.creatures[static_cast<std::size_t>(c)];
        ++taken;
    }
    if (off.size() < 2) {  // undo
        for (std::size_t c = 0; c < off.creatures.size(); ++c) l.creatures[c] = static_cast<std::uint8_t>(l.creatures[c] + off.creatures[c]);
        return false;
    }
    g.legions[p].push_back(off);
    return true;
}

// Moves and musters for one roll. Returns the total value mustered.
double move_and_muster(Game& g, int p, int roll, bool count_choices = false) {
    std::vector<Legion>& mine = g.legions[p];
    for (Legion& l : mine) l.moved = false;
    bool teleport_left = true;
    int moves = 0;
    const auto make = [&](const Option& o) {
        Legion& l = mine[static_cast<std::size_t>(o.legion)];
        LandMask ends, engagements;
        normal_moves(l.land, roll, occupied(g.legions[1 - p]), ends, engagements);
        if (!ends[static_cast<std::size_t>(o.land)]) teleport_left = false;  // only a teleport gets there
        l.land = o.land;
        l.moved = true;
        l.planned = o.creature;
        ++moves;
    };

    for (;;) {  // every move that beats staying, best first
        const Option o = best_move(g, p, roll, teleport_left, -1);
        if (o.legion < 0 || o.gain <= 0) break;
        make(o);
    }
    // Legions sharing a land (the opening pair, or a fresh split) must part.
    for (std::size_t i = 0; i < mine.size(); ++i) {
        const int here = mine[i].land;
        const auto sharing = std::count_if(mine.begin(), mine.end(), [&](const Legion& l) { return l.land == here; });
        if (sharing < 2) continue;
        const Option o = best_move(g, p, roll, teleport_left, here);
        if (o.legion >= 0) {
            make(o);
        } else {  // nobody can leave: the split is undone
            for (std::size_t j = mine.size(); j-- > 0;) {
                if (j == i || mine[j].land != here) continue;
                for (std::size_t c = 0; c < mine[i].creatures.size(); ++c)
                    mine[i].creatures[c] = static_cast<std::uint8_t>(mine[i].creatures[c] + mine[j].creatures[c]);
                mine.erase(mine.begin() + static_cast<std::ptrdiff_t>(j));
            }
        }
        i = static_cast<std::size_t>(-1);  // lands changed: look again from the start
    }
    if (moves == 0) {  // at least one legion must move if any can
        Option best;
        bool found = false;
        for (std::size_t i = 0; i < mine.size(); ++i) {
            const Option o = best_move(g, p, roll, teleport_left, mine[i].land);
            if (o.legion >= 0 && (!found || o.gain > best.gain)) best = o, found = true;
        }
        if (found) make(best);
    }

    double mustered = 0;
    for (Legion& l : mine) {
        if (!l.moved) continue;
        const int c = arrival(l, l.land, g.stock).first;  // stock may have changed since it moved
        const int richest = best_muster(l, terrain_of(l.land), g.stock);
        if (count_choices && richest >= 0 && c != richest)
            ++g_passed_over[std::string(c < 0 ? "nothing" : info(static_cast<C>(c)).name) + " over " +
                            info(static_cast<C>(richest)).name + " in " +
                            kTerrainName[static_cast<std::size_t>(terrain_of(l.land))]];
        if (c < 0) continue;
        ++l.creatures[static_cast<std::size_t>(c)];
        --g.stock[static_cast<std::size_t>(c)];
        mustered += value(static_cast<C>(c));
    }
    return mustered;
}

void take_turn(Game& g, int p, int turn, Rng& rng) {
    if (turn > 1)
        for (std::size_t i = 0, n = g.legions[p].size(); i < n; ++i) split(g, p, i);
    int roll = static_cast<int>(rng() % 6) + 1;
    if (turn == 1) {  // mulligan: reroll a first roll that musters less than average
        double by_roll[7] = {}, mean = 0;
        for (int r = 1; r <= 6; ++r) {
            Game trial = g;
            by_roll[r] = move_and_muster(trial, p, r);
            mean += by_roll[r] / 6;
        }
        if (by_roll[roll] < mean) roll = static_cast<int>(rng() % 6) + 1;
    }
    move_and_muster(g, p, roll, true);
}

std::string describe(const Legion& l) {
    // Most valuable first.
    std::vector<int> order;
    for (int c = 0; c < kCreatureCount; ++c)
        for (int k = 0; k < l.creatures[static_cast<std::size_t>(c)]; ++k) order.push_back(c);
    std::stable_sort(order.begin(), order.end(), [](int a, int b) { return value(static_cast<C>(a)) > value(static_cast<C>(b)); });
    std::string text;
    for (int c : order) text += (text.empty() ? "" : " ") + std::string(info(static_cast<C>(c)).name);
    return text;
}

}  // namespace

int main(int argc, char** argv) {
    long games = 10000;
    int turns = 12;  // enough to cover the legions that meet in early and mid-game battles
    unsigned long long seed = 1;
    std::string out_path, ask;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next = [&]() -> const char* {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "legion_sim: missing value for %s\n", arg.c_str());
                std::exit(2);
            }
            return argv[++i];
        };
        if (arg == "--games") games = std::atol(next());
        else if (arg == "--turns") turns = std::atoi(next());
        else if (arg == "--lookahead") g_lookahead = std::atoi(next());
        else if (arg == "--seed") seed = std::strtoull(next(), nullptr, 10);
        else if (arg == "--out") out_path = next();
        else if (arg == "--ask") ask = next();
        else {
            std::fprintf(stderr, "usage: legion_sim [--games N] [--turns T] [--lookahead D] [--seed S] [--out FILE]\n");
            return 2;
        }
    }

    if (!ask.empty()) {
        Legion l{0};
        std::string word;
        for (char ch : ask + " ") {
            if (ch != ' ') { word += ch; continue; }
            if (word.empty()) continue;
            const int c = find_creature(word);
            if (c < 0) { std::fprintf(stderr, "legion_sim: unknown creature '%s'\n", word.c_str()); return 2; }
            ++l.creatures[static_cast<std::size_t>(c)];
            word.clear();
        }
        // terrain -> choice -> lands where it is made
        std::map<std::string, std::map<std::string, std::vector<int>>> table;
        const Counts stock = full_stock();
        for (int land = 0; land < kLandCount; ++land) {
            const std::uint32_t options = muster_options(l.creatures, terrain_of(land), stock);
            if (!options) continue;
            const int c = arrival(l, land, stock).first;
            table[kTerrainName[static_cast<std::size_t>(terrain_of(land))]][c < 0 ? "nothing" : info(static_cast<C>(c)).name]
                .push_back(kLands[static_cast<std::size_t>(land)].label);
        }
        std::printf("%s, lookahead %d\n", describe(l).c_str(), g_lookahead);
        for (const auto& [terrain, choices] : table) {
            std::printf("  %-9s", terrain.c_str());
            for (const auto& [creature, lands] : choices) {
                std::printf(" %s at", creature.c_str());
                for (int label : lands) std::printf(" %d", label);
                std::printf(";");
            }
            std::printf("\n");
        }
        return 0;
    }

    std::vector<int> towers;
    for (int i = 0; i < kLandCount; ++i)
        if (terrain_of(i) == Terrain::Tower) towers.push_back(i);

    // turn -> "Terrain: creatures" -> how often
    std::vector<std::map<std::string, long>> seen(static_cast<std::size_t>(turns) + 1);
    std::vector<double> legion_count(static_cast<std::size_t>(turns) + 1), creature_count(static_cast<std::size_t>(turns) + 1);
    Rng rng(seed);
    for (long game = 0; game < games; ++game) {
        Game g;
        const int t1 = towers[rng() % towers.size()];
        int t2 = t1;
        while (t2 == t1) t2 = towers[rng() % towers.size()];
        g.legions[0] = {make_legion(t1, {C::Gargoyle, C::Gargoyle, C::Ogre, C::Angel}),
                        make_legion(t1, {C::Centaur, C::Centaur, C::Ogre, C::Titan})};
        g.legions[1] = {make_legion(t2, {C::Ogre, C::Ogre, C::Centaur, C::Titan}),
                        make_legion(t2, {C::Gargoyle, C::Gargoyle, C::Centaur, C::Angel})};
        for (int p = 0; p < 2; ++p)
            for (const Legion& l : g.legions[p])
                for (std::size_t c = 0; c < l.creatures.size(); ++c) g.stock[c] = static_cast<std::uint8_t>(g.stock[c] - l.creatures[c]);

        const int first = static_cast<int>(rng() % 2);
        for (int turn = 1; turn <= turns; ++turn)
            for (int k = 0; k < 2; ++k) {
                const int p = (first + k) % 2;
                take_turn(g, p, turn, rng);
                const std::size_t t = static_cast<std::size_t>(turn);
                for (const Legion& l : g.legions[p]) {
                    ++seen[t][std::string(kTerrainName[static_cast<std::size_t>(terrain_of(l.land))]) + ": " + describe(l)];
                    legion_count[t] += 1;
                    creature_count[t] += l.size();
                }
            }
    }

    const double player_turns = 2.0 * static_cast<double>(games);
    std::printf("%ld games, %d turns each, two players, no fighting, lookahead %d\n\n", games, turns, g_lookahead);
    std::printf("turn  legions/player  creatures/legion  distinct stacks\n");
    for (std::size_t t = 1; t < seen.size(); ++t)
        std::printf("%4zu  %14.2f  %16.2f  %15zu\n", t, legion_count[t] / player_turns, creature_count[t] / legion_count[t], seen[t].size());

    // Creatures on the board at the end, per player.
    std::map<std::string, double> final_creatures;
    for (const auto& [stack, n] : seen.back()) {
        std::string word;
        for (char ch : stack.substr(stack.find(": ") + 2) + " ") {
            if (ch != ' ') { word += ch; continue; }
            final_creatures[word] += static_cast<double>(n);
            word.clear();
        }
    }
    std::printf("\ncreatures per player after turn %d:", turns);
    for (const auto& [name, n] : final_creatures) std::printf(" %s %.2f", name.c_str(), n / player_turns);
    std::printf("\n\nmusters that passed over the most valuable creature on offer (per game):\n");
    std::vector<std::pair<long, std::string>> passed;
    for (const auto& [what, n] : g_passed_over) passed.emplace_back(n, what);
    std::sort(passed.rbegin(), passed.rend());
    for (std::size_t i = 0; i < passed.size() && i < 14; ++i)
        std::printf("  %6.3f  %s\n", static_cast<double>(passed[i].first) / static_cast<double>(games), passed[i].second.c_str());
    if (passed.empty()) std::printf("  none\n");

    if (!out_path.empty()) {
        std::ofstream out(out_path);
        out << "# turn\tcount\tterrain: creatures   (" << games << " games, seed " << seed << ")\n";
        for (std::size_t t = 1; t < seen.size(); ++t) {
            std::vector<std::pair<long, std::string>> rows;
            for (const auto& [stack, n] : seen[t]) rows.emplace_back(n, stack);
            std::sort(rows.rbegin(), rows.rend());
            for (const auto& [n, stack] : rows) out << t << '\t' << n << '\t' << stack << '\n';
        }
        std::printf("\nwrote %s\n", out_path.c_str());
    }
    return 0;
}
