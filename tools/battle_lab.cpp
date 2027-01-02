// Battle lab: set up any battle and play it, watch it, or run it many times.
//
//   battle_lab [options] "<scenario>"
//
// Scenario, one line:
//   <terrain> <left|bottom|right> A[score]: creature... | D[score]: creature... [| options]
//   options: summon=angel,archangel   reinforce=troll,ogre
// e.g.
//   battle_lab "mountains bottom A[300]: titan lion lion minotaur | D: troll troll ranger | summon=angel"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "ai/battle_ai.h"
#include "ai/battle_model.h"
#include "ai/formations.h"
#include "ai/master_ai.h"
#include "engine/battle.h"
#include "engine/names.h"
#include "tools/setups.h"

using namespace bh;

namespace {

[[noreturn]] void die(const std::string& message) {
    std::fprintf(stderr, "battle_lab: %s\n", message.c_str());
    std::exit(2);
}

const char* const kUsage =
    "usage: battle_lab [options] \"<scenario>\"\n"
    "  --attacker PLAYER   who plays the attacker (default deep)\n"
    "  --defender PLAYER   who plays the defender (default deep)\n"
    "                      PLAYER fast+x or deep+x is the player under trial (--xw, --positions-trial)\n"
    "                      PLAYER is human, random, shy (stands back and shoots, never closes), rush (everything onto the enemy Titan, E110), hunter (fliers held back, then landed beside the Titan, E208), fast (one-ply AI) or deep (AI that\n"
    "                      plays each candidate placement out)\n"
    "  --d-layout K        --batch: the defender's first maneuver is the random placement K, the same in every battle (E111)\n"
    "  --samples N         deep players: playouts per candidate placement\n"
    "  --candidates N      deep players: placements examined in depth\n"
    "  --seed N            dice and player seed (default 1)\n"
    "  --batch N           play N battles and print the outcome table\n"
    "  --suite FILE        with --batch: play N battles of every scenario in FILE\n"
    "                      (one per line, # for comments) and print the totals\n"
    "  --formations        print where the defender would best stand to be attacked\n"
    "  --x-samples N, --x-candidates N   the +x player's own budget, where it is to differ\n"
    "  --game-stakes X     --batch: a Titan is worth its points + X to both players, as in a game (50), not the lab's 1,000\n"
    "  --stakes A,D        single battles: the players are told each attacking creature is worth A times its points to the game, each defending one D times\n"
    "  --d-script MOVES    the defender's maneuvers for the first rounds: 1:Ogre>B1,2:Ogre@B1>C3 (round:Creature[@from]>to)\n"
    "  --x-tree N          the +x player judges placements by a minimax search N maneuvers deep, strikes by expected hits (E084); --x-tree-defend N: the defender N deep;\n"
    "                      --x-tree-risk R: unlikely kills charged at R times the worth;\n"
    "                      --base-tree N,M: the plain deep player searches N deep (M as defender) whatever the +x player does\n"
    "  --tree-all          the plain deep player searches the tree too (--x-tree, --x-tree-defend, --x-tree-risk), so that +x differs from it only by its other options\n"
    "  --x-focus W         the +x player also weighs a placement ganging up on each enemy creature (BattleAiConfig::focus)\n"
    "  --positions-trial   only the +x player weighs holding a position (BattleAiConfig::positions)\n"
    "  --compare           with --batch: play every battle both ways round (the two\n"
    "                      players swap sides, same dice seed) and print how much\n"
    "                      better the --attacker player does than the --defender one\n"
    "  --threads T         with --compare (default: all cores)\n"
    "  --field-net FILE    the +x player values the tree's leaves by this network (train/field_net.py); --field-net-base FILE: the other player too, by this one\n"
    "  --record FILE       with --setups or --suite and --batch N: play N battles in all (on --threads), the two players as given, and append to FILE what the\n"
    "                      field network learns from: the battle at the start of every maneuver and how it ended. --explore E: this share of maneuvers take a\n"
    "                      candidate placement at random; --titan-stake X: the players value a Titan at its points + X, as in a game (default 50; 0: as the lab does)\n"
    "  --field-check FILE  print what --field-net makes of the first rows of a recorded FILE (to set beside train/field_net.py's own)\n"
    "  --setups FILE       with --batch: battles of real games (game_sim --record-battles)\n"
    "  --take FROM,COUNT   which of them (default 0,1000)\n"
    "  --xw W=V,...        the +x player's evaluation weights (BattleWeights: healthy,\n"
    "                      kill_points, threat, elevation, native_ground, titan_danger,\n"
    "                      titan_exposure, depth, wounds)\n"
    "scenario:\n"
    "  <terrain> <left|bottom|right> A[score]: creature... | D[score]: creature... [| options]\n"
    "  options: summon=angel,archangel  reinforce=troll,ogre\n"
    "example:\n"
    "  battle_lab \"mountains bottom A[300]: titan lion lion minotaur | D: troll troll ranger | summon=angel\"\n";

// --- scenario parsing ---------------------------------------------------------

std::vector<std::string> split(const std::string& text, char sep) {
    std::vector<std::string> parts;
    std::stringstream in(text);
    for (std::string part; std::getline(in, part, sep);) parts.push_back(part);
    return parts;
}

Creature creature_named(const std::string& name) {
    const int c = find_creature(name);
    if (c < 0) die("unknown creature '" + name + "'");
    return static_cast<Creature>(c);
}

// "A[300]: titan lion" -> creatures, score. `tag` is 'A' or 'D'.
void parse_legion(const std::string& text, char tag, std::vector<Creature>& out, int& score) {
    std::stringstream in(text);
    std::string head;
    in >> head;
    if (head.empty() || std::toupper(static_cast<unsigned char>(head[0])) != tag || head.back() != ':')
        die(std::string("expected '") + tag + ":' or '" + tag + "[score]:' but got '" + head + "'");
    const auto open = head.find('[');
    if (open != std::string::npos) score = std::atoi(head.c_str() + open + 1);
    for (std::string name; in >> name;) out.push_back(creature_named(name));
    if (out.empty() || out.size() > kMaxLegion) die(std::string("legion ") + tag + " needs 1 to 7 creatures");
}

BattleSetup parse_scenario(const std::string& text) {
    const std::vector<std::string> parts = split(text, '|');
    if (parts.size() < 2 || parts.size() > 3) die("scenario needs 'A: ... | D: ...'");
    BattleSetup setup;

    std::stringstream head(parts[0]);
    std::string terrain, side;
    head >> terrain >> side;
    const int t = find_terrain(terrain);
    if (t < 0) die("unknown terrain '" + terrain + "'");
    setup.terrain = static_cast<Terrain>(t);
    if (same_name(side, "right")) setup.attacker_side = EntrySide::Right;
    else if (same_name(side, "bottom")) setup.attacker_side = EntrySide::Bottom;
    else if (same_name(side, "left")) setup.attacker_side = EntrySide::Left;
    else die("entry side must be left, bottom or right, not '" + side + "'");
    std::string rest;
    std::getline(head, rest);
    parse_legion(rest, 'A', setup.attacker, setup.attacker_score);
    parse_legion(parts[1], 'D', setup.defender, setup.defender_score);

    if (parts.size() == 3) {
        std::stringstream options(parts[2]);
        for (std::string option; options >> option;) {
            const auto eq = option.find('=');
            const std::string key = option.substr(0, eq);
            if (eq == std::string::npos || (key != "summon" && key != "reinforce")) die("unknown option '" + option + "'");
            for (const std::string& name : split(option.substr(eq + 1), ',')) {
                const Creature c = creature_named(name);
                if (key == "reinforce") setup.reinforcements |= creature_bit(c);
                else if (c == Creature::Angel) setup.summon_angel = true;
                else if (c == Creature::Archangel) setup.summon_archangel = true;
                else die("only an angel or archangel can be summoned");
            }
        }
    }
    return setup;
}

// --- display ------------------------------------------------------------------

std::string short_name(Creature c) {
    if (c == Creature::Warbear) return "Wbr";
    if (c == Creature::Warlock) return "Wlk";
    return std::string(info(c).name).substr(0, 3);
}

std::string unit_name(const BattleState& s, int i) {
    const Unit& u = s.units[i];
    std::string name = info(u.type).name;
    name += u.side == Side::Attacker ? " a" : " d";
    name += std::to_string(i);
    if (u.hex >= 0) name += std::string("@") + kBattleHexLabel[static_cast<std::size_t>(u.hex)];
    return name;
}

const char* terrain_code(HexTerrain t) {
    switch (t) {
    case HexTerrain::Plains: return "  ";
    case HexTerrain::Tree: return "tr";
    case HexTerrain::Brambles: return "br";
    case HexTerrain::Drift: return "dr";
    case HexTerrain::Volcano: return "vo";
    case HexTerrain::Bog: return "bg";
    case HexTerrain::Sand: return "sa";
    case HexTerrain::Tower: return "tw";
    }
    return "??";
}

// One line of text per hex, e.g. "D4vo2 aTit0 0/9": label, hazard,
// elevation, then side + creature + unit number and hits/power.
// Odd columns sit half a hex lower, as on the board.
void print_board(const BattleState& s) {
    constexpr int kWidth = 17;
    std::vector<std::string> canvas(12, std::string(6 * kWidth, ' '));
    const Battleland& m = s.map();
    for (int h = 0; h < kBattleHexCount; ++h) {
        const auto& xy = kBattleHexXY[static_cast<std::size_t>(h)];
        const std::size_t r = static_cast<std::size_t>(2 * xy[1] + (xy[0] & 1));
        const std::size_t c = static_cast<std::size_t>(xy[0] * kWidth);
        std::string cell = std::string(kBattleHexLabel[static_cast<std::size_t>(h)]) + terrain_code(m.terrain[h]) +
                           (m.elevation[h] > 0 ? std::to_string(m.elevation[h]) : " ");
        if (s.occupant[h] >= 0) {
            const Unit& u = s.units[s.occupant[h]];
            cell += std::string(" ") + (u.side == Side::Attacker ? "a" : "d") + short_name(u.type) +
                    std::to_string(s.occupant[h]) + " " + std::to_string(u.hits) + "/" + std::to_string(u.power);
        } else {
            cell += " .";
        }
        canvas[r].replace(c, cell.size(), cell);
    }
    std::printf("\nRound %d, %s's half\n", s.round, s.active == Side::Attacker ? "attacker" : "defender");
    for (const std::string& line : canvas) std::printf("%s\n", line.c_str());
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].alive && s.units[i].hex < 0) std::printf("  off board: %s\n", unit_name(s, i).c_str());
}

