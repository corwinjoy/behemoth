#include "ai/master_ai.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>

#include "ai/battle_model.h"
#include "ai/move_policy.h"
#include "ai/standing_net.h"
#include "ai/standing_generated.inc"

namespace bh {
namespace {

using C = Creature;

constexpr std::size_t idx(int i) { return static_cast<std::size_t>(i); }

// What a creature is worth to have: flyers and rangestrikers fight above
// their points (the same bonus the muster simulation uses).
double worth(int creature, int titan_power) {
    const CreatureInfo& c = kCreatures[idx(creature)];
    const int power = creature == static_cast<int>(C::Titan) ? titan_power : c.power;
    return power * c.skill * (1 + (c.flies ? 0.25 : 0) + (c.rangestrikes ? 0.25 : 0));
}

double worth(const GameState& s, const Legion& l) {
    double total = 0;
    for (int c = 0; c < kCreatureCount; ++c) total += l.creatures[idx(c)] * worth(c, titan_power_of(s, l.owner));
    return total;
}

// The best creature the legion could muster on `terrain`, or -1.
int best_recruit(const GameState& s, const Legion& l, Terrain terrain) {
    if (l.height() >= kMaxLegion) return -1;
    const std::uint32_t options = muster_options(l.creatures, terrain, s.stock);
    int best = -1;
    for (int c = 0; c < kCreatureCount; ++c)
        if ((options & (1u << c)) && (best < 0 || worth(c, 0) > worth(best, 0))) best = c;
    return best;
}

// ponytail: a strength ratio, good for about 72% of results (DESIGN.md 6.3).
// Used only for how dangerous an enemy looks; attacks we make ourselves go
// through the estimator.
double chance_to_beat(double attacker, double defender, Terrain terrain) {
    if (terrain == Terrain::Tower) defender *= 1.4;
    return 1 / (1 + std::pow(defender / std::max(attacker, 1.0), 3.0));
}

LandMask occupied(const GameState& s, int not_owner) {
    LandMask m;
    for (const Legion& l : s.legions)
        if (l.owner >= 0 && l.owner != not_owner) m.set(l.land);
    return m;
}

// How much `mine` (worth `value`, standing in `land`) should expect to lose
// to attacks before its owner moves again.
double exposure(const GameState& s, int owner, double strength, double value, int land) {
    double survives = 1;
    const Terrain terrain = kLands[idx(land)].terrain;
    for (const Legion& e : s.legions) {
        if (e.owner < 0 || e.owner == owner || e.land == land) continue;
        const double win = chance_to_beat(worth(s, e), strength, terrain);
        if (win < 0.35) continue;
        LandMask foes = occupied(s, e.owner);
        foes.set(idx(land));
        int rolls = 0;
        for (int roll = 1; roll <= 6; ++roll) rolls += legion_moves(e.land, roll, foes, {}).engagements[idx(land)];
        survives *= 1 - rolls / 6.0 * win * win;
    }
    // It can only be lost once, however many enemies are in reach.
    return (1 - survives) * value;
}

// Settles the battle that has just begun by a draw from the outcome model:
// the loser is destroyed and the winner loses creatures at random until it
// keeps about the share of its value that the drawn class stands for.
void sample_battle(GameState& s, std::mt19937_64& rng) {
    double p[kOutcomeClasses];
    battle_outcome_distribution(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)), p);
    double u = uniform01(rng);
    int c = 0;
    while (c + 1 < kOutcomeClasses && (u -= p[c]) >= 0) ++c;
    const bool time_loss = c == 7;
    const bool survives[2] = {c < 3, (c >= 3 && c < 6) || time_loss};  // attacker, defender
    BattleState& b = s.battle;
    double total = 0;
    for (int i = 0; i < b.unit_count; ++i) {
        Unit& unit = b.units[i];
        if (!survives[static_cast<int>(unit.side)]) unit.alive = false;
        else total += unit.value();
    }
    if (c < 6) {
        const double keep = outcome_share(c) * total;
        double left = total;
        int order[kMaxUnits];
        for (int i = 0; i < b.unit_count; ++i) order[i] = i;
        for (int i = b.unit_count; i > 1; --i) std::swap(order[i - 1], order[rng() % static_cast<unsigned>(i)]);
        for (int k = 0; k < b.unit_count; ++k) {
            Unit& unit = b.units[order[k]];
            if (!unit.alive || unit.type == C::Titan || left - unit.value() / 2.0 < keep) continue;
            unit.alive = false;
            left -= unit.value();
        }
    }
    end_battle(s, time_loss);
}

