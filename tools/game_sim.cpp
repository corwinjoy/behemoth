// Plays complete games between masterboard players and reports who wins.
//
//   game_sim --players ai,ai,random --games 200
//   game_sim --players ai,ai,ai --games 1 --verbose
//
//   game_sim --players model+x,model,model --games 6000 --x caution=1.5,points=0.7
//
// Players are `ai` (battles estimated by playouts), `model` (the same AI,
// battles estimated by the fitted model) or `random` (random masterboard
// play; battles by the battle AI). Add `+r` for lookahead by rollouts
// (--rollouts, --horizon, --candidates), `+l` to judge positions by the
// linear estimate instead of the network, and `+x` for the --x weights
// (horizon= and rollouts= among them) and MasterAiConfig::experiment:
// `model+r`, `model+r+l`, `ai+r+x`. `+o` draws the opening at random
// (--o-splits, --o-mulligans, --o-six, --opening-log; DESIGN.md 6.6) and
// `+0` plays the opening the AI had before that study; `+h` sees only what
// the rules show of other players' legions (DESIGN.md 6.7); `+n` judges by
// the network in --net FILE (train/standing_net.py --save). Seats rotate from
// game to game, so results are per player type and not per Tower.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "tools/setups.h"
#include "ai/battle_model.h"
#include "ai/master_ai.h"
#include "ai/standing_net.h"
#include "engine/names.h"
#include "engine/state_text.h"

#include <map>

using namespace bh;

namespace {

struct Seat {
    std::string type;
    int ai_six = -1;  // the first-turn-6 plan drawn for a +o player
    std::unique_ptr<MasterAi> ai;
    MasterAiConfig config, twin;  // --diverge: this seat's settings, and the same with --x; a fresh player of each is asked at every decision
    std::shared_ptr<BattleEstimator> estimator;
    std::mt19937_64 rng;
    std::vector<MoveSample> samples;  // --record-moves
    std::vector<GameState> states;
};

std::string describe(const GameState& s, int legion) {
    const Legion& l = s.legions[legion];
    std::string text = std::to_string(kLands[l.land].label) + ":";
    for (int c = 0; c < kCreatureCount; ++c)
        for (int k = 0; k < l.creatures[static_cast<std::size_t>(c)]; ++k) text += std::string(" ") + kCreatures[static_cast<std::size_t>(c)].name;
    return text;
}

void print_turn(const GameState& s) {
    std::printf("turn %d, player %d to move\n", s.turn, s.mover);
    for (int p = 0; p < s.player_count; ++p) {
        if (!s.players[p].alive) continue;
        std::printf("  player %d  score %d\n", p, s.players[p].score);
        for (int i = 0; i < kMaxLegions; ++i)
            if (s.legions[i].owner == p) std::printf("    %s\n", describe(s, i).c_str());
    }
}

// What the lookahead player makes of a position saved by the GUI: in the
// movement phase every candidate move with the planner's score and how its
// rollouts came out against the planner's own choice; otherwise its choice.
// The whole of a file; empty if it cannot be read.
std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

// --first "a; b": makes these moves, written as a game record writes them. False, with what could
// have been made instead on stderr, at the first that cannot be.
bool make_moves(GameState& s, const std::string& moves) {
    std::stringstream list(moves);
    for (std::string line; std::getline(list, line, ';');) {
        line.erase(0, line.find_first_not_of(' '));
        GameAction a;
        if (!find_action(s, line, a)) {
            std::fprintf(stderr, "game_sim: --first: cannot be made here: %s\n", line.c_str());
            std::vector<GameAction> legal;
            legal_actions(s, legal);
            for (const std::string& l : action_lines(s, legal)) std::fprintf(stderr, "  possible: %s\n", l.c_str());
            return false;
        }
        apply(s, a);
    }
    return true;
}

// --x: the settings a trial may give its +x players, by name.
bool set_trial(MasterAiConfig& c, const std::string& key, double v) {
    using M = MasterAiConfig;
    static const std::pair<const char*, double M::*> doubles[] = {
        {"points", &M::points}, {"line", &M::line}, {"titan", &M::titan}, {"titan_kill", &M::titan_kill}, {"enemy_loss", &M::enemy_loss}, {"titan_dent", &M::titan_dent},
        {"caution", &M::caution}, {"caution_titan", &M::caution_titan}, {"titan_stake", &M::titan_stake}, {"stake_angel", &M::stake_angel}, {"stake_shed", &M::stake_shed}, {"muster_shed", &M::muster_shed}, {"hopeless", &M::hopeless}, {"hopeless_dent", &M::hopeless_dent}, {"race", &M::race},
        {"doubt", &M::doubt}, {"titan_doubt", &M::titan_doubt}, {"prey_doubt", &M::prey_doubt}, {"hold_doubt", &M::hold_doubt},
        {"split_recruits", &M::split_recruits},
        {"core_shed", &M::core_shed}, {"titan_floor", &M::titan_floor}, {"route_entry", &M::route_entry}, {"intent_weight", &M::intent_weight}, {"pin_titan", &M::pin_titan}, {"decisive", &M::decisive}, {"policy_decisive", &M::policy_decisive}, {"hunt", &M::hunt}, {"split_sets", &M::split_sets}, {"split_prize", &M::split_prize}, {"split_strike", &M::split_strike}, {"split_doubt", &M::split_doubt}, {"lost_doubt", &M::lost_doubt}, {"titan_tower", &M::titan_tower}, {"stake_mix", &M::stake_mix}, {"mobility", &M::mobility}, {"split_judge", &M::split_judge}, {"ground_ends", &M::ground_ends},
        {"ground", &M::ground}, {"muster_set", &M::muster_set},
    };
    static const std::pair<const char*, int M::*> ints[] = {
        {"rollouts", &M::rollouts}, {"reply", &M::reply}, {"reply_rollouts", &M::reply_rollouts}, {"muster_future", &M::muster_future}, {"muster_pick", &M::muster_pick}, {"intent", &M::intent}, {"intent_part", &M::intent_part}, {"muster_skip", &M::muster_skip}, {"screen_turn", &M::screen_turn}, {"muster_rule", &M::muster_rule}, {"split_each", &M::split_each}, {"hopeless_any", &M::hopeless_any}, {"horizon", &M::horizon}, {"battle_model", &M::battle_model}, {"rank_once", &M::rank_once}, {"split_holds", &M::split_holds}, {"centre_rung", &M::centre_rung}, {"split_three", &M::split_three}, {"titan_split", &M::titan_split}, {"stake_sets", &M::stake_sets}, {"candidates", &M::candidates}, {"belief_draws", &M::belief_draws},
        {"flee_battle", &M::flee_battle}, {"flee_rollouts", &M::flee_rollouts}, {"attack_battle", &M::attack_battle},
        {"joint", &M::joint}, {"titan_keeps", &M::titan_keeps}, {"joint_rounds", &M::joint_rounds}, {"joint_top", &M::joint_top}, {"joint_finalists", &M::joint_finalists},
    };
    static const std::pair<const char*, bool M::*> bools[] = {
        {"sampled_battles", &M::sampled_battles}, {"risk_model", &M::risk_model}, {"risk_titan", &M::risk_titan}, {"risk_vacate", &M::risk_vacate}, {"risk_summon_titan", &M::risk_summon_titan}, {"tower_base", &M::tower_base}, {"muster_up", &M::muster_up}, {"lost_floor", &M::lost_floor}, {"reinforce_best", &M::reinforce_best}, {"flee_lookahead", &M::flee_lookahead}, {"policy_playouts", &M::policy_playouts}, {"redraw", &M::redraw}, {"net", &M::net}, {"muster_third", &M::muster_third}, {"cyclops_third", &M::cyclops_third}, {"doubt_alt", &M::doubt_alt}, {"titan_core", &M::titan_core},
    };
    for (const auto& [name, field] : doubles)
        if (key == name) return c.*field = v, true;
    for (const auto& [name, field] : ints)
        if (key == name) return c.*field = static_cast<int>(v), true;
    for (const auto& [name, field] : bools)
        if (key == name) return c.*field = v != 0, true;
    if (key == "battle_deep") return v != 0 ? (c.battle = BattleAiConfig::deep(), true) : true;
    if (key == "battle_healthy") return c.battle.weights.healthy = v, true;
    if (key == "battle_clock_titan") return c.battle.weights.clock_titan = v, true;
    if (key == "battle_titan_danger") return c.battle.weights.titan_danger = v, true;
    if (key == "battle_snipe") return c.battle.weights.snipe = v, true;
    if (key == "battle_titan_kill") return c.battle.titan_kill = v, true;  // E211
    if (key == "battle_guard") return c.battle.guard = v, true;  // E220
    if (key == "battle_threat") return c.battle.weights.threat = v, true;
    if (key == "battle_playouts") return c.battle.playouts = static_cast<int>(v), true;
    if (key == "battle_focus") return c.battle.focus = v, true;
    if (key == "battle_wounds") return c.battle.weights.wounds = v, true;
    if (key == "battle_tree_defend") return c.battle.tree_defend = static_cast<int>(v), true;
    if (key == "battle_tree_risk") return c.battle.tree_risk = v, true;
    if (key == "battle_titan_attacker") return c.battle.titan_back_attacker = v > 0, true;
    if (key == "battle_titan_hexes") return c.battle.titan_hexes = static_cast<int>(v), true;
    if (key == "battle_titan_back") return c.battle.titan_back = static_cast<int>(v), true;
    if (key == "battle_tree_random") return c.battle.tree_random = static_cast<int>(v), true;
    if (key == "battle_tree") return c.battle.tree = static_cast<int>(v), true;
    if (key == "battle_reach_threat") return c.battle.weights.reach_threat = v, true;
    if (key == "battle_sunk") return c.battle.sunk = static_cast<int>(v), true;
    if (key == "battle_candidates") return c.battle.candidates = static_cast<int>(v), true;
    return false;
}

bool g_trial_strong = false;  // --strong given: --explain's GUI player takes the --x settings too

int explain_snapshot(const std::string& path, const std::shared_ptr<BattleEstimator>& estimator, int rollouts, int horizon, int at, const MasterAiConfig& trial, const std::string& first = {}) {
    // A game as text (engine/state_text.h: a snapshot or a saved game), or an old snapshot: the state as it lay in memory.
    GameState s;
    std::vector<LegionTracker> known;  // from a game record: what each player has seen
    std::string bytes = read_file(path);
    while (!bytes.empty() && bytes[0] == '#') bytes.erase(0, bytes.find('\n') + 1);  // a mined position's notes
    if (bytes.rfind("behemoth", 0) == 0) {
        const std::string error = from_text(bytes, s);
        if (!error.empty()) {
            std::fprintf(stderr, "game_sim: %s: %s\n", path.c_str(), error.c_str());
            return 2;
        }
        // With a game record: the game played over, to the end or through move `at`, each player seeing what it saw.
        std::string start;
        std::vector<std::string> moves;
        bool seen = false;
        GameState r;
        if (read_record(bytes, start, moves, seen) && from_text(start, r).empty()) {
            for (int p = 0; p < r.player_count; ++p) {
                known.emplace_back(p);
                if (seen) known.back().reveal_all(r);
            }
            const std::size_t upto = at >= 0 ? std::min(moves.size(), static_cast<std::size_t>(at)) : moves.size();
            for (std::size_t i = 0; i < upto; ++i) {
                GameAction a;
                if (!find_action(r, moves[i], a)) {
                    std::fprintf(stderr, "game_sim: %s: move %d of the record cannot be made: %s\n", path.c_str(), static_cast<int>(i + 1), moves[i].c_str());
                    std::vector<GameAction> legal;
                    legal_actions(r, legal);
                    for (const std::string& line : action_lines(r, legal)) std::fprintf(stderr, "  possible there: %s\n", line.c_str());
                    return 2;
                }
                const GameState before = r;
                apply(r, a);
                for (LegionTracker& k : known) k.observe(before, a, r);
            }
            if (at < 0 && to_text(r) != to_text(s)) {
                std::printf("(the record does not lead to the position in the file - edited by hand? The position is taken as it stands, every legion seen.)\n");
                known.clear();
            } else {
                s = r;
                std::printf("after %d of the record's %d moves:\n", static_cast<int>(upto), static_cast<int>(moves.size()));
                for (std::size_t i = upto > 5 ? upto - 5 : 0; i < upto; ++i) std::printf("  %s\n", moves[i].c_str());
            }
        } else if (at >= 0) {
            std::fprintf(stderr, "game_sim: %s has no game record to play over (--at)\n", path.c_str());
            return 2;
        }
    } else if (bytes.size() == sizeof s) {
        std::memcpy(static_cast<void*>(&s), bytes.data(), sizeof s);
    }
    if (!make_moves(s, first)) return 2;  // --first: before the decision explained
    if (bytes.rfind("behemoth", 0) != 0 && (bytes.size() != sizeof s || s.player_count < 2 || s.player_count > kMaxPlayers)) {
        std::fprintf(stderr, "game_sim: %s is neither a game as text nor a snapshot from this build\n", path.c_str());
        return 2;
    }
    if (std::getenv("BEHEMOTH_AS_TEXT")) {  // an old snapshot, rewritten as text
        std::fputs(to_text(s).c_str(), stdout);
        return 0;
    }
    // A battle not yet joined is taken back to the defender's choice to flee, which is what gets asked about.
    if (s.stage == Stage::Battle) {
        const Legion& d = s.legions[s.defender];
        if (!d.count(Creature::Titan) && !d.count(Creature::Angel) && !d.count(Creature::Archangel)) s.stage = Stage::Flee;  // a lord cannot flee
    }
    print_turn(s);
    const int actor = to_act(s);
    std::printf("stage %d, roll %d, player %d to act; standings by the network:", static_cast<int>(s.stage), s.roll, actor);
    for (int p = 0; p < s.player_count; ++p) std::printf(" %.3f", net_standing(s, p));
    std::printf("\nstock:");  // what the caretaker has left (the dead do not come back)
    for (int c = 0; c < kCreatureCount; ++c) std::printf(" %s=%d", kCreatures[static_cast<std::size_t>(c)].name, s.stock[static_cast<std::size_t>(c)]);
    std::printf("\n");
    if (actor < 0) return 0;
    const auto text = [&](const GameAction& a) {
        if (a.kind == GameAction::DoneMoving) return std::string("end the movement");
        if (a.kind == GameAction::Move)
            return describe(s, a.legion) + "  ->  " + std::to_string(kLands[a.land].label) + " " + kTerrainName[static_cast<std::size_t>(kLands[a.land].terrain)] +
                   (enemy_at(s, a.land, s.mover) >= 0 ? "  (attacks " + describe(s, enemy_at(s, a.land, s.mover)) + ")" : "") + (a.teleport ? "  (teleport)" : "");
        if (a.kind == GameAction::Split) {
            std::string part = "split off";
            for (int k = 0; k < a.part_size; ++k) part += std::string(" ") + info(a.part[static_cast<std::size_t>(k)]).name;
            return part + " from " + describe(s, a.legion);
        }
        return action_text(s, a);
    };
    if (!known.empty()) {
        // What the GUI's player does here, seeing what a player sees; and what it takes the others' legions to be.
        const LegionTracker& k = known[static_cast<std::size_t>(actor)];
        std::printf("\nthe GUI's player, seeing only what %s has seen:\n", kPlayerName[actor]);
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            MasterAiConfig c = g_trial_strong ? trial : MasterAiConfig::strong();
            c.hidden = true, c.me = actor, c.seed = c.battle.seed = seed;
            MasterAi ai(c, estimator);
            ai.set_known(k);
            std::printf("  seed %d chooses: %s\n", static_cast<int>(seed), text(ai.choose(s)).c_str());
        }
        std::printf("  the others' legions as it may take them to be (4 draws; * where not what is there):\n");
        std::mt19937_64 rng(1);
        for (int d = 0; d < 4; ++d) {
            const GameState b = k.sample(s, rng);
            std::string line;
            for (int i = 0; i < kMaxLegions; ++i)
                if (b.legions[i].owner >= 0 && b.legions[i].owner != actor)
                    line += "  " + describe(b, i) + (b.legions[i].creatures != s.legions[i].creatures ? "*" : "");
            std::printf("   %s\n", line.c_str());
        }
        std::printf("\nseeing every legion:\n");
    }
    MasterAiConfig config = trial;  // --x settings, else the defaults
    config.rollouts = rollouts;
    if (horizon > 0) config.horizon = horizon;
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    // A move also with the battles of the turn played out in the lookahead: by quick players, by the battle AI.
    for (int played = 0; played <= 2 && s.stage == Stage::Move && actions.size() > 1; ++played) {
        config.attack_battle = played;
        if (played) std::printf("\nwith the turn's battles played %s:\n", played == 1 ? "quickly" : "by the battle AI");
        MasterAi planner(config, estimator);
        std::vector<std::pair<double, GameAction>> ranked;
        planner.rank_moves(s, actions, ranked);
        const bool stops = ranked.empty() || ranked.front().first <= 0;
        std::vector<std::pair<double, GameAction>> shown;
        if (stops) shown.push_back({0, {GameAction::DoneMoving}});
        for (std::size_t i = 0; i < ranked.size() && i < static_cast<std::size_t>(config.candidates); ++i) shown.push_back(ranked[i]);
        if (!stops) shown.push_back({0, {GameAction::DoneMoving}});
        std::vector<MoveRecord> log;
        planner.move_log = &log;
        const GameAction chosen = planner.choose(s);
        std::printf("planner's score, rollout gain in thousandths of standing (+- error) over the one at 0 +-0 (the planner's choice; with titan_doubt, never the Titan's own attack), move:\n");
        for (std::size_t i = 0; i < shown.size(); ++i)
            std::printf("  %7.1f  %s  %s\n", shown[i].first,
                        i < log.size() ? (std::to_string(static_cast<int>(1000 * log[i].gain)) + " +-" + std::to_string(static_cast<int>(1000 * log[i].error))).c_str() : "-",
                        text(shown[i].second).c_str());
        std::printf("chosen: %s\n", text(chosen).c_str());
        if (played == 0)  // what the battle estimate makes of each attack
            for (const auto& [score, a] : ranked) {
                if (a.kind != GameAction::Move || enemy_at(s, a.land, s.mover) < 0) continue;
                const BattleEstimate b = (*estimator)(battle_setup(s, a.legion, enemy_at(s, a.land, s.mover), static_cast<EntrySide>(a.value)));
                std::printf("  estimate: attacker wins %.2f, defender wins %.2f (a time loss among them), mutual %.2f; value left %.1f / %.1f  - %s\n", b.attacker_wins,
                            b.defender_wins, 1 - b.attacker_wins - b.defender_wins, b.attacker_left, b.defender_left, text(a).c_str());
            }
        for (std::size_t i = config.candidates; i < ranked.size(); ++i) std::printf("  %7.1f  (not examined)  %s\n", ranked[i].first, text(ranked[i].second).c_str());
        if (played < 2) continue;
        // And legion by legion, as the GUI's hint for a selected legion has it (its player's settings, seeing all).
        std::printf("\neach legion on its own, by the GUI's player:\n");
        MasterAiConfig strong = MasterAiConfig::strong();
        for (int drawn = 0; drawn <= 1; ++drawn) {
            strong.attack_battle = drawn ? 0 : MasterAiConfig::strong().attack_battle;
            MasterAi hinter(strong, estimator);
            for (int i = 0; i < kMaxLegions; ++i) {
                if (s.legions[i].owner != s.mover) continue;
                GameAction best;
                const bool moves = hinter.best_move_for(s, i, best);
                std::printf("  %s%s: %s\n", drawn ? "(battles drawn from the model) " : "", describe(s, i).c_str(), moves ? text(best).c_str() : "stays");
            }
        }
        return 0;
    }
    if (s.stage == Stage::Flee) {
        // What the flee decision weighs: the estimate of the battle, from playouts and from the model.
        const BattleSetup setup = battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side));
        BattleEstimator fitted(0);
        for (BattleEstimator* e : {estimator.get(), &fitted}) {
            const BattleEstimate b = (*e)(setup);
            std::printf("%s: attacker wins %.2f, defender wins %.2f; points %.1f / %.1f; value left %.1f of %d / %.1f of %d\n",
                        e == &fitted ? "model   " : "playouts", b.attacker_wins, b.defender_wins, b.attacker_points, b.defender_points,
                        b.attacker_left, legion_value(s, s.attacker), b.defender_left, legion_value(s, s.defender));
        }
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            const BattleEstimate b = estimate_battle(setup, 6, seed, config.battle);
            std::printf("careful  (seed %d): attacker wins %.2f; value left %.1f / %.1f\n", static_cast<int>(seed), b.attacker_wins, b.attacker_left, b.defender_left);
        }
    }
    // What standing gains over fleeing by the lookahead, in thousandths of standing (MasterAi::fight_gain).
    if (s.stage == Stage::Flee)
        for (int played = 1; played <= 2; ++played) {
            MasterAiConfig judge = config;
            judge.rollouts = 128, judge.flee_battle = played, judge.hidden = false;
            const MoveRecord g = MasterAi(judge, estimator).fight_gain(s);
            std::printf("standing gains %+.1f +- %.1f thousandths over fleeing (128 rollouts, battle played %s)\n", 1000 * g.gain, 1000 * g.error,
                        played == 1 ? "quickly" : "by the battle AI");
        }
    // At a flee choice also with the battle played out in the lookahead: by quick players, by the battle AI.
    for (int played = 0; played <= (s.stage == Stage::Flee ? 2 : 0); ++played)
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            config.seed = seed;
            config.flee_battle = played;
            MasterAi ai(config, estimator);
            std::printf("seed %d%s chooses: %s\n", static_cast<int>(seed), played == 0 ? "" : played == 1 ? ", battle played quickly" : ", battle played by the battle AI", text(ai.choose(s)).c_str());
        }
    return 0;
}