void print_hexsides(const BattleState& s) {
    static const char* const names[] = {"", "dune", "cliff", "slope", "wall"};
    const Battleland& m = s.map();
    bool any = false;
    for (int h = 0; h < kBattleHexCount; ++h)
        for (int k = 0; k < 6; ++k) {
            if (m.side[h][k] == Hexside::None) continue;
            const int n = kBattleHexNeighbor[static_cast<std::size_t>(h)][static_cast<std::size_t>(k)];
            std::printf("%s%s %s>%s", any ? ", " : "Hexsides (high>low): ", names[static_cast<int>(m.side[h][k])],
                        kBattleHexLabel[static_cast<std::size_t>(h)], kBattleHexLabel[static_cast<std::size_t>(n)]);
            any = true;
        }
    if (any) std::printf("\n");
}

std::string describe(const BattleState& s, const Action& a) {
    const auto hex = [](int h) { return std::string(kBattleHexLabel[static_cast<std::size_t>(h)]); };
    switch (a.kind) {
    case Action::Move: return unit_name(s, a.unit) + " -> " + hex(a.target);
    case Action::DoneManeuver: return "end maneuver";
    case Action::Strike:
        return unit_name(s, a.unit) + (in_contact(s, a.unit, true) ? " strikes " : " rangestrikes ") +
               unit_name(s, a.target) + ": " + std::to_string(a.dice) + " dice, " + std::to_string(a.strike_number) + "+";
    case Action::DoneStrikes: return "end strikes";
    case Action::Hits: return std::to_string(a.target) + " hit" + (a.target == 1 ? "" : "s");
    case Action::Carry: return "carry " + std::to_string(s.excess) + " to " + unit_name(s, a.target);
    case Action::NoCarry: return "no carry";
    case Action::Summon: return std::string("summon ") + info(static_cast<Creature>(a.target)).name;
    case Action::Reinforce: return std::string("reinforce with ") + info(static_cast<Creature>(a.target)).name;
    }
    return "?";
}

