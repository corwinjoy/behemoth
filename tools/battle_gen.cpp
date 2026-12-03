// Battle data generator: plays out sampled match-ups and records the results,
// as training data for the battle-outcome model (DESIGN.md 6.3).
//
//   legion_sim --games 20000 --turns 12 --out legions.tsv
//   battle_gen --legions legions.tsv --matchups 100000 --plays 2 --out battles.tsv
//   battle_gen --creatures creatures.tsv     (the creature table, for the model's inputs)
//   game_sim ... --record-battles setups.tsv
//   battle_gen --setups setups.tsv --plays 8 --player fast --out battles.tsv
//       (the battles of real games instead of sampled match-ups)
//
// Match-ups: a defender is drawn from the legion record (weighted by how
// often it occurs) and fights on the terrain it was standing on. The
// attacker is drawn from about the same stage of the game and is usually of
// similar strength - close fights are where the outcome is in doubt - with a
// minority of lopsided ones. A share of legions get one creature added or
// removed, so that the data is not confined to the stacks the muster
// simulation happened to produce, and three battles in ten are moved to a
// terrain drawn at random.
//
// Output, one row per battle played, tab separated:
//   matchup terrain side attacker_score defender_score summon reinforce
//   attacker defender | result rounds attacker_points defender_points
//   attacker_left defender_left
// result is A (attacker wins), D (defender wins), M (mutual), T (time loss).
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "ai/battle_ai.h"
#include "engine/masterboard.h"
#include "engine/names.h"

using namespace bh;

namespace {

using C = Creature;
using Rng = std::mt19937_64;

struct Stack {
    int turn;
    Terrain terrain;
    std::vector<C> creatures;
    double cumulative;  // running total of occurrence counts, for weighted draws
};

double strength(const std::vector<C>& legion) {
    double total = 0;
    for (C c : legion) {
        const CreatureInfo& i = info(c);
        total += (i.power == 0 ? 24 : i.power * i.skill) * (1 + (i.flies ? 0.25 : 0) + (i.rangestrikes ? 0.25 : 0));
    }
    return total;
}

std::vector<Stack> load(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::fprintf(stderr, "battle_gen: cannot read %s\n", path.c_str());
        std::exit(2);
    }
    std::vector<Stack> stacks;
    double total = 0;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::stringstream row(line);
        Stack s{};
        double count;
        std::string terrain;
        row >> s.turn >> count >> terrain;
        terrain.pop_back();  // the colon
        s.terrain = static_cast<Terrain>(find_terrain(terrain));
        for (std::string name; row >> name;) s.creatures.push_back(static_cast<C>(find_creature(name)));
        s.cumulative = total += count;
        stacks.push_back(s);
    }
    return stacks;
}

const Stack& draw(const std::vector<Stack>& stacks, Rng& rng) {
    const double x = uniform01(rng) * stacks.back().cumulative;
    std::size_t lo = 0, hi = stacks.size() - 1;
    while (lo < hi) {
        const std::size_t mid = (lo + hi) / 2;
        if (stacks[mid].cumulative > x) hi = mid;
        else lo = mid + 1;
    }
    return stacks[lo];
}

// Sometimes one creature fewer, sometimes one more (borrowed from another legion).
void vary(std::vector<C>& legion, const std::vector<Stack>& stacks, Rng& rng) {
    const double x = uniform01(rng);
    if (x < 0.15 && legion.size() > 2) {
        const std::size_t i = rng() % legion.size();
        if (!info(legion[i]).lord) legion.erase(legion.begin() + static_cast<std::ptrdiff_t>(i));
    } else if (x < 0.30 && legion.size() < kMaxLegion) {
        const std::vector<C>& donor = draw(stacks, rng).creatures;
        const C c = donor[rng() % donor.size()];
        if (c != C::Titan) legion.push_back(c);
    }
}