// A recorded game gone over, movement phase by movement phase: what the player did with the roll
// (all its legions' moves together), what the one-turn planner and the lookahead player would
// have done, and how the three positions compare by `rollouts` paired rollouts (everything seen;
// the turn's battles fought by quick players). A turn where what was played and what the AI plays
// differ by two standard errors is written to `out`, if given, as a position to open or --explain:
// where the played turn is ahead the AI failed to find it; where it is behind, either the player
// erred or the AI misjudges, which is for a person to say.
int review_game(const std::string& path, const std::shared_ptr<BattleEstimator>& estimator, int rollouts, int horizon, const std::string& out, int at, const MasterAiConfig& trial) {
    std::string bytes = read_file(path), start;
    std::vector<std::string> moves;
    bool seen = false;
    GameState r;
    if (!read_record(bytes, start, moves, seen) || !from_text(start, r).empty()) {
        std::fprintf(stderr, "game_sim: %s has no game record to go over\n", path.c_str());
        return 2;
    }
    std::string humans = "none";
    if (const std::size_t pos = bytes.find("\nhumans "); pos != std::string::npos) humans = bytes.substr(pos + 8, bytes.find('\n', pos + 1) - pos - 8);
    std::printf("%s: %d moves, played by a person: %s. Gains in thousandths of standing over the lookahead's turn, +- standard error (%d rollouts, %d turns ahead).\n",
                path.c_str(), static_cast<int>(moves.size()), humans.c_str(), rollouts, horizon);
    // What a turn did: every legion of the mover's that is somewhere else.
    const auto turn_text = [](const GameState& before, const GameState& after) {
        std::string text;
        for (int i = 0; i < kMaxLegions; ++i) {
            const Legion& l = before.legions[i];
            if (l.owner != before.mover || (after.legions[i].owner == l.owner && after.legions[i].land == l.land)) continue;
            const int to = after.legions[i].land;
            text += (text.empty() ? "" : "; ") + describe(before, i) + " -> " + std::to_string(kLands[to].label) + " " + kTerrainName[static_cast<std::size_t>(kLands[to].terrain)];
            if (const int foe = enemy_at(before, to, before.mover); foe >= 0) text += " (attacks " + describe(before, foe) + ")";
        }
        return text.empty() ? std::string("nothing moves") : text;
    };
    const auto moving = [](const GameState& s, int mover) { return s.stage == Stage::Move && to_act(s) == mover; };
    struct Sum {
        int turns = 0, same = 0, ahead = 0, behind = 0;
        double gain = 0;
    } sums[kMaxPlayers];
    int written = 0;
    for (std::size_t i = 0; i < moves.size();) {
        if (!moving(r, r.mover) || r.players[r.mover].turns == 0) {  // not a movement phase, or the opening
            GameAction a;
            if (!find_action(r, moves[i], a)) {
                std::fprintf(stderr, "game_sim: move %d of the record cannot be made: %s\n", static_cast<int>(i + 1), moves[i].c_str());
                return 2;
            }
            apply(r, a), ++i;
            continue;
        }
        const GameState before = r;
        const std::size_t first = i;
        for (GameAction a; i < moves.size() && moving(r, before.mover) && find_action(r, moves[i], a); ++i) apply(r, a);
        if (r.stage == Stage::Move) continue;  // the record ends in the phase, or the roll was made again
        MasterAiConfig config;
        config.rollouts = rollouts, config.horizon = horizon, config.attack_battle = 1;
        config.seed = 1000 + first;
        MasterAiConfig plain = config;
        plain.rollouts = 0;
        MasterAiConfig tried = trial;  // the lookahead player under trial (--x); judged by the plain one's rollouts
        tried.rollouts = rollouts, tried.horizon = horizon, tried.attack_battle = 1, tried.seed = config.seed;
        std::vector<GameState> afters;  // the lookahead's turn, the turn played, the planner's
        for (const MasterAiConfig& c : {tried, plain}) {
            MasterAi ai(c, estimator);
            GameState s = before;
            while (moving(s, before.mover)) apply(s, ai.choose(s));
            afters.push_back(s);
        }
        afters.insert(afters.begin() + 1, r);
        const bool same = turn_text(before, afters[0]) == turn_text(before, afters[1]);
        const std::vector<MoveRecord> gains = MasterAi(config, estimator).compare(afters, before.mover);
        const MoveRecord played = gains[1];
        const int verdict = same ? 0 : played.gain > 2 * played.error ? 1 : played.gain < -2 * played.error ? -1 : 0;
        Sum& sum = sums[before.mover];
        ++sum.turns, sum.same += same, sum.ahead += verdict > 0, sum.behind += verdict < 0, sum.gain += same ? 0 : played.gain;
        std::printf("\nmove %d, turn %d, %s rolls %d%s\n", static_cast<int>(first), before.turn, kPlayerName[before.mover], before.roll,
                    same ? "  (the lookahead plays the same)" : verdict > 0 ? "  ** PLAYED AHEAD **" : verdict < 0 ? "  ** PLAYED BEHIND **" : "");
        std::printf("  played     %+5.0f +-%3.0f  %s\n", 1000 * played.gain, 1000 * played.error, turn_text(before, afters[1]).c_str());
        std::printf("  lookahead      0       %s\n", turn_text(before, afters[0]).c_str());
        std::printf("  planner    %+5.0f +-%3.0f  %s\n", 1000 * gains[2].gain, 1000 * gains[2].error, turn_text(before, afters[2]).c_str());
        if (!same && !out.empty())  // both turns as made, for playing on from (tools/turn_playouts.sh): which is ahead in play, whatever the rollouts say?
            for (int k = 0; k < 2; ++k) {
                std::string text = to_text(afters[static_cast<std::size_t>(k)]);
                text.insert(text.find('\n') + 1, std::string("# ") + kPlayerName[before.mover] + (k ? " played: " : " lookahead: ") + turn_text(before, afters[static_cast<std::size_t>(k)]) + "\n");
                if (std::FILE* f = std::fopen((out + "/after-" + std::to_string(first) + (k ? "-played" : "-lookahead") + ".behemoth").c_str(), "w")) std::fputs(text.c_str(), f), std::fclose(f);
            }
        if ((verdict != 0 || static_cast<int>(first) == at) && !out.empty()) {
            std::string text = to_text(before);
            char note[160];
            std::snprintf(note, sizeof note, "%+.0f +- %.0f thousandths of standing over the lookahead's turn, %d rollouts", 1000 * played.gain, 1000 * played.error, rollouts);
            const std::string notes = std::string("# ") + path + ", move " + std::to_string(first) + ": " + kPlayerName[before.mover] + " rolls " + std::to_string(before.roll) +
                                      ".\n# played (" + note + "): " + turn_text(before, afters[1]) + "\n# lookahead: " + turn_text(before, afters[0]) + "\n";
            text.insert(text.find('\n') + 1, notes);
            const std::string name = out + "/" + (verdict > 0 ? "ahead" : verdict < 0 ? "behind" : "level") + "-" + std::to_string(first) + ".behemoth";
            if (std::FILE* f = std::fopen(name.c_str(), "w")) {
                std::fputs(text.c_str(), f);
                std::fclose(f);
                ++written;
            }
        }
        std::fflush(stdout);
    }
    std::printf("\nplayer: movement phases, the lookahead plays the same, played ahead by 2 errors, behind by 2 errors, mean gain where different\n");
    for (int p = 0; p < r.player_count; ++p)
        std::printf("  %-6s %3d %3d %3d %3d  %+.1f\n", kPlayerName[p], sums[p].turns, sums[p].same, sums[p].ahead, sums[p].behind,
                    1000 * sums[p].gain / std::max(1, sums[p].turns - sums[p].same));
    if (!out.empty()) std::printf("%d positions written to %s\n", written, out.c_str());
    return 0;
}