// --- players ------------------------------------------------------------------

using Rng = std::mt19937_64;

// Uniformly random, except that it brings its creatures on before doing
// anything else, so that it at least turns up for the fight.
Action random_action(const BattleState& s, const std::vector<Action>& actions, Rng& rng) {
    std::vector<Action> entering;
    for (const Action& a : actions)
        if (a.kind == Action::Move && s.units[a.unit].hex < 0) entering.push_back(a);
    const std::vector<Action>& pool = entering.empty() ? actions : entering;
    return pool[rng() % pool.size()];
}

Action human_action(const BattleState& s, const std::vector<Action>& actions) {
    print_board(s);
    if (actions.size() == 1) return actions[0];
    for (std::size_t i = 0; i < actions.size(); ++i) std::printf("%3zu  %s\n", i, describe(s, actions[i]).c_str());
    for (;;) {
        std::printf("%s> ", to_act(s) == Actor::Attacker ? "attacker" : "defender");
        std::fflush(stdout);
        std::string line;
        if (!std::getline(std::cin, line)) std::exit(0);
        char* end = nullptr;
        const unsigned long choice = std::strtoul(line.c_str(), &end, 10);
        if (end != line.c_str() && choice < actions.size()) return actions[choice];
        std::printf("enter a number from 0 to %zu\n", actions.size() - 1);
    }
}

void print_result(const BattleState& s) {
    const BattleResult r = result(s);
    const char* outcome = r.time_loss ? "time loss: defender wins, no points"
                          : r.attacker_eliminated && r.defender_eliminated ? "mutual elimination"
                          : r.defender_eliminated ? "attacker wins" : "defender wins";
    std::printf("\nResult after round %d: %s (attacker %d points, defender %d points)\n", s.round, outcome,
                r.attacker_points, r.defender_points);
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].alive) std::printf("  survivor: %s\n", unit_name(s, i).c_str());
}

enum class Player { Human, Random, Fast, Deep, Shy, Rush, Hunter };
struct Spec {
    Player player;
    bool experiment;
};

// The attacker a person plays with rangestrikers against something slower: each creature goes where it can
// shoot and is furthest from the enemy, and never walks into contact. Returns false if no move does better.
// ponytail: distance to the nearest enemy, not where the enemy can reach; its strikes are the fast AI's.
bool shy_move(const BattleState& s, const std::vector<Action>& actions, Action& out) {
    const auto score = [&](const BattleState& t, int unit) {
        const Unit& u = t.units[unit];
        if (u.hex < 0) return -1e9;
        double nearest = 99;
        bool shoots = false;
        for (int e = 0; e < t.unit_count; ++e) {
            if (!t.units[e].alive || t.units[e].side == u.side || t.units[e].hex < 0) continue;
            nearest = std::min<double>(nearest, hex_range(u.hex, t.units[e].hex));
            shoots = shoots || can_rangestrike(t, unit, e);
        }
        return (in_contact(t, unit, false) ? -500.0 : 0.0) + (shoots ? 100.0 : 0.0) + nearest;
    };
    double best = 0;
    bool found = false;
    for (const Action& a : actions) {
        if (a.kind != Action::Move) continue;
        BattleState t = s;
        apply(t, a);
        const double gain = score(t, a.unit) - score(s, a.unit);
        if (gain > best) best = gain, out = a, found = true;
    }
    return found;
}

// What a person does to an exposed Titan (E110): every creature goes as near the enemy Titan as it can and strikes it when it
// can, whatever the mean dice say of its chances. False if there is no Titan or nothing to do for it (the AI then plays).
bool rush_action(const BattleState& s, const std::vector<Action>& actions, Action& out) {
    int titan = -1;
    for (int e = 0; e < s.unit_count; ++e)
        if (s.units[e].alive && s.units[e].type == Creature::Titan && s.units[e].hex >= 0 && s.units[e].side != (to_act(s) == Actor::Attacker ? Side::Attacker : Side::Defender)) titan = e;
    if (titan < 0) return false;
    int best = 99;
    bool found = false;
    for (const Action& a : actions) {
        if (a.kind == Action::Strike && a.target == titan) { out = a; return true; }
        if (a.kind != Action::Move) continue;
        const int was = s.units[a.unit].hex < 0 ? 99 : hex_range(s.units[a.unit].hex, s.units[titan].hex);
        const int d = hex_range(a.target, s.units[titan].hex);
        if (d < was && d < best) best = d, out = a, found = true;
    }
    return found;
}

// The line a person plays against a Titan (the user, 31 December; E208): a flier is kept as far from the enemy as it can go
// until, from round 2, a hex beside the enemy Titan is open and in its reach; then it lands there and strikes the Titan until
// one of them is dead. False if there is nothing of that to do: the AI then plays the rest.
// ponytail: a flier already at its farthest is left to the AI, which may send it forward; the summons is the AI's to call.
bool hunter_action(const BattleState& s, const std::vector<Action>& actions, Action& out) {
    const Side me = to_act(s) == Actor::Attacker ? Side::Attacker : Side::Defender;
    int titan = -1;
    for (int e = 0; e < s.unit_count; ++e)
        if (s.units[e].alive && s.units[e].type == Creature::Titan && s.units[e].hex >= 0 && s.units[e].side != me) titan = e;
    if (titan < 0) return false;
    const std::uint32_t beside = contact_hexes(s, s.units[titan].hex);
    const auto apart = [&](int hex) {
        int d = 99;
        for (int e = 0; e < s.unit_count; ++e)
            if (s.units[e].alive && s.units[e].side != me && s.units[e].hex >= 0) d = std::min(d, hex_range(hex, s.units[e].hex));
        return d;
    };
    int best = -1;
    bool found = false;
    for (const Action& a : actions) {
        if (a.kind == Action::Strike && a.target == titan && info(s.units[a.unit].type).flies) { out = a; return true; }
        if (a.kind != Action::Move || !info(s.units[a.unit].type).flies) continue;
        const int from = s.units[a.unit].hex;
        if (from >= 0 && (beside & (1u << from))) continue;  // there already
        if (s.round >= 2 && (beside & (1u << a.target))) { out = a; return true; }
        if (const int d = apart(a.target); d > best && d >= (from < 0 ? 0 : apart(from))) best = d, out = a, found = true;
    }
    return found;
}

