#include "ai/master_ai.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <unordered_map>

#include "ai/battle_model.h"
#include "ai/standing_net.h"
#include "engine/names.h"

#include <map>
#include "engine/state_text.h"
#include "ai/standing_generated.inc"

namespace bh {
namespace {

using C = Creature;

constexpr std::size_t idx(int i) { return static_cast<std::size_t>(i); }

// What a creature is worth to have: flyers and rangestrikers fight above
// their points (the same bonus the muster simulation uses).
// For game_sim --muster-study --fitted alone: the battle values fitted from designed battles (E142), not power x skill.
thread_local bool g_study_fitted = false;
}
thread_local double g_study_line = 1;  // ponytail: the study's scale on the centre line's creatures (Warbear, Minotaur, Giant, Dragon, Colossus), set by game_sim --review-centre only
namespace {
thread_local Counts g_study_stock = [] { Counts s; s.fill(99); return s; }();  // --muster-study --stock: what the caretaker has
thread_local double g_study_shed = 0;      // muster_shed: the share of a shed pair's worth charged to the muster that sheds it
thread_local double g_study_enemy = 0;     // --muster-study --enemy: the strongest enemy legion's points; then the discount is by the legion's strength
thread_local std::map<std::string, std::unordered_map<std::string, double>> g_muster_memos;  // muster_future's tables, one for each set of the settings above
thread_local std::unordered_map<std::string, double>* g_muster_memo = nullptr;  // the one in use
thread_local double g_study_discount = 1;  // --muster-study --discount: the chance the legion is there next turn
double fitted_value(int creature) {
    static const std::array<double, kCreatureCount> table = [] {
        std::array<double, kCreatureCount> t{};
        const std::pair<const char*, double> fitted[] = {
            {"Colossus", 48.3}, {"Archangel", 44.5}, {"Serpent", 34.2}, {"Giant", 32.6},   {"Hydra", 31.2},   {"Dragon", 27.6},  {"Angel", 25.4},  {"Unicorn", 23.5},
            {"Warlock", 22.4},  {"Behemoth", 20.4},  {"Guardian", 20.1}, {"Griffon", 19.0}, {"Wyvern", 17.1},  {"Gorgon", 16.7},  {"Minotaur", 16.1}, {"Ranger", 15.8},
            {"Warbear", 13.1},  {"Cyclops", 12.8},   {"Troll", 10.2},    {"Lion", 9.9},     {"Centaur", 8.4},  {"Gargoyle", 7.6}, {"Ogre", 6.1}};
        for (const auto& [name, v] : fitted) t[idx(find_creature(name))] = v;
        return t;
    }();
    return table[idx(creature)];
}

double worth(int creature, int titan_power) {
    const CreatureInfo& c = kCreatures[idx(creature)];
    if (g_study_fitted && creature != static_cast<int>(C::Titan))
        return fitted_value(creature) * (creature == static_cast<int>(C::Warbear) || creature == static_cast<int>(C::Minotaur) || creature == static_cast<int>(C::Giant) || creature == static_cast<int>(C::Dragon) || creature == static_cast<int>(C::Colossus) ? g_study_line : 1);
    const int power = creature == static_cast<int>(C::Titan) ? titan_power : c.power;
    return power * c.skill * (1 + (c.flies ? 0.25 : 0) + (c.rangestrikes ? 0.25 : 0));
}

double worth(const GameState& s, const Legion& l) {
    const int titan_power = l.count(C::Titan) ? titan_power_of(s, l.owner) : 0;
    double total = 0;
    for (int c = 0; c < kCreatureCount; ++c)
        if (l.creatures[idx(c)]) total += l.creatures[idx(c)] * worth(c, titan_power);
    return total;
}

// muster_future (E120): the worth a legion can expect to add by mustering in its next `depth` turns, alone on the
// board: each turn it sees the roll, then stays, or moves and musters what serves it best from there on. A legion
// that reaches seven sheds its two cheapest creatures (not lords), as a split would: what only they could muster is
// gone, so the muster that needs them comes first, and a third Troll counts for the Warbear it leads to.
// ponytail: other legions and teleports are not looked at, and the stock only as the study gives it (it does not run
// down as the legion or anyone else musters: count that when a pick is made from this); the memo is per thread and never emptied.
// (shed_kept, counting the pair shed at seven as still mustering, was level: E189 -1.0 +- 1.7 over 48 positions. Deleted.)
Counts shed_at_seven(Counts& c) {
    Counts off{};
    int height = 0;
    for (const auto n : c) height += n;
    for (int shed = height >= kMaxLegion ? 2 : 0; shed > 0; --shed) {
        int cheapest = -1;
        for (int k = 0; k < kCreatureCount; ++k)
            if (c[idx(k)] && !kCreatures[idx(k)].lord && (cheapest < 0 || worth(k, 0) < worth(cheapest, 0))) cheapest = k;
        if (cheapest >= 0) --c[idx(cheapest)], ++off[idx(cheapest)];
    }
    return off;
}

// The chance a legion is there on its player's next turn. With --enemy, from E154 (three players, after turn 5): the
// share lost by the legion's points against the strongest enemy legion's, the Titan's legion apart.
// ponytail: straight lines between the four measured bands; the Titan counted at 24 points.
double keep_of(const Counts& c) {
    if (g_study_enemy <= 0) return g_study_discount;
    double points = 0;
    for (int k = 0; k < kCreatureCount; ++k) points += c[idx(k)] * (k == static_cast<int>(C::Titan) ? 24 : kCreatures[idx(k)].power * kCreatures[idx(k)].skill);
    static const double at[] = {0.35, 0.65, 1.0, 1.5}, other[] = {0.105, 0.07, 0.048, 0.008}, titan[] = {0.05, 0.032, 0.013, 0.002};
    const double* lost = c[idx(static_cast<int>(C::Titan))] ? titan : other;
    const double r = std::clamp(points / g_study_enemy, at[0], at[3]);
    int i = 0;
    while (i < 2 && r > at[i + 1]) ++i;
    return 1 - (lost[i] + (lost[i + 1] - lost[i]) * (r - at[i]) / (at[i + 1] - at[i]));
}

// Mustering m into c and what follows it, `rest` (called on the legion as it then is). With muster_shed, a legion made
// seven sheds its pair only if what the five then muster is worth more than that share of the pair: a creature that
// only pushes another out of the legion has added little to it (the Centaur before the second Warbear, 31 December).
double shed_charge(const Counts& off) {
    double charge = 0;
    for (int k = 0; k < kCreatureCount; ++k) charge += g_study_shed * off[idx(k)] * worth(k, 0);
    return charge;
}

template <class Rest>
double muster_gain(Counts& c, int m, Rest rest) {
    ++c[idx(m)];
    const double charge = shed_charge(shed_at_seven(c));
    const double after = keep_of(c) * rest(c) - charge;
    return worth(m, 0) + (charge > 0 ? std::max(0.0, after) : after);
}

double muster_future(const Counts& c, int land, int depth) {
    if (depth <= 0) return 0;
    if (!g_muster_memo) g_muster_memo = &g_muster_memos[""];
    auto& memo = *g_muster_memo;
    std::string key(reinterpret_cast<const char*>(c.data()), sizeof(c));
    key += static_cast<char>(land), key += static_cast<char>(depth);
    if (const auto it = memo.find(key); it != memo.end()) return it->second;
    int height = 0;
    for (const auto n : c) height += n;
    double total = 0;
    for (int roll = 1; roll <= 6; ++roll) {
        LandMask ends, fights;
        normal_moves(land, roll, {}, ends, fights);
        const double keep = keep_of(c);
        double best = keep * muster_future(c, land, depth - 1);  // stays
        for (std::size_t d = 0; d < kLandCount; ++d) {
            if (!ends[d]) continue;
            best = std::max(best, keep * muster_future(c, static_cast<int>(d), depth - 1));
            const std::uint32_t options = height < kMaxLegion ? muster_options(c, kLands[d].terrain, g_study_stock) : 0;
            for (int m = 0; m < kCreatureCount; ++m) {
                if (!(options & (1u << m))) continue;
                Counts grown = c;
                best = std::max(best, muster_gain(grown, m, [&](const Counts& g) { return muster_future(g, static_cast<int>(d), depth - 1); }));
            }
        }
        total += best;
    }
    if (memo.size() > 400000) memo.clear();  // bounded: a long session ran a laptop out of memory (and there are up to 12 tables a thread)
    return memo[key] = total / 6;
}

// The best creature the legion could muster on `terrain`, or -1.
// ponytail: no legions in the way, and a fixed 0.8 a turn; make the discount the legion's survival if this is kept.
double near_entry(int land) {
    static const auto table = [] {
        std::array<double, kLandCount> v{};
        const LandMask none;
        const auto centre = [](std::size_t i) { return kLands[i].terrain == Terrain::Tundra || kLands[i].terrain == Terrain::Mountains; };
        for (int pass = 0; pass < 60; ++pass)
            for (std::size_t i = 0; i < kLandCount; ++i) {
                double sum = 0;
                bool entry = false;
                for (int roll = 1; roll <= 6; ++roll) {
                    LandMask ends, fights;
                    normal_moves(static_cast<int>(i), roll, none, ends, fights);
                    double best = v[i];  // it may stay
                    for (std::size_t j = 0; j < kLandCount; ++j)
                        if (ends[j]) best = std::max(best, v[j]), entry |= roll == 1 && centre(j) && !centre(i);
                    sum += best;
                }
                v[i] = entry ? 1 : 0.8 * sum / 6;
            }
        return v;
    }();
    return table[idx(land)];
}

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
    const double r = std::max(defender, 0.0) / std::max(attacker, 1.0);
    return 1 / (1 + r * r * r);
}

LandMask occupied(const GameState& s, int not_owner) {
    LandMask m;
    for (const Legion& l : s.legions)
        if (l.owner >= 0 && l.owner != not_owner) m.set(l.land);
    return m;
}

// For each enemy legion, how many of its six rolls would carry it into each
// land, were that land an enemy's: worked out once per enemy and decision,
// for every land at once.
struct Reach {
    const GameState& s;
    std::uint8_t rolls[kMaxLegions][kLandCount];
    bool known[kMaxLegions] = {};
    explicit Reach(const GameState& state) : s(state) {}
    int operator()(int e, int land) {
        if (!known[e]) {
            known[e] = true;
            std::fill(rolls[e], rolls[e] + kLandCount, std::uint8_t{0});
            const Legion& l = s.legions[e];
            const LandMask foes = occupied(s, l.owner);
            for (int roll = 1; roll <= 6; ++roll) {
                const LandMask in = lands_entered(l.land, roll, foes);
                for (std::size_t i = in._Find_first(); i < kLandCount; i = in._Find_next(i)) ++rolls[e][i];  // set bits only: 8% of a game otherwise
            }
        }
        return rolls[e][land];
    }
    // The same with the land `from` empty: the legion asking has left it, and no longer stops an enemy that must pass it.
    int vacated(int e, int land, int from) {
        if ((*this)(e, from) == 0) return (*this)(e, land);  // it was not in that enemy's way
        const Legion& l = s.legions[e];
        LandMask foes = occupied(s, l.owner);
        foes.reset(idx(from));
        int n = 0;
        for (int roll = 1; roll <= 6; ++roll) n += lands_entered(l.land, roll, foes).test(idx(land));
        return n;
    }
};

// How much `mine` (worth `value`, standing in `land`) should expect to lose
// to attacks before its owner moves again.
// `enemies` lists the legions not the owner's, `count` of them.
double exposure(const GameState& s, Reach& reach, const int* enemies, int count, double strength, double value, int land,
                const double enemy_worth[kMaxLegions], const MasterAiConfig& config = {}, const Legion* mine = nullptr, int recruit = -1) {
    double survives = 1;
    const Terrain terrain = kLands[idx(land)].terrain;
    for (int n = 0; n < count; ++n) {
        const int i = enemies[n];
        if (s.legions[i].land == land) continue;
        double win = chance_to_beat(enemy_worth[i], strength, terrain);
        // risk_vacate (a bug found in the user's game of 1 January): a legion that moves no longer blocks the way past its old
        // land. Green's Titan on 8 attacked 9 with Red's seven on 7 counted as unable to reach 9 - its way there was through 8.
        // Not when another of its owner's legions stays on that land (the half a split left behind still stands in the way).
        const bool leaves = config.risk_vacate && mine && mine->land != land &&
                            std::count_if(std::begin(s.legions), std::end(s.legions), [&](const Legion& o) { return o.owner == mine->owner && o.land == mine->land; }) == 1;
        const int rolls = leaves ? reach.vacated(i, land, mine->land) : reach(i, land);
        if (config.risk_model && mine && rolls > 0) {
            // ponytail: entered from the bottom, no reinforcement: the model's plain fight.
            BattleSetup b;
            b.terrain = terrain;
            for (int c = 0; c < kCreatureCount; ++c) {
                b.attacker.insert(b.attacker.end(), s.legions[i].creatures[idx(c)], static_cast<Creature>(c));
                b.defender.insert(b.defender.end(), mine->creatures[idx(c)] + (c == recruit), static_cast<Creature>(c));
            }
            b.attacker_score = s.players[s.legions[i].owner].score, b.defender_score = s.players[mine->owner].score;
            // risk_summon_titan (E224): against the Titan's legion only, the attacker has room and an Angel or Archangel to
            // summon, or a small win elsewhere first would award one (within 25 points of the next hundred). For every
            // legion this was 4.5 points behind (E219 c: too cautious); the Titan is the one loss that ends the game.
            // ponytail: the model has one input for both, so an Archangel counts as an Angel; refit it to tell them apart.
            if (config.risk_summon_titan && mine->count(C::Titan) && s.legions[i].height() < kMaxLegion) {
                b.summon_angel = s.players[s.legions[i].owner].score % 100 >= 75;
                for (int d = 0; d < kMaxLegions && !b.summon_angel; ++d)
                    b.summon_angel = d != i && s.legions[d].owner == s.legions[i].owner && (s.legions[d].count(C::Angel) || s.legions[d].count(C::Archangel));
            }
            win = model_estimate(b, config.battle_model).attacker_wins;
        }
        if (win < 0.35 && !(config.risk_titan && mine && mine->count(C::Titan))) continue;
        survives *= 1 - rolls / 6.0 * win * win;
    }
    // It can only be lost once, however many enemies are in reach.
    return (1 - survives) * value;
}

// titan_core (E130, a person's scoring): what losing `lost` points of creatures costs legion `legion`, a Titan's. It
// sheds two at seven anyway, so only its best five count: the creatures beyond them die free. (Taking off the Angel
// a fighting attacker summons, which a flee denies it, was -2.4 in E130 against +0.3 without: removed.)
// ponytail: the cheapest are taken to die first (the estimate gives the value left, not which creatures).
// core_shed (E173, on trial): the share of the shed creatures' value that still counts (they would have made a new legion).
double core_loss(double shed, const GameState& s, int legion, double lost) {
    const Legion& l = s.legions[legion];
    std::vector<int> points;
    for (int c = 0; c < kCreatureCount; ++c)
        if (c != static_cast<int>(C::Titan)) points.insert(points.end(), l.creatures[idx(c)], kCreatures[idx(c)].power * kCreatures[idx(c)].skill);
    std::sort(points.begin(), points.end());
    double free = 0;
    for (int k = 0; k < l.height() - 5; ++k) free += (1 - shed) * points[idx(k)];
    return std::max(0.0, lost - free);
}

// Whether legion `e` could stand in `land` after two of its own moves (or one, or none).
bool within_two(const GameState& s, const Legion& e, int land) {
    const LandMask foes = occupied(s, e.owner);
    LandMask first;
    first.set(idx(e.land));
    for (int roll = 1; roll <= 6; ++roll) first |= lands_entered(e.land, roll, foes);
    for (int mid = 0; mid < kLandCount; ++mid)
        for (int roll = 1; first[idx(mid)] && roll <= 6; ++roll)
            if (mid == land || lands_entered(mid, roll, foes)[idx(land)]) return true;
    return false;
}

// Settles the battle that has just begun by a draw from the outcome model:
// the loser is destroyed and the winner loses creatures at random until it
// keeps about the share of its value that the drawn class stands for.
void sample_battle(GameState& s, std::mt19937_64& rng, int model) {
    double p[kOutcomeClasses];
    battle_outcome_distribution(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)), p, model);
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
        const double keep = outcome_share(c, model) * total;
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