// --battles FILE: every battle of a saved game's record against the deep battle player's own
// playouts of it. The margin is the value the attacker has left less the defender's, seen from
// Every maneuver a person made in the battles of a saved game, as the game's tree search sees it: was the
// placement among the search's candidates, and what does the search make of it beside its own choice?
// ponytail: no stakes (the creatures at their points), so a Titan or a muster piece counts as any other.
// --review-centre FILE: for every movement phase of a saved game, each legion of the mover's that the roll lets into
// a Tundra or the Mountains: the best creature of that land's line it could muster there, and whether it went.
// One line a legion ("C ..."), and one ("P ...") for each legion holding a pair of Warbears, Minotaurs, Giants or
// Dragons whether it can get there or not. For tools outside to count (E137).
double g_review_discount = 0;  // --review-centre with --discount: the "P" rows, by planned_growth at this flat chance of living a turn
int g_review_musters = 4;

int review_centre(const std::string& path, const std::shared_ptr<BattleEstimator>& estimator, const MasterAiConfig& now) {
    std::string bytes = read_file(path), start;
    std::vector<std::string> moves;
    bool seen = false;
    GameState r;
    if (!read_record(bytes, start, moves, seen) || !from_text(start, r).empty()) return std::fprintf(stderr, "game_sim: %s has no game record to go over\n", path.c_str()), 2;
    std::string humans;
    if (const std::size_t pos = bytes.find("\nhumans "); pos != std::string::npos) humans = bytes.substr(pos + 8, bytes.find('\n', pos + 1) - pos - 8);
    using C = Creature;
    const C line[] = {C::Troll, C::Lion, C::Warbear, C::Minotaur, C::Giant, C::Dragon, C::Colossus};  // by rung
    std::vector<GameAction> acts;
    for (std::size_t i = 0; i < moves.size();) {
        const bool phase = r.stage == Stage::Move && to_act(r) == r.mover;
        const GameState before = r;
        const int at = static_cast<int>(i);  // for --explain --at
        if (phase) {
            for (GameAction a; i < moves.size() && r.stage == Stage::Move && to_act(r) == before.mover && find_action(r, moves[i], a); ++i) apply(r, a);
            if (r.stage == Stage::Move) continue;  // the record ends in the phase, or the roll was made again
            const char* who = humans.find(kPlayerName[before.mover]) != std::string::npos ? "human" : "AI";
            legal_actions(before, acts);
            GameState today = before;  // "N" rows: the same phase as the player given (--x, 16 rollouts) plays it, seeing every legion
            for (MasterAi ai(now, estimator); today.stage == Stage::Move && to_act(today) == before.mover;) apply(today, ai.choose(today));
            for (int l = 0; l < kMaxLegions; ++l) {
                const Legion& g = before.legions[l];
                if (g.owner != before.mover) continue;
                const bool titan = g.creatures[static_cast<std::size_t>(C::Titan)] > 0;
                int pair = -1;
                for (int k = 2; k < 6; ++k)
                    if (g.creatures[static_cast<std::size_t>(line[k])] >= 2) pair = k;
                int best = -2, land = -1, foe = -1;  // -1: a centre land with nothing of the line to muster
                for (const GameAction& a : acts) {
                    if (a.kind != GameAction::Move || a.legion != l) continue;
                    const Terrain t = kLands[a.land].terrain;
                    if (t != Terrain::Tundra && t != Terrain::Mountains) continue;
                    const std::uint32_t can = g.height() < 7 ? muster_options(g.creatures, t, before.stock) : 0;
                    int rung = -1;
                    for (int k = 0; k < 7; ++k)
                        if (can >> static_cast<int>(line[k]) & 1) rung = k;
                    if (rung > best) best = rung, land = a.land, foe = enemy_at(before, a.land, before.mover);
                }
                const int to = r.legions[l].owner == g.owner ? r.legions[l].land : g.land;
                if (best > -2)
                    std::printf("C %s turn %d height %d %s can %s in %d %s went %s to %d | %s\n", who, before.players[before.mover].turns, g.height(), titan ? "titan" : "other",
                                best < 0 ? "nothing" : info(line[best]).name, kLands[land].label, foe >= 0 ? "enemy" : "free",
                                kLands[to].terrain == Terrain::Tundra || kLands[to].terrain == Terrain::Mountains ? "in" : to == g.land ? "stayed" : "elsewhere", kLands[to].label, describe(before, l).c_str());
                // "U": the same for every land - the best creature the roll offers the legion anywhere free of enemies, and
                // what the land it ended in offered (its own land if it stayed: nothing).
                const auto pts = [](int c) { return info(static_cast<C>(c)).power * info(static_cast<C>(c)).skill; };
                const auto recruit = [&](Terrain t) {
                    int top = -1;
                    const std::uint32_t can = g.height() < 7 ? muster_options(g.creatures, t, before.stock) : 0;
                    for (int c = 0; c < kCreatureCount; ++c)
                        if ((can >> c & 1) && (top < 0 || pts(c) > pts(top))) top = c;
                    return top;
                };
                int offer = -1;
                for (const GameAction& a : acts)
                    if (a.kind == GameAction::Move && a.legion == l && enemy_at(before, a.land, before.mover) < 0)
                        if (const int c = recruit(kLands[a.land].terrain); c >= 0 && (offer < 0 || pts(c) > pts(offer))) offer = c;
                for (const char* row : {"U", "N"}) {
                    if (offer < 0) continue;
                    const GameState& end = *row == 'U' ? r : today;
                    const int to = end.legions[l].owner == g.owner ? end.legions[l].land : g.land;
                    const int took = to == g.land ? -1 : recruit(kLands[to].terrain);
                    std::printf("%s %s turn %d height %d %s offer %s took %s %s at %d\n", row, who, before.players[before.mover].turns, g.height(), titan ? "titan" : "other", info(static_cast<C>(offer)).name,
                                took < 0 ? "nothing" : info(static_cast<C>(took)).name, to == g.land ? "stayed" : enemy_at(before, to, before.mover) >= 0 ? "attacked" : "moved", at);
                }
                // "P" (31 December, the user's study): the empty-board plan's value (planned_growth) of the best free land
                // the roll allows or of staying, of where the legion went as played, and as the player given plays it.
                if (g_review_discount > 0 && g.height() < 7) {
                    const auto went = [&](const GameState& end) { return end.legions[l].owner == g.owner ? end.legions[l].land : -1; };
                    const int u = went(r), n = went(today);
                    int options = 0;
                    for (const GameAction& a : acts) options += a.kind == GameAction::Move && a.legion == l && enemy_at(before, a.land, before.mover) < 0;
                    const bool clear = u >= 0 && n >= 0 && (u == g.land || enemy_at(before, u, before.mover) < 0) && (n == g.land || enemy_at(before, n, before.mover) < 0);
                    if (options > 1 && clear)  // neither attacked, and there was a choice
                        for (const double line : {1.0, 1.5, 2.0})
                            for (const double d : {0.85, 0.9, 0.95, 0.98})
                                for (const int m : {2, 4, 6}) {
                                    g_study_line = line;
                                    const auto value = [&](int to) { return planned_growth(g.creatures, to, to != g.land, m, before.stock, -d); };
                                    double top = value(g.land);
                                    for (const GameAction& a : acts)
                                        if (a.kind == GameAction::Move && a.legion == l && enemy_at(before, a.land, before.mover) < 0) top = std::max(top, value(a.land));
                                    std::printf("P %s turn %d height %d %s line %.1f d %.2f m %d best %.2f played %.2f now %.2f same %d\n", who, before.players[before.mover].turns, g.height(),
                                                titan ? "titan" : "other", line, d, m, top, value(u), value(n), u == n);
                                }
                    g_study_line = 1;
                }
                // "R" (29 December): a legion with two Trolls or two Lions outside the centre - how near an entry land it stood
                // (entry_near), and how near it ended as played and as the player given plays it; 1 also for a centre land.
                const bool centre_now = kLands[g.land].terrain == Terrain::Tundra || kLands[g.land].terrain == Terrain::Mountains;
                if (!centre_now && g.height() < 7 && (g.creatures[static_cast<std::size_t>(C::Troll)] >= 2 || g.creatures[static_cast<std::size_t>(C::Lion)] >= 2)) {
                    const auto near = [&](const GameState& end) {
                        const int to = end.legions[l].owner == g.owner ? end.legions[l].land : g.land;
                        return kLands[to].terrain == Terrain::Tundra || kLands[to].terrain == Terrain::Mountains ? 1.0 : entry_near(to);
                    };
                    std::printf("R %s turn %d %s near %.3f played %.3f now %.3f\n", who, before.players[before.mover].turns, titan ? "titan" : "other", entry_near(g.land), near(r), near(today));
                }
                if (pair >= 0)
                    std::printf("P %s turn %d %s pair %s reach %s\n", who, before.players[before.mover].turns, titan ? "titan" : "other", info(line[pair]).name,
                                best >= std::min(pair + 2, 6) ? "next-rung" : best > -2 ? "centre" : "no");
            }
            continue;
        }
        GameAction a;
        if (!find_action(r, moves[i], a)) return std::fprintf(stderr, "game_sim: move %d of the record cannot be made: %s\n", static_cast<int>(i + 1), moves[i].c_str()), 2;
        apply(r, a), ++i;
    }
    return 0;
}

int review_maneuvers(const std::string& path, const MasterAiConfig& config) {
    std::string bytes = read_file(path), start;
    std::vector<std::string> moves;
    bool seen = false;
    GameState r;
    if (!read_record(bytes, start, moves, seen) || !from_text(start, r).empty()) {
        std::fprintf(stderr, "game_sim: %s has no game record to go over\n", path.c_str());
        return 2;
    }
    std::string humans;
    if (const std::size_t pos = bytes.find("\nhumans "); pos != std::string::npos) humans = bytes.substr(pos + 8, bytes.find('\n', pos + 1) - pos - 8);
    const auto where = [](const BattleState& b, Side side) {
        std::string text;
        for (int i = 0; i < b.unit_count; ++i)
            if (const Unit& u = b.units[i]; u.side == side && u.alive)
                text += std::string(" ") + info(u.type).name + (u.hex >= 0 ? std::string("@") + kBattleHexLabel[static_cast<std::size_t>(u.hex)] : "-off");
        return text;
    };
    // Alike creatures may change places: the same kinds, as hurt, on the same hexes.
    const auto same = [](const BattleState& a, const BattleState& b, Side side) {
        const auto stand = [&](const BattleState& s) {
            std::vector<std::array<int, 3>> v;
            for (int i = 0; i < s.unit_count; ++i)
                if (const Unit& u = s.units[i]; u.side == side && u.alive) v.push_back({static_cast<int>(u.type), u.hits, u.hex});
            std::sort(v.begin(), v.end());
            return v;
        };
        return stand(a) == stand(b);
    };
    std::printf("%s (a person: %s). Values are the tree search's, for the side moving; 'in' = the person's placement was a candidate.\n", path.c_str(), humans.c_str());
    BattleState began{};
    int from = -1, total = 0, among = 0, at_least = 0;
    double short_of = 0;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        GameAction a;
        if (!find_action(r, moves[i], a)) {
            std::fprintf(stderr, "game_sim: move %d of the record cannot be made: %s\n", static_cast<int>(i + 1), moves[i].c_str());
            return 2;
        }
        const bool battle = r.stage == Stage::Battle && r.battle.phase == Phase::Maneuver;
        const Side side = r.battle.active;
        const int owner = battle ? r.legions[side == Side::Attacker ? r.attacker : r.defender].owner : -1;
        const bool person = battle && humans.find(kPlayerName[owner]) != std::string::npos;
        if (person && from < 0) began = r.battle, from = static_cast<int>(i + 1);
        apply(r, a);
        if (r.stage != Stage::Battle) from = -1;
        if (from < 0 || !(a.kind == GameAction::Battle && a.battle.kind == Action::DoneManeuver)) continue;
        const BattleState ended = r.stage == Stage::Battle ? r.battle : began;
        if (r.stage == Stage::Battle) {
            BattleAi ai(config.battle);
            BattleAi::Audit audit;
            audit.also = &ended;
            ai.audit = &audit;
            ai.choose(began);
            if (audit.rated.size() > 1) {
                const double played = audit.rated.back().second;
                audit.rated.pop_back();
                std::size_t best = 0;
                bool in = false;
                for (std::size_t k = 0; k < audit.rated.size(); ++k) {
                    if (audit.rated[k].second > audit.rated[best].second) best = k;
                    in = in || same(audit.rated[k].first, ended, side);
                }
                const double top = audit.rated[best].second;
                ++total, among += in, at_least += played >= top - 1e-9, short_of += std::min(played - top, 0.0);
                std::printf("move %d, land %d, round %d, %s: %d candidates, the person's %s, valued %.1f against the search's best %.1f (%+.1f)\n", from,
                            kLands[r.legions[r.defender].land].label, began.round, side == Side::Attacker ? "attacker" : "defender", static_cast<int>(audit.rated.size()),
                            in ? "in" : "NOT in", played, top, played - top);
                std::printf("    person:%s\n    search:%s\n", where(ended, side).c_str(), where(audit.rated[best].first, side).c_str());
                // Who is right? Both positions fought to the end by the game's battle player on both sides, with dice.
                if (std::abs(played - top) > 5) {
                    double mean[2], won[2];
                    for (int which = 0; which < 2; ++which) {
                        const BattleState& from_here = which ? audit.rated[best].first : ended;
                        const int fights = 16;
                        std::atomic<int> next{0}, wins{0};
                        std::atomic<long> margin{0};
                        std::vector<std::thread> pool;
                        for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t)
                            pool.emplace_back([&] {
                                for (int f; (f = next++) < fights;) {
                                    BattleAiConfig c = config.battle;
                                    c.seed = static_cast<std::uint64_t>(f) * 2 + 11;
                                    BattleAi attacker(c);
                                    c.seed += 1;
                                    BattleAi defender(c);
                                    std::mt19937_64 dice(static_cast<std::uint64_t>(f) + 5);
                                    BattleState s = from_here;
                                    play_out(s, attacker, defender, dice);
                                    long m = 0;
                                    for (int u = 0; u < s.unit_count; ++u)
                                        if (s.units[u].alive && !s.units[u].slain()) m += (s.units[u].side == side ? 1 : -1) * s.units[u].value();
                                    const BattleResult res = result(s);
                                    margin += m, wins += side == Side::Attacker ? res.defender_eliminated && !res.attacker_eliminated : !res.defender_eliminated;
                                }
                            });
                        for (std::thread& th : pool) th.join();
                        mean[which] = static_cast<double>(margin) / fights, won[which] = 100.0 * wins / fights;
                    }
                    std::printf("    fought on 16 times: from the person's, margin %.0f and %.0f%% won; from the search's, margin %.0f and %.0f%% won\n", mean[0], won[0], mean[1], won[1]);
                }
            }
        }
        from = -1;
    }
    std::printf("%d maneuvers by a person: %d were among the candidates; %d were valued as high as the search's best; the rest fell short by %.1f on average\n", total, among,
                at_least, total > at_least ? short_of / (total - at_least) : 0.0);
    return 0;
}