// --d-script: the defender's maneuvers for the first rounds, "1:Ogre>B1,2:Ogre@B1>C3" (round:Creature[@from]>to),
// to measure a line of play a person found against the AI attacker. After the scripted rounds the defender's own player takes over.
struct ScriptMove {
    int round;
    std::string creature, from, to;
};
std::vector<ScriptMove> d_script, a_script;  // --a-script: the same for the attacker (E223: a person's recorded attack)

// Both sides' players for one run; each AI keeps its own plan.
long d_layout = 0;  // --d-layout K: the defender's first maneuver is the random placement K, the same in every battle of the batch (E111); 0: its own
Rng layout_rng;

struct Table {
    Player attacker, defender;
    BattleAi attacker_ai, defender_ai;
    Rng& rng;

    Action choose(const BattleState& s, const std::vector<Action>& actions) {
        if (to_act(s) == Actor::Chance) return chance_outcome(s, uniform01(rng));
        const bool a = to_act(s) == Actor::Attacker;
        const std::vector<ScriptMove>& script = a ? a_script : d_script;
        if (!script.empty() && s.round <= script.back().round)
            for (const Action& done : actions) {
                if (done.kind != Action::DoneManeuver) continue;
                for (const ScriptMove& m : script)
                    for (const Action& x : actions) {
                        if (x.kind != Action::Move || m.round != s.round) continue;
                        const auto& u = s.units[static_cast<std::size_t>(x.unit)];
                        if (m.creature == info(u.type).name && m.to == kBattleHexLabel[static_cast<std::size_t>(x.target)] &&
                            (u.hex < 0 ? m.from.empty() : m.from == kBattleHexLabel[static_cast<std::size_t>(u.hex)]))
                            return x;
                    }
                return done;
            }
        if (!a && d_layout > 0 && s.round == 1 && s.phase == Phase::Maneuver) {
            std::vector<Action> on;
            for (const Action& x : actions)
                if (x.kind == Action::Move && s.units[static_cast<std::size_t>(x.unit)].hex < 0) on.push_back(x);
            return on.empty() ? Action{Action::DoneManeuver} : on[layout_rng() % on.size()];
        }
        switch (a ? attacker : defender) {
        case Player::Shy:
            for (const Action& done : actions)
                if (Action move; done.kind == Action::DoneManeuver) return shy_move(s, actions, move) ? move : done;
            return (a ? attacker_ai : defender_ai).choose(s);
        case Player::Rush:
            if (Action move; rush_action(s, actions, move)) return move;
            return (a ? attacker_ai : defender_ai).choose(s);
        case Player::Hunter:
            if (Action move; hunter_action(s, actions, move)) return move;
            return (a ? attacker_ai : defender_ai).choose(s);
        case Player::Human: {
            const Action ai = actions.size() > 1 ? (a ? attacker_ai : defender_ai).choose(s) : actions[0];
            std::printf("  AI would: %s\n", describe(s, ai).c_str());
            return human_action(s, actions);
        }
        case Player::Random: return random_action(s, actions, rng);
        case Player::Fast:
        case Player::Deep: return (a ? attacker_ai : defender_ai).choose(s);
        }
        return actions.front();
    }
    bool human(const BattleState& s) const {
        return (to_act(s) == Actor::Attacker && attacker == Player::Human) ||
               (to_act(s) == Actor::Defender && defender == Player::Human);
    }
};

void play(const BattleSetup& setup, Table& table) {
    BattleState s = start_battle(setup);
    print_hexsides(s);
    const bool watching = table.attacker != Player::Human && table.defender != Player::Human;
    std::vector<Action> actions;
    while (s.phase != Phase::Over) {
        legal_actions(s, actions);
        const bool human = table.human(s);
        const Action a = table.choose(s, actions);
        if (watching && a.kind == Action::DoneManeuver) print_board(s);
        if (!human || actions.size() == 1 || a.kind == Action::Hits) std::printf("  %s\n", describe(s, a).c_str());
        apply(s, a);
    }
    print_board(s);
    print_result(s);
}

double worth_scale[kCreatureCount];  // --worth angel=3,gargoyle=0.5: with --game-stakes, these creatures' worth times that (what a game's judge might say of them)
double shed_scale = 1;  // --shed X: with --game-stakes, the two cheapest creatures of a side of six or more are worth X times as much (as MasterAi::stakes' stake_shed)
double game_stakes = 0;  // --game-stakes: in --batch, a Titan is worth its points + this to both players, as in a game (E110); 0: the lab's 1,000