// The part of a move's features that is about the game, not the move.
void game_features(const GameState& s, MoveFeatures& f) {
    int legions = 0, unmoved = 0;
    for (const Legion& l : s.legions)
        if (l.owner == s.mover) ++legions, unmoved += !l.moved;
    f[18] = static_cast<float>(legions) / 12.0f;
    f[19] = static_cast<float>(s.turn) / 60.0f;
    f[20] = static_cast<float>(unmoved) / 12.0f;
    f[21] = static_cast<float>(s.players[s.mover].score) / 100.0f;
}

}  // namespace

// How far up the muster trees a legion is: for every step of every tree,
// the worth of the creature it leads to, times the share of the creatures
// needed that the legion holds. Three Centaurs are a Warbear waiting for a
// wood; one Warbear is half a Unicorn.
double ladder(const Legion& l) {
    bool seen[kCreatureCount][kCreatureCount] = {};
    double total = 0;
    for (const MusterTree& tree : kMusterTrees)
        for (int i = 1; i < tree.size; ++i) {
            const int from = static_cast<int>(tree.step[i - 1].creature), to = static_cast<int>(tree.step[i].creature);
            if (seen[from][to]) continue;
            seen[from][to] = true;
            total += worth(to, 0) * std::min<int>(l.creatures[idx(from)], tree.step[i].needed) / tree.step[i].needed;
        }
    return total;
}

void standing_inputs(const GameState& s, int player, double out[kStandingInputs]) {
    double total = 0, titan_legion = 0, best = 0, open_ladder = 0, shut_ladder = 0;
    int legions = 0, room = 0, height = 0, angels = 0;
    for (const Legion& l : s.legions) {
        if (l.owner != player) continue;
        const double w = worth(s, l);
        total += w;
        best = std::max(best, w);
        if (l.count(C::Titan)) titan_legion = w;
        ++legions;
        room += l.height() < kMaxLegion;
        height += l.height();
        angels += l.count(C::Angel) + l.count(C::Archangel);
        (l.height() < kMaxLegion ? open_ladder : shut_ladder) += ladder(l);
    }
    out[0] = std::log(std::max(total, 1.0));
    out[1] = legions;
    out[2] = room;
    out[3] = s.players[player].score / 100.0;
    out[4] = titan_legion / 100;
    out[5] = best / 100;
    out[6] = total / std::max(height, 1) / 10;  // quality: mean worth of a creature
    out[7] = angels;
    out[8] = height / 10.0;
    out[9] = open_ladder / 100;  // in legions with room to muster
    out[10] = shut_ladder / 100;  // in full ones
}

// ponytail: a linear score per player, softmax over those alive. Blind to
// where anything stands on the board; a network with the map in view is the
// next step if this proves the limit (DESIGN.md 6.5).
double standing(const GameState& s, int me) {
    if (s.stage == Stage::Over) return s.winner == me ? 1 : 0;
    if (!s.players[me].alive) return 0;
    double mine = 0, all = 0;
    for (int p = 0; p < s.player_count; ++p) {
        if (!s.players[p].alive) continue;
        double x[kStandingInputs], z = 0;
        standing_inputs(s, p, x);
        for (int k = 0; k < kStandingInputs; ++k) z += kStandingWeights[k] * x[k];
        const double e = std::exp(z);
        all += e;
        if (p == me) mine = e;
    }
    return mine / all;
}