// A person's strikes in a saved game beside the battle player's own choice in the same position (E107).
// ponytail: no stakes, as in review_maneuvers; and a different striker first is only counted, since the order alone may not matter.
int review_strikes(const std::string& path, const MasterAiConfig& config) {
    std::string bytes = read_file(path), start;
    std::vector<std::string> moves;
    bool seen = false;
    GameState r;
    if (!read_record(bytes, start, moves, seen) || !from_text(start, r).empty()) {
        std::fprintf(stderr, "game_sim: %s has no game record to go over\n", path.c_str());
        return 2;
    }
    std::string humans;
    if (const std::size_t pos = bytes.find("\nhumans "); pos != std::string::npos) humans = bytes.substr(pos + 8, bytes.find('\n', pos + 1) - pos - 8);
    const auto text = [](const BattleState& b, const Action& a) {
        const auto unit = [&](int i) { return std::string(info(b.units[i].type).name) + "@" + kBattleHexLabel[static_cast<std::size_t>(b.units[i].hex)]; };
        switch (a.kind) {
            case Action::Strike: return unit(a.unit) + " strikes " + unit(a.target) + " (" + std::to_string(a.dice) + " dice at " + std::to_string(a.strike_number) + ")";
            case Action::Carry: return "carries to " + unit(a.target);
            case Action::NoCarry: return std::string("no carry");
            default: return std::string("done striking");
        }
    };
    int total = 0, same = 0, order = 0, target = 0, declared = 0, stop = 0, carry = 0;
    double gap = 0, gap_won = 0;
    int gaps = 0;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        GameAction a;
        if (!find_action(r, moves[i], a)) {
            std::fprintf(stderr, "game_sim: move %d of the record cannot be made: %s\n", static_cast<int>(i + 1), moves[i].c_str());
            return 2;
        }
        const BattleState& b = r.battle;
        if (r.stage == Stage::Battle && a.kind == GameAction::Battle && (b.phase == Phase::Strike || b.phase == Phase::StrikeBack) && to_act(b) != Actor::Chance) {
            const Side side = to_act(b) == Actor::Attacker ? Side::Attacker : Side::Defender;
            std::vector<Action> legal;
            legal_actions(b, legal);
            if (legal.size() > 1 && humans.find(kPlayerName[r.legions[side == Side::Attacker ? r.attacker : r.defender].owner]) != std::string::npos) {
                BattleAi ai(config.battle);
                const Action mine = a.battle, its = ai.choose(b);
                ++total;
                const char* what = nullptr;
                if (mine == its) ++same;
                else if (mine.kind == Action::Carry || mine.kind == Action::NoCarry) ++carry, what = "carry";
                else if (mine.kind != its.kind) ++stop, what = "stops or goes on";
                else if (mine.unit != its.unit) ++order;
                else if (mine.target != its.target) ++target, what = "target";
                else ++declared, what = "declared";
                if (what) std::printf("move %d, land %d, round %d, %s: the person %s; the AI %s\n", static_cast<int>(i + 1), kLands[r.legions[r.defender].land].label, b.round, what, text(b, mine).c_str(), text(b, its).c_str());
                if (what) {  // who is right: both fought on by the game's battle player, the same dice. ponytail: review_maneuvers's loop again, one thread
                    double mean[2] = {}, won[2] = {};
                    const int fights = 64;
                    for (int which = 0; which < 2; ++which)
                        for (int f = 0; f < fights; ++f) {
                            BattleAiConfig c = config.battle;
                            c.seed = static_cast<std::uint64_t>(f) * 2 + 11;
                            BattleAi attacker(c);
                            c.seed += 1;
                            BattleAi defender(c);
                            std::mt19937_64 dice(static_cast<std::uint64_t>(f) + 5);
                            BattleState s = b;
                            apply(s, which ? its : mine);
                            play_out(s, attacker, defender, dice);
                            for (int u = 0; u < s.unit_count; ++u)
                                if (s.units[u].alive && !s.units[u].slain()) mean[which] += (s.units[u].side == side ? 1.0 : -1.0) * s.units[u].value() / fights;
                            const BattleResult res = result(s);
                            won[which] += 100.0 / fights * (side == Side::Attacker ? res.defender_eliminated && !res.attacker_eliminated : !res.defender_eliminated);
                        }
                    std::printf("    fought on %d times: the person's, margin %.1f and %.0f%% won; the AI's, margin %.1f and %.0f%% won\n", fights, mean[0], won[0], mean[1], won[1]);
                    gap += mean[0] - mean[1], gap_won += won[0] - won[1], ++gaps;
                }
            }
        }
        apply(r, a);
    }
    if (gaps) std::printf("where they differ (%d), fought on: the person's is ahead by %.1f in margin and %.1f%% in wins on average\n", gaps, gap / gaps, gap_won / gaps);
    std::printf("%d strike choices by a person: %d as the AI's; %d another creature first; %d another target; %d another declaration; %d stop/go on; %d carry\n", total, same, order, target, declared, stop, carry);
    return 0;
}

// the person's side where a person fought; far above the playouts' is a battle the AI plays worse
// than it was played (or luck: the last column says how many playouts did as well).
int review_battles(const std::string& path, int playouts, const MasterAiConfig& trial) {
    std::string bytes = read_file(path), start;
    std::vector<std::string> moves;
    bool seen = false;
    GameState r;
    if (!read_record(bytes, start, moves, seen) || !from_text(start, r).empty()) {
        std::fprintf(stderr, "game_sim: %s has no game record to go over\n", path.c_str());
        return 2;
    }
    std::string humans;
    if (const std::size_t pos = bytes.find("\nhumans "); pos != std::string::npos) humans = bytes.substr(pos + 8, bytes.find('\n', pos + 1) - pos - 8);
    // As the estimate counts it: an Angel summoned from another legion is no gain alive and a loss dead.
    const auto margin = [](const Unit* units, int count, int began) {
        double m = 0;
        for (int i = 0; i < count; ++i) {
            const Unit& u = units[i];
            const bool lives = u.alive && !u.slain();
            if (i >= began && u.side == Side::Attacker) m -= lives ? 0 : u.value();
            else if (lives) m += u.side == Side::Attacker ? u.value() : -u.value();
        }
        return m;
    };
    std::printf("%s (a person: %s). Margin: attacker's value left less defender's, from the person's side if one fought.\n", path.c_str(), humans.c_str());
    std::printf("  move  land  played  playouts' mean +- sd  did as well  battle\n");
    BattleSetup setup;
    GameState begin;
    BattleState last{};
    std::string what;
    double sign = 1;
    bool fighting = false, person = false;
    int other = 0;  // the owner of the side the person did not play
    for (std::size_t i = 0; i < moves.size(); ++i) {
        GameAction a;
        if (!find_action(r, moves[i], a)) {
            std::fprintf(stderr, "game_sim: move %d of the record cannot be made: %s\n", static_cast<int>(i + 1), moves[i].c_str());
            return 2;
        }
        if (r.stage == Stage::Battle && !fighting) {
            fighting = true;
            begin = r;
            setup = battle_setup(r, r.attacker, r.defender, static_cast<EntrySide>(r.legions[r.attacker].entry_side));
            const std::string att = kPlayerName[r.legions[r.attacker].owner], def = kPlayerName[r.legions[r.defender].owner];
            person = humans.find(att) != std::string::npos || humans.find(def) != std::string::npos;
            sign = humans.find(def) != std::string::npos ? -1 : 1;
            other = r.legions[sign < 0 ? r.attacker : r.defender].owner;
            what = std::to_string(kLands[r.legions[r.defender].land].label) + "  " + att + " " + describe(r, r.attacker) + " on " + def + " " + describe(r, r.defender);
        }
        if (r.stage == Stage::Battle) last = r.battle;
        apply(r, a);
        if (r.stage == Stage::Battle) last = r.battle;
        if (!fighting || r.stage == Stage::Battle) continue;
        fighting = false;
        // ponytail: the units as they stood before the battle's last action, so the last strike's dead still count as alive.
        const int began = static_cast<int>(setup.attacker.size() + setup.defender.size());
        // --playouts -1: only the person's battles as battle_lab --setups reads them (tests/scenarios/person-battles.tsv),
        // each under a comment with the person's side and margin.
        if (playouts < 0) {
            if (person) std::printf("# move %d, land %s: the person %s, margin %.0f%s\n%s", static_cast<int>(i + 1), what.c_str(), sign < 0 ? "defender" : "attacker", sign * margin(last.units, last.unit_count, began), r.players[other].alive ? "" : ", the other player out", setup_row(setup).c_str());
            continue;
        }
        std::vector<BattleSample> samples;
        samples.reserve(static_cast<std::size_t>(playouts));
        estimate_battle(setup, playouts, 1000 + i, BattleAiConfig::deep(), &samples, nullptr, static_cast<int>(std::thread::hardware_concurrency()));
        const double played = sign * margin(last.units, last.unit_count, began);
        double sum = 0, squares = 0;
        int as_well = 0;
        for (const BattleSample& b : samples) {
            const double m = sign * margin(b.units.data(), b.unit_count, began);
            sum += m, squares += m * m, as_well += m >= played;
        }
        const double n = static_cast<double>(samples.size()), mean = sum / n, sd = std::sqrt(std::max(squares / n - mean * mean, 0.0));
        std::printf("%6d  %s%7.0f  %8.0f +- %-5.0f  %5.0f%%  %s\n", static_cast<int>(i + 1), person ? "*" : " ", played, mean, sd, 100.0 * as_well / n, what.c_str());
        // The battle again as the game's own players fight it (the GUI's: its battle AI as the game sets it, told what each creature is
        // worth to the game), and with the attacker's player as --x sets it.
        for (const bool tried : {false, true}) {
            if (tried && !std::getenv("BH_TRIED")) break;  // ponytail: the --x pass only when asked for; make it a flag if it is used again
            const int fights = 48;
            std::atomic<int> next{0}, attacker_won{0}, defender_won{0}, as_good{0};
            std::atomic<long> margins{0};
            std::vector<std::thread> pool;
            for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t)
                pool.emplace_back([&] {
                    for (int f; (f = next++) < fights;) {
                        GameState g = begin;
                        std::vector<std::unique_ptr<MasterAi>> ais;
                        for (int p = 0; p < g.player_count; ++p) {
                            MasterAiConfig c = tried && p == g.legions[g.attacker].owner ? trial : MasterAiConfig{};
                            c.seed = c.battle.seed = static_cast<std::uint64_t>(f) * 100 + static_cast<std::uint64_t>(p);
                            ais.push_back(std::make_unique<MasterAi>(c, std::make_shared<BattleEstimator>(0)));
                        }
                        std::mt19937_64 dice(static_cast<std::uint64_t>(f) + 7);
                        const int att = g.attacker, def = g.defender;
                        std::vector<GameAction> actions;
                        BattleState end = g.battle;
                        while (g.stage == Stage::Battle) {
                            end = g.battle;
                            const int actor = to_act(g);
                            if (actor == kChance) {
                                legal_actions(g, actions);
                                double u = uniform01(dice);
                                std::size_t k = 0;
                                for (; k + 1 < actions.size(); ++k)
                                    if ((u -= probability(g, actions[k])) < 0) break;
                                apply(g, actions[k]);
                            } else {
                                apply(g, ais[static_cast<std::size_t>(actor)]->choose(g));
                            }
                        }
                        const bool a = g.legions[att].height() > 0, d = g.legions[def].height() > 0;
                        attacker_won += a && !d, defender_won += d && !a;
                        const double m = sign * margin(end.units, end.unit_count, began);
                        margins += std::lround(m), as_good += m >= played;
                    }
                });
            for (std::thread& t : pool) t.join();
            std::printf("        the game's players, %s: attacker wins %d, defender wins %d of %d; margin %.0f, %d did as well as was played\n", tried ? "attacker as --x" : "as they are", attacker_won.load(), defender_won.load(), fights, static_cast<double>(margins.load()) / fights, as_good.load());
        }
    }
    return 0;
}