BattleSetup sample(const std::vector<Stack>& stacks, Rng& rng) {
    BattleSetup setup;
    const Stack& d = draw(stacks, rng);
    setup.terrain = d.terrain;
    // A legion mostly fights where it mustered; three times in ten it is
    // caught anywhere, so that the rare terrains (and creatures away from
    // home) are covered too.
    if (uniform01(rng) < 0.3) setup.terrain = static_cast<Terrain>(rng() % kTerrainCount);
    setup.defender = d.creatures;
    vary(setup.defender, stacks, rng);
    const double ds = strength(setup.defender);
    for (;;) {
        const Stack& a = draw(stacks, rng);
        if (std::abs(a.turn - d.turn) > 3) continue;
        setup.attacker = a.creatures;
        vary(setup.attacker, stacks, rng);
        const double log_ratio = std::log(strength(setup.attacker) / ds);
        // Mostly within about a third of each other; one in eight, anything.
        if (uniform01(rng) < std::max(0.125, std::exp(-log_ratio * log_ratio / (2 * 0.3 * 0.3)))) break;
    }
    setup.attacker_side = static_cast<EntrySide>(1 + 2 * (rng() % 3));
    const auto has_titan = [](const std::vector<C>& l) { return std::find(l.begin(), l.end(), C::Titan) != l.end(); };
    const int scores[] = {0, 0, 0, 100, 200, 300};
    if (has_titan(setup.attacker)) setup.attacker_score = scores[rng() % 6];
    if (has_titan(setup.defender)) setup.defender_score = scores[rng() % 6];
    setup.summon_angel = (rng() & 1) != 0;
    Counts counts{};
    for (C c : setup.defender) ++counts[static_cast<std::size_t>(c)];
    setup.reinforcements = muster_options(counts, setup.terrain, full_stock());
    return setup;
}

std::vector<C> legion_of(const std::string& text) {
    std::vector<C> out;
    std::stringstream names(text);
    for (std::string name; names >> name;)
        if (name != "-") out.push_back(static_cast<C>(find_creature(name)));
    return out;
}

// Setups written by game_sim --record-battles: terrain, entry side, the two
// scores, summon (0, 1 an Angel, 2 an Archangel), reinforcements, attacker,
// defender - tab separated, creature names space separated, "-" for none.
std::vector<BattleSetup> load_setups(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::fprintf(stderr, "battle_gen: cannot read %s\n", path.c_str());
        std::exit(2);
    }
    std::vector<BattleSetup> out;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        std::stringstream row(line);
        for (std::string field; std::getline(row, field, '\t');) f.push_back(field);
        if (f.size() != 8) continue;
        BattleSetup setup;
        setup.terrain = static_cast<Terrain>(find_terrain(f[0]));
        setup.attacker_side = static_cast<EntrySide>(std::atoi(f[1].c_str()));
        setup.attacker_score = std::atoi(f[2].c_str());
        setup.defender_score = std::atoi(f[3].c_str());
        setup.summon_angel = f[4] == "1";
        setup.summon_archangel = f[4] == "2";
        for (C c : legion_of(f[5])) setup.reinforcements |= creature_bit(c);
        setup.attacker = legion_of(f[6]);
        setup.defender = legion_of(f[7]);
        out.push_back(setup);
    }
    return out;
}

std::string names(const std::vector<C>& legion) {
    std::string text;
    for (C c : legion) text += (text.empty() ? "" : " ") + std::string(info(c).name);
    return text.empty() ? "-" : text;
}

std::string play(const BattleSetup& setup, const BattleAiConfig& base, std::uint64_t seed) {
    BattleAiConfig config = base;
    config.seed = seed;
    BattleAi attacker(config), defender(config);
    Rng dice(seed ^ 0x9e3779b97f4a7c15ull);
    BattleState s = start_battle(setup);
    while (s.phase != Phase::Over) {
        const Actor actor = to_act(s);
        if (actor == Actor::Chance) apply(s, chance_outcome(s, uniform01(dice)));
        else apply(s, (actor == Actor::Attacker ? attacker : defender).choose(s));
    }
    const BattleResult r = result(s);
    std::vector<C> left[2];
    // What goes back to the masterboard. An eliminated side keeps nothing,
    // even where a dead Titan's companions were still standing.
    for (int i = 0; i < s.unit_count; ++i) {
        const Side side = s.units[i].side;
        const bool gone = side == Side::Attacker ? r.attacker_eliminated : r.defender_eliminated;
        if (s.units[i].alive && !gone) left[static_cast<int>(side)].push_back(s.units[i].type);
    }
    const char outcome = r.time_loss ? 'T' : r.attacker_eliminated && r.defender_eliminated ? 'M' : r.defender_eliminated ? 'A' : 'D';
    std::ostringstream row;
    row << outcome << '\t' << static_cast<int>(s.round) << '\t' << r.attacker_points << '\t' << r.defender_points << '\t'
        << names(left[0]) << '\t' << names(left[1]);
    return row.str();
}

}  // namespace