double MasterAi::rollout(GameState s, int me, std::uint64_t seed) {
    // Each roll and each battle draws from a stream of its own, named by the
    // turn (and the land): whatever a candidate changes, the luck everywhere
    // else stays the same, so candidates differ by their merits and not by
    // their dice. Without this, looking further ahead played worse.
    const auto stream = [&](std::uint64_t what) {
        std::uint64_t z = seed + 0x9e3779b97f4a7c15ull * (s.turn * 256ull + what + 1);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        return z ^ (z >> 31);
    };
    std::vector<GameAction> actions;
    const int last = s.turn + config_.horizon;
    std::uint64_t decisions = 0;
    while (s.stage != Stage::Over && s.turn <= last) {
        if (to_act(s) == kChance) {
            legal_actions(s, actions);
            double u = static_cast<double>(stream(0) >> 11) * 0x1.0p-53;
            std::size_t k = 0;
            for (; k + 1 < actions.size(); ++k)
                if ((u -= probability(s, actions[k])) < 0) break;
            apply(s, actions[k]);
        } else if (s.stage == Stage::Battle) {
            std::mt19937_64 rng(stream(1 + s.legions[s.attacker].land));
            sample_battle(s, rng);
        } else {
            // A drawing policy draws from the stream too, so that candidates stay paired.
            if (config_.temperature > 0) policy_->rng_.seed(stream(1000 + static_cast<std::uint64_t>(++decisions)));
            apply(s, policy_->choose(s));
        }
    }
    return judge(s, me);
}

double MasterAi::judge(const GameState& s, int player) const {
    return config_.net ? net_standing(s, player, config_.net_weights) : standing(s, player);
}

GameAction MasterAi::best_by_rollout(const GameState& s, const std::vector<GameAction>& candidates) {
    if (candidates.size() == 1) return candidates.front();
    std::vector<GameState> afters(candidates.size(), s);
    for (std::size_t c = 0; c < candidates.size(); ++c) apply(afters[c], candidates[c]);
    return candidates[best_position(afters, to_act(s))];
}

// Which of the positions `me` could bring about is best, by rollouts.
std::size_t MasterAi::best_position(const std::vector<GameState>& afters, int me, std::vector<std::pair<double, double>>* gains) {
    if (!policy_) {
        MasterAiConfig plain = config_;
        plain.rollouts = 0;
        plain.hidden = false;  // in its rollouts, the position imagined is the position
        policy_ = std::make_unique<MasterAi>(plain, std::make_shared<BattleEstimator>(0));
    }
    const std::uint64_t base = rng_();
    // The first is the planner's own choice. Another replaces it only if it
    // did better by more than the luck of the draw would explain: rollout k
    // of every candidate has the same dice, so the differences are paired.
    const int n = config_.rollouts;
    std::vector<double> planner(static_cast<std::size_t>(n)), other(static_cast<std::size_t>(n));
    // Hidden, with redraw: rollout k of every candidate imagines the unseen
    // contents the same way, and each k differently. A candidate is the
    // mover's own act, so it changes nothing of what the draw fills in.
    std::vector<GameState> drawn;
    if (config_.hidden && config_.redraw && actual_)
        for (int k = 0; k < n; ++k) {
            std::mt19937_64 draw(base ^ (0xd1b54a32d192ed03ull * static_cast<std::uint64_t>(k + 1)));
            drawn.push_back(tracker_.sample(*actual_, draw));
        }
    const auto run = [&](const GameState& after, std::vector<double>& out) {
        for (int k = 0; k < n; ++k) {
            if (drawn.empty()) {
                out[static_cast<std::size_t>(k)] = rollout(after, me, base + static_cast<std::uint64_t>(k));
                continue;
            }
            GameState s = after;
            const GameState& d = drawn[static_cast<std::size_t>(k)];
            for (int i = 0; i < kMaxLegions; ++i)
                if (s.legions[i].owner >= 0 && s.legions[i].owner != config_.me) s.legions[i].creatures = d.legions[i].creatures;
            out[static_cast<std::size_t>(k)] = rollout(s, me, base + static_cast<std::uint64_t>(k));
        }
    };
    run(afters.front(), planner);
    if (gains) gains->assign(1, {0.0, 0.0});
    std::size_t best = 0;
    double best_gain = 0;
    for (std::size_t c = 1; c < afters.size(); ++c) {
        run(afters[c], other);
        double sum = 0, squares = 0;
        for (std::size_t k = 0; k < other.size(); ++k) {
            const double d = other[k] - planner[k];
            sum += d, squares += d * d;
        }
        const double mean = sum / n;
        const double error = std::sqrt(std::max(0.0, squares / n - mean * mean) / n);
        if (gains) gains->emplace_back(mean, error);
        if (mean - config_.doubt * error > best_gain) best_gain = mean - config_.doubt * error, best = c;
    }
    return best;
}