// Settles the battle that has just begun as one of the estimator's own
// playouts of it ended, if it has played this setup: these creatures and not
// those, the Angel summoned (and taken from a legion that has one), the
// reinforcement, the points. False, and nothing changed, if it has not.
bool replay_battle(GameState& s, BattleEstimator& estimator, std::mt19937_64& rng) {
    BattleSample b;
    if (!estimator.sample(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)), rng(), b)) return false;
    BattleState& battle = s.battle;
    if (b.unit_count < battle.unit_count) return false;
    for (int i = 0; i < battle.unit_count; ++i)
        if (b.units[i].type != battle.units[i].type || b.units[i].side != battle.units[i].side) return false;
    int donor = -1;
    for (int i = battle.unit_count; i < b.unit_count; ++i) {
        if (b.units[i].side != Side::Attacker) continue;
        const int owner = s.legions[s.attacker].owner;
        for (int l = 0; l < kMaxLegions && donor < 0; ++l)
            if (l != s.attacker && s.legions[l].owner == owner && s.legions[l].creatures[idx(static_cast<int>(b.units[i].type))] > 0) donor = l;
        if (donor < 0) return false;
    }
    std::copy(b.units.begin(), b.units.begin() + b.unit_count, battle.units);
    battle.unit_count = b.unit_count;
    s.donor = static_cast<std::int8_t>(donor);
    end_battle(s, b.time_loss);
    return true;
}

// Fights the battle that has just begun, both sides by `config`: what is
// left is what a battle leaves - these creatures and not those, the Angel
// that was summoned now in the remnant, the points.
void play_battle(GameState& s, std::mt19937_64& rng, BattleAiConfig config, bool defender_holds = false) {
    config.seed = rng();
    BattleAiConfig held = config;
    held.hold = defender_holds;  // stands back where it came on (ai/estimator.h)
    BattleAi attacker(config), defender(held);
    std::vector<GameAction> actions;
    while (s.stage == Stage::Battle) {
        legal_actions(s, actions);
        std::size_t k = 0;
        if (to_act(s) == kChance) {
            double u = uniform01(rng);
            for (; k + 1 < actions.size(); ++k)
                if ((u -= probability(s, actions[k])) < 0) break;
        } else {
            const Action b = (to_act(s.battle) == Actor::Attacker ? attacker : defender).choose(s.battle);
            while (k + 1 < actions.size() && !(actions[k].battle == b)) ++k;
        }
        apply(s, actions[k]);
    }
}

}  // namespace

double entry_near(int land) { return near_entry(land); }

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

double MasterAi::rollout(GameState s, int me, std::uint64_t seed, int last) {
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
    // Searching a reply only when a legion of the replying player can reach one of the chooser's (reply_near, E204):
    // -1.2 +- 1.5 over two seed sets for 12.6% less time; deleted.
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
            if (s.turn == played_turn_ && (played_land_ < 0 || s.legions[s.attacker].land == played_land_)) {
                BattleAiConfig quick;  // as the estimate's (ai/estimator.cpp)
                quick.sunk = 0;  // the write-off is for the battle really fought, not these quick ones
                quick.strike_depth = 0;
                quick.maneuver_orderings = 2;
                // The quick defender stands back and waits where the estimate found that the better way for it.
                const bool holds = played_by_ != 2 && estimator_->holds(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)));
                play_battle(s, rng, played_by_ == 2 ? config_.flee_player : quick, holds);
            } else if (!config_.sampled_battles || !replay_battle(s, *estimator_, rng)) {
                sample_battle(s, rng, config_.battle_model);
            }
        } else if (reply_ && to_act(s) != me && s.stage == Stage::Move && s.turn > last - config_.horizon && s.turn <= last - config_.horizon + config_.reply &&
                   s.players[s.mover].turns > 0) {
            // E149: the reply is searched. The same position (the same candidate and roll) is decided once.
            const auto [it, fresh] = reply_memo_.try_emplace(to_text(s));
            if (fresh) {
                reply_->turn_plan_.clear();
                GameState r = s;
                while (r.stage == Stage::Move && r.turn == s.turn && to_act(r) == s.mover) {
                    it->second.push_back(reply_->choose(r));
                    apply(r, it->second.back());
                }
            }
            for (const GameAction& a : it->second) apply(s, a);
        } else {
            apply(s, policy_->choose(s));
        }
    }
    return judge(s, me);
}

double MasterAi::judge(const GameState& s, int player) const {
    return config_.net ? net_standing(s, player, config_.net_weights) : standing(s, player);
}

// With three or more players still in, the mover's Titan legion moving onto an enemy: winning
// leaves it thin among two others, so it is to be made only when it is surely worth it (titan_doubt).
// titan_tower (2): the Titan's legion leaving a Tower that a strong enemy legion can reach, and not to attack:
// from a person's play, it stays in and comes out for points only. 0: neither.
char MasterAi::titan_attack(const GameState& s, const GameAction& a) const {
    if (s.stage != Stage::Move || a.kind != GameAction::Move) return 0;
    const Legion& l = s.legions[a.legion];
    const bool titan = l.count(Creature::Titan) > 0;
    const bool attack = enemy_at(s, a.land, s.mover) >= 0;
    if (titan && config_.titan_tower > 0 && !attack && a.land != l.land && kLands[idx(l.land)].terrain == Terrain::Tower) {
        Reach reach(s);
        const double mine = worth(s, l);
        for (int e = 0; e < kMaxLegions; ++e)
            if (s.legions[e].owner >= 0 && s.legions[e].owner != l.owner && reach(e, l.land) > 0 && worth(s, s.legions[e]) >= 0.8 * mine) return 2;
    }
    int alive = 0;
    for (int p = 0; p < s.player_count; ++p) alive += s.players[p].alive;
    // titan_floor (E190; the user: "a human wouldn't attack unless they had maybe at least 60% chance of winning"): with three
    // or more players in, the Titan's own legion makes no attack the estimate gives less than this chance of winning. In the
    // 29 December game a last legion at 9% of the game attacked a seven it beat in 0 of 100 replays (its Titan dead in 79).
    // titan_lead (E192, the floor raised to the mover's standing) was level, -0.07 +- 1.57 over 48 positions, and is gone.
    if (alive >= 3 && titan && attack && config_.titan_floor > 0 && estimator_ &&
        (*estimator_)(battle_setup(s, a.legion, enemy_at(s, a.land, s.mover), static_cast<EntrySide>(a.value))).attacker_wins <
            config_.titan_floor)
        return 9;
    // prey_doubt (E128): an attack on a legion that holds a Titan - picking a creature or two off it and losing is not worth it.
    const bool prey = attack && s.legions[enemy_at(s, a.land, s.mover)].count(Creature::Titan) > 0;
    const char kind = !attack ? 0 : titan && config_.titan_doubt > 0 ? 1 : prey && config_.prey_doubt > 0 ? 3 : 0;
    // lost_floor (the user, 31 December: two Gargoyles sent onto a six-high legion, the rollouts 4 +- 3 thousandths for it and
    // lost_doubt's three errors passed on their too-narrow error): an attack the estimate gives under one chance in ten is
    // not made at all, unless the defender holds a Titan (a legion thrown at a Titan's to strip it can be right).
    if (config_.lost_floor && attack && !prey && estimator_ &&
        (*estimator_)(battle_setup(s, a.legion, enemy_at(s, a.land, s.mover), static_cast<EntrySide>(a.value))).attacker_wins < 0.1)
        return 9;
    // lost_doubt (E160): an attack the estimate calls lost outright, made for what it kills on the way down.
    if (!kind) return attack && config_.lost_doubt > 0 && estimator_ && (*estimator_)(battle_setup(s, a.legion, enemy_at(s, a.land, s.mover), static_cast<EntrySide>(a.value))).attacker_wins < 0.1 ? 5 : 0;
    return alive >= 3 ? kind : 0;
}

// The per-candidate charge of the lookahead's comparison. E180's charge for a costly win was level at 0.1 and behind at 0.2: deleted.
// route_credit (E183, a credit for a centre-line legion ending nearer the entry lands): level at 0.03 (-1.6 +- 1.5), behind
// at 0.1 (-4.7 +- 1.5 over two seed sets). growth_credit: level in E185, E186, E185b. Both deleted; nothing is charged now.
double MasterAi::costly(const GameState&, const GameAction&) const { return 0; }

GameAction MasterAi::best_by_rollout(const GameState& s, const std::vector<GameAction>& candidates) {
    if (candidates.size() == 1) return candidates.front();
    std::vector<GameState> afters(candidates.size(), s);
    for (std::size_t c = 0; c < candidates.size(); ++c) apply(afters[c], candidates[c]);
    const bool attacks = s.stage == Stage::Move && config_.attack_battle > 0;
    if (attacks) played_turn_ = s.turn, played_land_ = -1, played_by_ = config_.attack_battle;
    std::vector<char> wary;
    std::vector<double> charge;
    for (const GameAction& a : candidates) wary.push_back(titan_attack(s, a)), charge.push_back(costly(s, a));  // 0, 1 or 2
    const std::size_t best = best_position(afters, to_act(s), s.stage == Stage::Move ? move_log : nullptr, &wary, &charge);
    if (attacks) played_turn_ = -1;
    return candidates[best];
}