// Flee choices recorded by --record-flee, each judged by `reference` paired
// rollouts that fight the battle out with the battle AI and play on
// (fight_gain): the expected gain in standing from standing rather than
// fleeing. Against that, each flee rule's choice and what it gives up.
// The rules decide seeing the position whole, as the reference does.
int evaluate_flee(const std::string& path, const std::shared_ptr<BattleEstimator>& estimator, int reference, int mode, int reference_horizon, int horizon, int rollouts, unsigned threads) {
    std::vector<GameState> states;
    if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
        for (GameState s; std::fread(&s, sizeof s, 1, f) == 1;) states.push_back(s);
        std::fclose(f);
    }
    if (states.empty()) {
        std::fprintf(stderr, "game_sim: no flee choices in %s\n", path.c_str());
        return 2;
    }
    struct Row {
        MoveRecord truth;
        bool fight[4];  // the formula alone, the lookahead as it is, mode 1, mode 2
        double attacker_wins;
    };
    const char* names[4] = {"formula alone", "flee_battle=0", "flee_battle=1", "flee_battle=2"};
    std::vector<Row> rows(states.size());
    std::atomic<std::size_t> next{0};
    const auto work = [&] {
        for (std::size_t i; (i = next.fetch_add(1)) < states.size();) {
            const GameState& s = states[i];
            Row& r = rows[i];
            MasterAiConfig judge;
            judge.rollouts = reference, judge.horizon = reference_horizon, judge.flee_battle = mode, judge.doubt = 0;
            judge.seed = 7777 + i;
            r.truth = MasterAi(judge, estimator).fight_gain(s);
            const BattleSetup setup = battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side));
            r.attacker_wins = (*estimator)(setup).attacker_wins;
            for (int m = 0; m < 4; ++m) {
                MasterAiConfig c;
                c.rollouts = m == 0 ? 0 : rollouts, c.horizon = horizon, c.flee_battle = m == 0 ? 0 : m - 1;
                c.seed = 1 + i;
                MasterAi ai(c, estimator);
                r.fight[m] = m == 0 ? !ai.should_flee(s) : ai.choose(s).kind == GameAction::Fight;
            }
        }
    };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max(1u, threads); ++t) pool.emplace_back(work);
    for (auto& t : pool) t.join();

    int clear_fight = 0, clear_flee = 0;
    for (const Row& r : rows) clear_fight += r.truth.gain > 2 * r.truth.error, clear_flee += r.truth.gain < -2 * r.truth.error;
    std::printf("%zu flee choices, judged by %d rollouts to horizon %d (battle played by %s)\n", rows.size(), reference, reference_horizon,
                mode == 1 ? "the quick players" : "the battle AI");
    std::printf("  standing is clearly better (2 SE) for fighting in %d, for fleeing in %d\n", clear_fight, clear_flee);
    std::printf("  rule                  fights  agrees  loss per choice (thousandths of standing)  on the clear ones: agrees\n");
    for (int m = 0; m < 4; ++m) {
        int fights = 0, agree = 0, clear = 0, clear_agree = 0;
        double loss = 0, loss2 = 0;
        for (const Row& r : rows) {
            const double g = r.truth.gain;
            fights += r.fight[m];
            agree += r.fight[m] == (g > 0);
            const double l = r.fight[m] ? std::max(0.0, -g) : std::max(0.0, g);
            loss += l, loss2 += l * l;
            if (std::abs(g) > 2 * r.truth.error) ++clear, clear_agree += r.fight[m] == (g > 0);
        }
        const double n = static_cast<double>(rows.size()), mean = loss / n;
        std::printf("  %-20s  %5.1f%%  %5.1f%%  %6.2f +- %.2f  %5.1f%%\n", names[m], 100.0 * fights / n, 100.0 * agree / n, 1000 * mean,
                    1000 * std::sqrt(std::max(0.0, loss2 / n - mean * mean) / n), clear ? 100.0 * clear_agree / clear : 0.0);
    }
    // Where the quick estimate gives the defence no chance: does fighting still pay?
    int hopeless = 0, hopeless_fight = 0;
    double hopeless_gain = 0;
    for (const Row& r : rows)
        if (r.attacker_wins > 0.95) ++hopeless, hopeless_fight += r.truth.gain > 0, hopeless_gain += r.truth.gain;
    if (hopeless)
        std::printf("  quick estimate gives the attacker >95%%: %d choices, fighting better in %d, mean gain of fighting %.2f thousandths\n", hopeless,
                    hopeless_fight, 1000 * hopeless_gain / hopeless);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> types = {"ai", "ai", "ai"};
    long games = 20;
    int turn_limit = 600, playouts = 16;
    unsigned threads = std::thread::hardware_concurrency();
    unsigned long long seed = 1;
    bool verbose = false;
    bool differ = false;  // count, by round, the movement decisions the planner with the --x weights makes otherwise
    std::atomic<long> differ_seen[12] = {}, differ_other[12] = {};
    bool hold_estimate = false;  // battle estimates: the defender may stand back and wait (the GUI's have it)
    int at = -1;  // --explain: this many moves of the file's game record
    std::string explain;  // a position saved by the GUI's Snapshot button
    std::string muster_study;
    Counts study_stock = [] { Counts s; s.fill(99); return s; }();
    std::string plan_study;  // --plan-study "Creature Creature ...": what planned_growth (E186) says for a legion on every land
    double study_enemy = 0;  // --muster-study: the strongest enemy legion's points; the discount then goes by the legion's strength (E154)
    double study_shed = 0;  // --shed: muster_shed for --muster-study
    int study_musters = 4;  // --musters: --plan-study's horizon
    double study_discount = 1;  // --muster-study: the chance a legion is there on its next turn
    bool study_fitted = false;  // --muster-study by the fitted battle values (E142)
    bool show_turn = false;  // with --from: only the movement phase in hand is played, and printed as the record has moves
    std::string mine;  // --mine DIR: each game stops at one movement phase of rounds 11 to 15, written there as a position
    std::string diverge;  // --diverge DIR: each game stops at the first masterboard decision the --x settings would make otherwise; the position and both choices go to DIR (for tools/flagged_playon.sh)
    std::string from, first_moves;  // --from: every game starts at this position; --first: after these moves of it ("a; b")
    std::string review, review_out;  // a saved game to go over turn by turn; where to write the turns that differ
    std::string dump_titan;  // directory: the position before each Titan attack after which its player was put out within a round
    std::atomic<int> dumped{0};
    // --lifetimes: of the legions a player has as its turn begins, how many are gone by its next turn. By Titan's legion
    // or not, by its points against the strongest enemy legion's (under 0.5, to 0.8, to 1.25, over), and by the player's
    // turn (1-5, 6-10, 11-20, later): [..][0] legion-turns, [..][1] of them gone.
    // ponytail: a legion is its slot; one lost and its slot taken again by a split within the round counts as kept.
    bool lifetimes = std::find(argv, argv + argc, std::string("--lifetimes")) != argv + argc;
    static std::atomic<long> life[2][4][4][2];
    std::string centre;  // --review-centre: see review_centre
    std::string maneuvers;  // --maneuvers: a saved game whose maneuvers by a person are set against the tree search's candidates and values
    std::string battles;  // --battles: a saved game whose battles are set against the deep player's playouts of them
    std::string record;  // file for the standing model's training rows
    std::vector<int> o_splits = {0, 1, 2, 3, 4, 5, 6}, o_six = {0, 1, 2, 3, 4}, o_mulligans;
    for (int m = 0; m < 64; ++m) o_mulligans.push_back(m);
    bool first_six = false;
    std::string opening_log;  // one row per player: what it did on its first turn and how it ended
    std::string record_battles;  // file: the setup of every battle fought, for battle_gen --setups
    std::string record_flee;  // file: every flee choice met, as raw GameStates, for --flee-eval
    std::string record_attacks;  // --record-attacks FILE.tsv (E102): every attack and every turn, with the judge's standing of the mover before and after and how the game ended
    std::string record_moves;  // PREFIX: every lookahead move decision's candidates, their features and gains (.tsv), and
                               // its position (.pos/.leg/.reach)
    std::string flee_eval;  // such a file: each choice judged by many rollouts, and the flee rules scored against that
    int eval_rollouts = 256, eval_mode = 2, eval_horizon = 0;
    std::string record_net;  // PREFIX of the .pos, .leg and .reach files for the standing network
    const NetWeights* other_net = nullptr;  // --net FILE: the network the +n players judge by
    const NetWeights* base_net = nullptr;   // --net-base FILE: the network the others judge by, in place of the built-in
    const FieldNet *field_x = nullptr, *field_base = nullptr;  // --field-net, --field-net-base
    MasterAiConfig trial;  // what the +x players use
    MasterAiConfig style;  // what the +s players use (--style-x): a scripted opponent, idea 36
    MasterAiConfig base;   // what the others use: the default, or with --strong (given before any --x) the GUI's
    int rollouts = 64, horizon = 1, candidates = 12;  // 64 from 27 December (E150, E151: +4.4 +- 0.94 over 16)
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "game_sim: missing value for %s\n", arg.c_str());
                std::exit(2);
            }
            return argv[++i];
        };
        if (arg == "--players") {
            types.clear();
            std::stringstream list(next());
            for (std::string t; std::getline(list, t, ',');) types.push_back(t);
        } else if (arg == "--games") games = std::atol(next().c_str());
        else if (arg == "--turns") turn_limit = std::atoi(next().c_str());
        else if (arg == "--playouts") playouts = std::atoi(next().c_str());
        else if (arg == "--threads") threads = static_cast<unsigned>(std::atoi(next().c_str()));
        else if (arg == "--seed") seed = std::strtoull(next().c_str(), nullptr, 10);
        else if (arg == "--verbose") verbose = true;
        else if (arg == "--explain") explain = next();
        else if (arg == "--muster-study") muster_study = next();
        else if (arg == "--plan-study") plan_study = next();
        else if (arg == "--fitted") study_fitted = true;
        else if (arg == "--discount") study_discount = std::atof(next().c_str());
        else if (arg == "--musters") study_musters = std::atoi(next().c_str());
        else if (arg == "--enemy") study_enemy = std::atof(next().c_str());
        else if (arg == "--shed") study_shed = std::atof(next().c_str());
        else if (arg == "--stock") {  // --stock "Ranger=0 Gorgon=3": what the caretaker has left; the rest plentiful
            std::istringstream in(next());
            for (std::string item; in >> item;) {
                const std::size_t eq = item.find('=');
                const int k = find_creature(item.substr(0, eq));
                if (k < 0 || eq == std::string::npos) return std::fprintf(stderr, "--stock: %s\n", item.c_str()), 2;
                study_stock[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(std::atoi(item.c_str() + eq + 1));
            }
        }
        else if (arg == "--lifetimes") {}  // read where it is used
        else if (arg == "--review") review = next();
        else if (arg == "--review-out") review_out = next();
        else if (arg == "--from") from = next();
        else if (arg == "--mine") mine = next();
        else if (arg == "--diverge") diverge = next();
        else if (arg == "--first") first_moves = next();
        else if (arg == "--show-turn") show_turn = true;
        else if (arg == "--at") at = std::atoi(next().c_str());
        else if (arg == "--hold-estimate") hold_estimate = true;
        else if (arg == "--dump-titan-deaths") dump_titan = next();
        else if (arg == "--differ") differ = true;
        else if (arg == "--record") record = next();
        else if (arg == "--record-net") record_net = next();
        else if (arg == "--record-battles") record_battles = next();
        else if (arg == "--record-flee") record_flee = next();
        else if (arg == "--record-moves") record_moves = next();
        else if (arg == "--record-attacks") record_attacks = next();
        else if (arg == "--battles") battles = next();
        else if (arg == "--maneuvers") maneuvers = next();
        else if (arg == "--review-centre") centre = next();
        else if (arg == "--strikes") return review_strikes(next(), [&] { MasterAiConfig c; return c; }());
        else if (arg == "--flee-eval") flee_eval = next();
        else if (arg == "--eval-rollouts") eval_rollouts = std::atoi(next().c_str());
        else if (arg == "--eval-mode") eval_mode = std::atoi(next().c_str());  // the reference's battles: 2 the battle AI, 1 the quick players
        else if (arg == "--eval-horizon") eval_horizon = std::atoi(next().c_str());  // the reference's horizon (default: --horizon)
        else if (arg == "--net") other_net = load_net_weights(next());
        else if (arg == "--net-base") base_net = load_net_weights(next());
        else if (arg == "--field-net") field_x = load_field_net(next());  // +f seats: their battle search values its leaves by this network (E100)
        else if (arg == "--field-net-base") field_base = load_field_net(next());  // and the other seats by this one
        else if (arg == "--net-check") {  // PREFIX: the --net network's answers on the first 8 recorded positions,
            const std::string prefix = next();  // to hold beside the "check:" lines train/standing_net.py --save prints
            const auto slurp = [&](const char* ext) {
                std::vector<unsigned char> bytes;
                if (std::FILE* f = std::fopen((prefix + ext).c_str(), "rb")) {
                    bytes.resize(1 << 20);  // the first 8 positions are well within a megabyte
                    bytes.resize(std::fread(bytes.data(), 1, bytes.size(), f));
                    std::fclose(f);
                }
                return bytes;
            };
            const auto pos = slurp(".pos"), leg = slurp(".leg"), reach = slurp(".reach"), land = slurp(".land"), fight = slurp(".fight");
            std::size_t l = 0, r = 0;
            for (int i = 0; i < 8; ++i) {
                PositionRow row;
                std::memcpy(&row, pos.data() + static_cast<std::size_t>(i) * sizeof row, sizeof row);
                double p[kMaxPlayers];
                net_standing(row, reinterpret_cast<const LegionRow*>(leg.data()) + l, reach.data() + r, p, other_net,
                             land.data() + l * kNetExtras, fight.data() + r);
                std::printf("check:");
                for (double v : p) std::printf(" %.4f", v);
                std::printf("\n");
                l += row.legions, r += static_cast<std::size_t>(row.legions) * row.legions;
            }
            return 0;
        }
        else if (arg == "--opening-log") opening_log = next();
        else if (arg == "--o-first-six") first_six = true;  // seat g % n's first roll is a 6 (and its plan for one is measured)
        else if (arg == "--o-splits" || arg == "--o-six" || arg == "--o-mulligans") {  // what +o players draw from
            std::vector<int>& list = arg == "--o-splits" ? o_splits : arg == "--o-six" ? o_six : o_mulligans;
            list.clear();
            std::stringstream items(next());
            for (std::string item; std::getline(items, item, ',');) list.push_back(std::atoi(item.c_str()));
        }
        else if (arg == "--rollouts") rollouts = std::atoi(next().c_str());
        else if (arg == "--horizon") horizon = std::atoi(next().c_str());
        else if (arg == "--strong") base = trial = style = MasterAiConfig::strong(), g_trial_strong = true;  // rollouts and horizon still from the flags
        else if (arg == "--candidates") candidates = std::atoi(next().c_str());
        else if (arg == "--x" || arg == "--base-x" || arg == "--style-x") {  // weights for the +x players: points=0.7,caution=1.5; --base-x: for the others (E109)
            MasterAiConfig& to = arg == "--x" ? trial : arg == "--style-x" ? style : base;
            std::stringstream list(next());
            for (std::string item; std::getline(list, item, ',');) {
                const std::size_t eq = item.find('=');
                const std::string key = item.substr(0, eq);
                const double v = std::atof(item.substr(eq + 1).c_str());
                if (!set_trial(to, key, v)) {
                    std::fprintf(stderr, "game_sim: unknown weight %s\n", key.c_str());
                    return 2;
                }
            }
        }
        else {
            std::fprintf(stderr, "usage: game_sim [--players ai,model,ai+x,random,...] [--games N] [--turns LIMIT]\n"
                                 "                [--playouts N] [--threads T] [--seed S] [--verbose] [--x weight=value,...]\n"
                                 "                [--explain FILE.behemoth]  (what the lookahead makes of a game saved by the GUI: a snapshot or a saved game)\n"
                                 "                [--hold-estimate]  (battle estimates in which the defender may stand back and wait, as the GUI's are)\n"
                                 "                [--maneuvers FILE.behemoth]  (every maneuver a person made in a saved game's battles: was it among the tree search's candidates, and its value beside the search's best)\n"
                                 "                [--battles FILE.behemoth]  (every battle of a saved game against the deep battle player's playouts of it; --playouts N, default 64)\n"
        "                [--review FILE.behemoth [--review-out DIR]]  (a saved game gone over: each movement phase as played, as the lookahead\n"
                                 "                    and the planner would play it, compared by --rollouts rollouts --horizon turns ahead; the turns that differ\n"
                                 "                    by two standard errors, and the one at move --at, written to DIR as positions; --x sets the lookahead player)\n"
                                 "                [--from FILE.behemoth [--first \"MOVE; MOVE\"]]  (every game starts at this position, after these moves of it)\n"
                "                [--mine DIR]  (each game stops at a movement phase of rounds 11 to 15 and is written to DIR as a position)\n"
                "                [--show-turn]  (with --from: each game is the movement phase in hand alone, printed as a game record has it)\n"
                "                [--at N]  (with --explain: the position after N moves of the file's game record, seen as its player saw it)\n"
                                 "                [--rollouts N] [--horizon TURNS] [--candidates N]\n"
                                 "                [--record FILE]  (each player's standing inputs every turn, and whether it won)\n"
                                 "                [--net FILE]  (the network +n players judge by)  [--net-base FILE]  (the others', not the built-in)\n");
            return 2;
        }
    }
    const int n = static_cast<int>(types.size());
    if (n < 2 || n > kMaxPlayers) {
        std::fprintf(stderr, "game_sim: 2 to 6 players\n");
        return 2;
    }
    if (verbose) threads = 1, games = 1;

    const auto estimator = std::make_shared<BattleEstimator>(playouts, hold_estimate);
    if (!battles.empty()) return review_battles(battles, playouts < 0 ? -1 : std::max(playouts, 64), trial);
    if (!centre.empty()) {
        MasterAiConfig now = trial;
        now.rollouts = rollouts, now.horizon = horizon, now.attack_battle = 1;
        g_review_discount = study_discount < 1 ? study_discount : 0, g_review_musters = study_musters;
        return review_centre(centre, estimator, now);
    }
    if (!maneuvers.empty()) return review_maneuvers(maneuvers, trial);
    if (!review.empty()) return review_game(review, estimator, rollouts, horizon, review_out, at, trial);
    if (muster_study == "values") {
        // --muster-study values: what one, two and three of a creature alone can expect to add by mustering in ten turns,
        // averaged over every land they might stand on, for each of them; beside the creature's own worth.
        std::printf("%-10s %6s   %s\n", "creature", "worth", "muster value each, in a legion of one, two, three of it");
        for (int k = 0; k < kCreatureCount; ++k) {
            if (kCreatures[static_cast<std::size_t>(k)].lord) continue;
            Counts one{};
            one[static_cast<std::size_t>(k)] = 1;
            std::printf("%-10s %6.1f  ", kCreatures[static_cast<std::size_t>(k)].name, muster_ahead(Counts{}, 0, 1, k, study_fitted, study_discount, &study_stock, study_enemy, study_shed));
            for (int count = 1; count <= 3; ++count) {
                Counts c{};
                c[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(count);
                double sum = 0;
                for (std::size_t land = 0; land < kLandCount; ++land) sum += muster_ahead(c, static_cast<int>(land), 10, -1, study_fitted, study_discount, &study_stock, study_enemy, study_shed);
                std::printf(" %7.1f", sum / static_cast<double>(kLandCount) / count);
            }
            std::printf("\n");
            std::fflush(stdout);
        }
        return 0;
    }
    if (!muster_study.empty()) {
        // --muster-study "LAND Creature Creature ...": a legion alone on the board. For each creature it could muster where
        // it stands, the worth of that muster plus what it can then expect to add in the turns after, by turns looked ahead.
        std::istringstream in(muster_study);
        int land = 0;
        in >> land;
        Counts c{};
        for (std::string name; in >> name;) {
            const int k = find_creature(name);
            if (k < 0) return std::fprintf(stderr, "unknown creature %s\n", name.c_str()), 2;
            ++c[static_cast<std::size_t>(k)];
        }
        const int found = find_land(land);
        if (found < 0) return std::fprintf(stderr, "unknown land %d\n", land), 2;
        const std::size_t at = static_cast<std::size_t>(found);
        const std::uint32_t options = muster_options(c, kLands[at].terrain, study_stock);
        static const int depths[] = {1, 2, 3, 4, 6, 8, 10, 12};
        std::printf("%s (%s)\n%-10s", muster_study.c_str(), kTerrainName[static_cast<std::size_t>(kLands[at].terrain)], "turns:");
        for (const int d : depths) std::printf("%7d", d);
        std::printf("\n");
        for (int m = -1; m < kCreatureCount; ++m) {
            if (m >= 0 && !(options & (1u << m))) continue;
            std::printf("%-10s", m < 0 ? "nothing" : kCreatures[static_cast<std::size_t>(m)].name);
            for (const int d : depths) std::printf("%7.1f", muster_ahead(c, static_cast<int>(at), d, m, study_fitted, study_discount, &study_stock, study_enemy, study_shed));
            std::printf("\n");
        }
        return 0;
    }
    if (!plan_study.empty()) {
        // For a legion alone on the board, four musters ahead: by terrain, what it musters on arriving and what arriving is
        // worth; the lands best and worst to stand on; and the line it follows (the best muster, then the best after it...).
        Counts c{};
        std::istringstream in(plan_study);
        for (std::string name; in >> name;) {
            const int k = find_creature(name);
            if (k < 0) return std::fprintf(stderr, "unknown creature %s\n", name.c_str()), 2;
            ++c[static_cast<std::size_t>(k)];
        }
        const double enemy = study_discount < 1 ? -study_discount : study_enemy > 0 ? study_enemy : 100;  // --discount: a flat chance of living a turn
        const int musters = study_musters;
        muster_ahead(Counts{}, 0, 0, -1, false, 1, nullptr, 0, study_shed);  // sets the shed charge for planned_growth (--shed)
        std::printf("== %s\n", plan_study.c_str());
        std::map<int, std::map<int, int>> takes;  // terrain -> creature -> lands
        std::map<int, double> worth_of;           // terrain -> best arriving value
        std::vector<std::pair<double, int>> stand;
        double mean = 0;
        for (int l = 0; l < static_cast<int>(kLandCount); ++l) {
            int took = -1;
            const double go = planned_growth(c, l, true, musters, study_stock, enemy, &took);
            const int t = static_cast<int>(kLands[static_cast<std::size_t>(l)].terrain);
            ++takes[t][took];
            worth_of[t] = std::max(worth_of[t], go);
            stand.emplace_back(planned_growth(c, l, false, musters, study_stock, enemy), l);
            mean += stand.back().first / kLandCount;
        }
        std::printf("  arriving:");
        for (const auto& [t, by] : takes) {
            std::printf(" %s", kTerrainName[static_cast<std::size_t>(t)]);
            for (const auto& [m, n] : by) std::printf(" %s", m < 0 ? "-" : kCreatures[static_cast<std::size_t>(m)].name);
            std::printf(" (%.0f);", worth_of[t]);
        }
        std::sort(stand.rbegin(), stand.rend());
        std::printf("\n  standing: mean %.1f; best", mean);
        for (int i = 0; i < 5; ++i) std::printf(" %d %s %.1f,", kLands[static_cast<std::size_t>(stand[static_cast<std::size_t>(i)].second)].label, kTerrainName[static_cast<std::size_t>(kLands[static_cast<std::size_t>(stand[static_cast<std::size_t>(i)].second)].terrain)], stand[static_cast<std::size_t>(i)].first);
        std::printf(" worst %d %s %.1f\n  line:", kLands[static_cast<std::size_t>(stand.back().second)].label, kTerrainName[static_cast<std::size_t>(kLands[static_cast<std::size_t>(stand.back().second)].terrain)], stand.back().first);
        for (int step = musters; step > 0; --step) {  // the best muster anywhere, then on from it
            double best = 0;
            int m = -1, where = -1;
            for (int l = 0; l < static_cast<int>(kLandCount); ++l) {
                int took = -1;
                const double go = planned_growth(c, l, true, step, study_stock, enemy, &took);
                if (took >= 0 && go > best) best = go, m = took, where = l;
            }
            if (m < 0) break;
            std::printf(" %s in the %s,", kCreatures[static_cast<std::size_t>(m)].name, kTerrainName[static_cast<std::size_t>(kLands[static_cast<std::size_t>(where)].terrain)]);
            ++c[static_cast<std::size_t>(m)];
            int height = 0;
            for (const auto n : c) height += n;
            if (height >= kMaxLegion) break;  // ponytail: the line stops at seven; the shedding is inside planned_growth
        }
        std::printf("\n");
        return 0;
    }
    if (!explain.empty()) return explain_snapshot(explain, estimator, rollouts > 0 ? rollouts : 8, horizon, at, trial, first_moves);
    const auto model = std::make_shared<BattleEstimator>(0), refit = std::make_shared<BattleEstimator>(0);
    refit->model = 1;
    if (!flee_eval.empty()) return evaluate_flee(flee_eval, estimator, eval_rollouts, eval_mode, eval_horizon > 0 ? eval_horizon : horizon, horizon, rollouts, threads);
    std::vector<std::atomic<long>> wins(static_cast<std::size_t>(n));
    std::atomic<long> draws{0}, unfinished{0}, turns{0}, next_game{0};
    // The line yardstick (plan of 1 January, step 0): by seat type, musters by creature, moves into the inner ring and movement phases.
    std::vector<std::array<std::atomic<long>, kCreatureCount + 2>> lines(static_cast<std::size_t>(n));
    std::atomic<long> joint[4] = {};  // MasterAi::joint_counts, over every seat
    std::atomic<long> screens[3] = {};  // MasterAi::screen_counts
    // By entry of --players: games in which that player was put out (its Titan killed), the
    // player-turns that took in total, and games in which it was the first out.
    std::vector<std::atomic<long>> out(static_cast<std::size_t>(n)), out_turns(static_cast<std::size_t>(n)), first_out(static_cast<std::size_t>(n));
    // ... and of those, put out in a battle its Titan's legion began, or within a round after one.
    std::vector<std::atomic<long>> out_attacking(static_cast<std::size_t>(n)), out_after(static_cast<std::size_t>(n));
    std::FILE* rows = record.empty() ? nullptr : std::fopen(record.c_str(), "w");
    std::FILE* pos_file = record_net.empty() ? nullptr : std::fopen((record_net + ".pos").c_str(), "wb");
    std::FILE* leg_file = record_net.empty() ? nullptr : std::fopen((record_net + ".leg").c_str(), "wb");
    std::FILE* reach_file = record_net.empty() ? nullptr : std::fopen((record_net + ".reach").c_str(), "wb");
    std::FILE* land_file = record_net.empty() ? nullptr : std::fopen((record_net + ".land").c_str(), "wb");    // the extras
    std::FILE* fight_file = record_net.empty() ? nullptr : std::fopen((record_net + ".fight").c_str(), "wb");
    std::FILE* battles_file = record_battles.empty() ? nullptr : std::fopen(record_battles.c_str(), "w");
    std::FILE* flee_file = record_flee.empty() ? nullptr : std::fopen(record_flee.c_str(), "wb");
    std::FILE* attacks_file = record_attacks.empty() ? nullptr : std::fopen(record_attacks.c_str(), "w");
    if (attacks_file) std::fputs("game\tturn\tplayer\tkind\twon_battle\tbefore\tafter\theight\tvalue\tdef_value\ttitan\theight_after\tvalue_after\tgone\twon_game\tp_win\tp_titan\tp_left\tfought\tdied\n", attacks_file);
    std::FILE* moves_file = record_moves.empty() ? nullptr : std::fopen((record_moves + ".tsv").c_str(), "w");
    std::FILE* move_pos = moves_file ? std::fopen((record_moves + ".pos").c_str(), "wb") : nullptr;
    std::FILE* move_leg = moves_file ? std::fopen((record_moves + ".leg").c_str(), "wb") : nullptr;
    std::FILE* move_reach = moves_file ? std::fopen((record_moves + ".reach").c_str(), "wb") : nullptr;
    if (moves_file) {
        std::fputs("game\tseat\tdecision\tgain\terror\tposition\ttoken\tland", moves_file);
        for (int k = 0; k < kMoveFeatures; ++k) std::fprintf(moves_file, "\tf%d", k);
        std::fputs("\n", moves_file);
    }
    std::FILE* opening_file = opening_log.empty() ? nullptr : std::fopen(opening_log.c_str(), "w");
    if (opening_file)
        std::fputs("game\tplayer\ttower\ttowers\tforced\tplan\tsplit\troll1\tmulligan\troll\ttele\ttele_land\ttele_terrain\t"
                   "muster_titan\tmuster_angel\tstand4\tstand8\twon\tturns\t"
                   "theight4\ttworth4\trest4\ttheight8\ttworth8\trest8\tdied\n", opening_file);
    std::mutex rows_mutex;
    const auto start = std::chrono::steady_clock::now();
    const auto work = [&] {
        for (long g; (g = next_game.fetch_add(1)) < games;) {
            // Seat k is played by entry (k + g) % n of the list; from a position (--from), by entry k: its seats are not alike.
            const long turn_about = from.empty() ? g : 0;
            std::vector<Seat> seats(static_cast<std::size_t>(n));
            for (int k = 0; k < n; ++k) {
                Seat& seat = seats[static_cast<std::size_t>(k)];
                seat.type = types[static_cast<std::size_t>((k + turn_about) % n)];
                for (int twin = 0; twin < (diverge.empty() ? 1 : 2); ++twin) {
                const bool x = twin || seat.type.find("+x") != std::string::npos;
                MasterAiConfig config = x ? trial : seat.type.find("+s") != std::string::npos ? style : base;
                if (seat.type.find("+r") != std::string::npos) {
                    // --x horizon= / rollouts= set these for the +x players alone.
                    config.rollouts = x && trial.rollouts != base.rollouts ? trial.rollouts : rollouts;
                    config.horizon = x && trial.horizon != base.horizon ? trial.horizon : horizon;
                    config.candidates = x && trial.candidates != base.candidates ? trial.candidates : candidates;
                }
                config.seed = config.battle.seed = seed * 1000003ull + static_cast<std::uint64_t>(g * n + k);
                config.experiment = x;
                config.net = seat.type.find("+l") == std::string::npos;
                config.net_weights = seat.type.find("+n") != std::string::npos ? other_net : base_net;  // +n: the --net network
                config.policy_opening = seat.type.find("+0") == std::string::npos;  // +0: the opening before the study
                config.hidden = seat.type.find("+h") != std::string::npos;          // +h: sees only what the rules show
                config.me = k;
                config.battle.field = seat.type.find("+f") != std::string::npos ? field_x : field_base;
                if (seat.type.find("+o") != std::string::npos) {  // an opening drawn at random
                    std::mt19937_64 draw(config.seed ^ 0x5bd1e995u);
                    config.opening.split = o_splits[draw() % o_splits.size()];
                    config.opening.mulligan = o_mulligans[draw() % o_mulligans.size()];
                    config.opening.six = seat.ai_six = o_six[draw() % o_six.size()];
                }
                (twin ? seat.twin : seat.config) = config;
                seat.estimator = seat.type.starts_with("model") ? (config.battle_model ? refit : model) : estimator;
                if (!twin) seat.ai = std::make_unique<MasterAi>(config, seat.estimator);
                if (moves_file) seat.ai->move_samples = &seat.samples, seat.ai->move_states = &seat.states;
                seat.rng.seed(config.seed);
                }
            }
            bool any_hidden = false;
            for (const std::string& t : types) any_hidden |= t.find("+h") != std::string::npos;
            std::mt19937_64 dice(seed * 7919ull + static_cast<std::uint64_t>(g));
            // Towers at random.
            std::vector<int> towers = {100, 200, 300, 400, 500, 600};
            for (std::size_t i = towers.size(); i > 1; --i) std::swap(towers[i - 1], towers[dice() % i]);
            towers.resize(static_cast<std::size_t>(n));
            GameState s = new_game(towers);
            if (!from.empty()) {  // every legion seen: no record of who saw what comes with a position
                const std::string bytes = read_file(from);
                const std::string error = from_text(bytes, s);
                if (!error.empty() || s.player_count != n) {
                    std::fprintf(stderr, "game_sim: --from %s: %s\n", from.c_str(), error.empty() ? "not as many players as --players" : error.c_str());
                    std::exit(2);
                }
                if (!make_moves(s, first_moves)) std::exit(2);
            }
            std::vector<GameAction> actions;
            std::string turn_shown;  // --show-turn
            // What each player did on its first turn.
            struct First {
                int split = -1, roll1 = 0, mulligan = 0, roll = 0, tele = 0, tele_land = 0, tele_terrain = -1;
                int muster[2] = {-1, -1};  // by the Titan's legion, by the Angel's
                double stand[2] = {0, 0};  // after 4 and 8 rounds
                int theight[2] = {0, 0}, tworth[2] = {0, 0}, rest[2] = {0, 0};  // Titan's legion; the player's other legions
                int died = 0;  // the turn its Titan fell
            };
            std::vector<First> first(static_cast<std::size_t>(n));
            int stood = 0;
            int shown = 0, recorded = 0;
            long diverge_seen = -1;
            struct LifeSeen {
                int owner = -1, titan = 0, ratio = 0, phase = 0;
            } life_seen[kMaxLegions];
            int life_turn = 0;
            std::vector<std::array<double, kStandingInputs + 2>> seen;  // turn, player, inputs
            std::vector<PositionRow> positions;
            std::vector<LegionRow> legion_rows;
            int net_recorded = 0;
            std::vector<std::uint8_t> reaches;
            std::vector<std::uint8_t> lands, fights;
            std::string battle_rows;  // --record-battles
            std::vector<GameState> flee_states;  // --record-flee
            // --record-attacks. kind A: an attack - the judge's standing of the attacker's player as the engagement was
            // picked (before) and when its turn was over (after), the legion then, and whether it was gone by that
            // player's next turn. kind T: a turn, the mover's standing when it was over (before = after).
            struct Attack {
                int turn, player, legion, land;
                double before, after = -1;
                int height, value, def_value, titan, won = 0, height_after = 0, value_after = 0, gone = -1;
                double p_win = 0, p_titan = 0, p_left = 0;  // the battle model's estimate as the attack was picked (E108)
                int fought = 0, died = 0;  // a battle was fought (the defender did not flee); the attacker's player was out when its turn ended
            };
            std::vector<Attack> attacks;
            std::size_t attacks_open = 0;
            int attacks_turn = -1, attacks_mover = -1;
            const auto close_attacks = [&](const GameState& s) {
                const auto stands = [&](int p) { return s.stage == Stage::Over ? double(s.winner == p) : s.players[p].alive ? net_standing(s, p) : 0.0; };
                for (Attack& k : attacks) {
                    const Legion& l = s.legions[k.legion < 0 ? 0 : k.legion];
                    const bool there = k.legion >= 0 && l.owner == k.player && l.height() > 0;
                    if (k.after < 0) k.died = !s.players[k.player].alive, k.after = stands(k.player), k.won = there && l.land == k.land, k.height_after = k.won ? l.height() : 0, k.value_after = k.won ? legion_value(s, k.legion) : 0;
                    else if (k.gone < 0 && k.won && (s.stage == Stage::Over || s.mover == k.player)) k.gone = !there;
                }
                if (attacks_mover >= 0 && s.stage != Stage::Over) attacks.push_back({attacks_turn, attacks_mover, -1, -1, stands(attacks_mover), stands(attacks_mover), 0, 0, 0, 0});
                attacks_open = attacks.size();
            };
            NetPosition np;
            int out_at[kMaxPlayers];
            std::fill(out_at, out_at + kMaxPlayers, -1);
            int outs = 0;
            GameState before_titan_move[kMaxPlayers];  // the position when its Titan's legion last moved onto an enemy
            int titan_attacked[kMaxPlayers];  // the player-turn its Titan's legion last began a battle
            std::fill(titan_attacked, titan_attacked + kMaxPlayers, -1000);
            const auto note_out = [&] {
                for (int p = 0; p < s.player_count; ++p)
                    if (!s.players[p].alive && out_at[p] < 0) {
                        out_at[p] = s.turn;
                        const auto e = static_cast<std::size_t>((p + turn_about) % n);
                        ++out[e], out_turns[e] += s.turn;
                        if (outs++ == 0) ++first_out[e];
                        if (s.turn == titan_attacked[p]) ++out_attacking[e];
                        else if (s.turn - titan_attacked[p] <= n) {
                            ++out_after[e];
                            if (!dump_titan.empty() && dumped < 200) {
                                const std::string path = dump_titan + "/g" + std::to_string(g) + "_p" + std::to_string(p) + "_" + types[e] + ".behemoth";
                                if (std::FILE* f = std::fopen(path.c_str(), "w")) {
                                    std::fputs(to_text(before_titan_move[p]).c_str(), f);
                                    std::fclose(f);
                                    ++dumped;
                                }
                            }
                        }
                    }
            };
            while (s.stage != Stage::Over && s.turn <= turn_limit) {
                note_out();
                if (attacks_file && s.stage != Stage::Setup && s.turn != attacks_turn) {
                    close_attacks(s);
                    attacks_turn = s.turn, attacks_mover = s.mover;
                }
                // One turn in three: positions a turn apart are nearly the same.
                if (pos_file && s.turn != net_recorded && s.stage != Stage::Setup) {
                    net_recorded = s.turn;
                    if (dice() % 3 == 0) {
                        read_position(s, np, true);
                        np.row.game = static_cast<std::uint32_t>(g);
                        lands.insert(lands.end(), np.land, np.land + np.row.legions * kNetExtras);
                        fights.insert(fights.end(), np.fight, np.fight + np.row.legions * np.row.legions);
                        positions.push_back(np.row);
                        legion_rows.insert(legion_rows.end(), np.legions, np.legions + np.row.legions);
                        reaches.insert(reaches.end(), np.reach, np.reach + np.row.legions * np.row.legions);
                    }
                }
                if (rows && s.turn != recorded && s.stage != Stage::Setup) {
                    recorded = s.turn;
                    for (int p = 0; p < n; ++p) {
                        if (!s.players[p].alive) continue;
                        seen.push_back({static_cast<double>(s.turn), static_cast<double>(p)});
                        standing_inputs(s, p, seen.back().data() + 2);
                    }
                }
                if (lifetimes && s.turn != life_turn && s.stage != Stage::Setup) {
                    life_turn = s.turn;
                    for (int l = 0; l < kMaxLegions; ++l) {
                        LifeSeen& k = life_seen[l];
                        if (k.owner < 0 || (k.owner != s.mover && s.players[k.owner].alive)) continue;
                        ++life[k.titan][k.ratio][k.phase][0];
                        if (s.legions[l].owner != k.owner) ++life[k.titan][k.ratio][k.phase][1];
                        k.owner = -1;
                    }
                    int strongest = 1;
                    for (int l = 0; l < kMaxLegions; ++l)
                        if (s.legions[l].owner >= 0 && s.legions[l].owner != s.mover) strongest = std::max(strongest, legion_value(s, l));
                    const int turns = s.players[s.mover].turns;
                    for (int l = 0; l < kMaxLegions; ++l) {
                        if (s.legions[l].owner != s.mover) continue;
                        const double r = static_cast<double>(legion_value(s, l)) / strongest;
                        life_seen[l] = {s.mover, s.legions[l].count(Creature::Titan) ? 1 : 0, r < 0.5 ? 0 : r < 0.8 ? 1 : r < 1.25 ? 2 : 3, turns < 5 ? 0 : turns < 10 ? 1 : turns < 20 ? 2 : 3};
                    }
                }
                if (verbose && s.turn != shown && s.stage != Stage::Setup) print_turn(s), shown = s.turn;
                const int actor = to_act(s);
                if (opening_file && stood < 2 && s.turn > (stood + 1) * 4 * n) {
                    for (int p = 0; p < n; ++p) {
                        First& f = first[static_cast<std::size_t>(p)];
                        f.stand[stood] = net_standing(s, p);
                        for (int l = 0; l < kMaxLegions; ++l)
                            if (s.legions[l].owner == p) {
                                if (s.legions[l].count(Creature::Titan)) f.theight[stood] = s.legions[l].height(), f.tworth[stood] = legion_value(s, l);
                                else f.rest[stood] += legion_value(s, l);
                            }
                    }
                    ++stood;
                }
                if (actor == kChance) {
                    legal_actions(s, actions);
                    double u = uniform01(dice);
                    std::size_t k = 0;
                    for (; k + 1 < actions.size(); ++k)
                        if ((u -= probability(s, actions[k])) < 0) break;
                    if (first_six && s.players[s.mover].turns == 0 && s.mover == g % n && actions[k].kind == GameAction::Roll)
                        while (actions[k].value != 6) k = (k + 1) % actions.size();
                    if (s.players[s.mover].turns == 0 && actions[k].kind == GameAction::Roll) {
                        First& f = first[static_cast<std::size_t>(s.mover)];
                        if (f.roll1 == 0) f.roll1 = actions[k].value;
                        f.roll = actions[k].value;
                    }
                    if (any_hidden) {
                        const GameState before = s;
                        apply(s, actions[k]);
                        for (Seat& other : seats) other.ai->observe(before, actions[k], s);  // dice in battle kill
                    } else {
                        apply(s, actions[k]);
                    }
                    // ponytail: one position a game, at a turn fixed by the game's number; draw it if the spread matters
                    if (!mine.empty() && s.stage == Stage::Move && s.turn == 10 * n + 1 + static_cast<int>(g % (5 * n))) {
                        if (std::FILE* f = std::fopen((mine + "/g" + std::to_string(g) + ".behemoth").c_str(), "w"))
                            std::fputs(to_text(s).c_str(), f), std::fclose(f);
                        break;
                    }
                    continue;
                }
                Seat& seat = seats[static_cast<std::size_t>(actor)];
                if (differ && s.stage == Stage::Move) {  // would the planner with the --x weights move otherwise?
                    thread_local MasterAi plain(MasterAiConfig{}, std::make_shared<BattleEstimator>(0)), tried(trial, std::make_shared<BattleEstimator>(0));
                    legal_actions(s, actions);
                    std::vector<std::pair<double, GameAction>> a0, a1;
                    plain.rank_moves(s, actions, a0), tried.rank_moves(s, actions, a1);
                    const auto top = [](const auto& r) { return r.empty() || r.front().first <= 0 ? -1 : r.front().second.legion * 1000 + r.front().second.land; };
                    const std::size_t round = std::min<std::size_t>((s.turn - 1u) / static_cast<unsigned>(n), 11);
                    ++differ_seen[round];
                    if (top(a0) != top(a1)) ++differ_other[round];
                }
                if (flee_file && s.stage == Stage::Flee) flee_states.push_back(s);
                GameAction a = seat.ai->choose(s);
                const bool masterboard = s.stage != Stage::Battle && s.stage != Stage::Setup;
                // --diverge. Two fresh players on one seed, so that only the settings can make them differ (a second player kept
                // through the game drifts from the first: 5 differences in 16 games with the same settings), each playing the phase
                // out, so that the same moves in another order are no difference.
                // ponytail: the first difference of a game only, so early decisions are over-represented; start from mined positions if that matters.
                if (const long phase = s.turn * 1000L + static_cast<long>(s.stage) * 10 + actor; !diverge.empty() && masterboard && phase != diverge_seen) {
                    diverge_seen = phase;
                    const auto play = [&](const MasterAiConfig& c) {
                        // Its own battle estimates: what one player has already had estimated changes how the next one's rollouts resolve a battle.
                        MasterAi ai(c, seat.type.starts_with("model") ? seat.estimator : std::make_shared<BattleEstimator>(playouts, hold_estimate));
                        GameState end = s;
                        std::string moves;
                        std::vector<GameAction> legal;
                        for (int k = 0; k < 60 && end.stage == s.stage && end.turn == s.turn && to_act(end) == actor; ++k) {
                            const GameAction m = ai.choose(end);
                            legal_actions(end, legal);
                            const std::vector<std::string> lines = action_lines(end, legal);
                            for (std::size_t i = 0; i < legal.size(); ++i)
                                if (legal[i] == m) moves += (moves.empty() ? "" : "; ") + lines[i];
                            apply(end, m);
                        }
                        return std::pair(to_text(end), moves);
                    };
                    if (const auto plain_end = play(seat.config), twin_end = play(seat.twin); plain_end.first != twin_end.first) {
                        const std::lock_guard<std::mutex> lock(rows_mutex);
                        if (std::FILE* f = std::fopen((diverge + "/g" + std::to_string(g) + ".behemoth").c_str(), "w")) std::fputs(to_text(s).c_str(), f), std::fclose(f);
                        if (std::FILE* f = std::fopen((diverge + "/playon.txt").c_str(), "a")) std::fprintf(f, "g%ld|%s|%s\n", g, twin_end.second.c_str(), plain_end.second.c_str()), std::fclose(f);
                        break;
                    }
                }
                if (seat.type == "random" && masterboard) {
                    legal_actions(s, actions);
                    do a = actions[seat.rng() % actions.size()];
                    while (a.kind == GameAction::Concede);
                }
                if (attacks_file && s.stage == Stage::PickEngagement) {
                    const int l = legion_at(s, a.land, s.mover), e = enemy_at(s, a.land, s.mover);
                    if (l >= 0 && e >= 0)
                        attacks.push_back({s.turn, s.mover, l, a.land, net_standing(s, s.mover), -1, s.legions[l].height(), legion_value(s, l), legion_value(s, e),
                                           s.legions[l].count(Creature::Titan) > 0});
                    if (l >= 0 && e >= 0) {
                        const BattleEstimate b = model_estimate(battle_setup(s, l, e, static_cast<EntrySide>(s.legions[l].entry_side)));
                        attacks.back().p_win = b.attacker_wins, attacks.back().p_titan = b.attacker_titan_dies, attacks.back().p_left = b.attacker_left;
                    }
                }
                if (verbose && s.stage == Stage::PickEngagement)
                    std::printf("  engagement: %s  attacks  %s\n", describe(s, legion_at(s, a.land, s.mover)).c_str(),
                                describe(s, enemy_at(s, a.land, s.mover)).c_str());
                if (s.stage == Stage::Setup || s.players[actor].turns == 0) {
                    First& f = first[static_cast<std::size_t>(actor)];
                    if (a.kind == GameAction::InitialSplit)
                        for (int k = 0; k < 7; ++k)
                            if (std::count(a.part.begin(), a.part.begin() + 3, Creature::Centaur) == kOpeningSplits[k][0] &&
                                std::count(a.part.begin(), a.part.begin() + 3, Creature::Gargoyle) == kOpeningSplits[k][1])
                                f.split = k;
                    if (a.kind == GameAction::Mulligan) f.mulligan = 1;
                    if (a.kind == GameAction::Move && a.teleport) {
                        f.tele = s.legions[a.legion].count(Creature::Titan) ? 1 : 2;
                        f.tele_land = kLands[static_cast<std::size_t>(a.land)].label;
                        f.tele_terrain = static_cast<int>(kLands[static_cast<std::size_t>(a.land)].terrain);
                    }
                    if (a.kind == GameAction::Muster) f.muster[s.legions[a.legion].count(Creature::Titan) ? 0 : 1] = a.value;
                }
                const Stage was = s.stage;
                if (show_turn) {
                    if (s.stage != Stage::Move) {
                        std::printf("turn: %s\n", turn_shown.c_str());
                        break;
                    }
                    legal_actions(s, actions);
                    const std::vector<std::string> lines = action_lines(s, actions);
                    for (std::size_t i = 0; i < actions.size(); ++i)
                        if (actions[i] == a) turn_shown += (turn_shown.empty() ? "" : "; ") + lines[i];
                }
                if (a.kind == GameAction::Muster || a.kind == GameAction::Move || a.kind == GameAction::DoneMoving) {
                    const auto inner = [](int land) { const Terrain t = kLands[static_cast<std::size_t>(land)].terrain; return t == Terrain::Tundra || t == Terrain::Mountains; };
                    auto& row = lines[static_cast<std::size_t>(((a.kind == GameAction::DoneMoving ? s.mover : s.legions[a.legion].owner) + turn_about) % n)];
                    if (a.kind == GameAction::Muster) ++row[a.value];
                    else if (a.kind == GameAction::DoneMoving) ++row[kCreatureCount + 1];
                    else if (inner(a.land) && !inner(s.legions[a.legion].land)) ++row[kCreatureCount];
                }
                if (a.kind == GameAction::Move && s.legions[a.legion].count(Creature::Titan) && enemy_at(s, a.land, s.mover) >= 0)
                    before_titan_move[s.mover] = s;
                if (any_hidden) {
                    const GameState before = s;
                    apply(s, a);
                    for (Seat& other : seats) other.ai->observe(before, a, s);
                } else {
                    apply(s, a);
                }
                if (was != Stage::Battle && s.stage == Stage::Battle && s.legions[s.attacker].count(Creature::Titan))
                    titan_attacked[s.legions[s.attacker].owner] = s.turn;
                if (was != Stage::Battle && s.stage == Stage::Battle)
                    for (Attack& k : attacks)
                        if (k.after < 0 && k.legion == s.attacker) k.fought = 1;
                if (battles_file && was != Stage::Battle && s.stage == Stage::Battle) {
                    const BattleSetup b = battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side));
                    battle_rows += setup_row(b);
                }
                if (opening_file)
                    for (int p = 0; p < n; ++p)
                        if (!s.players[p].alive && !first[static_cast<std::size_t>(p)].died) first[static_cast<std::size_t>(p)].died = s.turn;
            }
            turns += s.turn;
            for (const Seat& seat : seats)
                for (int k = 0; seat.ai && k < 4; ++k) joint[k] += seat.ai->joint_counts[k], k < 3 ? screens[k] += seat.ai->screen_counts[k] : 0;
            if (opening_file && s.stage == Stage::Over && s.winner >= 0) {
                int tower_bits = 0;
                for (int p = 0; p < n; ++p) tower_bits |= 1 << (kLands[s.players[p].tower].label / 100);
                const std::lock_guard<std::mutex> lock(rows_mutex);
                for (int p = 0; p < n; ++p) {
                    const First& f = first[static_cast<std::size_t>(p)];
                    const bool forced = seats[static_cast<std::size_t>(p)].type.find("+o") != std::string::npos;
                    std::fprintf(opening_file, "%ld\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.4f\t%.4f\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", g, p,
                                 kLands[s.players[p].tower].label, tower_bits, forced, forced ? seats[static_cast<std::size_t>(p)].ai_six : -1, f.split, f.roll1, f.mulligan, f.roll, f.tele,
                                 f.tele_land, f.tele_terrain, f.muster[0], f.muster[1], f.stand[0], f.stand[1], s.winner == p, s.turn,
                                 f.theight[0], f.tworth[0], f.rest[0], f.theight[1], f.tworth[1], f.rest[1], f.died);
                }
            }
            note_out();
            if (s.stage != Stage::Over) ++unfinished;
            else if (s.winner < 0) ++draws;
            else ++wins[static_cast<std::size_t>((s.winner + turn_about) % n)];
            if (verbose) print_turn(s), std::printf("winner: %d\n", s.winner);
            if (pos_file && s.stage == Stage::Over && s.winner >= 0) {
                for (PositionRow& p : positions) p.winner = static_cast<std::uint8_t>(s.winner);
                const std::lock_guard<std::mutex> lock(rows_mutex);
                std::fwrite(positions.data(), sizeof(PositionRow), positions.size(), pos_file);
                std::fwrite(legion_rows.data(), sizeof(LegionRow), legion_rows.size(), leg_file);
                std::fwrite(reaches.data(), 1, reaches.size(), reach_file);
                std::fwrite(lands.data(), 1, lands.size(), land_file);
                std::fwrite(fights.data(), 1, fights.size(), fight_file);
            }
            if (moves_file) {
                // Each decision's position goes to PREFIX.pos/.leg/.reach as --record-net writes them, numbered
                // in the order written; its candidates name it, and the mover's legion by its place there.
                const std::lock_guard<std::mutex> lock(rows_mutex);
                static long written = 0;
                std::string text;
                char buf[96];
                for (int k = 0; k < n; ++k) {
                    const Seat& seat = seats[static_cast<std::size_t>(k)];
                    for (const MoveSample& m : seat.samples) {
                        const GameState& at = seat.states[static_cast<std::size_t>(m.decision)];
                        int token = -1;
                        if (m.legion >= 0) {
                            token = 0;
                            for (int i = 0; i < m.legion; ++i) token += at.legions[i].owner >= 0;
                        }
                        std::snprintf(buf, sizeof buf, "%ld\t%d\t%d\t%.6g\t%.6g\t%ld\t%d\t%d", g, k, m.decision, m.gain, m.error,
                                      written + m.decision, token, m.land);
                        text += buf;
                        for (float x : m.f) std::snprintf(buf, sizeof buf, "\t%.6g", x), text += buf;
                        text += '\n';
                    }
                    for (const GameState& at : seat.states) {
                        read_position(at, np);
                        np.row.game = static_cast<std::uint32_t>(g);
                        std::fwrite(&np.row, sizeof(PositionRow), 1, move_pos);
                        std::fwrite(np.legions, sizeof(LegionRow), np.row.legions, move_leg);
                        std::fwrite(np.reach, 1, static_cast<std::size_t>(np.row.legions * np.row.legions), move_reach);
                    }
                    written += static_cast<long>(seat.states.size());
                }
                std::fputs(text.c_str(), moves_file);
            }
            if (attacks_file && s.stage == Stage::Over && s.winner >= 0) {
                close_attacks(s);
                const std::lock_guard<std::mutex> lock(rows_mutex);
                for (const Attack& k : attacks)
                    std::fprintf(attacks_file, "%ld\t%d\t%d\t%c\t%d\t%.4f\t%.4f\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.3f\t%.3f\t%.1f\t%d\t%d\n", g, k.turn, k.player, k.legion < 0 ? 'T' : 'A', k.won, k.before,
                                 k.after, k.height, k.value, k.def_value, k.titan, k.height_after, k.value_after, k.gone, s.winner == k.player, k.p_win, k.p_titan, k.p_left, k.fought, k.died);
            }
            if (flee_file && !flee_states.empty()) {
                const std::lock_guard<std::mutex> lock(rows_mutex);
                std::fwrite(flee_states.data(), sizeof(GameState), flee_states.size(), flee_file);
            }
            if (battles_file && !battle_rows.empty()) {
                const std::lock_guard<std::mutex> lock(rows_mutex);
                std::fputs(battle_rows.c_str(), battles_file);
            }
            if (rows && s.stage == Stage::Over && s.winner >= 0) {
                const std::lock_guard<std::mutex> lock(rows_mutex);
                for (const auto& row : seen) {
                    std::fprintf(rows, "%ld\t%d\t%d", g, static_cast<int>(row[0]), static_cast<int>(row[1]) == s.winner);
                    for (int k = 0; k < kStandingInputs; ++k) std::fprintf(rows, "\t%.4f", row[static_cast<std::size_t>(k) + 2]);
                    std::fputc('\n', rows);
                }
            }
        }
    };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max(1u, threads); ++t) pool.emplace_back(work);
    for (std::thread& t : pool) t.join();
    if (differ) {
        std::printf("movement decisions the planner with the --x weights makes otherwise, by round:\n");
        for (int r = 0; r < 12; ++r)
            if (differ_seen[r] > 0)
                std::printf("  round %s%d: %ld of %ld (%.1f%%)\n", r == 11 ? ">" : "", r + (r < 11), differ_other[r].load(), differ_seen[r].load(),
                            100.0 * static_cast<double>(differ_other[r]) / static_cast<double>(differ_seen[r]));
    }
    if (rows) std::fclose(rows);
    if (battles_file) std::fclose(battles_file);
    if (flee_file) std::fclose(flee_file);
    if (attacks_file) std::fclose(attacks_file);
    if (moves_file) std::fclose(moves_file), std::fclose(move_pos), std::fclose(move_leg), std::fclose(move_reach);
    if (opening_file) std::fclose(opening_file);
    if (pos_file) std::fclose(pos_file), std::fclose(leg_file), std::fclose(reach_file), std::fclose(land_file), std::fclose(fight_file);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    std::printf("%ld games, %.0f s, mean length %.0f player-turns, %zu battle line-ups estimated\n", games, seconds,
                static_cast<double>(turns) / static_cast<double>(games), estimator->size());
    for (int k = 0; k < n; ++k)
        std::printf("  %-8s wins %5.1f%%   put out %5.1f%% (at player-turn %.0f on average), first out %5.1f%%\n", types[static_cast<std::size_t>(k)].c_str(),
                    100.0 * static_cast<double>(wins[static_cast<std::size_t>(k)]) / static_cast<double>(games),
                    100.0 * static_cast<double>(out[static_cast<std::size_t>(k)]) / static_cast<double>(games),
                    static_cast<double>(out_turns[static_cast<std::size_t>(k)]) / std::max(1.0, static_cast<double>(out[static_cast<std::size_t>(k)])),
                    100.0 * static_cast<double>(first_out[static_cast<std::size_t>(k)]) / static_cast<double>(games));
    for (int k = 0; k < n; ++k)
        std::printf("  %-8s put out in its Titan's own attack %5.1f%%, within a round after one %5.1f%% (of games)\n", types[static_cast<std::size_t>(k)].c_str(),
                    100.0 * static_cast<double>(out_attacking[static_cast<std::size_t>(k)]) / static_cast<double>(games),
                    100.0 * static_cast<double>(out_after[static_cast<std::size_t>(k)]) / static_cast<double>(games));
    for (int k = 0; k < n; ++k) {
        const auto& row = lines[static_cast<std::size_t>(k)];
        std::printf("  %-8s lines: %.1f moves into the inner ring per 100 movement phases; musters a game:", types[static_cast<std::size_t>(k)].c_str(),
                    100.0 * static_cast<double>(row[kCreatureCount]) / std::max(1.0, static_cast<double>(row[kCreatureCount + 1])));
        for (int c = 0; c < kCreatureCount; ++c)
            if (row[static_cast<std::size_t>(c)] > 0) std::printf(" %s %.2f", kCreatures[static_cast<std::size_t>(c)].name, static_cast<double>(row[static_cast<std::size_t>(c)]) / static_cast<double>(games));
        std::printf("\n");
    }
    if (screens[0] > 0) std::printf("  screen_turn: turns with a strong enemy in reach of the Titan's legion %ld, a screening pair offered %ld, chosen %ld\n", screens[0].load(), screens[1].load(), screens[2].load());
    if (joint[0] > 0)
        std::printf("  whole-turn decisions %ld; changes per decision: one legion's move %.2f, a legion held %.2f, two legions' moves %.2f\n", joint[0].load(),
                    static_cast<double>(joint[1]) / static_cast<double>(joint[0]), static_cast<double>(joint[2]) / static_cast<double>(joint[0]),
                    static_cast<double>(joint[3]) / static_cast<double>(joint[0]));
    if (lifetimes) {
        static const char* const ratios[] = {"under 0.5", "0.5 to 0.8", "0.8 to 1.25", "over 1.25"};
        static const char* const phases[] = {"turns 1-5", "6-10", "11-20", "21 on"};
        std::printf("  legions gone by their player's next turn (legion-turns, share gone): points against the strongest enemy legion's, by the player's turn\n");
        for (int titan = 0; titan < 2; ++titan)
            for (int r = 0; r < 4; ++r) {
                std::printf("  %-7s %-12s", titan ? "Titan's" : "other", ratios[r]);
                for (int ph = 0; ph < 4; ++ph) {
                    const long turns = life[titan][r][ph][0], gone = life[titan][r][ph][1];
                    std::printf("  %s %7ld %5.1f%%", phases[ph], turns, turns ? 100.0 * static_cast<double>(gone) / static_cast<double>(turns) : 0.0);
                }
                std::printf("\n");
            }
    }
    std::printf("  draws %.1f%%, unfinished after %d turns %.1f%%\n", 100.0 * static_cast<double>(draws) / static_cast<double>(games),
                turn_limit, 100.0 * static_cast<double>(unfinished) / static_cast<double>(games));
    return 0;
}