void batch(const std::vector<BattleSetup>& setups, long per_setup, Table& table) {
    long attacker = 0, defender = 0, mutual = 0, time_loss = 0, actions_total = 0;
    long reinforced = 0, rounds = 0, attacker_dead = 0, defender_dead = 0, attacker_value = 0;
    double attacker_points = 0, defender_points = 0, attacker_score = 0;
    std::map<std::string, std::pair<long, long>> kinds[2];  // per side, per kind of creature: how many died, how many fought
    std::vector<Action> actions;
    const auto start = std::chrono::steady_clock::now();
    const long count = per_setup * static_cast<long>(setups.size());
    for (long i = 0; i < count; ++i) {
        BattleState s = start_battle(setups[static_cast<std::size_t>(i) % setups.size()]);
        layout_rng.seed(static_cast<std::uint64_t>(d_layout));
        if (game_stakes > 0) {
            Stakes k;
            for (; k.count < s.unit_count; ++k.count) k.of[k.count] = s.units[k.count].value() * worth_scale[static_cast<int>(s.units[k.count].type)] + (s.units[k.count].type == Creature::Titan ? game_stakes : 0);
            for (int u = 0; u < s.unit_count; ++u)
                if (sheds(s.units, s.unit_count, u)) k.of[u] *= shed_scale;
            table.attacker_ai.set_stakes(k), table.defender_ai.set_stakes(k);
        }
        while (s.phase != Phase::Over) {
            legal_actions(s, actions);
            const Action a = table.choose(s, actions);
            reinforced += a.kind == Action::Reinforce;
            if (d_layout > 0 && i == 0 && a.kind == Action::DoneManeuver && s.round == 1 && s.active == Side::Defender) {
                std::printf("  layout:");
                for (int u = 0; u < s.unit_count; ++u)
                    if (const Unit& unit = s.units[static_cast<std::size_t>(u)]; unit.side == Side::Defender && unit.hex >= 0)
                        std::printf(" %s@%s", short_name(unit.type).c_str(), kBattleHexLabel[static_cast<std::size_t>(unit.hex)]);
                std::printf("\n");
            }
            apply(s, a);
            ++actions_total;
        }
        const BattleResult r = result(s);
        rounds += s.round;
        for (int u = 0; u < s.unit_count; ++u) {
            auto& kind = kinds[s.units[static_cast<std::size_t>(u)].side == Side::Attacker ? 0 : 1][short_name(s.units[static_cast<std::size_t>(u)].type)];
            kind.first += !s.units[static_cast<std::size_t>(u)].alive, ++kind.second;
        }
        for (int u = 0; u < s.unit_count; ++u)
            if (const Unit& unit = s.units[static_cast<std::size_t>(u)]; !unit.alive) {
                ++(unit.side == Side::Attacker ? attacker_dead : defender_dead);
                if (unit.side == Side::Attacker) attacker_value += unit.value();
            }
        if (r.time_loss) ++time_loss;
        else if (r.attacker_eliminated && r.defender_eliminated) ++mutual;
        else if (r.defender_eliminated) ++attacker;
        else ++defender;
        attacker_points += r.attacker_points;
        defender_points += r.defender_points;
        attacker_score += material_scorer(s).attacker;
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    const double n = static_cast<double>(count);
    const auto percent = [n](long k) { return 100 * static_cast<double>(k) / n; };
    std::printf("%ld battles over %zu scenario%s\n", count, setups.size(), setups.size() == 1 ? "" : "s");
    std::printf("  attacker wins  %6.2f%%   mean points %.1f\n", percent(attacker), attacker_points / n);
    std::printf("  defender wins  %6.2f%%   mean points %.1f\n", percent(defender), defender_points / n);
    std::printf("  time loss      %6.2f%%\n", percent(time_loss));
    std::printf("  mutual         %6.2f%%\n", percent(mutual));
    std::printf("  mean outcome score for the attacker %+.1f\n", attacker_score / n);
    std::printf("  defender reinforced %.1f%%, mean last round %.2f, creatures lost: attacker %.2f (worth %.1f), defender %.2f\n", percent(reinforced),
                static_cast<double>(rounds) / n, static_cast<double>(attacker_dead) / n, static_cast<double>(attacker_value) / n, static_cast<double>(defender_dead) / n);
    for (int side = 0; side < 2; ++side) {
        std::printf("  %s dead, of those that fought:", side == 0 ? "attacker" : "defender");
        for (const auto& [name, k] : kinds[side]) std::printf(" %s %.0f%%", name.c_str(), 100.0 * static_cast<double>(k.first) / static_cast<double>(k.second));
        std::printf("\n");
    }
    std::printf("  %.0f battles/s, %.1f actions per battle\n", n / seconds, static_cast<double>(actions_total) / n);
}

// A paired comparison of two AI configurations: each battle is played twice
// from the same seed, with the players swapping sides. Reports how much more
// often (and by how much outcome score) `x` wins as attacker than `y` does
// in the same battles; zero means equal strength.
void compare(const std::vector<BattleSetup>& setups, long per_setup, const BattleAiConfig& x, const BattleAiConfig& y,
             unsigned long long seed, unsigned threads) {
    const long count = per_setup * static_cast<long>(setups.size());
    struct Pair { double win[2], score[2]; };
    std::vector<Pair> pairs(static_cast<std::size_t>(count));
    std::atomic<long> next{0};
    const auto start = std::chrono::steady_clock::now();
    const auto work = [&] {
        for (long i; (i = next.fetch_add(1)) < count;) {
            for (int swapped = 0; swapped < 2; ++swapped) {
                BattleAiConfig a = swapped ? y : x, d = swapped ? x : y;
                a.seed = d.seed = seed * 1000003ull + static_cast<std::uint64_t>(i);
                BattleAi attacker(a), defender(d);
                Rng dice(a.seed ^ 0x9e3779b97f4a7c15ull);
                BattleState s = start_battle(setups[static_cast<std::size_t>(i) % setups.size()]);
                play_out(s, attacker, defender, dice);
                const BattleResult r = result(s);
                Pair& p = pairs[static_cast<std::size_t>(i)];
                p.win[swapped] = r.time_loss || r.attacker_eliminated ? (r.defender_eliminated ? 0.5 : 0) : 1;
                p.score[swapped] = material_scorer(s).attacker;
            }
        }
    };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max(1u, threads); ++t) pool.emplace_back(work);
    for (std::thread& t : pool) t.join();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    const double n = static_cast<double>(count);
    double wx = 0, wy = 0, edge = 0, edge2 = 0, score = 0, score2 = 0;
    for (const Pair& p : pairs) {
        wx += p.win[0], wy += p.win[1];
        const double e = (p.win[0] - p.win[1]) / 2, sc = (p.score[0] - p.score[1]) / 2;
        edge += e, edge2 += e * e, score += sc, score2 += sc * sc;
    }
    const auto se = [n](double sum, double sum2) { return std::sqrt(std::max(0.0, sum2 / n - sum * sum / n / n) / n); };
    std::printf("%ld battles each way over %zu scenario%s, %.0f s\n", count, setups.size(), setups.size() == 1 ? "" : "s", seconds);
    std::printf("  attacker wins: first player %.1f%%, second player %.1f%%\n", 100 * wx / n, 100 * wy / n);
    std::printf("  first player's edge: %+.1f%% wins (s.e. %.1f), %+.1f outcome score (s.e. %.1f)\n", 100 * edge / n,
                100 * se(edge, edge2), score / n, se(score, score2));
}