// For hints: where one legion had best go, judged the way choose() judges
// (the planner proposes, rollouts decide), against its staying where it is.
bool MasterAi::best_move_for(const GameState& s, int legion, GameAction& out) {
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    std::vector<std::pair<double, GameAction>> ranked;
    rank_moves(s, actions, ranked);
    std::erase_if(ranked, [&](const auto& r) { return r.second.legion != legion; });
    if (ranked.empty()) return false;
    if (ranked.size() > static_cast<std::size_t>(config_.candidates)) ranked.resize(static_cast<std::size_t>(config_.candidates));
    const bool planner_moves = ranked.front().first > 0;
    if (config_.rollouts == 0) {
        out = ranked.front().second;
        return planner_moves;
    }
    // Staying, for the rollouts: the legion has had its turn. The planner's own preference goes first.
    GameState stay = s;
    stay.legions[legion].moved = stay.legions[legion].mustered = true;
    std::vector<GameState> afters;
    if (!planner_moves) afters.push_back(stay);
    for (const auto& r : ranked) {
        afters.push_back(s);
        apply(afters.back(), r.second);
    }
    if (planner_moves) afters.push_back(stay);
    const std::size_t best = best_position(afters, s.mover);
    const std::size_t first_move = planner_moves ? 0 : 1;
    if (best < first_move || best - first_move >= ranked.size()) return false;
    out = ranked[best - first_move].second;
    return true;
}

// What each unit in the battle that has just begun is worth to the player
// about to act: how far that player's own standing moves if the creature
// dies - down for its own, up for the enemy's (by less, in a game of three:
// the bystander gains too). Scaled so that the creatures of both legions
// together are worth their power x skill as before; one that hardly matters
// still counts for a little. The Titan is the exception: its stake is set
// by measurement (MasterAiConfig::titan_stake), not by standing.
Stakes MasterAi::stakes(const GameState& s) const {
    Stakes k;
    const int me = to_act(s);
    const double now = judge(s, me);
    double change[kMaxUnits] = {}, changes = 0, values = 0;
    for (int i = 0; i < s.battle_units; ++i) {
        const Unit& u = s.battle.units[i];
        if (u.type == C::Titan) continue;
        GameState without = s;
        --without.legions[u.side == Side::Attacker ? s.attacker : s.defender].creatures[idx(static_cast<int>(u.type))];
        change[i] = std::abs(judge(without, me) - now);
        changes += change[i], values += u.value();
    }
    if (changes <= 0) return k;
    k.count = s.battle_units;
    for (int i = 0; i < k.count; ++i) {
        const Unit& u = s.battle.units[i];
        k.of[i] = u.type == C::Titan ? u.value() + config_.titan_stake : std::max(change[i] * values / changes, 0.2 * u.value());
    }
    return k;
}

bool MasterAi::should_flee(const GameState& s) {
    const BattleEstimate e = (*estimator_)(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)));
    const double fight = e.defender_left + config_.points * (e.defender_points - e.attacker_points) +
                         config_.enemy_loss * (legion_value(s, s.attacker) - e.attacker_left);
    const double flee = -config_.points * legion_value(s, s.defender) / 2.0;
    return flee > fight;
}