// Which of the positions `me` could bring about is best, by rollouts.
// `wary` marks the positions that come of the Titan's own legion attacking (titan_doubt): the
// first of the others is then what the rest are measured against, and those must beat it surely.
std::size_t MasterAi::best_position(const std::vector<GameState>& afters, int me, std::vector<MoveRecord>* gains, const std::vector<char>* wary, const std::vector<double>* charge) {
    if (!policy_) {
        MasterAiConfig plain = config_;
        plain.rollouts = 0;
        plain.flee_lookahead = false;  // or every flee inside a rollout starts rollouts of its own, without end (the GUI hung, 31 December)
        plain.hidden = false;  // in its rollouts, the position imagined is the position
        plain.imagined = true;
        if (config_.policy_decisive >= 0) plain.decisive = config_.policy_decisive;  // the players imagined alone, or the root alone
        const auto fitted = std::make_shared<BattleEstimator>(0);
        fitted->model = config_.battle_model;
        policy_ = std::make_unique<MasterAi>(plain, config_.policy_playouts ? estimator_ : fitted);
    }
    if (config_.reply > 0 && !reply_) {
        MasterAiConfig small = config_;
        small.reply = 0, small.rollouts = config_.reply_rollouts, small.hidden = false, small.imagined = true;
        small.attack_battle = 0;  // the reply's own attacks by the estimate: played out they were 40% of all the time (sampled, 26 December)
        reply_ = std::make_unique<MasterAi>(small, estimator_);
    }
    reply_memo_.clear();
    const std::uint64_t base = rng_();
    // The first is the planner's own choice. Another replaces it only if it
    // did better by more than the luck of the draw would explain: rollout k
    // of every candidate has the same dice, so the differences are leading.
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
    // Rollouts of `after` into `out`, in order; `enough(k)` is asked after
    // half and three quarters of them whether to stop. How many were run.
    const auto run = [&](const GameState& after, std::vector<double>& out, const auto& enough) {
        const int last = after.turn + config_.horizon;
        // Until the first roll or battle every rollout plays the same, unless
        // each imagines the unseen differently: play that once.
        GameState start = after;
        if (drawn.empty())
            while (start.stage != Stage::Over && start.turn <= last && to_act(start) != kChance && start.stage != Stage::Battle)
                apply(start, policy_->choose(start));
        for (int k = 0; k < n; ++k) {
            if (k > 0 && (k == n / 2 || k == 3 * n / 4) && enough(k)) return k;
            if (drawn.empty()) {
                out[static_cast<std::size_t>(k)] = rollout(start, me, base + static_cast<std::uint64_t>(k), last);
                continue;
            }
            GameState s = after;
            const GameState& d = drawn[static_cast<std::size_t>(k)];
            for (int i = 0; i < kMaxLegions; ++i)
                if (s.legions[i].owner >= 0 && s.legions[i].owner != config_.me) s.legions[i].creatures = d.legions[i].creatures;
            out[static_cast<std::size_t>(k)] = rollout(s, me, base + static_cast<std::uint64_t>(k), last);
        }
        return n;
    };
    std::size_t first = 0;
    if (wary)
        while (first + 1 < afters.size() && (*wary)[first] != 0) ++first;
    if (wary && (*wary)[first] != 0) first = 0;  // nothing but such attacks
    run(afters[first], planner, [](int) { return false; });
    std::size_t best = first;
    double best_gain = 0;
    // Mean gain over the planner's choice in the first k rollouts, and its standard error.
    const auto gain = [&](int k) {
        double sum = 0, squares = 0;
        for (std::size_t i = 0; i < static_cast<std::size_t>(k); ++i) {
            const double d = other[i] - planner[i];
            sum += d, squares += d * d;
        }
        const double mean = sum / k;
        return std::pair{mean, std::sqrt(std::max(0.0, squares / k - mean * mean) / k)};
    };
    for (std::size_t c = 0; c < afters.size(); ++c) {
        if (c == first) {
            if (gains) gains->push_back({0, 0});
            continue;
        }
        if (wary && (*wary)[c] == 9) {  // titan_floor: not made at all. (A doubt, however large, is times the rollouts' error, which is often 0 on shared dice.)
            if (gains) gains->push_back({-1, 0});
            continue;
        }
        const double doubt = !wary || !(*wary)[c] ? config_.doubt : (*wary)[c] == 1 ? config_.titan_doubt : (*wary)[c] == 2 ? config_.titan_tower : (*wary)[c] == 4 ? config_.hold_doubt : (*wary)[c] == 5 ? config_.lost_doubt : (*wary)[c] == 7 ? config_.split_doubt : (*wary)[c] == 9 ? 1e9 : config_.prey_doubt;
        const double paid = charge ? (*charge)[first] - (*charge)[c] : 0;  // costly: each side of the comparison less its charge
        // With race > 0 a candidate stops early once even race standard
        // errors above its mean would not beat the best so far.
        const int ran = run(afters[c], other, [&](int k) {
            const auto [mean, error] = gain(k);
            return config_.race > 0 && mean + paid + config_.race * error < best_gain;
        });
        const auto [raw, error] = gain(ran);
        const double mean = raw + paid;
        if (gains) gains->push_back({static_cast<float>(mean), static_cast<float>(error)});
        // doubt_floor (E194, a least error for a marked move's margin) was level, +1.11 +- 1.66 over 48 positions, and is gone.
        const double margin = doubt * error;
        if (ran == n && mean - margin > best_gain) best_gain = mean - margin, best = c;
    }
    return best;
}

// For hints: where one legion had best go, judged the way choose() judges
// (the planner proposes, rollouts decide), against its staying where it is.
std::vector<GameAction> MasterAi::move_order(const GameState& actual) {
    GameState believed;  // a hidden AI judges from what it knows, as in choose()
    if (config_.hidden) {
        std::mt19937_64 draw(config_.seed * 0x9e3779b97f4a7c15ull + actual.turn);
        believed = tracker_.sample(actual, draw);
    }
    const GameState& s = config_.hidden ? believed : actual;
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    std::vector<std::pair<double, GameAction>> ranked;
    rank_moves(s, actions, ranked);
    std::vector<GameAction> order;
    for (const auto& [gain, a] : ranked)
        if (gain > 0 && std::none_of(order.begin(), order.end(), [&](const GameAction& b) { return b.legion == a.legion; })) order.push_back(a);
    return order;
}

bool MasterAi::best_move_for(const GameState& actual, int legion, GameAction& out) {
    // A hidden AI judges from what it knows, as in choose().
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
    std::vector<char> wary;
    if (!planner_moves) afters.push_back(stay), wary.push_back(false);
    for (const auto& r : ranked) {
        afters.push_back(s);
        apply(afters.back(), r.second);
        wary.push_back(titan_attack(s, r.second));
    }
    if (planner_moves) afters.push_back(stay), wary.push_back(false);
    // As in best_by_rollout: the battles of this turn are fought, if moves are judged that way.
    if (config_.attack_battle > 0) played_turn_ = s.turn, played_land_ = -1, played_by_ = config_.attack_battle;
    const std::size_t best = best_position(afters, s.mover, nullptr, &wary);
    played_turn_ = -1;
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
// pin_titan (E218, the user's game of 1 January): 1 if `legion` is a cork - an enemy Titan's legion can leave its land on at
// most one roll of six without attacking one of our legions, this one among them - and 2 if it is a striker: another legion
// of ours that a roll takes onto a cork's land and that the battle model gives at least `need` to beat that Titan's legion
// there. No striker, no trap: 0. ponytail: the model's plain fight from the bottom; the striker as it is now, the Titan's
// legion unhurt by the cork.
static int pin_role(const GameState& s, int legion, double need, int model) {
    const Legion& me = s.legions[legion];
    LandMask mine;
    for (const Legion& l : s.legions)
        if (l.owner == me.owner) mine.set(idx(l.land));
    for (int t = 0; t < kMaxLegions; ++t) {
        const Legion& titan = s.legions[t];
        if (titan.owner < 0 || titan.owner == me.owner || !titan.count(C::Titan)) continue;
        const LandMask stops = occupied(s, titan.owner);
        LandMask theirs, corks;
        for (const Legion& l : s.legions)
            if (l.owner == titan.owner) theirs.set(idx(l.land));
        int shut = 0;
        for (int roll = 1; roll <= 6; ++roll) {
            LandMask ends, fights;
            normal_moves(titan.land, roll, stops, ends, fights);
            const LandMask in = (ends & ~theirs) | fights;
            if ((in & ~mine).none()) ++shut, corks |= in;
        }
        if (shut < 5 || corks.none()) continue;
        bool striker = false, any = false;
        for (int m = 0; m < kMaxLegions; ++m) {
            const Legion& l = s.legions[m];
            if (l.owner != me.owner || corks.test(idx(l.land))) continue;
            for (int roll = 1; roll <= 6 && !(m == legion ? striker : false); ++roll) {
                LandMask ends, fights;  // with the Titan's legion where the cork was
                normal_moves(l.land, roll, occupied(s, me.owner) | corks, ends, fights);
                const LandMask hit = fights & corks;
                for (std::size_t land = hit._Find_first(); land < kLandCount; land = hit._Find_next(land)) {
                    BattleSetup b;
                    b.terrain = kLands[land].terrain;
                    for (int c = 0; c < kCreatureCount; ++c) {
                        b.attacker.insert(b.attacker.end(), l.creatures[idx(c)], static_cast<Creature>(c));
                        b.defender.insert(b.defender.end(), titan.creatures[idx(c)], static_cast<Creature>(c));
                    }
                    b.attacker_score = s.players[l.owner].score, b.defender_score = s.players[titan.owner].score;
                    // An Angel to summon from another legion that is not a cork (a seven makes room with its first loss).
                    for (int d = 0; d < kMaxLegions && !b.summon_angel; ++d)
                        b.summon_angel = d != m && s.legions[d].owner == me.owner && !corks.test(idx(s.legions[d].land)) && (s.legions[d].count(C::Angel) || s.legions[d].count(C::Archangel));
                    if (model_estimate(b, model).attacker_wins < need) continue;
                    any = true;
                    if (m == legion) striker = true;
                }
            }
        }
        if (any && corks.test(idx(me.land))) return 1;
        if (striker) return 2;
    }
    return 0;
}

// Intent: whether a legion holds a line asset, so that it has somewhere to take it (the themes of tools/themes.py, all but "early").
static bool role(const Counts& c) {
    const auto n = [&](C x) { return static_cast<int>(c[idx(static_cast<int>(x))]); };
    return n(C::Warbear) || n(C::Minotaur) || n(C::Giant) || n(C::Dragon) || n(C::Colossus) || n(C::Behemoth) || n(C::Serpent) || n(C::Griffon) || n(C::Wyvern) ||
           n(C::Unicorn) || n(C::Ranger) >= 3 || n(C::Gorgon) >= 3 || n(C::Centaur) >= 3 || n(C::Ogre) >= 3 || n(C::Troll) >= 2 || n(C::Lion) >= 2 || n(C::Cyclops) >= 2;
}

// stake_growth (E213: the battle player's price of a creature raised by what its legion's musters lose without it): wins and
// deaths by kind within noise over 12,000 sampled battles. Deleted.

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
        if (auto& kind = without.legions[u.side == Side::Attacker ? s.attacker : s.defender].creatures[idx(static_cast<int>(u.type))]; config_.stake_sets > 0 && kind > 0) {
            const int all = kind + 1;
            kind = 0;
            change[i] = std::max(change[i], std::abs(judge(without, me) - now) / all);
        }
        changes += change[i], values += u.value();
    }
    if (changes <= 0) return k;
    k.count = s.battle_units;
    for (int i = 0; i < k.count; ++i) {
        const Unit& u = s.battle.units[i];
        k.of[i] = u.type == C::Titan ? u.value() + config_.titan_stake : std::max(config_.stake_mix * change[i] * values / changes + (1 - config_.stake_mix) * u.value(), 0.2 * u.value());
        // On trial (E165, the user's reading of Marsh 140, 28 December). An Angel is worth more than its points; the two a
        // tall legion would split off next have done their work, and their dying in its place even frees the room to muster.
        if (u.type == C::Angel || u.type == C::Archangel) k.of[i] *= config_.stake_angel;
        if (sheds(s.battle.units, s.battle_units, i)) k.of[i] *= config_.stake_shed;
    }
    return k;
}

std::vector<MoveRecord> MasterAi::compare(const std::vector<GameState>& afters, int me) {
    std::vector<MoveRecord> gains;
    const double race = config_.race;
    config_.race = 0;
    if (config_.attack_battle > 0) played_turn_ = afters.front().turn, played_land_ = -1, played_by_ = config_.attack_battle;
    best_position(afters, me, &gains);
    played_turn_ = -1, config_.race = race;
    return gains;
}

MoveRecord MasterAi::fight_gain(const GameState& s) {
    const auto find = [&](GameAction::Kind kind) {
        std::vector<GameAction> actions;
        legal_actions(s, actions);
        for (const GameAction& a : actions)
            if (a.kind == kind) return a;
        return actions.front();
    };
    std::vector<GameState> afters(2, s);
    apply(afters[0], find(GameAction::Fight));
    apply(afters[1], find(GameAction::Flee));
    played_turn_ = s.turn, played_land_ = s.legions[s.attacker].land, played_by_ = config_.flee_battle;
    std::vector<MoveRecord> gains;
    best_position(afters, to_act(s), &gains);
    played_turn_ = played_land_ = -1;
    return {-gains[1].gain, gains[1].error};
}

bool MasterAi::should_flee(const GameState& s) {
    const BattleSetup setup = battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side));
    const BattleEstimate e = (*estimator_)(setup);
    // Every hundred a score passes is an Angel and a point of Titan power, over and above the points:
    // a flee that keeps the attacker short of the next hundred is worth more than one that does not.
    const auto lines = [&](int legion, int points) {
        const int score = s.players[s.legions[legion].owner].score;
        return config_.line * ((score + points) / 100 - score / 100);
    };
    const int mine = legion_value(s, s.defender), theirs = legion_value(s, s.attacker);
    const double dent = config_.enemy_loss * (1 + config_.titan_dent * (s.legions[s.attacker].count(C::Titan) > 0));
    const bool core = config_.titan_core && s.legions[s.attacker].count(C::Titan) > 0;
    const double fight = e.defender_left + config_.points * (e.defender_points - e.attacker_points) + dent * (core ? core_loss(config_.core_shed, s, s.attacker, theirs - e.attacker_left) : theirs - e.attacker_left) +
                         e.defender_wins * lines(s.defender, theirs) - e.attacker_wins * lines(s.attacker, mine);
    const double flee = -config_.points * mine / 2.0 - lines(s.attacker, mine / 2);
    return flee > fight;
}