// --record: battles played to the end, and of each the field at the start of every maneuver with how it turned out (ai/field_net.h).
void record(const std::vector<BattleSetup>& setups, long count, const BattleAiConfig& x, const BattleAiConfig& y, unsigned long long seed, unsigned threads,
            const std::string& path, double titan_stake) {
    std::FILE* out = std::fopen(path.c_str(), "ab");
    if (!out) die("cannot write " + path);
    std::atomic<long> next{0}, rows{0};
    std::mutex writing;
    const auto start = std::chrono::steady_clock::now();
    const auto work = [&] {
        std::vector<FieldRow> seen;
        std::vector<int> units;
        for (long i; (i = next.fetch_add(1)) < count;) {
            BattleAiConfig a = x, d = y;
            a.seed = d.seed = seed * 1000003ull + static_cast<std::uint64_t>(i);
            BattleAi ais[2] = {BattleAi(a), BattleAi(d)};
            Rng dice(a.seed ^ 0x9e3779b97f4a7c15ull);
            BattleState s = start_battle(setups[static_cast<std::size_t>(i) % setups.size()]);
            if (titan_stake > 0) {
                Stakes k;
                for (; k.count < s.unit_count; ++k.count) k.of[k.count] = s.units[k.count].value() + (s.units[k.count].type == Creature::Titan ? titan_stake : 0);
                ais[0].set_stakes(k), ais[1].set_stakes(k);
            }
            seen.clear(), units.clear();
            int last = -1;
            while (s.phase != Phase::Over) {
                const Actor actor = to_act(s);
                if (actor == Actor::Chance) {
                    apply(s, chance_outcome(s, uniform01(dice)));
                    continue;
                }
                if (const int now = s.round * 2 + static_cast<int>(s.active); s.phase == Phase::Maneuver && now != last) {
                    last = now;
                    field_features(s, seen.emplace_back());
                    units.push_back(s.unit_count);
                }
                apply(s, ais[actor == Actor::Attacker ? 0 : 1].choose(s));
            }
            const BattleResult r = result(s);
            const auto kept = [&](int u) {
                const Unit& unit = s.units[static_cast<std::size_t>(u)];
                return unit.alive && !(unit.side == Side::Attacker ? r.attacker_eliminated : r.defender_eliminated);
            };
            for (std::size_t n = 0; n < seen.size(); ++n) {
                double extra = r.attacker_points - r.defender_points;
                for (int u = 0; u < s.unit_count; ++u) {
                    if (u < units[n]) seen[n].kept[u] = kept(u);
                    else if (kept(u)) extra += (s.units[static_cast<std::size_t>(u)].side == Side::Attacker ? 1 : -1) * s.units[static_cast<std::size_t>(u)].value();
                }
                seen[n].extra = static_cast<float>(extra / 100);
            }
            const std::lock_guard<std::mutex> lock(writing);
            std::fwrite(seen.data(), sizeof(FieldRow), seen.size(), out);
            rows += static_cast<long>(seen.size());
        }
    };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max(1u, threads); ++t) pool.emplace_back(work);
    for (std::thread& t : pool) t.join();
    std::fclose(out);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("%ld battles recorded, %ld rows, %.1f battles a second\n", count, rows.load(), static_cast<double>(count) / seconds);
}

}  // namespace