GameAction MasterAi::choose_move(const GameState& s, const std::vector<GameAction>& actions) {
    std::vector<std::pair<double, GameAction>> ranked;
    std::vector<MoveFeatures> features;
    const bool learned = config_.learned_moves && config_.rollouts == 0;
    const bool want_features = move_log != nullptr || learned;
    rank_moves(s, actions, ranked, want_features ? &features : nullptr);
    const GameAction* done = nullptr;
    for (const GameAction& a : actions)
        if (a.kind == GameAction::DoneMoving) done = &a;
    if (config_.rollouts > 0) {
        // The planner's own choice goes first, so that it wins ties.
        std::vector<GameAction> candidates;
        std::vector<MoveFeatures> candidate_features;
        MoveFeatures stop{};
        if (want_features) game_features(s, stop), stop[0] = 1;
        const bool planner_stops = done && (ranked.empty() || ranked.front().first <= 0);
        if (planner_stops) candidates.push_back(*done), candidate_features.push_back(stop);
        for (std::size_t i = 0; i < ranked.size() && i < static_cast<std::size_t>(config_.candidates); ++i) {
            candidates.push_back(ranked[i].second);
            if (want_features) candidate_features.push_back(features[i]);
        }
        if (done && !planner_stops) candidates.push_back(*done), candidate_features.push_back(stop);
        if (!move_log || candidates.size() == 1) return best_by_rollout(s, candidates);
        std::vector<GameState> afters(candidates.size(), s);
        for (std::size_t c = 0; c < candidates.size(); ++c) apply(afters[c], candidates[c]);
        std::vector<std::pair<double, double>> gains;
        const std::size_t best = best_position(afters, s.mover, &gains);
        for (std::size_t c = 0; c < candidates.size(); ++c)
            move_log->push_back({logged_, static_cast<float>(gains[c].first), static_cast<float>(gains[c].second), candidate_features[c]});
        ++logged_;
        return candidates[best];
    }
    if (learned && (done || !ranked.empty())) {
        // The scorer chooses among the moves the lookahead would try.
        const GameAction* pick = nullptr;
        double best = 0;
        if (done) {
            MoveFeatures stop{};
            game_features(s, stop);
            stop[0] = 1;
            pick = done, best = move_score(stop);
        }
        for (std::size_t i = 0; i < ranked.size() && i < static_cast<std::size_t>(config_.candidates); ++i) {
            const double score = move_score(features[i]);
            if (!pick || score > best) pick = &ranked[i].second, best = score;
        }
        return *pick;
    }
    if (config_.temperature > 0 && config_.rollouts == 0 && done && !ranked.empty()) {
        // Ending the move is worth 0; draw among it and the best few.
        const std::size_t k = std::min(ranked.size(), static_cast<std::size_t>(config_.candidates));
        const double top = std::max(ranked.front().first, 0.0);
        double total = std::exp(-top / config_.temperature);
        for (std::size_t i = 0; i < k; ++i) total += std::exp((ranked[i].first - top) / config_.temperature);
        double u = uniform01(rng_) * total - std::exp(-top / config_.temperature);
        if (u < 0) return *done;
        for (std::size_t i = 0; i < k; ++i)
            if ((u -= std::exp((ranked[i].first - top) / config_.temperature)) < 0) return ranked[i].second;
        return ranked[k - 1].second;
    }
    if (!ranked.empty() && (ranked.front().first > 0 || !done)) return ranked.front().second;
    return done ? *done : actions.front();
}

// The measured opening (DESIGN.md 6.6; tables in docs/opening-study).
Opening opening_policy(int players, std::mt19937_64& rng) {
    Opening o;
    // Split the gargoyles and keep the Centaur pair and the Ogre pair whole,
    // the Titan with either pair at random: best or level with the best at
    // every player count, for the planner and the lookahead player alike.
    o.split = rng() % 2 ? 0 : 5;
    // Roll again on a 2 and a 3, and on a 5 with three players or a 4 with
    // more: once a 6 is used well, a weak first roll is worth trading for
    // another chance at one.
    o.mulligan = 1 << 1 | 1 << 2 | (players == 3 ? 1 << 4 : 1 << 3);
    // A 6: the Titan's legion to a Tower nobody started in, for a Warlock.
    // Not randomised: a teleport shows the lord that makes it and only a
    // Titan musters a Warlock, so no second choice would hide the Titan, and
    // every other use of the 6 costs three points or more.
    o.six = 9;
    return o;
}

// The opening this AI plays as `player`: what is forced, the policy's draw
// for the rest. The same every time it is asked about the same player.
Opening MasterAi::opening_for(const GameState& s, int player) const {
    Opening o = config_.opening;
    if (!config_.policy_opening) {
        if (o.split < 0) o.split = 1;
        if (o.mulligan < 0) o.mulligan = 0;
        return o;  // six stays -1: a 6 like any other roll
    }
    std::mt19937_64 draw(config_.seed * 0x9e3779b97f4a7c15ull + static_cast<std::uint64_t>(player) + 1);
    const Opening policy = opening_policy(s.player_count, draw);
    if (o.split < 0) o.split = policy.split;
    if (o.mulligan < 0) o.mulligan = policy.mulligan;
    if (o.six < 0) o.six = policy.six;
    return o;
}