// Plays the movement phase from `s` to its end: the `forced` moves first (each a legion and a land;
// false if one cannot be made), then the planner's own, one at a time while any gains, the legions
// in `held` (a bit each) and the forced ones left where they are.
bool MasterAi::complete_turn(const GameState& s, const std::vector<GameAction>& forced, std::uint32_t held, Turn& out) {
    out.end = s;
    out.actions.clear();
    out.wary = false;
    out.charge = 0;
    std::vector<GameAction> actions;
    std::vector<std::pair<double, GameAction>> ranked;
    const int me = s.mover;
    const auto make = [&](const GameAction& a) {
        out.wary = std::max(out.wary, titan_attack(out.end, a));
        out.charge += costly(out.end, a);
        out.actions.push_back(a);
        apply(out.end, a);
    };
    for (const GameAction& f : forced) {
        legal_actions(out.end, actions);
        ranked.clear();
        rank_moves(out.end, actions, ranked);  // of the ways to make it (the side to attack from), the planner's best
        const auto it = std::find_if(ranked.begin(), ranked.end(), [&](const auto& r) { return r.second.legion == f.legion && r.second.land == f.land; });
        if (it == ranked.end()) return false;
        held |= 1u << f.legion;
        make(it->second);
    }
    while (out.end.stage == Stage::Move && to_act(out.end) == me) {
        legal_actions(out.end, actions);
        ranked.clear();
        rank_moves(out.end, actions, ranked);
        const auto done = std::find_if(actions.begin(), actions.end(), [](const GameAction& a) { return a.kind == GameAction::DoneMoving; });
        const auto free = std::find_if(ranked.begin(), ranked.end(), [&](const auto& r) { return !(held >> r.second.legion & 1); });
        if (free != ranked.end() && (free->first > 0 || done == actions.end())) make(free->second);
        else if (done != actions.end()) make(*done);
        else if (!ranked.empty()) make(ranked.front().second);  // something must move, and only held legions can
        else make(actions.front());
    }
    return true;
}

// The lookahead over whole turns (MasterAiConfig::joint). The turn decided on is kept and played
// out move by move as choose() is asked again.
GameAction MasterAi::choose_turn(const GameState& s, const std::vector<GameAction>& actions) {
    const auto same = [](const GameAction& a, const GameAction& b) {
        return a.kind == b.kind && a.legion == b.legion && a.land == b.land && a.value == b.value && a.teleport == b.teleport;
    };
    if (plan_turn_ == s.turn && !turn_plan_.empty()) {
        const GameAction next = turn_plan_.front();
        for (const GameAction& a : actions)
            if (same(a, next)) {
                turn_plan_.erase(turn_plan_.begin());
                return a;
            }
    }
    // Round by round: the turn in hand (at first the planner's), and that turn with one more legion
    // made to take another move or to stay. The best that beats it surely becomes the turn in hand;
    // when none does, that is the turn. (Two legions changed at once was tried: no gain, E002.)
    std::vector<std::pair<double, GameAction>> ranked;
    rank_moves(s, actions, ranked);
    // With joint_top: the legions that matter most - the Titan's, then by worth and by what they are
    // on the way to mustering - have their best three moves tried whatever the planner makes of
    // them; a pair of Ogres is not worth the rollouts.
    std::vector<GameAction> leading;
    if (config_.joint_top > 0) {
        std::vector<std::pair<double, int>> order;
        for (int i = 0; i < kMaxLegions; ++i)
            if (const Legion& l = s.legions[i]; l.owner == s.mover)
                order.push_back({-(worth(s, l) + (l.height() < kMaxLegion ? ladder(l) : 0) + (l.count(C::Titan) ? 1000 : 0)), i});
        std::sort(order.begin(), order.end());
        if (order.size() > static_cast<std::size_t>(config_.joint_top)) order.resize(static_cast<std::size_t>(config_.joint_top));
        for (const auto& [importance, legion] : order) {
            int taken = 0;
            for (const auto& r : ranked)
                if (r.second.legion == legion && taken < 3) leading.push_back(r.second), ++taken;
        }
    }
    if (ranked.size() > static_cast<std::size_t>(config_.candidates)) ranked.resize(static_cast<std::size_t>(config_.candidates));
    if (config_.joint_top == 0)
        for (const auto& r : ranked) leading.push_back(r.second);
    struct Made {
        std::vector<GameAction> forced;
        std::uint32_t held = 0;
    };
    Made made;
    Turn chosen;
    complete_turn(s, {}, 0, chosen);
    const int me = to_act(s);
    if (config_.attack_battle > 0) played_turn_ = s.turn, played_land_ = -1, played_by_ = config_.attack_battle;
    for (int round = 0; round < config_.joint_rounds; ++round) {
        std::vector<Turn> turns{chosen};
        std::vector<Made> how{made};
        // No two candidates that leave the legions in the same places.
        const auto add = [&](std::vector<GameAction> forced, std::uint32_t held, int kind) {
            Turn t;
            Made m = made;
            m.forced.insert(m.forced.end(), forced.begin(), forced.end());
            m.held |= held;
            if (!complete_turn(s, m.forced, m.held, t)) return false;
            t.kind = kind;
            for (const Turn& u : turns) {
                bool differs = false;
                for (int i = 0; i < kMaxLegions && !differs; ++i) differs = u.end.legions[i].land != t.end.legions[i].land || u.end.legions[i].entry_side != t.end.legions[i].entry_side;
                if (!differs) return true;
            }
            turns.push_back(std::move(t));
            how.push_back(std::move(m));
            return true;
        };
        std::uint32_t fixed = made.held;
        for (const GameAction& f : made.forced) fixed |= 1u << f.legion;
        const auto open = [&](const GameAction& a) { return !(fixed >> a.legion & 1); };
        for (const auto& r : ranked)
            if (open(r.second)) add({r.second}, 0, 1);
        std::uint32_t moving = 0;
        for (const GameAction& a : chosen.actions)
            if (a.kind == GameAction::Move && open(a)) add({}, 1u << a.legion, 2), moving |= 1u << a.legion;
        if (round == 0) add({}, moving, 2);  // nothing moves
        // screen_turn (E201, PLAN_DEC31 step 3): a two-legion turn the one-legion rounds cannot reach. An enemy legion of 0.8 of
        // the Titan legion's worth can come onto it next roll: of every pair (the Titan's legion moves or stays, another legion
        // moves, neither attacking) the one leaving the fewest such rolls is a candidate, and goes to the finalists whatever
        // the screening makes of it. screen_counts: turns with such a threat, with a pair that lessens it, with it chosen.
        // ponytail: rolls counted by lands_entered alone (no teleports), the threat as worth, not by the battle estimate.
        std::size_t screen = 0;
        if (config_.screen_turn && round == 0) {
            int titan = -1;
            for (int i = 0; i < kMaxLegions; ++i)
                if (s.legions[i].owner == s.mover && s.legions[i].count(C::Titan)) titan = i;
            const auto threat = [&](const GameState& g) {
                int rolls = 0;
                for (const Legion& e : g.legions)
                    if (e.owner >= 0 && e.owner != s.mover && worth(s, e) >= 0.8 * worth(s, s.legions[titan])) {
                        const LandMask foes = occupied(g, e.owner);
                        for (int roll = 1; roll <= 6; ++roll) rolls += lands_entered(e.land, roll, foes)[idx(g.legions[titan].land)];
                    }
                return rolls;
            };
            const int base = titan >= 0 ? threat(turns[0].end) : 0;
            if (base > 0) {
                ++screen_counts[0];
                int least = base;
                const GameAction* at = nullptr;  // null: the Titan's legion stays
                const GameAction* by = nullptr;
                bool stays = false;
                for (const GameAction& b : actions) {
                    if (b.kind != GameAction::Move || b.legion == titan || !open(b) || enemy_at(s, b.land, s.mover) >= 0) continue;
                    const auto pair = [&](const GameAction* a) {
                        if (a && (a->land == b.land || enemy_at(s, a->land, s.mover) >= 0)) return;
                        GameState g = s;
                        g.legions[b.legion].land = b.land;
                        if (a) g.legions[titan].land = a->land;
                        if (const int t = threat(g); t < least) least = t, at = a, by = &b, stays = !a;
                    };
                    pair(nullptr);
                    for (const GameAction& a : actions)
                        if (a.kind == GameAction::Move && a.legion == titan && open(a)) pair(&a);
                }
                if (by && !(fixed >> titan & 1)) {
                    const std::size_t before = turns.size();
                    std::vector<GameAction> forced{*by};
                    if (at) forced.insert(forced.begin(), *at);
                    add(forced, stays ? 1u << titan : 0, 3);
                    if (turns.size() > before) screen = before, ++screen_counts[1];
                }
            }
        }
        if (screen && config_.screen_turn > 1) {  // 2: the offered pair is played outright - for mining the positions and for the forced arm of the play-on
            chosen = turns[screen], made = how[screen];
            ++screen_counts[2], ++joint_counts[3];
            break;
        }
        if (config_.joint_top > 0)
            for (const GameAction& a : leading)
                if (open(a)) add({a}, 0, 1);
        if (turns.size() < 2) break;
        std::vector<GameState> afters;
        for (const Turn& t : turns) afters.push_back(t.end);
        // Screened on half the rollouts; the best few then on all of them, with other dice.
        std::vector<std::size_t> finalists;
        std::vector<MoveRecord> gains;
        if (turns.size() > static_cast<std::size_t>(config_.joint_finalists) + 1) {
            const int rollouts = config_.rollouts;
            config_.rollouts = std::max(2, rollouts / 2);
            best_position(afters, me, &gains);
            config_.rollouts = rollouts;
            for (std::size_t c = 1; c < turns.size(); ++c)
                if (gains[c].gain > 0) finalists.push_back(c);
            std::stable_sort(finalists.begin(), finalists.end(), [&](std::size_t a, std::size_t b) { return gains[a].gain > gains[b].gain; });
            if (finalists.size() > static_cast<std::size_t>(config_.joint_finalists)) finalists.resize(static_cast<std::size_t>(config_.joint_finalists));
        } else {
            for (std::size_t c = 1; c < turns.size(); ++c) finalists.push_back(c);
        }
        // doubt_alt (E194): the turn in hand makes a marked move (the Titan's own attack, an attack called lost...) and no
        // finalist is without one, so there is nothing for its margin to be measured against: the best unmarked turn of the
        // screening joins the finalists, though it screened behind.
        if (config_.doubt_alt && turns[0].wary && !gains.empty() && std::none_of(finalists.begin(), finalists.end(), [&](std::size_t c) { return !turns[c].wary; })) {
            std::size_t alt = 0;
            for (std::size_t c = 1; c < turns.size(); ++c)
                if (!turns[c].wary && (!alt || gains[c].gain > gains[alt].gain)) alt = c;
            if (alt) finalists.push_back(alt);
        }
        if (screen && std::find(finalists.begin(), finalists.end(), screen) == finalists.end()) finalists.push_back(screen);
        if (finalists.empty()) break;
        std::vector<GameState> last{afters[0]};
        std::vector<char> wary{turns[0].wary};
        std::vector<double> charge{turns[0].charge};
        // hold_doubt (E140): a turn that differs by a legion staying put (kind 2) must beat the turn in hand by more.
        for (std::size_t c : finalists) last.push_back(afters[c]), charge.push_back(turns[c].charge), wary.push_back(turns[c].wary ? turns[c].wary : config_.hold_doubt > 0 && turns[c].kind == 2 ? 4 : 0);
        const std::size_t won = best_position(last, me, nullptr, &wary, &charge);
        if (won == 0) break;
        chosen = turns[finalists[won - 1]];
        made = how[finalists[won - 1]];
        if (screen && finalists[won - 1] == screen) ++screen_counts[2];
        ++joint_counts[chosen.kind];
    }
    played_turn_ = -1;
    ++joint_counts[0];
    turn_plan_ = chosen.actions;
    plan_turn_ = s.turn;
    const GameAction first = turn_plan_.front();
    turn_plan_.erase(turn_plan_.begin());
    for (const GameAction& a : actions)
        if (same(a, first)) return a;
    turn_plan_.clear();  // cannot happen: the plan was made of this position's legal moves
    return actions.front();
}