int main(int argc, char** argv) {
    std::fill(std::begin(worth_scale), std::end(worth_scale), 1.0);
    Spec attacker{Player::Deep, false}, defender{Player::Deep, false};
    bool comparing = false;
    std::string setups_path;
    long take_from = 0, take_count = 1000;
    unsigned threads = std::thread::hardware_concurrency();
    std::string suite;
    BattleAiConfig deep = BattleAiConfig::deep();
    deep.weights.reach_threat = 1;  // as the game's battle player (MasterAiConfig::strong())
    BattleWeights x_weights = deep.weights;  // the +x player starts as the deep one; --xw changes what it names
    unsigned long long seed = 1;
    long batch_count = 0;
    std::string scenario;
    bool formations = false;
    bool positions_trial = false;
    int x_samples = 0, x_candidates = 0;
    int x_tree = 0, x_tree_defend = 0, base_tree = 0, base_tree_defend = 0;
    double x_tree_risk = 0, x_titan_kill = 0, x_guard = 0;
    int x_sunk = 0;
    bool tree_all = false;
    long x_tree_random = 0;
    long x_titan_back = 0, x_titan_hexes = 1;
    double x_focus = -1;  // the +x deep player's own focus (< 0: as the other's)
    double stake_a = 0, stake_d = 0;
    std::string record_path, field_check;
    const FieldNet *field_x = nullptr, *field_base = nullptr;
    double explore = 0, titan_stake = 50;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto value = [&]() -> std::string {
            if (i + 1 >= argc) die("missing value for " + arg);
            return argv[++i];
        };
        const auto player = [&]() -> Spec {
            std::string v = value();
            const bool x = v.size() > 2 && v.substr(v.size() - 2) == "+x";
            if (x) v.resize(v.size() - 2);
            if (v == "human") return {Player::Human, x};
            if (v == "random") return {Player::Random, x};
            if (v == "fast") return {Player::Fast, x};
            if (v == "shy") return {Player::Shy, x};
            if (v == "rush") return {Player::Rush, x};
            if (v == "hunter") return {Player::Hunter, x};
            if (v != "deep") die("player must be human, random, fast or deep, not '" + v + "'");
            return {Player::Deep, x};
        };
        if (arg == "--attacker") attacker = player();
        else if (arg == "--defender") defender = player();
        else if (arg == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10);
        else if (arg == "--batch") batch_count = std::atol(value().c_str());
        else if (arg == "--suite") suite = value();
        else if (arg == "--setups") setups_path = value();
        else if (arg == "--take") {  // FROM,COUNT of the --setups file
            const std::string v = value();
            take_from = std::atol(v.c_str());
            take_count = std::atol(v.substr(v.find(',') + 1).c_str());
        }
        else if (arg == "--compare") comparing = true;
        else if (arg == "--xw") {  // the +x player's evaluation weights: threat=0.5,depth=0
            std::stringstream list(value());
            for (std::string item; std::getline(list, item, ',');) {
                const std::size_t eq = item.find('=');
                const std::string key = item.substr(0, eq);
                const double v = std::atof(item.substr(eq + 1).c_str());
                BattleWeights& w = x_weights;
                double* field = key == "healthy" ? &w.healthy : key == "kill_points" ? &w.kill_points : key == "threat" ? &w.threat
                              : key == "elevation" ? &w.elevation : key == "native_ground" ? &w.native_ground
                              : key == "titan_danger" ? &w.titan_danger : key == "titan_exposure" ? &w.titan_exposure
                              : key == "depth" ? &w.depth : key == "reach_threat" ? &w.reach_threat : key == "wounds" ? &w.wounds : key == "snipe" ? &w.snipe : key == "clock_titan" ? &w.clock_titan : nullptr;
                if (!field || eq == std::string::npos) die("unknown weight '" + item + "'");
                *field = v;
            }
        }
        else if (arg == "--threads") threads = static_cast<unsigned>(std::atoi(value().c_str()));
        else if (arg == "--samples") deep.playouts = std::atoi(value().c_str());
        else if (arg == "--candidates") deep.candidates = std::atoi(value().c_str());
        else if (arg == "--formations") formations = true;
        else if (arg == "--positions-trial") positions_trial = true;
        else if (arg == "--x-samples") x_samples = std::atoi(value().c_str());
        else if (arg == "--x-candidates") x_candidates = std::atoi(value().c_str());
        else if (arg == "--x-focus") x_focus = std::atof(value().c_str());
        else if (arg == "--x-tree") x_tree = std::atoi(value().c_str());
        else if (arg == "--x-tree-defend") x_tree_defend = std::atoi(value().c_str());
        else if (arg == "--base-tree") {  // N,M: the plain deep player searches the tree N deep (M as defender), whatever --x-tree says
            const std::string v = value();
            base_tree = std::atoi(v.c_str()), base_tree_defend = std::atoi(v.substr(v.find(',') + 1).c_str());
        }
        else if (arg == "--x-tree-risk") x_tree_risk = std::atof(value().c_str());
        else if (arg == "--x-titan-kill") x_titan_kill = std::atof(value().c_str());  // E208
        else if (arg == "--x-guard") x_guard = std::atof(value().c_str());  // E220
        else if (arg == "--x-sunk") x_sunk = std::atoi(value().c_str());  // E166: the +x player writes its expected loss off its cheapest creatures, from this many playouts
        else if (arg == "--x-titan-back" && i + 1 < argc) x_titan_back = std::atol(argv[++i]);
        else if (arg == "--x-titan-hexes" && i + 1 < argc) x_titan_hexes = std::atol(argv[++i]);
        else if (arg == "--x-tree-random" && i + 1 < argc) x_tree_random = std::atol(argv[++i]);
        else if (arg == "--tree-all") tree_all = true;
        else if (arg == "--field-net") field_x = load_field_net(value());
        else if (arg == "--field-net-base") field_base = load_field_net(value());
        else if (arg == "--record") record_path = value();
        else if (arg == "--explore") explore = std::atof(value().c_str());
        else if (arg == "--titan-stake") titan_stake = std::atof(value().c_str());
        else if (arg == "--game-stakes") game_stakes = std::atof(value().c_str());
        else if (arg == "--shed") shed_scale = std::atof(value().c_str());
        else if (arg == "--worth") {
            std::stringstream list(value());
            for (std::string item; std::getline(list, item, ',');)
                if (const auto eq = item.find('='); eq != std::string::npos && find_creature(item.substr(0, eq)) >= 0) worth_scale[find_creature(item.substr(0, eq))] = std::atof(item.c_str() + eq + 1);
        }
        else if (arg == "--d-layout") d_layout = std::atol(value().c_str());
        else if (arg == "--field-check") field_check = value();
        else if (arg == "--stakes") {
            const std::string v = value();
            stake_a = std::atof(v.c_str()), stake_d = std::atof(v.substr(v.find(',') + 1).c_str());
        }
        else if (arg == "--d-script" || arg == "--a-script") {
            std::vector<ScriptMove>& script = arg == "--a-script" ? a_script : d_script;
            std::stringstream in(value());
            for (std::string item; std::getline(in, item, ',');) {
                const auto colon = item.find(':'), gt = item.find('>'), at = item.find('@');
                if (colon == std::string::npos || gt == std::string::npos) die("--d-script and --a-script items are round:Creature[@from]>to, not '" + item + "'");
                const auto end = at == std::string::npos ? gt : at;
                script.push_back({std::atoi(item.c_str()), item.substr(colon + 1, end - colon - 1), at == std::string::npos ? "" : item.substr(at + 1, gt - at - 1), item.substr(gt + 1)});
            }
        }
        else if (arg == "--help" || arg == "-h") { std::fputs(kUsage, stdout); return 0; }
        else if (arg.rfind("--", 0) == 0) die("unknown option " + arg);
        else scenario = arg;
    }
    if (!field_check.empty()) {
        if (!field_x) die("--field-check needs --field-net");
        std::FILE* f = std::fopen(field_check.c_str(), "rb");
        FieldRow row;
        float kept[kMaxUnits];
        for (int n = 0; f && n < 5 && std::fread(&row, sizeof row, 1, f) == 1; ++n) {
            std::printf("%.4f", field_net(row, kept, *field_x));
            for (int i = 0; i < kMaxUnits; ++i)
                if (row.u[i][0] != 0) std::printf(" %.4f", kept[i]);
            std::printf("\n");
        }
        return 0;
    }
    std::vector<BattleSetup> setups;
    if (!setups_path.empty()) {
        // Battles of real games (game_sim --record-battles): setups [from, from + count).
        const std::vector<BattleSetup> all = load_setups(setups_path);
        for (long k = take_from; k < std::min<long>(take_from + take_count, static_cast<long>(all.size())); ++k)
            setups.push_back(all[static_cast<std::size_t>(k)]);
        if (setups.empty() || batch_count <= 0) die("--setups needs setups and --batch N");
    } else if (!suite.empty()) {
        std::ifstream in(suite);
        if (!in) die("cannot read " + suite);
        for (std::string line; std::getline(in, line);) {
            line = line.substr(0, line.find('#'));
            if (line.find_first_not_of(" \t\r") != std::string::npos) setups.push_back(parse_scenario(line));
        }
        // BH_ESTIMATE=1: the battle model's own odds for every scenario, to set beside the fights played (calibration).
        if (std::getenv("BH_ESTIMATE")) {
            for (const BattleSetup& b : setups) {
                double p[kOutcomeClasses];
                battle_outcome_distribution(b, p);
                // ... and the playout estimator's, as the GUI's player asks it (12 playouts, the defender may hold).
                static BattleEstimator quick(12, true);
                const BattleEstimate e = quick(b);
                std::printf("estimate attacker %.3f defender %.3f mutual %.3f time %.3f playout attacker %.3f defender %.3f titan dies %.3f\n", p[0] + p[1] + p[2],
                            p[3] + p[4] + p[5], p[6], p[7], e.attacker_wins, e.defender_wins, e.defender_titan_dies);
            }
            return 0;
        }
        if (setups.empty() || batch_count <= 0) die("--suite needs scenarios and --batch N");
    } else if (scenario.empty()) {
        std::fputs(kUsage, stderr);
        return 2;
    } else {
        setups.push_back(parse_scenario(scenario));
    }

    if (formations) {
        // Where the defender would best stand to be attacked, as its first maneuver opens (ai/formations.h).
        const BattleState s = start_battle(setups.front());
        const auto label = [](const std::vector<int>& hexes) {
            std::string text;
            for (int h : hexes) text += std::string(text.empty() ? "" : " ") + kBattleHexLabel[static_cast<std::size_t>(h)];
            return text;
        };
        for (const Formation& f : defensive_formations(s, Side::Defender, 6)) {
            std::string who;
            for (std::size_t k = 0; k < f.units.size(); ++k)
                who += std::string(who.empty() ? "" : ", ") + info(s.units[f.units[k]].type).name + " " + kBattleHexLabel[static_cast<std::size_t>(f.hexes[k])];
            std::printf("score %6.1f  exchange %+5.1f  %d can strike at once from {%s}, arriving in %.1f rounds:  %s\n", f.score, f.exchange,
                        f.engaged, label(f.slots).c_str(), f.arrival, who.c_str());
        }
        return 0;
    }

    Rng rng(seed);
    const auto config = [&](Spec p) {
        BattleAiConfig c = p.player == Player::Deep || p.player == Player::Human || p.player == Player::Hunter ? deep : BattleAiConfig::fast();  // a person is shown the deep AI's choice
        c.seed = seed;
        if (p.experiment) c.weights = x_weights;
        if (positions_trial && !p.experiment) c.positions = false;
        if (p.experiment && x_samples > 0) c.playouts = x_samples;
        if (p.experiment && x_candidates > 0) c.candidates = x_candidates;
        if (p.experiment && x_focus >= 0) c.focus = x_focus;
        if (p.experiment || tree_all) c.tree = x_tree, c.tree_defend = x_tree_defend, c.tree_risk = x_tree_risk;
        if (p.experiment) c.sunk = x_sunk, c.titan_kill = x_titan_kill, c.guard = x_guard;
        if (!p.experiment && base_tree > 0) c.tree = base_tree, c.tree_defend = base_tree_defend, c.tree_risk = 0.5;  // the game's own charge, whatever the +x player is given
        if (p.experiment) c.tree_random = static_cast<int>(x_tree_random), c.titan_back = static_cast<int>(x_titan_back), c.titan_hexes = static_cast<int>(x_titan_hexes);
        c.field = p.experiment ? field_x : field_base;
        return c;
    };
    if (!record_path.empty()) {
        if (batch_count <= 0) die("--record needs --batch N");
        BattleAiConfig a = config(attacker), d = config(defender);
        a.explore = d.explore = explore;
        record(setups, batch_count, a, d, seed, threads, record_path, titan_stake);
        return 0;
    }
    if (comparing) {
        if (batch_count <= 0) die("--compare needs --batch N");
        compare(setups, batch_count, config(attacker), config(defender), seed, threads);
        return 0;
    }
    Table table{attacker.player, defender.player, BattleAi(config(attacker)), BattleAi(config(defender)), rng};
    if (stake_a > 0 || stake_d > 0) {  // --stakes A,D: as a game gives them, each creature worth this many times its points to its owner
        Stakes k;
        for (const Creature c : setups.front().attacker) k.of[k.count++] = stake_a * info(c).power * info(c).skill;
        for (const Creature c : setups.front().defender) k.of[k.count++] = stake_d * info(c).power * info(c).skill;
        table.attacker_ai.set_stakes(k), table.defender_ai.set_stakes(k);
    }
    if (batch_count > 0) batch(setups, batch_count, table);
    else play(setups.front(), table);
    return 0;
}