// The first turn: the mulligan, and what to do with a 6.
GameAction MasterAi::choose_first_move(const GameState& s, std::vector<GameAction> actions) {
    const Opening o = opening_for(s, s.mover);
    for (const GameAction& a : actions)
        if (a.kind == GameAction::Mulligan && o.mulligan >= 0 && (o.mulligan >> (s.roll - 1) & 1)) return a;
    if (s.roll == 6 && o.six >= 0) {
        const auto home = [&](int land) {
            for (int p = 0; p < s.player_count; ++p)
                if (s.players[p].tower == land) return true;
            return false;
        };
        const auto wanted = [&](const GameAction& a, int plan) {
            if (a.kind != GameAction::Move || !a.teleport) return false;
            const bool titan = s.legions[a.legion].count(C::Titan), tower = kLands[idx(a.land)].terrain == Terrain::Tower;
            if (plan == 9) return titan && tower && !home(a.land);
            const int kind = (plan - 1) % 4;  // 0 Titan to Tower, 1 Titan to land, 2 Angel to Tower, 3 Angel to land
            return plan > 0 && titan == (kind < 2) && tower == (kind % 2 == 0);
        };
        std::vector<GameAction> teleports;
        for (const GameAction& a : actions)
            if (wanted(a, o.six)) teleports.push_back(a);
        if (o.six == 9 && teleports.empty())  // every Tower is someone's home
            for (const GameAction& a : actions)
                if (wanted(a, 1)) teleports.push_back(a);
        if (!s.teleport_used && !teleports.empty())
            return o.six <= 4 || o.six == 9 ? teleports[rng_() % teleports.size()] : choose_move(s, teleports);
        std::erase_if(actions, [](const GameAction& a) { return a.kind == GameAction::Move && a.teleport; });
    }
    return choose_move(s, actions);
}