GameAction MasterAi::choose_move(const GameState& s, const std::vector<GameAction>& actions) {
    // centre_rung (E137, from a person's play: 93% of such trips taken in 20 saved games, the AI's seats 60%): a legion
    // the roll lets into a Tundra or the Mountains free of enemies, to muster a Warbear, Minotaur, Giant, Dragon or
    // Colossus there, goes. 1: players without lookahead (the rollouts' players); 2: every player.
    // Not onto a land an enemy legion of 0.8 of its worth can reach in two moves (29 December game: three Lions sent to 1000
    // beside a six in 1, a free attack and muster for it, where the lookahead itself preferred 5000): the lookahead decides then.
    const bool centre_go = config_.centre_rung > 0 && (config_.rollouts == 0 || config_.centre_rung > 1);
    if (centre_go) {
        const GameAction* go = nullptr;
        int got = -1;
        for (const GameAction& a : actions) {
            const Terrain t = kLands[idx(a.land)].terrain;
            if (a.kind != GameAction::Move || (t != Terrain::Tundra && t != Terrain::Mountains)) continue;
            const Legion& l = s.legions[a.legion];
            if (std::any_of(std::begin(s.legions), std::end(s.legions), [&](const Legion& e) { return e.owner >= 0 && e.owner != s.mover && (e.land == a.land || (worth(s, e) >= 0.8 * worth(s, l) && within_two(s, e, a.land))); })) continue;
            const int r = best_recruit(s, s.legions[a.legion], t);
            if (r < 0 || r == static_cast<int>(C::Troll) || r == static_cast<int>(C::Lion)) continue;
            if (!go || worth(r, 0) > worth(got, 0)) go = &a, got = r;
        }
        if (go) return *go;
    }
    // plan_quiet (E199: a legion with no attack on offer takes the empty-board plan's best move): behind in games in all
    // four forms, the lone +x seat 23 to 26 against 32.5. Deleted; the plan stays for --plan-study and --review-centre.
    if (config_.rollouts > 0 && config_.joint > 0 && !move_samples && !move_log && s.players[s.mover].turns > 0) return choose_turn(s, actions);
    const GameAction* done = nullptr;
    for (const GameAction& a : actions)
        if (a.kind == GameAction::DoneMoving) done = &a;
    // rank_once: what one legion does hardly changes what a move of another is worth, only whether
    // it can still be made. So within a phase the first scoring serves: the best move still legal.
    // ponytail: a land a legion has just left is not thought of for the others until the next phase.
    const bool once = config_.imagined && config_.rank_once > 0 && config_.rollouts == 0;
    if (once && s.turn == phase_turn_ && s.mover == phase_mover_) {
        bool begun = false;
        for (const Legion& l : s.legions) begun |= l.owner == s.mover && l.moved;
        if (begun) {
            for (const auto& [value, was] : phase_ranked_)
                for (const GameAction& a : actions)
                    if (a.kind == GameAction::Move && a.legion == was.legion && a.land == was.land && a.value == was.value) {
                        if (value > 0 || !done) return a;
                        return *done;
                    }
            if (done) return *done;
        }
    }
    std::vector<std::pair<double, GameAction>> ranked;
    std::vector<MoveFeatures> features;
    rank_moves(s, actions, ranked, move_samples && config_.rollouts > 0 ? &features : nullptr);
    if (once) phase_ranked_ = ranked, phase_turn_ = s.turn, phase_mover_ = s.mover;
    if (config_.rollouts > 0) {
        // The planner's own choice goes first, so that it wins ties.
        std::vector<GameAction> candidates;
        const bool planner_stops = done && (ranked.empty() || ranked.front().first <= 0);
        if (planner_stops) candidates.push_back(*done);
        for (std::size_t i = 0; i < ranked.size() && i < static_cast<std::size_t>(config_.candidates); ++i) candidates.push_back(ranked[i].second);
        if (done && !planner_stops) candidates.push_back(*done);
        if (!move_samples || candidates.size() < 2) return best_by_rollout(s, candidates);
        std::vector<MoveRecord>* const log = move_log;
        std::vector<MoveRecord> gains;
        move_log = &gains;
        const GameAction chosen = best_by_rollout(s, candidates);
        move_log = log;
        if (log) log->insert(log->end(), gains.begin(), gains.end());
        for (std::size_t c = 0; c < candidates.size() && c < gains.size(); ++c) {
            MoveSample m{decisions_, {}, gains[c].gain, gains[c].error};
            const std::size_t r = planner_stops ? c - 1 : c;  // index into ranked, unless it is stopping
            if (candidates[c].kind == GameAction::Move) m.f = features[r], m.legion = candidates[c].legion, m.land = candidates[c].land;
            move_samples->push_back(m);
        }
        if (move_states) move_states->push_back(s);
        ++decisions_;
        return chosen;
    }
    if (!ranked.empty() && (ranked.front().first > 0 || !done)) return ranked.front().second;
    return done ? *done : actions.front();
}

// The measured opening (DESIGN.md 6.6; tables in docs/opening-study).
Opening opening_policy(int players, int tower, std::mt19937_64& rng) {
    Opening o;
    // Split the gargoyles and keep the Centaur pair and the Ogre pair whole,
    // the Titan with either pair at random: best or level with the best at
    // every player count, for the planner and the lookahead player alike.
    // By home Tower: the Titan takes the pair that musters on more first rolls. From Towers 100, 300
    // and 500 a 3 ends in the Plains (a Lion for two Centaurs), and the Centaurs measured ahead
    // there (E018: +1.7, +1.1, +0.8; ± 0.5). From 200, 400 and 600 a 3 ends in the Marsh, but the
    // Ogres measured no better than the Centaurs (-0.7, -0.2, +0.6): there the draw stays.
    o.split = tower % 200 == 100 ? 0 : rng() % 2 ? 0 : 5;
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
    const Opening policy = opening_policy(s.player_count, kLands[s.players[idx(player)].tower].label, draw);
    if (o.split < 0) o.split = policy.split;
    if (o.mulligan < 0) o.mulligan = policy.mulligan;
    if (o.six < 0) o.six = policy.six;
    return o;
}

// The first turn: the mulligan, and what to do with a 6.
GameAction MasterAi::choose_first_move(const GameState& s, std::vector<GameAction> actions) {
    const Opening o = opening_for(s, s.mover);
    // A 3 from Towers 200, 400 and 600 ends in the Marsh, where two Ogres muster a Troll: with the Ogres beside the Titan it is
    // kept. The study's games (opening_planner2.tsv, by Tower and pair): rolling again there gains -0.1 +- 0.6, against +1.7
    // with the Centaurs beside the Titan and +1.1 and +3.2 from the other Towers.
    bool keep = false;
    for (const Legion& l : s.legions)
        keep |= s.roll == 3 && l.owner == s.mover && l.count(C::Titan) && l.count(C::Ogre) == 2 && kLands[s.players[idx(s.mover)].tower].label % 200 == 0;
    for (const GameAction& a : actions)
        if (a.kind == GameAction::Mulligan && !keep && o.mulligan >= 0 && (o.mulligan >> (s.roll - 1) & 1)) return a;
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
    Reach reach(s);
    double enemy_worth[kMaxLegions] = {};
    int enemies[kMaxLegions], enemy_count = 0;
    int enemy_on[kLandCount];  // enemy_at(), for every land at once
    std::fill(enemy_on, enemy_on + kLandCount, -1);
    for (int i = 0; i < kMaxLegions; ++i)
        if (s.legions[i].owner >= 0 && s.legions[i].owner != me) {
            enemy_worth[i] = worth(s, s.legions[i]), enemies[enemy_count++] = i;
            if (enemy_on[s.legions[i].land] < 0) enemy_on[s.legions[i].land] = i;
        }
    // What each of my legions is worth, and the best it could muster on each terrain, when first asked.
    double my_worth[kMaxLegions];
    std::int8_t recruits[kMaxLegions][kTerrainCount], shed_recruits[kMaxLegions][kTerrainCount];
    bool known[kMaxLegions] = {};
    // With two players left (decisive): my standing now, asked for once and only if a Titan may die.
    int alive = 0;
    for (int p = 0; p < s.player_count; ++p) alive += s.players[p].alive;
    const bool two_left = alive == 2;
    double standing_now = -1;
    const auto held = [&] { return standing_now < 0 ? standing_now = judge(s, me) : standing_now; };
    // ... and so are both Titans weighed, wherever one is put at risk or stood near: mine by what I hold, theirs by what I lack.
    const auto my_titan = [&] { return two_left && config_.decisive > 0 ? config_.decisive * config_.titan * held() : config_.titan; };
    const auto their_titan = [&] { return two_left && config_.decisive > 0 ? config_.decisive * config_.titan * (1 - held()) : config_.titan_kill; };
    // Exposure before the weight of caution.
    int risk_recruit = -1;  // risk_model: the creature the legion would have mustered where the risk is asked
    const auto risk = [&](const Legion& l, double strength, double value, int land) {
        return exposure(s, reach, enemies, enemy_count, strength, value + (l.count(C::Titan) ? my_titan() : 0), land, enemy_worth, config_, &l, risk_recruit);
    };
    // The hunt: what standing in `land` is worth for the rolls that would carry a legion of this
    // strength from there onto an enemy Titan's legion it would beat.
    // ponytail: the Titan is taken to stay where it is; where it can flee to is E005's.
    const LandMask foes = occupied(s, me);
    std::int8_t onto[kMaxLegions][kLandCount];
    for (int n = 0; n < enemy_count; ++n) std::fill(onto[enemies[n]], onto[enemies[n]] + kLandCount, std::int8_t{-1});
    const auto hunt = [&](double strength, int land) {
        double credit = 0;
        const double weight = config_.hunt;
        if (weight <= 0) return credit;
        for (int n = 0; n < enemy_count; ++n) {
            const Legion& t = s.legions[enemies[n]];
            const double prize = t.count(C::Titan) ? their_titan() : 0;
            if (prize <= 0 || t.land == land) continue;
            const double win = chance_to_beat(strength, enemy_worth[enemies[n]], kLands[idx(t.land)].terrain);
            if (win < 0.5) continue;
            std::int8_t& rolls = onto[enemies[n]][land];
            if (rolls < 0) {
                rolls = 0;
                for (int roll = 1; roll <= 6; ++roll) rolls = static_cast<std::int8_t>(rolls + lands_entered(land, roll, foes)[idx(t.land)]);
            }
            credit += weight * prize * rolls / 6.0 * win * win;
        }
        return credit;
    };
    // Where each roll carries a legion from a land, asked for once (ground, support).
    LandMask from[kLandCount][6];
    bool from_known[kLandCount] = {};
    const auto entered = [&](int land) -> const LandMask* {
        const std::size_t i = idx(land);
        if (!from_known[i]) {
            from_known[i] = true;
            // ground_ends: only where the move can end. (As first written, and as trialled, every
            // land the roll passes through counts - a mistake that measured as a gain all the same.)
            for (int roll = 1; roll <= 6; ++roll) {
                LandMask ends = lands_entered(land, roll, foes), fights;
                if (config_.ground_ends > 0) normal_moves(land, roll, foes, ends, fights);
                from[i][roll - 1] = ends;
            }
        }
        return from[i];
    };
    const auto prepare = [&](int legion) {
        if (known[legion]) return;
        known[legion] = true;
        my_worth[legion] = worth(s, s.legions[legion]);
        std::fill(recruits[legion], recruits[legion] + kTerrainCount, std::int8_t{-2});
        std::fill(shed_recruits[legion], shed_recruits[legion] + kTerrainCount, std::int8_t{-2});
    };
    const auto next_recruit = [&](int legion, Terrain t) {
        std::int8_t& r = shed_recruits[legion][static_cast<int>(t)];
        if (r == -2) r = static_cast<std::int8_t>(best_recruit(s, s.legions[legion], t));
        return static_cast<int>(r);
    };
    // Ground (E006): what standing in `land` is worth for next turn's muster - the best recruit the
    // legion could move to on each roll from there, averaged. `taller`: it musters this turn first.
    // ponytail: the recruit is the best for the legion as it is now, not as this turn's muster leaves
    // it; my own legions in the way and the enemy's moves before then are not looked at.
    double strongest = 1;  // as choose_muster's pick has it (E154)
    for (int n = 0; n < enemy_count; ++n) strongest = std::max(strongest, static_cast<double>(legion_value(s, enemies[n])));
    const auto led = [&](const Legion& l) { return config_.intent > 0 && config_.intent_part != 2 && role(l.creatures); };
    const auto ground = [&](int legion, int land, int recruit) {
        const Legion& l = s.legions[legion];
        const bool taller = recruit >= 0;
        // intent: the plan's value of arriving here (with its own muster, if one is on offer) or of staying
        if (led(l)) return config_.intent_weight * planned_growth(l.creatures, land, taller, config_.intent, s.stock, strongest);
        // mobility (STRATEGY_IDEAS 29): the lands the legion could go to from there, a roll's average.
        double ways = 0;
        if (config_.mobility > 0) {
            for (int roll = 1; roll <= 6; ++roll) {
                LandMask ends, fights;
                normal_moves(land, roll, foes, ends, fights);
                ways += static_cast<double>((ends | fights).count());
            }
            ways *= config_.mobility / 6;
        }
        // route_entry (E177): toward the lands the centre is entered from, for a legion with something to muster there.
        // ponytail: the legion as it is now, not as this turn's muster leaves it.
        if (config_.route_entry > 0) {
            int best = -1;
            for (const Terrain t : {Terrain::Tundra, Terrain::Mountains}) {
                const int r = next_recruit(legion, t);
                if (r >= 0 && r != static_cast<int>(C::Troll) && r != static_cast<int>(C::Lion) && (best < 0 || worth(r, 0) > worth(best, 0))) best = r;
            }
            if (best >= 0) ways += config_.route_entry * worth(best, 0) * near_entry(land);
        }
        if (config_.muster_future > 0) {  // E120: the same over several turns, for the legion as this turn's muster leaves it
            Counts c = l.creatures;
            if (taller) ++c[idx(recruit)];
            shed_at_seven(c);
            return config_.ground * muster_future(c, land, config_.muster_future) + ways;
        }
        if (config_.ground <= 0 || l.height() + taller >= kMaxLegion) return ways;
        const LandMask* in = entered(land);
        double sum = 0;
        for (int roll = 0; roll < 6; ++roll) {
            double best = 0;
            const LandMask open = in[roll] & ~foes;
            for (std::size_t i = open._Find_first(); i < kLandCount; i = open._Find_next(i)) {
                const Terrain t = kLands[i].terrain;
                std::int8_t& known_r = recruits[legion][static_cast<int>(t)];
                if (known_r == -2) known_r = static_cast<std::int8_t>(best_recruit(s, l, t));
                const int r = known_r;
                if (r >= 0) best = std::max(best, worth(r, 0));
            }
            sum += best;
        }
        return config_.ground * sum / 6 + ways;
    };
    struct Scored {
        double value;
        GameAction a;
        MoveFeatures f;
    };
    std::vector<Scored> scored;
    double stay_risk[kMaxLegions];
    // Hidden: an attack is judged against several draws of what the defender may hold, not
    // only the one this turn is decided on - one weak draw sent Titans into battles they lose.
    std::vector<GameState> draws;
    if (config_.hidden && actual_ && config_.belief_draws > 0) {
        std::mt19937_64 draw(config_.seed * 0x2545f4914f6cdd1dull + static_cast<std::uint64_t>(s.turn));
        for (int k = 0; k < config_.belief_draws; ++k) draws.push_back(tracker_.sample(*actual_, draw));
    }

    // E117: the Titan's legion may weigh its exposure differently from the rest.
    const auto caution = [&](const Legion& l) { return config_.caution_titan >= 0 && l.count(C::Titan) ? config_.caution_titan : config_.caution; };
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Move) continue;
        const Legion& l = s.legions[a.legion];
        prepare(a.legion);
        const double mine = my_worth[a.legion];
        if (!stay_known[a.legion]) {
            stay_risk[a.legion] = risk(l, mine, mine, l.land);
            stay[a.legion] = -caution(l) * stay_risk[a.legion] + hunt(mine, l.land) + ground(a.legion, l.land, -1);
            stay_known[a.legion] = true;
        }
        // The terms of the score (MoveFeatures), summed over the draws of the defender.
        double f[kMoveFeatures] = {};
        const Terrain terrain = kLands[idx(a.land)].terrain;
        std::int8_t& recruit = recruits[a.legion][static_cast<int>(terrain)];
        if (recruit == -2) recruit = static_cast<std::int8_t>(best_recruit(s, l, terrain));
        const double recruit_worth = recruit >= 0 ? worth(recruit, 0) : 0;
        const double recruit_gain = led(l) ? 0 : recruit_worth;  // intent: the muster is in the plan's value (ground)
        const int foe = enemy_on[a.land];
        double value;
        if (foe < 0) {
            risk_recruit = recruit;
            f[1] = recruit_worth, f[2] = risk(l, mine + recruit_worth, mine + recruit_worth, a.land);
            risk_recruit = -1;
            value = recruit_gain - caution(l) * f[2] + hunt(mine + recruit_worth, a.land) + ground(a.legion, a.land, recruit);
        } else {
            // The attack as it would go against the defender as `w` has it.
            const auto attack_value = [&](const GameState& w) {
                double value;
                const Legion& d = w.legions[foe];
                const BattleEstimate e = (*estimator_)(battle_setup(w, a.legion, foe, static_cast<EntrySide>(a.value)));
                const double theirs = legion_value(w, foe);
                const bool flees = !d.count(C::Titan) && !d.count(C::Angel) && !d.count(C::Archangel) && e.defender_wins < 0.1;
                if (flees) {
                    const double r = risk(l, mine, mine, a.land);
                    value = config_.points * theirs / 2 + config_.enemy_loss * theirs + recruit_gain - caution(l) * r + ground(a.legion, a.land, recruit);
                    f[1] += recruit_worth, f[2] += r, f[5] += theirs / 2, f[6] += theirs, f[14] += 1;
                } else {
                    const double left = e.attacker_left;
                    // What is left can be below nothing (the Angel summoned is subtracted): nothing is left to lose.
                    const double r = left > 0 ? risk(l, left, left, a.land) : 0;
                    const double kept = left - legion_value(s, a.legion);
                    value = kept + config_.points * (e.attacker_points - e.defender_points) + config_.enemy_loss * (config_.titan_core && w.legions[foe].count(C::Titan) ? core_loss(config_.core_shed, w, foe, theirs - e.defender_left) : theirs - e.defender_left) +
                            (two_left && config_.decisive > 0
                                 ? config_.decisive * config_.titan * ((1 - held()) * e.defender_titan_dies * (config_.imagined ? 1 : e.defender_titan_dies) - held() * e.attacker_titan_dies)
                                 : config_.titan_kill * e.defender_titan_dies * e.defender_titan_dies - config_.titan * e.attacker_titan_dies);
                    value += e.attacker_wins * (recruit_gain - caution(l) * r + ground(a.legion, a.land, recruit));
                    f[1] += e.attacker_wins * recruit_worth, f[2] += e.attacker_wins * r, f[4] += kept;
                    f[5] += e.attacker_points - e.defender_points, f[6] += theirs - e.defender_left;
                    f[7] += e.defender_titan_dies * e.defender_titan_dies, f[8] += e.attacker_titan_dies, f[14] += e.attacker_wins;
                }
                return value;
            };
            if (draws.empty()) {
                value = attack_value(s);
            } else {
                value = 0;
                for (const GameState& w : draws) value += attack_value(w);
                value /= static_cast<double>(draws.size());
                for (int k = 1; k < kMoveFeatures; ++k) f[k] /= static_cast<double>(draws.size());
            }
            f[9] = 1;
        }
        f[3] = stay_risk[a.legion];
        const bool titan = l.count(C::Titan) > 0;
        f[10] = titan, f[11] = titan * f[2], f[12] = titan * f[3], f[13] = titan * f[9];
        f[0] = value - stay[a.legion];
        Scored& row = scored.emplace_back(Scored{f[0], a, {}});
        for (int k = 0; k < kMoveFeatures; ++k) row.f[static_cast<std::size_t>(k)] = static_cast<float>(f[k]);
    }
    if (config_.titan_floor > 0 || config_.lost_floor) {  // titan_floor, lost_floor: such an attack is not a candidate at all, unless it is the only move there is
        const auto under = [&](const Scored& row) { return titan_attack(s, row.a) == 9; };
        if (!std::all_of(scored.begin(), scored.end(), under)) scored.erase(std::remove_if(scored.begin(), scored.end(), under), scored.end());
    }
    // pin_titan: a cork stays where it is.
    // ponytail: asked again for every move scored, and only of the real player (not the rollouts' players): cache a turn if it shows in the time.
    if (config_.pin_titan > 0 && !config_.imagined) std::erase_if(scored, [&](const Scored& row) { return pin_role(s, row.a.legion, config_.pin_titan, config_.battle_model) == 1; });
    std::stable_sort(scored.begin(), scored.end(), [](const Scored& a, const Scored& b) { return a.value > b.value; });
    for (const Scored& row : scored) {
        out.emplace_back(row.value, row.a);
        if (features) features->push_back(row.f);
    }
}