int main(int argc, char** argv) {
    std::string legions_path, setups_path, out_path = "battles.tsv", player = "deep";
    long matchups = 1000;
    int plays = 2;
    unsigned threads = std::thread::hardware_concurrency();
    unsigned long long seed = 1;
    BattleAiConfig config = BattleAiConfig::deep();
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next = [&]() -> const char* {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "battle_gen: missing value for %s\n", arg.c_str());
                std::exit(2);
            }
            return argv[++i];
        };
        if (arg == "--legions") legions_path = next();
        else if (arg == "--setups") setups_path = next();
        else if (arg == "--out") out_path = next();
        else if (arg == "--matchups") matchups = std::atol(next());
        else if (arg == "--plays") plays = std::atoi(next());
        else if (arg == "--threads") threads = static_cast<unsigned>(std::atoi(next()));
        else if (arg == "--seed") seed = std::strtoull(next(), nullptr, 10);
        else if (arg == "--player") player = next();
        else if (arg == "--creatures") {
            std::ofstream table(next());
            table << "name\tpower\tskill\tflies\trangestrikes\tmagic\tlord\tdemilord\t"
                     "native_brambles\tnative_drift\tnative_bog\tnative_sand\tnative_volcano\tnative_slope\n";
            for (const CreatureInfo& c : kCreatures) {
                table << c.name << '\t' << int(c.power) << '\t' << int(c.skill) << '\t' << c.flies << '\t' << c.rangestrikes
                      << '\t' << c.magic_missile << '\t' << c.lord << '\t' << c.demilord;
                for (HexTerrain t : {HexTerrain::Brambles, HexTerrain::Drift, HexTerrain::Bog, HexTerrain::Sand, HexTerrain::Volcano})
                    table << '\t' << ((c.native & native_bit(t)) != 0);
                table << '\t' << c.native_slope << '\n';
            }
            return 0;
        }
        else {
            std::fprintf(stderr, "usage: battle_gen --legions FILE | --setups FILE [--matchups N] [--plays K] [--player fast|light|deep]\n"
                                 "                  [--threads T] [--seed S] [--out FILE]\n");
            return 2;
        }
    }
    if (legions_path.empty() == setups_path.empty()) {
        std::fprintf(stderr, "battle_gen: one of --legions FILE (see legion_sim --out) or --setups FILE (game_sim --record-battles)\n");
        return 2;
    }
    if (player == "fast") config = BattleAiConfig::fast();
    else if (player == "light") config = BattleAiConfig::light();
    const std::vector<Stack> stacks = legions_path.empty() ? std::vector<Stack>{} : load(legions_path);
    const std::vector<BattleSetup> given = setups_path.empty() ? std::vector<BattleSetup>{} : load_setups(setups_path);
    if (!given.empty()) matchups = static_cast<long>(given.size());

    // Each match-up has its own generator, so the output does not depend on
    // how many threads ran it.
    std::vector<std::string> rows(static_cast<std::size_t>(matchups));
    std::atomic<long> next_index{0};
    const auto work = [&] {
        for (long m; (m = next_index.fetch_add(1)) < matchups;) {
            Rng rng(seed * 1000003ull + static_cast<std::uint64_t>(m));
            const BattleSetup setup = given.empty() ? sample(stacks, rng) : given[static_cast<std::size_t>(m)];
            std::string reinforce;
            for (int c = 0; c < kCreatureCount; ++c)
                if (setup.reinforcements & (1u << c)) reinforce += (reinforce.empty() ? "" : " ") + std::string(info(static_cast<C>(c)).name);
            std::ostringstream head;
            head << m << '\t' << kTerrainName[static_cast<std::size_t>(setup.terrain)] << '\t'
                 << static_cast<int>(start_battle(setup).attacker_side) << '\t' << setup.attacker_score << '\t'
                 << setup.defender_score << '\t' << (setup.summon_archangel ? 2 : setup.summon_angel ? 1 : 0) << '\t' << (reinforce.empty() ? "-" : reinforce) << '\t'
                 << names(setup.attacker) << '\t' << names(setup.defender) << '\t';
            std::string& out = rows[static_cast<std::size_t>(m)];
            for (int k = 0; k < plays; ++k) out += head.str() + play(setup, config, rng()) + '\n';
        }
    };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max(1u, threads); ++t) pool.emplace_back(work);
    for (std::thread& t : pool) t.join();

    std::ofstream out(out_path);
    out << "matchup\tterrain\tside\tattacker_score\tdefender_score\tsummon\treinforce\tattacker\tdefender\t"
           "result\trounds\tattacker_points\tdefender_points\tattacker_left\tdefender_left\n";
    for (const std::string& row : rows) out << row;
    std::printf("wrote %ld battles to %s\n", matchups * plays, out_path.c_str());
    return 0;
}