void MasterAi::rank_moves(const GameState& s, const std::vector<GameAction>& actions, std::vector<std::pair<double, GameAction>>& out,
                          std::vector<MoveFeatures>* features) {
    const int me = s.mover;
    double stay[kMaxLegions];
    bool stay_known[kMaxLegions] = {};
    const auto at_risk = [&](const Legion& l, double strength, double value, int land) {
        return config_.caution * exposure(s, me, strength, value + (l.count(C::Titan) ? config_.titan : 0), land);
    };
    MoveFeatures base{};
    if (features) game_features(s, base);
    std::vector<MoveFeatures> found;
    // What a legion of `strength` standing on `land` would have in reach a
    // turn from now: enemy worth it could attack, weighted by the rolls that
    // get there and the chance of winning; and the same of the enemy's
    // against it. Only for the features.
    const LandMask enemies = occupied(s, me);
    const auto reach = [&](int land, double strength, float& chances, float& threats) {
        chances = threats = 0;
        const Terrain here = kLands[idx(land)].terrain;
        int rolls[kMaxLegions] = {};
        for (int roll = 1; roll <= 6; ++roll) {
            LandMask ends, engagements;
            normal_moves(land, roll, enemies, ends, engagements);
            for (int e = 0; e < kMaxLegions; ++e)
                if (s.legions[e].owner >= 0 && s.legions[e].owner != me && engagements[idx(s.legions[e].land)]) ++rolls[e];
        }
        for (int e = 0; e < kMaxLegions; ++e) {
            const Legion& foe = s.legions[e];
            if (foe.owner < 0 || foe.owner == me || foe.land == land) continue;
            const double theirs = worth(s, foe);
            chances += static_cast<float>(rolls[e] / 6.0 * chance_to_beat(strength, theirs, kLands[idx(foe.land)].terrain) * theirs / 100);
            LandMask foes = occupied(s, foe.owner);
            foes.set(idx(land));
            int against = 0;
            for (int roll = 1; roll <= 6; ++roll) {
                LandMask ends, engagements;
                normal_moves(foe.land, roll, foes, ends, engagements);
                against += engagements[idx(land)];
            }
            threats += static_cast<float>(against / 6.0 * chance_to_beat(theirs, strength, here));
        }
    };

    const std::size_t first = out.size();
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Move) continue;
        const Legion& l = s.legions[a.legion];
        const double mine = worth(s, l);
        if (!stay_known[a.legion]) {
            stay[a.legion] = -at_risk(l, mine, mine, l.land);
            stay_known[a.legion] = true;
        }
        const Terrain terrain = kLands[idx(a.land)].terrain;
        const int recruit = best_recruit(s, l, terrain);
        const double recruit_worth = recruit >= 0 ? worth(recruit, 0) : 0;
        const int foe = enemy_at(s, a.land, me);
        MoveFeatures f = base;
        double value;
        if (foe < 0) {
            const double risk = at_risk(l, mine + recruit_worth, mine + recruit_worth, a.land);
            value = recruit_worth - risk;
            f[3] = static_cast<float>(risk / 100);
        } else {
            const Legion& foe_legion = s.legions[foe];
            const BattleEstimate e = (*estimator_)(battle_setup(s, a.legion, foe, static_cast<EntrySide>(a.value)));
            const double theirs = legion_value(s, foe);
            const bool flees = !foe_legion.count(C::Titan) && !foe_legion.count(C::Angel) && !foe_legion.count(C::Archangel) && e.defender_wins < 0.1;
            f[5] = 1, f[6] = flees, f[22] = static_cast<float>(theirs / 100);
            if (flees) {
                const double risk = at_risk(l, mine, mine, a.land);
                value = config_.points * theirs / 2 + config_.enemy_loss * theirs + recruit_worth - risk;
                f[3] = static_cast<float>(risk / 100), f[7] = 1, f[11] = static_cast<float>(theirs / 100), f[12] = static_cast<float>(theirs / 200);
            } else {
                const double left = e.attacker_left;
                const double risk = at_risk(l, left, left, a.land);
                value = (left - legion_value(s, a.legion)) + config_.points * (e.attacker_points - e.defender_points) +
                        config_.enemy_loss * (theirs - e.defender_left) + config_.titan_kill * e.defender_titan_dies * e.defender_titan_dies - config_.titan * e.attacker_titan_dies +
                        e.attacker_wins * (recruit_worth - risk);
                f[3] = static_cast<float>(e.attacker_wins * risk / 100), f[7] = static_cast<float>(e.attacker_wins);
                f[8] = static_cast<float>(e.attacker_titan_dies), f[9] = static_cast<float>(e.defender_titan_dies);
                f[10] = static_cast<float>((left - legion_value(s, a.legion)) / 100), f[11] = static_cast<float>((theirs - e.defender_left) / 100);
                f[12] = static_cast<float>((e.attacker_points - e.defender_points) / 100);
            }
        }
        out.emplace_back(value - stay[a.legion], a);
        if (features) {
            f[1] = static_cast<float>((value - stay[a.legion]) / 100);
            f[2] = static_cast<float>(recruit_worth / 100);
            f[4] = static_cast<float>(-stay[a.legion] / 100);
            f[13] = static_cast<float>(mine / 100);
            f[14] = static_cast<float>(l.height()) / 7.0f;
            f[15] = l.count(C::Titan) > 0;
            f[16] = terrain == Terrain::Tower;
            f[17] = a.teleport;
            reach(a.land, mine + (foe < 0 ? recruit_worth : 0), f[23], f[24]);
            reach(l.land, mine, f[25], f[26]);
            found.push_back(f);
        }
    }
    std::vector<std::size_t> order(out.size() - first);
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return out[first + a].first > out[first + b].first; });
    std::vector<std::pair<double, GameAction>> sorted;
    for (std::size_t i : order) sorted.push_back(out[first + i]);
    std::copy(sorted.begin(), sorted.end(), out.begin() + static_cast<std::ptrdiff_t>(first));
    if (features)
        for (std::size_t i : order) features->push_back(found[i]);
}