GameAction MasterAi::choose_split(const GameState& s, const std::vector<GameAction>& actions) {
    // Only a full legion splits: it sheds two creatures, never the Titan: the
    // least valuable, by preference a matched pair, weighed against what the
    // two legions could muster afterwards. (Choosing among
    // splits of two or three from any legion of five or more by rollout was
    // tried: no better than this rule, 41.5% against 43.0% over 600 games.)
    // pin_titan: neither a cork nor a striker splits.
    if (config_.pin_titan > 0 && !config_.imagined) {
        std::vector<GameAction> kept;
        for (const GameAction& a : actions)
            if (a.kind != GameAction::Split || pin_role(s, a.legion, config_.pin_titan, config_.battle_model) == 0) kept.push_back(a);
        if (kept.size() != actions.size()) {
            const double need = config_.pin_titan;
            config_.pin_titan = 0;
            const GameAction a = choose_split(s, kept);
            config_.pin_titan = need;
            return a;
        }
    }
    const GameAction* best = nullptr;
    double best_score = -std::numeric_limits<double>::infinity();
    Reach reach(s);
    std::vector<const GameAction*> threes;  // and the other splits the lookahead is shown
    std::map<int, std::pair<double, const GameAction*>> each;  // the best split of each legion (split_each)
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Split) continue;
        const Legion& l = s.legions[a.legion];
        if (std::count(a.part.begin(), a.part.begin() + a.part_size, C::Titan)) continue;
        // split_holds: a player without lookahead (the rollouts' players above all) keeps a full legion whole
        // while a weaker enemy stands within a roll of it: seven attack where five would not.
        // ponytail: by strength ratio alone (chance_to_beat), any one roll counts; the estimator if this is kept.
        if (config_.split_holds > 0 && config_.rollouts == 0 && std::any_of(std::begin(s.legions), std::end(s.legions), [&](const Legion& e) {
                return e.owner >= 0 && e.owner != l.owner && reach(a.legion, e.land) >= 1 && chance_to_beat(worth(s, l), worth(s, e), kLands[idx(e.land)].terrain) > 0.6;
            }))
            continue;
        Legion rest = l, part{};
        for (int k = 0; k < a.part_size; ++k) --rest.creatures[idx(static_cast<int>(a.part[idx(k)]))], ++part.creatures[idx(static_cast<int>(a.part[idx(k)]))];
        // split_three: three of a kind may leave a full legion together while no enemy can reach it; the lookahead decides.
        // muster_up (the user, 1 January): three Centaurs, Ogres or Gargoyles leave together only once they have mustered up (the
        // legion holds their Lion, Troll or Cyclops) and so only take up room - the user's Centaurs out of three Centaurs, two
        // Gorgons and two Lions. Before that they stay in the five and a pair that musters alone goes (Angel, three Centaurs, two
        // Cyclops and a Gorgon shed the Cyclops).
        if (config_.split_three > 0 && a.part_size == 3 && l.height() == kMaxLegion && a.part[0] == a.part[1] && a.part[1] == a.part[2] &&
            !(config_.muster_up && ((a.part[0] == C::Centaur && !l.count(C::Lion)) || (a.part[0] == C::Ogre && !l.count(C::Troll)) || (a.part[0] == C::Gargoyle && !l.count(C::Cyclops)))) &&
            std::none_of(std::begin(s.legions), std::end(s.legions), [&](const Legion& e) { return e.owner >= 0 && e.owner != l.owner && reach(static_cast<int>(&e - s.legions), l.land) > 0; }))
            threes.push_back(&a);
        if (a.part_size != 2 || l.height() != kMaxLegion) continue;
        // titan_split: the Titan's legion splits only if it could then muster something better than the better of the two
        // it sheds, somewhere; otherwise the split only thins it (Red's 5-2 out of the Tower, 16 December game).
        if (config_.titan_split > 0 && l.count(C::Titan)) {
            double best_muster = 0;
            for (int t = 0; t < kTerrainCount; ++t)
                if (const int r = best_recruit(s, rest, static_cast<Terrain>(t)); r >= 0) best_muster = std::max(best_muster, worth(r, 0));
            if (best_muster <= std::max(worth(static_cast<int>(a.part[0]), 0), worth(static_cast<int>(a.part[1]), 0))) continue;
            // And only if some roll takes the five left to a land they can muster in (28 December, the user's rule: it splits to grow).
            // ponytail: by the board alone - legions in the way and teleports are not counted.
            bool grows = false;
            for (int roll = 1; roll <= 6 && !grows; ++roll) {
                LandMask ends, fights;
                normal_moves(l.land, roll, {}, ends, fights);
                for (std::size_t d = 0; d < kLandCount && !grows; ++d) grows = ends[d] && best_recruit(s, rest, kLands[d].terrain) >= 0;
            }
            if (!grows) continue;
        }
        double score = -worth(static_cast<int>(a.part[0]), 0) - worth(static_cast<int>(a.part[1]), 0);
        if (a.part[0] == a.part[1]) score += 20;
        for (int k = 0; k < 2; ++k)
            if (a.part[0] != a.part[1] && l.count(a.part[idx(k)]) == 2) score -= 10;  // breaks up a pair
        // What the two legions could then muster beyond the first rank, over all the terrains:
        // three Centaurs keep the Warbear, a lone one left behind musters only more Centaurs.
        if (const double w = config_.split_recruits; w > 0)
            for (int t = 0; t < kTerrainCount; ++t)
                for (const Legion* half : {&rest, &part})
                    if (const int r = best_recruit(s, *half, static_cast<Terrain>(t)); r >= 0 && worth(r, 0) > worth(static_cast<int>(C::Centaur), 0)) score += w * worth(r, 0);
        // split_sets: a set that has yet to muster what it is for (three Lions and no Griffon) is not broken up;
        // one that has (two Centaurs beside their Lions) is what to send away. From a person's splits, 16 December.
        if (config_.split_sets > 0)
            for (int k = 0; k < (a.part[0] == a.part[1] ? 1 : 2); ++k) {
                const C c = a.part[idx(k)];
                bool breaks = false, spent = false;
                for (const MusterTree& tree : kMusterTrees)
                    for (int i = 1; i < tree.size; ++i) {
                        if (tree.step[i - 1].creature != c || l.count(c) < tree.step[i].needed) continue;
                        if (l.count(tree.step[i].creature) > 0) spent = true;
                        else if (rest.count(c) < tree.step[i].needed) breaks = true;
                    }
                score += breaks ? -config_.split_sets : spent ? config_.split_sets : 0;
            }
        if (score > best_score) best_score = score, best = &a;
        if (auto& mine = each[a.legion]; !mine.second || score > mine.first) mine = {score, &a};
    }
    // A seven kept whole for what only seven can do, whatever the lookahead makes of the split:
    // (split_stand, holding against an enemy that beats the five but not the seven, was behind: E169 -5.9 +- 1.9. Deleted.)
    // split_strike (28 December, from the 27 December evening game): an enemy within a roll of the seven that the seven
    // would beat (its chance over split_strike) and the five would not - or that holds a Titan, where the five's
    // chance is not good enough. (There: a seven beside the enemy Titan shed two Rangers and attacked with five.)
    const auto held = [&](const GameAction& a) {
        const Legion& l = s.legions[a.legion];
        Legion rest = l;
        for (int k = 0; k < a.part_size; ++k) --rest.creatures[idx(static_cast<int>(a.part[idx(k)]))];
        for (const Legion& e : s.legions) {
            if (e.owner < 0 || e.owner == l.owner) continue;
            // split_prize (E169; the user, 28 December): strike only for a real gain - a Titan, or
            // (rolls that reach it / 6) x (the seven's chance) x (its points) of at least split_prize.
            const int ei = static_cast<int>(&e - s.legions);
            const Terrain there = kLands[idx(e.land)].terrain;
            const int rolls = reach(a.legion, e.land);
            // strike_titan (E212: the hold also for an enemy Titan two moves off, the seven then sent at it): -1.67 +- 1.63 over 48
            // positions, -1.11 +- 1.77 with the follow-up moves too. Deleted; with E179 the two-turn hold has lost in both forms.
            if (config_.split_strike > 0 && rolls > 0 && chance_to_beat(worth(s, l), worth(s, e), there) > config_.split_strike &&
                (e.count(C::Titan) > 0 || (chance_to_beat(worth(s, rest), worth(s, e), there) <= config_.split_strike &&
                                           rolls / 6.0 * chance_to_beat(worth(s, l), worth(s, e), there) * legion_value(s, ei) >= config_.split_prize)))
                return true;
        }
        return false;
    };
    if (best && !(config_.split_judge > 0 && config_.rollouts > 0 && !config_.imagined) && held(*best)) return actions.back();
    if (best && config_.split_judge > 0 && config_.rollouts > 0 && !config_.imagined) {
        std::vector<const GameAction*> order{best};
        if (config_.split_each)
            for (const auto& e : each)
                if (e.second.second != best) order.push_back(e.second.second);
        for (const GameAction* split : order) {
            if (held(*split)) continue;
            const std::size_t more = split == best ? threes.size() : 0;
            std::vector<GameState> afters(2 + more, s);  // split, or done splitting, or three of a kind
            apply(afters[0], *split);
            apply(afters[1], actions.back());
            for (std::size_t k = 0; k < more; ++k) apply(afters[2 + k], *threes[k]);
            std::vector<char> marks(afters.size(), 0);
            if (config_.split_doubt > 0) marks[1] = 7;  // split_doubt (E161): done splitting must beat the split by more
            const std::size_t pick = best_position(afters, s.mover, nullptr, &marks);
            if (pick == 0) return *split;
            if (pick >= 2) return *threes[pick - 2];
        }
        return actions.back();
    }
    return best ? *best : actions.back();  // DoneSplitting is last
}