GameAction MasterAi::choose_split(const GameState& s, const std::vector<GameAction>& actions) {
    // Only a full legion splits: it sheds its two least valuable creatures,
    // by preference a matched pair, and never the Titan. (Choosing among
    // splits of two or three from any legion of five or more by rollout was
    // tried: no better than this rule, 41.5% against 43.0% over 600 games.)
    const GameAction* best = nullptr;
    double best_score = -std::numeric_limits<double>::infinity();
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Split || a.part_size != config_.split_off || s.legions[a.legion].height() < config_.split_height) continue;
        const Legion& l = s.legions[a.legion];
        const auto part = std::span(a.part.data(), a.part_size);
        if (std::count(part.begin(), part.end(), C::Titan)) continue;
        double score = 0;
        for (std::size_t k = 0; k < part.size(); ++k) {
            const auto shed = std::count(part.begin(), part.end(), part[k]);
            score -= worth(static_cast<int>(part[k]), 0);
            if (shed >= 2) score += 10;                                         // a matched pair goes together
            else if (l.count(part[k]) == 2) score -= 10;                        // breaks up a pair
        }
        if (score > best_score) best_score = score, best = &a;
    }
    return best ? *best : actions.back();  // DoneSplitting is last
}

GameAction MasterAi::choose_muster(const GameState& s, const std::vector<GameAction>& actions, bool) {
    const GameAction* best = nullptr;
    double best_score = 0;
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Muster) continue;
        // Between equals, the one the legion already holds: pairs recruit.
        const double score = worth(a.value, 0) + 0.5 * s.legions[a.legion].creatures[a.value];
        if (!best || score > best_score) best_score = score, best = &a;
    }
    return best ? *best : actions.back();
}

GameAction MasterAi::choose(const GameState& actual) {
    GameState believed;
    if (config_.hidden) {
        std::mt19937_64 draw(config_.seed * 0x9e3779b97f4a7c15ull + actual.turn);
        believed = tracker_.sample(actual, draw);
    }
    const GameState& s = config_.hidden ? believed : actual;
    actual_ = config_.hidden ? &actual : nullptr;
    struct Forget {
        const GameState*& p;
        ~Forget() { p = nullptr; }
    } forget{actual_};
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    const auto find = [&](GameAction::Kind kind) -> const GameAction* {
        for (const GameAction& a : actions)
            if (a.kind == kind) return &a;
        return nullptr;
    };
    switch (s.stage) {
    case Stage::Setup: {
        const int* with_titan = kOpeningSplits[opening_for(s, s.mover).split];
        for (const GameAction& a : actions)
            if (std::count(a.part.begin(), a.part.begin() + 3, C::Centaur) == with_titan[0] &&
                std::count(a.part.begin(), a.part.begin() + 3, C::Gargoyle) == with_titan[1] &&
                std::count(a.part.begin(), a.part.begin() + 3, C::Ogre) == with_titan[2])
                return a;
        break;
    }
    case Stage::Split: return choose_split(s, actions);
    case Stage::Move: return s.players[s.mover].turns == 0 ? choose_first_move(s, actions) : choose_move(s, actions);
    case Stage::Flee:
        // A battle the planner would flee is fled: its estimate comes from playing the battle,
        // while the rollouts draw from the outcome model, whose coarse classes overstate what a
        // hopeless defence costs the attacker - and so never give up the half points.
        if (config_.rollouts > 0 && !should_flee(s)) return best_by_rollout(s, {*find(GameAction::Fight), *find(GameAction::Flee)});
        return *find(should_flee(s) ? GameAction::Flee : GameAction::Fight);
    case Stage::AttackerConcede:
    case Stage::DefenderConcede: return *find(GameAction::Fight);
    case Stage::Battle: {
        if (s.turn != staked_turn_ || s.legions[s.attacker].land != staked_land_) {
            staked_turn_ = s.turn, staked_land_ = s.legions[s.attacker].land;
            battle_.set_stakes(stakes(s));
        }
        const Action b = battle_.choose(s.battle);
        for (const GameAction& a : actions)
            if (a.battle == b) return a;
        break;
    }
    case Stage::Acquire:
        for (auto it = actions.rbegin(); it != actions.rend(); ++it)
            if (it->kind == GameAction::Acquire) return *it;  // the Archangel, when there is one
        break;
    case Stage::Summon: return *find(GameAction::Decline);  // ponytail: summons only in battle
    case Stage::Reinforce:
    case Stage::Muster: return choose_muster(s, actions, true);
    default: break;
    }
    return actions.front();
}

}  // namespace bh