GameAction MasterAi::choose_muster(const GameState& s, const std::vector<GameAction>& actions, bool may_pass) {
    // muster_up (the user, 1 January, the snapshot of Angel, two Behemoths, Ranger, Serpent and the Titan offered a Troll): a
    // legion of six takes no creature it does not hold that is weaker than all it holds. It only fills the last place, which
    // a fighting legion wants for the Angel it summons. (muster_skip, the same from five high, was -2.7 +- 1.7: E196.)
    if (config_.muster_up) {
        std::vector<GameAction> kept;
        for (const GameAction& a : actions) {
            const Legion* l = a.kind == GameAction::Muster ? &s.legions[a.legion] : nullptr;
            bool filler = l && l->height() == kMaxLegion - 1 && l->creatures[a.value] == 0;
            for (int c = 0; filler && c < kCreatureCount; ++c)
                if (l->creatures[idx(c)] > 0 && c != static_cast<int>(C::Titan) && worth(c, 0) <= worth(a.value, 0)) filler = false;
            if (!filler) kept.push_back(a);
        }
        if (kept.size() != actions.size()) return choose_muster(s, kept, may_pass);
    }
    const GameAction* best = nullptr;
    double best_score = 0;
    if (config_.intent > 0 && config_.intent_part != 1)  // the muster the plan takes here, for a legion with a line
        for (const GameAction& a : actions) {
            if (a.kind != GameAction::Muster || !role(s.legions[a.legion].creatures)) continue;
            const Legion& l = s.legions[a.legion];
            double enemy = 1;
            for (int e = 0; e < kMaxLegions; ++e)
                if (s.legions[e].owner >= 0 && s.legions[e].owner != l.owner) enemy = std::max(enemy, static_cast<double>(legion_value(s, e)));
            int took = -1;
            planned_growth(l.creatures, l.land, true, config_.intent, s.stock, enemy, &took);
            for (const GameAction& b : actions)
                if (b.kind == GameAction::Muster && b.legion == a.legion && b.value == took) return b;
            break;  // the plan takes nothing: the rules below decide
        }
    if (config_.cyclops_third)  // E182: before the Gorgon, as a person does
        for (const GameAction& a : actions)
            if (a.kind == GameAction::Muster && a.value == static_cast<int>(C::Cyclops)) {
                const Legion& l = s.legions[a.legion];
                // Not with another legion of the player's already on the line (two or more Cyclops, or a Behemoth): there the
                // person took the Cyclops 16 times and the Gorgon 15; with none, 11 and 3.
                // Nor in a legion that will not carry the line (the user, 29 December): two or more rangestrikers make it an
                // attack legion of Rangers and Gorgons that sheds its Cyclops; and three Cyclops and a Behemoth need four of the
                // seven places, so no more than three others worth keeping (all but Gargoyles, Centaurs and Ogres).
                int keep = 0;
                for (int c = 0; c < kCreatureCount; ++c)
                    if (c != static_cast<int>(C::Cyclops) && c != static_cast<int>(C::Gargoyle) && c != static_cast<int>(C::Centaur) && c != static_cast<int>(C::Ogre)) keep += l.creatures[idx(c)];
                if (l.count(C::Cyclops) == 2 && !l.count(C::Gorgon) && !l.count(C::Behemoth) && keep <= 3 && !(config_.muster_up && l.height() == kMaxLegion - 1) && l.count(C::Ranger) + l.count(C::Warlock) < 2 &&
                    std::none_of(std::begin(s.legions), std::end(s.legions), [&](const Legion& o) { return &o != &l && o.owner == l.owner && (o.count(C::Cyclops) >= 2 || o.count(C::Behemoth)); }))
                    return a;
            }
    if (config_.muster_rule)  // E163
        for (const GameAction& a : actions) {
            if (a.kind != GameAction::Muster) continue;
            const Legion& l = s.legions[a.legion];
            const Terrain t = kLands[idx(l.land)].terrain;
            const C c = static_cast<C>(a.value);
            if ((c == C::Gorgon && l.count(C::Cyclops) >= 2 && !l.count(C::Gorgon)) ||
                (c == C::Cyclops && l.count(C::Cyclops) == 2 && l.count(C::Gorgon) && !l.count(C::Behemoth)) ||
                (c == C::Ranger && ((t == Terrain::Plains && l.count(C::Lion) >= 2) || (t == Terrain::Marsh && l.count(C::Troll) >= 2))))
                return a;
        }
    // tower_base (the user, 31 December): a third Gargoyle in a Tower leads to nothing but a Guardian at the next Tower. The
    // Ogre or Centaur instead, whichever gives more of the next roll's six a land to end in with a muster above the first rank
    // (between equals, the greater worth of those musters).
    // ponytail: the lands as they are now (enemies where they stand, the player's own legions not in the way), no teleport.
    const auto tower = [&](const GameAction* best) {
    // Not a Jungle legion (the user, 1 January: Cyclops and three Gargoyles in a Tower took the Gargoyle - it fights where that
    // legion will be, in Brush and Jungle, and a Centaur there does not).
    if (config_.tower_base && best && best->value == static_cast<int>(C::Gargoyle) && s.legions[best->legion].count(C::Gargoyle) == 2 &&
        !s.legions[best->legion].count(C::Cyclops) && !s.legions[best->legion].count(C::Gorgon) && !s.legions[best->legion].count(C::Behemoth) && !s.legions[best->legion].count(C::Serpent) &&
        kLands[idx(s.legions[best->legion].land)].terrain == Terrain::Tower) {
        const Legion& l = s.legions[best->legion];
        const LandMask foes = occupied(s, l.owner);
        double top = -1;
        for (const GameAction& a : actions) {
            if (a.kind != GameAction::Muster || a.legion != best->legion || (a.value != static_cast<int>(C::Ogre) && a.value != static_cast<int>(C::Centaur))) continue;
            Legion with = l;
            ++with.creatures[a.value];
            double odds = 0;
            for (int roll = 1; roll <= 6; ++roll) {
                LandMask ends, fights;
                normal_moves(l.land, roll, foes, ends, fights);
                double prize = 0;
                for (std::size_t to = ends._Find_first(); to < kLandCount; to = ends._Find_next(to)) {
                    const int r = best_recruit(s, with, kLands[to].terrain);
                    if (r >= 0 && r != static_cast<int>(C::Ogre) && r != static_cast<int>(C::Centaur) && r != static_cast<int>(C::Gargoyle)) prize = std::max(prize, worth(r, 0));
                }
                if (prize > 0) odds += 1 + prize / 1000;
            }
            if (odds > top) top = odds, best = &a;
        }
    }
    // muster_up (the user, 1 January, the snapshot of Angel, three Centaurs and two Cyclops in the Brush): a third Centaur, Ogre
    // or Gargoyle is taken when nothing better is on offer, not sought: with a stronger creature on offer, that one. And no third Cyclops that fills the legion to seven: it splits next
    // turn, three ways if it holds two trios, and the Gorgon goes with whichever part needs it.
    if (config_.muster_up && best) {
        const Legion& l = s.legions[best->legion];
        const int v = best->value;
        const bool base = v == static_cast<int>(C::Centaur) || v == static_cast<int>(C::Ogre) || v == static_cast<int>(C::Gargoyle);
        const bool third = l.creatures[idx(v)] == 2 && (base || (v == static_cast<int>(C::Cyclops) && l.height() == kMaxLegion - 1));
        const double floor = v == static_cast<int>(C::Cyclops) ? worth(static_cast<int>(C::Gargoyle), 0) : worth(v, 0);
        const GameAction* other = nullptr;
        for (const GameAction& a : actions)
            if (third && a.kind == GameAction::Muster && a.legion == best->legion && a.value != v && worth(a.value, 0) > floor && (!other || worth(a.value, 0) > worth(other->value, 0)))
                other = &a;
        // Nor a first creature of a kind when one the legion already holds, worth as much, is on offer (four Gorgons and a
        // Serpent took a lone Cyclops): the kind it holds is what that legion is.
        for (const GameAction& a : actions)
            if (!third && l.creatures[idx(v)] == 0 && a.kind == GameAction::Muster && a.legion == best->legion && l.creatures[a.value] > 0 &&
                worth(a.value, 0) >= worth(v, 0) && (!other || worth(a.value, 0) > worth(other->value, 0)))
                other = &a;
        if (other) best = other;
    }
    return best;
    };
    // (muster_inner, the rollouts' players mustering by the pick, was level: E170. Deleted.)
    if (config_.muster_pick > 0 && !config_.imagined && config_.rollouts > 0) {
        // E157 (on trial): the real player's own muster, by the creature's fitted battle value and what the legion can
        // then expect to add in muster_pick - 1 more turns alone: the stock as it is, the discount by the legion's
        // strength against the strongest enemy legion (E154). The rollouts' players keep the rule below.
        double enemy = 1;
        for (int e = 0; e < kMaxLegions; ++e)
            if (s.legions[e].owner >= 0 && s.legions[e].owner != s.mover) enemy = std::max(enemy, static_cast<double>(legion_value(s, e)));
        for (const GameAction& a : actions) {
            if (a.kind != GameAction::Muster) continue;
            const Legion& l = s.legions[a.legion];
            // muster_skip (E161, the user's rule): a legion of five or more takes no lone creature weaker than all it holds -
            // it only fills a place (a Centaur into Angel, two Cyclops and two Gorgons in a Tower, 27 December game).
            // (Weighing the muster against the place left open by muster_ahead did not decline that one.)
            if (config_.muster_skip && l.height() >= 5 && l.creatures[a.value] == 0 && [&] {
                    for (int c = 0; c < kCreatureCount; ++c)
                        if (l.creatures[c] > 0 && c != static_cast<int>(C::Titan) && worth(c, 0) <= worth(a.value, 0)) return false;  // not the Titan: its worth here is 0 (no power given), which let every filler through (29 December snapshot: a Lion over a second Minotaur)
                    return true;
                }())
                continue;
            // muster_threat (E187, the pick by growth x the legion's chance of surviving the enemies in reach): level as a game
            // trial (+0.45 +- 1.5), behind from positions (-4.51 +- 1.75 over 48; the Gorgon for the Cyclops -5.5 +- 3.0). Deleted.
            // muster_plan (E214b, the pick by the board-wide plan of E186, six musters deep): the lone seat 27.4 +- 1.5 against an
            // even 32.5 over 1,000 games, stopped as behind. Deleted.
            const double score = muster_ahead(l.creatures, l.land, config_.muster_pick, a.value, true, 1, &s.stock, enemy, config_.muster_shed);
            if (!best || score > best_score) best_score = score, best = &a;
        }
        muster_ahead(Counts{}, 0, 0, -1);
  // the study's settings off again, for the planner's own use of muster_future
        if (config_.muster_skip && !best) return actions.back();
        if (best) return *tower(best);
    }
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Muster) continue;
        // Between equals, the one the legion already holds: pairs recruit.
        const Legion& l = s.legions[a.legion];
        double score = worth(a.value, 0) + 0.5 * l.creatures[a.value];
        if (config_.muster_third && l.creatures[a.value] == 2 && [&] {  // not once the legion holds what the three lead to: a third Lion is for a Griffon, a Troll for a Wyvern, a Cyclops for a Behemoth
                const C made = a.value == static_cast<int>(C::Lion) ? C::Griffon : a.value == static_cast<int>(C::Troll) ? C::Wyvern : a.value == static_cast<int>(C::Cyclops) ? C::Behemoth : C::Titan;
                return made != C::Titan && !l.count(made);
            }() &&
            std::none_of(std::begin(s.legions), std::end(s.legions), [&](const Legion& e) { return e.owner >= 0 && e.owner != l.owner && worth(s, e) >= 0.8 * worth(s, l) && within_two(s, e, l.land); }))
            score += 100;  // E127
        // In a Tower, where the three on offer are all of the first rank, one that makes up the
        // number for a step of a muster tree is worth more than its own points: a third Ogre is a
        // Minotaur at the next hills, a first Gargoyle only a Gargoyle. (Elsewhere the higher
        // creature on offer is the better: a Lion before a third Centaur.)
        bool seen[kCreatureCount] = {};
        for (const MusterTree& tree : kMusterTrees)
            for (int i = 1; i < tree.size && kLands[idx(l.land)].terrain == Terrain::Tower; ++i) {
                const int to = static_cast<int>(tree.step[i].creature);
                if (static_cast<int>(tree.step[i - 1].creature) != a.value || seen[to] || l.creatures[a.value] + 1 != tree.step[i].needed) continue;
                seen[to] = true;
                score += config_.muster_set * worth(to, 0);
            }
        if (!best || score > best_score) best_score = score, best = &a;
    }
    best = tower(best);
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
    case Stage::PickEngagement: {
        // One Angel may be summoned in a turn, and it belongs in the battle with the most at stake:
        // what the legion stands to lose, and the Titan's before any other. If one can be summoned
        // there now, that battle is fought now. If not, the lesser battles come first - one whose
        // points should take the score past the next hundred before the rest, for the Angel that
        // brings (and the Titan's power) - and the choice is made again after each.
        struct Battle {
            const GameAction* action;
            double stake;
            bool summons, makes_angel;
        };
        std::vector<Battle> battles;
        const int score = s.players[s.mover].score;
        for (const GameAction& a : actions) {
            const int legion = legion_at(s, a.land, s.mover);
            const Legion& l = s.legions[legion];
            const BattleSetup setup = battle_setup(s, legion, enemy_at(s, a.land, s.mover), static_cast<EntrySide>(l.entry_side));
            const BattleEstimate e = (*estimator_)(setup);
            const bool room = l.height() < kMaxLegion;
            battles.push_back({&a, legion_value(s, legion) - e.attacker_left + config_.titan * l.count(C::Titan),
                               room && (setup.summon_angel || setup.summon_archangel),
                               room && (score + static_cast<int>(e.attacker_points)) / 100 > score / 100});
        }
        const auto by_stake = [](const Battle& x, const Battle& y) { return x.stake < y.stake; };
        const auto most = std::max_element(battles.begin(), battles.end(), by_stake);
        if (most->summons || battles.size() == 1) return *most->action;
        battles.erase(most);
        std::stable_sort(battles.begin(), battles.end(), by_stake);
        for (const Battle& x : battles)
            if (x.makes_angel) return *x.action;
        return *battles.front().action;
    }
    case Stage::Flee:
        // A battle the planner would flee is fled: its estimate comes from playing the battle,
        // while the rollouts draw from the outcome model, whose coarse classes overstate what a
        // hopeless defence costs the attacker - and so never give up the half points.
        if ((config_.rollouts > 0 || config_.flee_lookahead) && config_.flee_battle > 0) {  // flee_lookahead: the planner-only player too, by flee_rollouts
            // The lookahead decides, from what the battle would leave: every rollout fights it out and
            // plays on. The planner's own choice goes first and so wins ties.
            const bool flee = should_flee(s);
            // A defence without a chance is fled, and the lookahead is not asked: what it judges by hardly
            // sees the points (12 of them 1.5 thousandths of standing, DESIGN 6.7), so the full points
            // instead of half look free, and they are not - they are the attacker's next Angel and its
            // Titan's power. Whether there is a chance is the battle player's to say, not the quick one's.
            if ((flee || config_.hopeless_any) && config_.hopeless >= 0) {
                const BattleSetup setup = battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side));
                const BattleEstimate e = estimate_battle(setup, 6, config_.seed, config_.flee_player);
                const double whole = legion_value(s, s.attacker);
                const double dear = 1;
                if (e.defender_wins <= config_.hopeless && (config_.hopeless_dent <= 0 || (config_.titan_core && s.legions[s.attacker].count(C::Titan) ? core_loss(config_.core_shed, s, s.attacker, whole - e.attacker_left) : whole - e.attacker_left) * dear < config_.hopeless_dent * whole)) return *find(GameAction::Flee);
            }
            played_turn_ = s.turn, played_land_ = s.legions[s.attacker].land, played_by_ = config_.flee_battle;
            const int rollouts = config_.rollouts;
            if (config_.flee_rollouts > 0) config_.rollouts = config_.flee_rollouts;
            const GameAction best = best_by_rollout(s, {*find(flee ? GameAction::Flee : GameAction::Fight), *find(flee ? GameAction::Fight : GameAction::Flee)});
            config_.rollouts = rollouts;
            played_turn_ = played_land_ = -1;
            return best;
        }
        if (should_flee(s)) return *find(GameAction::Flee);
        if (config_.rollouts > 0) return best_by_rollout(s, {*find(GameAction::Fight), *find(GameAction::Flee)});
        return *find(GameAction::Fight);
    case Stage::AttackerConcede:
    case Stage::DefenderConcede: return *find(GameAction::Fight);
    case Stage::Battle: {
        if (s.turn != staked_turn_ || s.legions[s.attacker].land != staked_land_) {
            staked_turn_ = s.turn, staked_land_ = s.legions[s.attacker].land;
            battle_.set_stakes(stakes(s));
        }
        if (config_.titan_keeps <= 0) {
            const Action b = battle_.choose(s.battle);
            for (const GameAction& a : actions)
                if (a.battle == b) return a;
            break;
        }
        // The Titan's legion gives up its Angel only if it stays this high, and last of the legions that could.
        // ponytail: by height alone, whoever stands near it; the estimates of the attack still count on the Angel.
        const auto gives = [&](const GameAction& a) {
            const Legion& d = s.legions[a.legion];
            if (a.battle.kind != Action::Summon) return true;
            return !d.count(C::Titan) || d.height() - 1 >= config_.titan_keeps;
        };
        BattleState shown = s.battle;
        for (const C type : {C::Angel, C::Archangel}) {
            bool any = false;
            for (const GameAction& a : actions) any = any || (a.battle.kind == Action::Summon && a.battle.target == static_cast<int>(type) && gives(a));
            if (!any) (type == C::Angel ? shown.summon_angel : shown.summon_archangel) = false;
        }
        const Action b = battle_.choose(shown);
        const GameAction* chosen = nullptr;
        for (const GameAction& a : actions)
            if (a.battle == b && gives(a) &&
                (!chosen || s.legions[chosen->legion].count(C::Titan) > 0))
                chosen = &a;
        if (chosen) return *chosen;
        break;
    }
    case Stage::Acquire:
        for (auto it = actions.rbegin(); it != actions.rend(); ++it)
            if (it->kind == GameAction::Acquire) return *it;  // the Archangel, when there is one
        break;
    case Stage::Summon: return *find(GameAction::Decline);  // ponytail: summons only in battle
    case Stage::Reinforce:
        // reinforce_best (the user, 31 December): a defender's reinforcement is for the fight in hand - the strongest on offer.
        if (config_.reinforce_best) {
            const GameAction* best = nullptr;
            for (const GameAction& a : actions)
                if (a.kind == GameAction::Muster && (!best || worth(a.value, 0) > worth(best->value, 0))) best = &a;
            if (best) return *best;
        }
        [[fallthrough]];
    case Stage::Muster: return choose_muster(s, actions, true);
    default: break;
    }
    return actions.front();
}

double muster_ahead(Counts legion, int land, int depth, int muster, bool fitted, double discount, const Counts* stock, double enemy, double shed) {
    Counts now;
    now.fill(99);
    if (stock) now = *stock;
    // So that picks share their tables (E157): the stock only as which creatures have run out, the enemy's strength in
    // steps of 25 points. ponytail: the stock does not run down within the look-ahead; count it if a pick turns on it.
    for (auto& n : now) n = n > 0 ? 99 : 0;
    if (enemy > 0) enemy = std::max(25.0, 25 * std::round(enemy / 25));
    g_study_fitted = fitted, g_study_discount = discount, g_study_enemy = enemy, g_study_stock = now, g_study_shed = shed;
    std::string key = std::to_string(fitted) + ' ' + std::to_string(discount) + ' ' + std::to_string(enemy) + ' ' + std::to_string(shed);
    for (const auto n : now) key += n ? '1' : '0';
    if (g_muster_memos.size() >= 12 && !g_muster_memos.count(key)) g_muster_memos.clear();
    g_muster_memo = &g_muster_memos[key];
    if (muster < 0) return muster_future(legion, land, depth);
    return muster_gain(legion, muster, [&](const Counts& g) { return muster_future(g, land, depth - 1); });
}

// growth_plan (E186, the user's design): the single-legion muster problem by dynamic programming over the board, not
// by turns. For one set of creatures, the value of standing on each of the 96 lands is the mean over the six rolls of
// the best of staying, moving, or moving and mustering - a fixed point, found by sweeping - so travelling costs only
// the discount (the legion's chance of living a turn, E154) and not depth. Depth counts musters: a muster leads to
// another set of creatures with its own table. The same board alone, fitted values, stock and shedding at seven as
// muster_future. Tables are made when first asked for and kept by thread.
// ponytail: no symmetry and nothing stored on disk (a table is milliseconds; add either if the timing says so);
// no teleports; the stock only as which creatures have run out.
namespace {
using LandValues = std::array<float, kLandCount>;
thread_local std::map<std::string, std::unordered_map<std::string, LandValues>> g_plan_memos;
thread_local std::unordered_map<std::string, LandValues>* g_plan_memo = nullptr;

const LandValues& land_values(const Counts& c, int musters) {
    static const LandValues zero{};
    if (musters <= 0) return zero;
    std::string key(reinterpret_cast<const char*>(c.data()), sizeof(c));
    key += static_cast<char>(musters);
    if (const auto it = g_plan_memo->find(key); it != g_plan_memo->end()) return it->second;
    static const std::vector<std::array<LandMask, 6>> ends = [] {
        std::vector<std::array<LandMask, 6>> e(kLandCount);
        LandMask fights;
        for (std::size_t l = 0; l < kLandCount; ++l)
            for (int roll = 1; roll <= 6; ++roll) normal_moves(static_cast<int>(l), roll, {}, e[l][idx(roll - 1)], fights);
        return e;
    }();
    int height = 0;
    for (const auto n : c) height += n;
    std::array<double, kLandCount> muster{};  // arriving on the land and mustering the best there (0: nothing to muster)
    if (height < kMaxLegion) {
        std::array<const LandValues*, kCreatureCount> after{};
        std::array<double, kCreatureCount> keep_after{}, charge{};
        for (std::size_t d = 0; d < kLandCount; ++d) {
            const std::uint32_t options = muster_options(c, kLands[d].terrain, g_study_stock);
            for (int m = 0; m < kCreatureCount; ++m) {
                if (!(options & (1u << m))) continue;
                if (!after[idx(m)]) {
                    Counts grown = c;
                    ++grown[idx(m)];
                    charge[idx(m)] = shed_charge(shed_at_seven(grown));
                    keep_after[idx(m)] = keep_of(grown), after[idx(m)] = &land_values(grown, musters - 1);
                }
                const double rest = keep_after[idx(m)] * (*after[idx(m)])[d] - charge[idx(m)];
                muster[d] = std::max(muster[d], worth(m, 0) + (charge[idx(m)] > 0 ? std::max(0.0, rest) : rest));
            }
        }
    }
    const double keep = keep_of(c);
    LandValues v{};
    for (int sweep = 0; sweep < 60; ++sweep) {
        double change = 0;
        for (std::size_t l = 0; l < kLandCount; ++l) {
            double total = 0;
            for (const LandMask& in : ends[l]) {
                double best = keep * v[l];  // stays
                for (std::size_t d = in._Find_first(); d < kLandCount; d = in._Find_next(d)) best = std::max({best, keep * v[d], muster[d]});
                total += best;
            }
            const auto now = static_cast<float>(total / 6);
            change = std::max(change, static_cast<double>(std::abs(now - v[l])));
            v[l] = now;
        }
        if (change < 0.01) break;
    }
    return g_plan_memo->emplace(std::move(key), v).first->second;
}
}  // namespace


double planned_growth(const Counts& legion, int land, bool moved, int musters, const Counts& stock, double enemy, int* took) {
    for (std::size_t k = 0; k < stock.size(); ++k) g_study_stock[k] = stock[k] > 0 ? 99 : 0;
    g_study_fitted = true, g_study_discount = 1, g_study_enemy = std::max(25.0, 25 * std::round(enemy / 25));
    if (enemy < 0) g_study_enemy = 0, g_study_discount = -enemy;  // ponytail: a negative enemy is a flat chance of living a turn (--plan-study --discount), for the study only
    std::string key = std::to_string(g_study_enemy) + std::to_string(g_study_discount) + std::to_string(g_study_line) + std::to_string(g_study_shed);
    for (const auto n : g_study_stock) key += n ? '1' : '0';
    if (g_plan_memos.size() >= 40 && !g_plan_memos.count(key)) g_plan_memos.clear();
    g_plan_memo = &g_plan_memos[key];
    if (g_plan_memo->size() > 20000) g_plan_memo->clear();  // bounded: about 8 MB a table
    if (took) *took = -1;
    double value = keep_of(legion) * land_values(legion, musters)[idx(land)];
    int height = 0;
    for (const auto n : legion) height += n;
    const std::uint32_t options = moved && height < kMaxLegion ? muster_options(legion, kLands[idx(land)].terrain, g_study_stock) : 0;
    for (int m = 0; m < kCreatureCount; ++m) {
        if (!(options & (1u << m))) continue;
        Counts grown = legion;
        const double with = muster_gain(grown, m, [&](const Counts& g) { return static_cast<double>(land_values(g, musters - 1)[idx(land)]); });
        if (with > value) value = with, took ? *took = m : 0;
    }
    g_study_fitted = false, g_study_enemy = 0, g_study_stock.fill(99);
    return value;
}

}  // namespace bh
