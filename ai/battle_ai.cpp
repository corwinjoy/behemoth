#include "ai/battle_ai.h"
#include "ai/formations.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>

namespace bh {
namespace {

// --- evaluation weights -----------------------------------------------------
// Hand-set, then tuned by paired battles and confirmed in whole games
// (DESIGN.md 6.2); the values are BattleWeights' defaults (ai/battle_ai.h).

// healthy         share of a unit's worth that does not depend on its wounds
// kill_points     how much of a dead enemy's value counts as points in the bank
// threat          weight of damage the enemy could do after its next move
// elevation       standing high
// native_ground   standing in one's own hazard
// titan_danger    being about to lose the Titan, as a share of its worth
// titan_exposure  a defending Titan with open hexes beside it (see titan_exposure)
// depth           moving in from the entry edge, to leave room behind
//
// The weights of the player now deciding: set on entry to choose() and
// evaluate(), read by the free functions below. A copy, per thread, so that
// the playouts' own players (copies of the same config) leave it as it was.
thread_local BattleWeights g_weights;
const BattleWeights& W() { return g_weights; }

double worth(const BattleState& s, const Unit& u, const Stakes& k) {
    const auto i = &u - s.units;
    return i < k.count ? k.of[i] : u.value() + (u.type == Creature::Titan ? kTitanBonus : 0);
}

bool fighting(const Unit& u) { return u.alive && !u.slain(); }

double health(const Unit& u) { return W().healthy + (1 - W().healthy) * (u.power - u.hits) / u.power; }

// How likely the attacker is to run out of rounds, from 0 to 1: the strike
// phases it would need to grind through the defender's remaining hits,
// against the strike phases it has left.
// ponytail: assumes every attacker is in contact and hits half the time.
double clock_pressure(const BattleState& s) {
    double to_kill = 0, rate = 0;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (!fighting(u)) continue;
        if (u.side == Side::Defender) to_kill += u.power - u.hits;
        else rate += u.power * 0.5;  // ponytail: an attacker out of contact counts as fighting. E191 (not counting it) halved time losses in the one battle that prompted it and lost 400 fresh ones; deleted.
    }
    const double phases_left = 2 * (kBattleRounds - s.round) + (s.active == Side::Defender ? 2 : 1);
    return std::clamp(to_kill / std::max(rate, 0.5) / phases_left, 0.15, 1.0);
}

// Units still standing, wounds discounted, plus credit for kills. The
// attacker's survivors are worth nothing if time runs out, so they are
// discounted by the clock: late on, the attacker trades freely and the
// defender is content to stall.
double material(const BattleState& s, Side me, const Stakes& k) {
    const double attacker_keeps = 1 - clock_pressure(s);
    double total = 0;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        const double sign = u.side == me ? 1 : -1;
        if (fighting(u)) total += sign * worth(s, u, k) * health(u) * (u.side == Side::Attacker ? attacker_keeps : 1);
        else total -= sign * W().kill_points * u.value();
    }
    return total;
}

// P(at least `need` of `dice` dice hit), each hitting with probability p.
double at_least(int dice, double p, int need) {
    if (need <= 0) return 1;
    if (need > dice) return 0;
    if (p >= 1) return 1;
    double term = 1, below = 0;  // term = P(exactly k)
    for (int i = 0; i < dice; ++i) term *= 1 - p;
    for (int k = 0; k < need; ++k) {
        below += term;
        term *= (dice - k) * p / ((k + 1) * (1 - p));
    }
    return 1 - below;
}

// Expected gain to the striker's side from one strike at `t` that has
// already absorbed `absorbed` expected hits from earlier strikes.
double strike_gain(const BattleState& s, int ui, int ti, double absorbed, double clock, const Stakes& k) {
    const Unit& t = s.units[ti];
    const int dice = strike_dice(s, ui, ti);
    const double p = (7 - strike_number(s, ui, ti)) / 6.0;
    const double left = std::max(0.5, t.power - t.hits - absorbed);
    const double kill = at_least(dice, p, static_cast<int>(left + 0.999));
    const double wound = std::min(dice * p, left) / t.power * (1 - W().healthy) * worth(s, t, k);
    const double keeps = t.side == Side::Attacker ? 1 - clock : 1;
    return kill * (worth(s, t, k) * health(t) * keeps + W().kill_points * t.value()) + (1 - kill) * wound * keeps;
}

// What the coming strike phase is expected to be worth to `me`: every unit
// takes its most profitable strike. `shooter` is the side that may rangestrike.
// With `unstruck_only`, just the strikes `me` has yet to make this phase.
double exchange(const BattleState& s, Side me, Side shooter, const Stakes& k, bool unstruck_only = false) {
    double total = 0;
    double absorbed[kMaxUnits] = {};
    const double clock = clock_pressure(s);
    for (int ui = 0; ui < s.unit_count; ++ui) {
        const Unit& u = s.units[ui];
        if (!u.alive || u.hex < 0) continue;
        if (unstruck_only && (u.struck || u.side != me)) continue;
        int best = -1;
        double best_gain = 0;
        const std::uint32_t adjacent = melee_targets(s, ui);
        for (int ti = 0; ti < s.unit_count; ++ti) {
            if (!(adjacent & (1u << ti))) continue;
            const double g = strike_gain(s, ui, ti, absorbed[ti], clock, k);
            if (g > best_gain) best_gain = g, best = ti;
        }
        if (!adjacent && u.side == shooter && info(u.type).rangestrikes) {
            for (int ti = 0; ti < s.unit_count; ++ti) {
                if (!can_rangestrike(s, ui, ti)) continue;
                const double g = strike_gain(s, ui, ti, absorbed[ti], clock, k);
                if (g > best_gain) best_gain = g, best = ti;
            }
        }
        if (best < 0) continue;
        absorbed[best] += strike_dice(s, ui, best) * (7 - strike_number(s, ui, best)) / 6.0;
        total += (u.side == me ? 1 : -1) * best_gain;
    }
    return total;
}

// Damage `me` should expect once the enemy has made its next move: every
// free enemy unit near enough to reach one of mine is counted against it.
// ponytail: range is a stand-in for real reach, and nothing here knows about
// the enemy's best *combination* of moves. The reply search replaces this.
// reach_threat: the same, from the hexes each free enemy can really reach (terrain, blockers, zones of control)
// and the blows it would really strike from there (slopes, hazards, rangestrikes), each hex taken by one enemy
// only, so that a bottleneck lets few strike at once.
// ponytail: greedy one-to-a-hex, each enemy's single best blow; no thought of the enemy ganging up.
double reach_threat(const BattleState& s, Side me, const Stakes& k) {
    BattleState t = s;
    struct Blow {
        double v;
        int foe, hex;
    };
    std::vector<Blow> blows;
    for (int ei = 0; ei < t.unit_count; ++ei) {
        Unit& e = t.units[ei];
        if (!fighting(e) || e.side == me) continue;
        if (e.hex >= 0 && in_contact(s, ei, false)) continue;
        e.moved = false;
        const int home = e.hex;
        std::uint32_t mask = reachable(t, ei);
        if (home >= 0) mask |= 1u << home;
        for (int h = 0; h < kBattleHexCount; ++h) {
            if (!(mask & (1u << h))) continue;
            if (home >= 0) t.occupant[home] = -1;
            e.hex = static_cast<std::int8_t>(h), t.occupant[h] = static_cast<std::int8_t>(ei);
            double best = 0;
            for (int ui = 0; ui < t.unit_count; ++ui) {
                const Unit& u = t.units[ui];
                if (!fighting(u) || u.side != me || u.hex < 0) continue;
                if (!can_melee(t, ei, ui) && !can_rangestrike(t, ei, ui)) continue;
                const double hits = std::min<double>(strike_dice(t, ei, ui) * (7 - strike_number(t, ei, ui)) / 6.0, u.power - u.hits);
                best = std::max(best, hits / u.power * worth(t, u, k));
            }
            t.occupant[h] = -1, e.hex = static_cast<std::int8_t>(home);
            if (home >= 0) t.occupant[home] = static_cast<std::int8_t>(ei);
            if (best > 0) blows.push_back({best, ei, h});
        }
    }
    std::sort(blows.begin(), blows.end(), [](const Blow& a, const Blow& b) { return a.v > b.v; });
    std::uint64_t foe_used = 0, hex_used = 0;
    double total = 0;
    for (const Blow& b : blows) {
        if (foe_used >> b.foe & 1 || hex_used >> b.hex & 1) continue;
        foe_used |= 1ull << b.foe, hex_used |= 1ull << b.hex;
        total += b.v;
    }
    return total;
}

double threat(const BattleState& s, Side me, const Stakes& k) {
    if (W().reach_threat > 0) return reach_threat(s, me, k);
    double total = 0;
    for (int ei = 0; ei < s.unit_count; ++ei) {
        const Unit& e = s.units[ei];
        if (!fighting(e) || e.side == me) continue;
        if (e.hex >= 0 && in_contact(s, ei, false)) continue;
        const CreatureInfo& c = info(e.type);
        double worst = 0;
        for (int ui = 0; ui < s.unit_count; ++ui) {
            const Unit& u = s.units[ui];
            if (!fighting(u) || u.side != me || u.hex < 0) continue;
            // An enemy still to come on is counted from its entry hexes: a
            // defender deploys before the attacker has shown itself.
            int range = 99;
            if (e.hex >= 0) range = hex_range(e.hex, u.hex);
            else
                for (int h : kEntryHexes[static_cast<std::size_t>(s.entry_side(e.side))])
                    if (h >= 0) range = std::min(range, hex_range(h, u.hex) + 1);
            if (range - 2 > c.skill - 1) continue;
            const double p = std::clamp((3 + c.skill - info(u.type).skill) / 6.0, 1 / 6.0, 1.0);
            const double hits = std::min<double>(e.power * p, u.power - u.hits);
            worst = std::max(worst, hits / u.power * worth(s, u, k));
        }
        total += worst;
    }
    return total;
}

// How close `side`'s Titan is to being killed in the next exchange, 0 to 1:
// the hits it should expect from every enemy that is in contact with it or
// can really get there (around its guards, not just within range), against
// the hits it has left.
double titan_danger(const BattleState& s, Side side) {
    for (int ti = 0; ti < s.unit_count; ++ti) {
        const Unit& t = s.units[ti];
        if (t.type != Creature::Titan || t.side != side || !fighting(t) || t.hex < 0) continue;
        const std::uint32_t around = contact_hexes(s, t.hex);
        double hits = 0;
        for (int ei = 0; ei < s.unit_count; ++ei) {
            const Unit& e = s.units[ei];
            if (!fighting(e) || e.side == side) continue;
            const bool there = e.hex >= 0 && (around & (1u << e.hex));
            if (!there && !(reachable(s, ei) & around)) continue;
            hits += e.power * std::clamp((3 + info(e.type).skill - info(t.type).skill) / 6.0, 1 / 6.0, 1.0);
        }
        // The Angel the attacker has yet to summon flies in from its edge
        // and strikes at once, if a hex beside the Titan is open and near enough.
        if (side == Side::Defender && !s.summoned && (s.summon_angel || s.summon_archangel)) {
            const CreatureInfo& a = info(s.summon_archangel ? Creature::Archangel : Creature::Angel);
            bool lands = false;
            for (int h = 0; h < kBattleHexCount && !lands; ++h) {
                if (!(around & (1u << h)) || s.occupant[h] >= 0) continue;
                for (int e : kEntryHexes[static_cast<std::size_t>(s.entry_side(Side::Attacker))])
                    if (e >= 0 && hex_range(e, h) <= a.skill) lands = true;
            }
            if (lands) hits += a.power * std::clamp((3 + a.skill - info(t.type).skill) / 6.0, 1 / 6.0, 1.0);
        }
        const double share = std::min(1.0, hits / (t.power - t.hits));
        return std::pow(share, 1.5);
    }
    return 0;
}

// How open the defender's Titan is to being mobbed sooner or later, 0 to 1:
// the hits it would take if every open hex beside it held one of the
// enemy's hardest hitters, against the hits it has left. Reach is ignored -
// that is titan_danger's business - so this is what keeps a weak Titan in a
// corner with its guards beside it while the enemy is still strong, and
// lets it out as the enemy dies. An Angel yet to be summoned counts as an
// enemy: it flies, and once beside a power-6 Titan it kills it more often
// than not, whatever else happens.
// Measured, not reasoned: the weight is far above the Titan's worth because
// lower ones lose more Titans (attackers' wins against a defending Titan,
// one-ply play: 41% without, 31% at 600, 19% at 2500). For an attacking
// Titan the same term loses 6% of battles to the clock, so it has none.
double titan_exposure(const BattleState& s) {
    const Side side = Side::Defender;
    for (int ti = 0; ti < s.unit_count; ++ti) {
        const Unit& t = s.units[ti];
        if (t.type != Creature::Titan || t.side != side || !fighting(t) || t.hex < 0) continue;
        const std::uint32_t around = contact_hexes(s, t.hex);
        int open = 0;
        for (int h = 0; h < kBattleHexCount; ++h)
            if ((around & (1u << h)) && (s.occupant[h] < 0 || s.units[s.occupant[h]].side != side)) ++open;
        double rate[kMaxUnits + 1];
        int n = 0;
        const auto hitter = [&](int power, int skill) {
            rate[n++] = power * std::clamp((3 + skill - info(t.type).skill) / 6.0, 1 / 6.0, 1.0);
        };
        for (int ei = 0; ei < s.unit_count; ++ei)
            if (fighting(s.units[ei]) && s.units[ei].side != side) hitter(s.units[ei].power, info(s.units[ei].type).skill);
        if (!s.summoned && (s.summon_angel || s.summon_archangel)) {
            const CreatureInfo& a = info(s.summon_archangel ? Creature::Archangel : Creature::Angel);
            hitter(a.power, a.skill);
        }
        std::sort(rate, rate + n, std::greater<>());
        double hits = 0;
        for (int k = 0; k < std::min(open, n); ++k) hits += rate[k];
        return std::min(1.0, hits / (t.power - t.hits));
    }
    return 0;
}

double position(const BattleState& s, Side me, double eagerness) {
    const Battleland& m = s.map();
    double total = 0, my_gap = 0;
    double mine = 0, theirs = 0;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (!fighting(u)) continue;
        (u.side == me ? mine : theirs) += u.value() * health(u);
        if (u.hex < 0) continue;
        const double sign = u.side == me ? 1 : -1;
        total += sign * W().elevation * m.elevation[u.hex];
        if (m.terrain[u.hex] != HexTerrain::Plains && (info(u.type).native & native_bit(m.terrain[u.hex])))
            total += sign * W().native_ground;
        if (u.side != me) continue;
        int nearest = 99, depth = 99;
        for (int j = 0; j < s.unit_count; ++j)
            if (fighting(s.units[j]) && s.units[j].side != me && s.units[j].hex >= 0)
                nearest = std::min(nearest, hex_range(u.hex, s.units[j].hex) - 2);
        if (nearest < 99) my_gap += nearest;
        for (int h : kEntryHexes[static_cast<std::size_t>(s.entry_side(me))])
            if (h >= 0) depth = std::min(depth, hex_range(u.hex, h) - 1);
        total += W().depth * depth;
    }
    // The attacker is on the clock and must close. A defender closes only
    // when it is the stronger side; otherwise it lets the attacker come.
    const double close = me == Side::Attacker ? 1.0 + 0.4 * s.round : mine > theirs ? 0.5 : -0.3;
    // A style can only make a side keener or more reluctant, never turn a
    // reluctant defender into a charging one by flipping the sign.
    return total - (close > 0 ? close * eagerness : close / eagerness) * my_gap;
}

// The worth of my off-board units that can no longer all get on: each needs
// a hex of its own among those it can still reach, and the most valuable
// are seated first. This is what makes a slow legion enter a narrow or
// obstructed side from the back (fast and native creatures go deep, leaving
// the entry hexes to those that can go no further).
// ponytail: counts hexes reachable now; a hex reached *through* an entry
// hex stops being reachable once that hex fills, so this can still be
// optimistic. Good enough to order the entry; revisit if units are lost.
double stranded(const BattleState& s, Side me, const Stakes& stakes) {
    int waiting[kMaxUnits], n = 0;
    std::uint32_t reach[kMaxUnits];
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (u.alive && u.side == me && u.hex < 0 && !u.moved) waiting[n++] = i;
    }
    if (n == 0) return 0;
    std::sort(waiting, waiting + n, [&](int a, int b) { return worth(s, s.units[a], stakes) > worth(s, s.units[b], stakes); });
    for (int k = 0; k < n; ++k) reach[k] = reachable(s, waiting[k]);

    // Bipartite matching by augmenting paths: seat[h] is who holds hex h.
    int seat[kBattleHexCount];
    std::fill(std::begin(seat), std::end(seat), -1);
    std::uint32_t tried = 0;
    const auto place = [&](auto&& self, int k) -> bool {
        for (int h = 0; h < kBattleHexCount; ++h) {
            if (!(reach[k] & (1u << h)) || (tried & (1u << h))) continue;
            tried |= 1u << h;
            if (seat[h] < 0 || self(self, seat[h])) {
                seat[h] = k;
                return true;
            }
        }
        return false;
    };
    double lost = 0;
    for (int k = 0; k < n; ++k) {
        tried = 0;
        if (!place(place, k)) lost += worth(s, s.units[waiting[k]], stakes);
    }
    return lost;
}

Actor actor_of(Side s) { return s == Side::Attacker ? Actor::Attacker : Actor::Defender; }

// What identifies the point in a maneuver that a plan step was made for.
bool same_point(const BattleState& a, const BattleState& b) {
    return a.round == b.round && a.active == b.active && a.unit_count == b.unit_count && a.phase == b.phase &&
           std::memcmp(a.occupant, b.occupant, sizeof a.occupant) == 0;
}

Side acting(const BattleState& s) { return to_act(s) == Actor::Attacker ? Side::Attacker : Side::Defender; }

bool is_melee_strike(const BattleState& s, const Action& a) { return can_melee(s, a.unit, a.target); }

// A unit whose only possible strike is one adjacent target with no
// carry-over option: no decision to make, so it goes first and its result
// informs the strikes that do involve a choice.
const Action* forced_strike(const BattleState& s, const std::vector<Action>& actions) {
    for (const Action& a : actions) {
        if (a.kind != Action::Strike || !is_melee_strike(s, a)) continue;
        const auto same_unit = [&](const Action& b) { return b.kind == Action::Strike && b.unit == a.unit; };
        if (std::count_if(actions.begin(), actions.end(), same_unit) == 1) return &a;
    }
    return nullptr;
}

}  // namespace

SideValues material_scorer(const BattleState& s) {
    const BattleResult r = result(s);
    double a = r.attacker_points - r.defender_points;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (u.alive && !r.time_loss) a += (u.side == Side::Attacker ? 1 : -1) * u.value();
        if (u.alive && r.time_loss && u.side == Side::Defender) a -= u.value();
    }
    if (r.attacker_titan_dead) a -= kTitanBonus;
    if (r.defender_titan_dead) a += kTitanBonus;
    return {a, -a};
}

// With stakes: what the survivors are worth to their owners, and the points.
double BattleAi::finished(const BattleState& s, Side me) const {
    if (stakes_.count == 0) return material_scorer(s).of(me);
    const BattleResult r = result(s);
    double a = r.attacker_points - r.defender_points;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (!u.alive) continue;
        if (u.side == Side::Attacker && !r.attacker_eliminated) a += worth(s, u, stakes_);
        if (u.side == Side::Defender && !r.defender_eliminated) a -= worth(s, u, stakes_);
    }
    return me == Side::Attacker ? a : -a;
}

// snipe (E188; the user, 29 and 30 December): a side with more rangestrikers than the other is credited for each of
// them standing free of contact with a target in range: what it can expect to shoot off its best target, as a share of
// that target's worth. Warlocks beside a Titan they alone can shoot are the extreme case, not the only one.
double snipe(const BattleState& s, Side me, const Stakes& k) {
    int more = 0;
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].alive && s.units[i].hex >= 0 && info(s.units[i].type).rangestrikes) more += s.units[i].side == me ? 1 : -1;
    if (more <= 0) return 0;
    double total = 0;
    for (int ui = 0; ui < s.unit_count; ++ui) {
        const Unit& u = s.units[ui];
        if (u.side != me || !u.alive || u.hex < 0 || !info(u.type).rangestrikes || melee_targets(s, ui)) continue;
        double best = 0;
        for (int ti = 0; ti < s.unit_count; ++ti) {
            const Unit& t = s.units[ti];
            if (t.side != me && t.alive && t.hex >= 0 && can_rangestrike(s, ui, ti))
                best = std::max(best, strike_dice(s, ui, ti) * (7 - strike_number(s, ui, ti)) / 6.0 / t.power * worth(s, t, k));
        }
        total += best;
    }
    return total;
}

double BattleAi::value(const BattleState& s, Side me) const {
    return s.phase == Phase::Over ? finished(s, me) : material(s, me, stakes_);
}

double BattleAi::evaluate(const BattleState& s, Side me, const Style& style) const {
    g_weights = config_.weights;
    if (s.phase == Phase::Over) return finished(s, me);
    double v = material(s, me, stakes_) + exchange(s, me, s.active, stakes_) + position(s, me, style.close) -
               W().threat * style.threat * threat(s, me, stakes_) + W().threat * threat(s, other(me), stakes_);
    // clock_titan (E193; the user's 29 December game, turn 23: an attacker stood back with its Titan and lost on time): the
    // attacker's Titan is lost on time with everything else, so the danger to it counts for less as the clock runs out.
    const double mine = W().clock_titan > 0 && me == Side::Attacker ? 1 - W().clock_titan * clock_pressure(s) : 1;
    const double theirs = W().clock_titan > 0 && me == Side::Defender ? 1 - W().clock_titan * clock_pressure(s) : 1;
    v += W().titan_danger * (0.5 * theirs * titan_danger(s, other(me)) - mine * titan_danger(s, me));
    v += W().titan_exposure * titan_exposure(s) * (me == Side::Defender ? -1 : 0.5);
    if (W().snipe > 0) v += W().snipe * (snipe(s, me, stakes_) - snipe(s, other(me), stakes_));
    return v;
}

// --- strikes ----------------------------------------------------------------

// Expected value for `me` of the rest of its strikes this phase, playing
// forced strikes first and searching `depth` strikes that involve a choice.
double BattleAi::strike_value(const BattleState& s, Side me, int depth) const {
    if (s.phase == Phase::Over) return value(s, me);

    if (s.pending == Pending::Roll) {
        // Hit counts beyond what the target and any carry targets can
        // absorb all lead to the same position: fold them together.
        const Unit& t = s.units[s.target];
        int useful = t.power - t.hits;
        if (!s.ranged) {
            const std::uint32_t carry = carry_targets(s, s.striker, s.target, s.dice, s.strike_number);
            for (int i = 0; i < s.unit_count; ++i)
                if (carry & (1u << i)) useful += s.units[i].power - s.units[i].hits;
        }
        double total = 0, seen = 0;
        for (int n = 0; n <= s.dice; ++n) {
            const Action hits{Action::Hits, -1, static_cast<std::int8_t>(n)};
            const double p = n >= useful ? 1 - seen : probability(s, hits);
            BattleState next = s;
            apply(next, hits);
            total += p * strike_value(next, me, depth);
            seen += p;
            if (n >= useful) break;
        }
        return total;
    }

    const bool striking = s.phase == Phase::Strike || s.phase == Phase::StrikeBack;
    if (!striking || to_act(s) != actor_of(me)) return value(s, me);  // my strikes are done

    std::vector<Action> actions;
    legal_actions(s, actions);
    const auto after = [&](const Action& a, int d) {
        BattleState next = s;
        apply(next, a);
        return strike_value(next, me, d);
    };

    if (s.pending == Pending::Carry) {
        double best = -std::numeric_limits<double>::infinity();
        for (const Action& a : actions) best = std::max(best, after(a, depth));
        return best;
    }
    if (const Action* forced = forced_strike(s, actions)) return after(*forced, depth);

    double best = -std::numeric_limits<double>::infinity();
    // Below the root only one unit's strikes are tried: the root has already
    // chosen who goes first, and trying every order of the rest costs far
    // more than it finds.
    int unit = -1;
    for (const Action& a : actions) {
        if (a.kind == Action::DoneStrikes) best = std::max(best, value(s, me));
        else if (depth > 0 && (unit < 0 || a.unit == unit)) {
            unit = a.unit;
            best = std::max(best, after(a, depth - 1));
        }
    }
    // Out of depth with compulsory strikes still to make: judge the position as it stands.
    if (best != -std::numeric_limits<double>::infinity()) return best;
    return value(s, me) + exchange(s, me, s.phase == Phase::Strike ? me : other(me), stakes_, true);
}

// --- maneuver ---------------------------------------------------------------

// One-ply planning: units move one at a time, each to the hex that looks
// best given where the others stand so far. Several unit orders are tried,
// since who moves first decides who is in whose way. Each order yields one
// complete plan.
void BattleAi::one_ply_plans(const BattleState& start, const Style& style, int orderings, std::vector<Plan>& out) {
    const Side me = start.active;
    std::vector<Action> actions;

    for (int attempt = 0; attempt < orderings; ++attempt) {
        BattleState s = start;
        std::vector<Action> plan;

        // ponytail: always take the summon or reinforcement. Whether the angel
        // is worth more where it is belongs to the scorer and the master AI.
        legal_actions(s, actions);
        const Action* arrival = nullptr;
        const auto size = [](const Action& a) {
            const CreatureInfo& c = info(static_cast<Creature>(a.target));
            return c.power * c.skill;
        };
        for (const Action& a : actions)
            if ((a.kind == Action::Summon || a.kind == Action::Reinforce) && (!arrival || size(a) > size(*arrival)))
                arrival = &a;
        if (arrival) {
            plan.push_back(*arrival);
            apply(s, plan.back());
        }

        std::vector<int> order;
        for (int i = 0; i < s.unit_count; ++i)
            if (s.units[i].alive && s.units[i].side == me && !s.units[i].moved) order.push_back(i);
        if (attempt == 0) {  // fastest first: they go deep and leave the entry hexes free
            std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                return info(s.units[a].type).skill > info(s.units[b].type).skill;
            });
        } else if (attempt == 1) {  // most valuable first: they get the pick of the ground
            std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return worth(s, s.units[a], stakes_) > worth(s, s.units[b], stakes_); });
        } else {
            for (std::size_t i = order.size(); i > 1; --i) std::swap(order[i - 1], order[rng_() % i]);
        }

        const auto judged = [&](const BattleState& t) {
            double v = evaluate(t, me, style) - stranded(t, me, stakes_);
            if (style.focus >= 0 && fighting(t.units[style.focus]))
                for (int i = 0; i < t.unit_count; ++i)
                    if (t.units[i].side == me && fighting(t.units[i]) && t.units[i].hex >= 0 &&
                        ((melee_targets(t, i) >> style.focus & 1) || can_rangestrike(t, i, style.focus)))
                        v += config_.focus * worth(t, t.units[style.focus], stakes_);
            return v;
        };

        for (int u : order) {
            const std::uint32_t mask = reachable(s, u);
            double best_here = s.units[u].hex >= 0 ? judged(s) : -std::numeric_limits<double>::infinity();
            int best_hex = -1;
            for (int h = 0; h < kBattleHexCount; ++h) {
                if (!(mask & (1u << h))) continue;
                BattleState t = s;
                apply(t, {Action::Move, static_cast<std::int8_t>(u), static_cast<std::int8_t>(h)});
                const double v = judged(t);
                if (v > best_here) best_here = v, best_hex = h;
            }
            if (best_hex >= 0) {
                plan.push_back({Action::Move, static_cast<std::int8_t>(u), static_cast<std::int8_t>(best_hex)});
                apply(s, plan.back());
            }
        }
        plan.push_back({Action::DoneManeuver});
        apply(s, plan.back());

        const auto same_end = [&](const Plan& p) {
            return p.end.unit_count == s.unit_count && std::memcmp(p.end.occupant, s.occupant, sizeof s.occupant) == 0;
        };
        if (std::none_of(out.begin(), out.end(), same_end)) out.push_back({plan, s, evaluate(s, me)});
    }
}

// How a placement turns out for `me`: the rest of the battle played out
// once, both sides playing one-ply with a shallow strike search.
double BattleAi::playout(const BattleState& placed, Side me, std::uint64_t dice_seed, bool hold, BattleState* end) const {
    BattleAiConfig quick;
    quick.seed = dice_seed;
    quick.weights = config_.weights;  // a trial's weights reach the playouts too: their players set g_weights as they choose
    quick.strike_depth = 0;
    quick.maneuver_orderings = 2;
    quick.sunk = 0;  // the write-off is the real player's: a playout's player that ran its own playouts would never end
    BattleAiConfig held = quick;
    held.hold = hold;  // the side whose plan this is stands where the plan put it
    BattleAi attacker(me == Side::Attacker ? held : quick), defender(me == Side::Defender ? held : quick);
    attacker.set_stakes(stakes_), defender.set_stakes(stakes_);
    std::mt19937_64 dice(dice_seed);
    BattleState s = placed;
    play_out(s, attacker, defender, dice);
    if (end) *end = s;
    // wounds: a small credit for hits left on the enemy's survivors. They heal, and are worth nothing in themselves;
    // but placements that cannot change the result otherwise tie, and the tie went to whichever ran furthest from
    // harm: a last Cyclops with much at stake fled Gorgons into a corner and was shot there (16 December game).
    double wounds = 0;
    if (W().wounds > 0)
        for (int i = 0; i < s.unit_count; ++i)
            if (const Unit& u = s.units[i]; u.alive && u.side != me && u.power > 0) wounds += static_cast<double>(u.hits) / u.power * u.value();
    return finished(s, me) + W().wounds * wounds;
}

// Standing one's ground, one step of the maneuver at a time: the strongest muster or
// summons on offer, then each creature still off the field to the best hex it can reach.
Action BattleAi::hold_step(const BattleState& s) const {
    const Side me = s.active;
    std::vector<Action> actions;
    legal_actions(s, actions);
    const Action* best = nullptr;
    double best_value = -std::numeric_limits<double>::infinity();
    for (const Action& a : actions) {
        double v;
        if (a.kind == Action::Summon || a.kind == Action::Reinforce) {
            const CreatureInfo& c = info(static_cast<Creature>(a.target));
            v = 1e9 + c.power * c.skill;
        } else if (a.kind == Action::Move && s.units[a.unit].hex < 0) {
            BattleState t = s;
            apply(t, a);
            v = evaluate(t, me, Style{0.1, 3.0});
        } else {
            continue;
        }
        if (v > best_value) best_value = v, best = &a;
    }
    return best ? *best : Action{Action::DoneManeuver};
}

// Staying put: the muster or summons, the creatures still off the field brought on, nothing else.
BattleAi::Plan BattleAi::stand_plan(const BattleState& start) const {
    BattleState s = start;
    std::vector<Action> actions;
    for (Action a = hold_step(s); a.kind != Action::DoneManeuver; a = hold_step(s)) actions.push_back(a), apply(s, a);
    actions.push_back({Action::DoneManeuver});
    apply(s, actions.back());
    return {std::move(actions), s, evaluate(s, start.active)};
}

// The tree's moves below the root: a few whole placements of different intent, best-looking first.
void BattleAi::portfolio(const BattleState& start, std::vector<Plan>& out) {
    one_ply_plans(start, {}, 2, out);                // as the quick player would
    one_ply_plans(start, Style{4.0, 0.2}, 1, out);   // charge
    one_ply_plans(start, Style{0.1, 3.0}, 1, out);   // hang back
    one_ply_plans(start, Style{-1.0, 1.0}, 1, out);  // keep away
    {  // and ganging up on the enemy's most valuable creature and on its nearest to death (E085, E087, E088: +2.1, +2.6, +2.8 in games)
        int prize = -1, weak = -1;
        for (int i = 0; i < start.unit_count; ++i) {
            const Unit& u = start.units[i];
            if (u.side == start.active || !fighting(u) || u.hex < 0) continue;
            if (prize < 0 || worth(start, u, stakes_) > worth(start, start.units[prize], stakes_)) prize = i;
            if (weak < 0 || u.power - u.hits < start.units[weak].power - start.units[weak].hits) weak = i;
        }
        if (prize >= 0) one_ply_plans(start, Style{1, 1, prize}, 1, out);
        if (weak >= 0 && weak != prize) one_ply_plans(start, Style{1, 1, weak}, 1, out);
    }
    if (config_.tree_rush) {
        // tree_rush (E202): what a person does to an exposed Titan - the Angel summoned, then every creature as near the enemy
        // Titan as it can get, whatever the one-ply evaluation makes of it. The styles above are all picked by that evaluation,
        // and none of them found the placement that killed Red's Titan in the Brush (the user's game of 30 December).
        // ponytail: nearest by range, the creature that gets closest first; no thought for who blocks whom.
        int titan = -1;
        for (int i = 0; i < start.unit_count; ++i)
            if (const Unit& u = start.units[i]; u.type == Creature::Titan && u.side != start.active && fighting(u) && u.hex >= 0) titan = i;
        if (titan >= 0) {
            BattleState s = start;
            std::vector<Action> actions, legal;
            for (;;) {
                legal_actions(s, legal);
                const Action* go = nullptr;
                int best = 99;
                for (const Action& a : legal) {
                    if (a.kind == Action::Summon || a.kind == Action::Reinforce) { go = &a; break; }
                    if (a.kind != Action::Move) continue;
                    const int was = s.units[a.unit].hex < 0 ? 99 : hex_range(s.units[a.unit].hex, s.units[titan].hex);
                    if (const int d = hex_range(a.target, s.units[titan].hex); d < was && d < best) best = d, go = &a;
                }
                if (!go) break;
                actions.push_back(*go), apply(s, *go);
            }
            actions.push_back({Action::DoneManeuver});
            apply(s, actions.back());
            out.push_back({std::move(actions), s, evaluate(s, start.active)});
        }
    }
    Plan stand = stand_plan(start);
    const auto same = [&](const Plan& p) { return p.end.unit_count == stand.end.unit_count && std::memcmp(p.end.occupant, stand.end.occupant, sizeof stand.end.occupant) == 0; };
    if (std::none_of(out.begin(), out.end(), same)) out.push_back(std::move(stand));
    std::sort(out.begin(), out.end(), [](const Plan& a, const Plan& b) { return a.value > b.value; });
}

// Minimax over whole placements (E084). `state` is just after a maneuver: its strikes are
// resolved first, every roll by its expected hits - the fraction left over is owed to the
// target and paid with the next blow on it, so that no strike is rounded away - and each
// side striking with the creature that has fewest targets first. Then the side to move
// picks the best for itself of its portfolio, `depth` more maneuvers deep.
// ponytail: one line of dice, the mean. A kill that needs luck is never seen, nor a blow
// that fails; sampled dice at the chance nodes are the upgrade if that matters.
double BattleAi::tree_value(BattleState s, std::array<double, kMaxUnits> owed, Side me, int depth, double alpha, double beta, double tail) {
    while (s.phase == Phase::Strike || s.phase == Phase::StrikeBack) {
        if (to_act(s) == Actor::Chance) {
            const double p_hit = (7 - s.strike_number) / 6.0;
            const double e = std::max(0.0, s.dice * p_hit) + owed[static_cast<std::size_t>(s.target)];
            int hits = std::clamp(static_cast<int>(e + 1e-9), 0, static_cast<int>(s.dice));
            owed[static_cast<std::size_t>(s.target)] = e - hits;
            if (config_.tree_risk > 0) {
                // What the mean line hides: the roll that kills where the mean only wounds, or fails where the mean kills.
                // ponytail: blow by blow, so several blows on one creature are charged as if they could not coincide
                // (a little too cautious), and carried hits are left out. E095: the blows taken together, level (+0.3).
                const Unit& t = s.units[s.target];
                const int left = t.power - t.hits;
                const double kill = at_least(s.dice, (7 - s.strike_number) / 6.0, left);  // E095, and again E202: the blows taken together, level and no help where it was wanted
                const double swing = (hits >= left ? 1 - kill : -kill) * config_.tree_risk * worth(s, t, stakes_);
                tail += t.side == me ? swing : -swing;
            }
            apply(s, {Action::Hits, -1, static_cast<std::int8_t>(hits)});
        } else {
            apply(s, choose_strike(s, 0, true));
        }
    }
    if (s.phase == Phase::Over) return finished(s, me) + tail;
    if (depth <= 0 && config_.field) {
        // What the network expects of finished(): the points and late arrivals, and every creature's worth by its chance of being kept.
        FieldRow row;
        float kept[kMaxUnits];
        field_features(s, row);
        double v = 100 * field_net(row, kept, *config_.field);
        for (int i = 0; i < s.unit_count; ++i)
            if (fighting(s.units[i])) v += (s.units[i].side == Side::Attacker ? 1 : -1) * kept[i] * worth(s, s.units[i], stakes_);
        return (me == Side::Attacker ? v : -v) + tail;
    }
    if (depth <= 0) return (config_.tree_leaf ? evaluate(s, me, {}) : material(s, me, stakes_)) + tail;
    std::vector<Plan> replies;
    portfolio(s, replies);
    const bool mine = s.active == me;
    double best = mine ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
    for (const Plan& p : replies) {
        const double v = tree_value(p.end, owed, me, depth - 1, alpha, beta, tail);
        if (mine) best = std::max(best, v), alpha = std::max(alpha, best);
        else best = std::min(best, v), beta = std::min(beta, best);
        if (alpha >= beta) break;
    }
    return best;
}

std::vector<Action> BattleAi::plan_maneuver(const BattleState& start) {
    const Side me = start.active;
    // The defender only: an attacker that wrote its loss off won less often (50.0 against 55.8, 36.5 against 41.7 over two suites) -
    // the playouts flatter it, and it has a clock to beat.
    if (config_.sunk > 0 && !sunk_done_ && start.round == 1 && me == Side::Defender) {
        sunk_done_ = true;
        Stakes k;
        for (; k.count < start.unit_count; ++k.count) k.of[k.count] = worth(start, start.units[k.count], stakes_);
        stakes_ = k;
        double lost = 0;
        for (int n = 0; n < config_.sunk; ++n) {
            BattleState end;
            playout(start, me, config_.seed + 7919 * static_cast<std::uint64_t>(n + 1), false, &end);
            bool won = false;
            for (int i = 0; i < end.unit_count; ++i) {
                if (end.units[i].side != me && fighting(end.units[i])) won = false, i = end.unit_count;  // an enemy stands: not won
                else if (i < start.unit_count && end.units[i].side == me && fighting(end.units[i])) won = true;
            }
            // Only a battle won in every playout: where it is in doubt the cheap creatures are what wins it
            // (written off regardless, the side using this lost 15 points of the challenge battles).
            if (!won) lost = -1e9;
            for (int i = 0; i < start.unit_count; ++i)
                if (start.units[i].side == me && !fighting(end.units[i])) lost += k.of[i] / config_.sunk;
        }
        std::vector<int> mine;
        for (int i = 0; i < start.unit_count; ++i)
            if (start.units[i].side == me && start.units[i].type != Creature::Titan) mine.push_back(i);
        std::sort(mine.begin(), mine.end(), [&](int a, int b) { return k.of[a] < k.of[b]; });
        for (int i : mine) {
            const double off = std::clamp(lost, 0.0, k.of[i]);
            stakes_.of[i] -= off, lost -= off;
        }
    }
    // A Titan defending its Tower takes the centre, the walled top that the fewest attackers can reach (the user's rule, 22 December).
    if (start.terrain == Terrain::Tower && me == Side::Defender && start.round == 1)
        for (int i = 0; i < start.unit_count; ++i) {
            const int centre = kTowerStartHexes[0];
            if (start.units[i].side != me || start.units[i].type != Creature::Titan || start.units[i].hex >= 0 || start.occupant[centre] >= 0) continue;
            std::vector<Action> legal;
            legal_actions(start, legal);
            for (const Action& a : legal) {
                if (a.kind != Action::Move || a.unit != i || a.target != centre) continue;
                BattleState s = start;
                apply(s, a);
                std::vector<Action> rest = plan_maneuver(s);
                rest.insert(rest.begin(), a);
                return rest;
            }
        }
    // A defending Titan's opening (E111-E116): the search's own, or the Titan entered first on one of the hexes farthest from
    // where the attacker comes in and the rest placed by the search - whichever does best over quick playouts on the same real dice.
    // (The same choice in rounds 2 and 3 among the hexes with fewest open sides - a person's sealed corner - was tried on the two
    // Titan defences a person won, 64 fights each, 28 December: Tundra 41 -> 44% won, land 8 25 -> 17%; removed.)
    if (config_.titan_back > 0 && start.round == 1 && (me == Side::Defender || config_.titan_back_attacker))
        for (int i = 0; i < start.unit_count; ++i) {
            if (start.units[i].side != me || start.units[i].type != Creature::Titan || start.units[i].hex >= 0) continue;
            std::vector<Action> legal;
            legal_actions(start, legal);
            std::vector<std::pair<int, Action>> entries;  // by distance from the attacker's entry
            for (const Action& a : legal) {
                if (a.kind != Action::Move || a.unit != i) continue;
                int d = 99;
                for (int h : kEntryHexes[static_cast<std::size_t>(start.entry_side(me == Side::Defender ? Side::Attacker : Side::Defender))])
                    if (h >= 0) d = std::min(d, hex_range(a.target, h));
                entries.emplace_back(d, a);
            }
            std::stable_sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            if (entries.size() > static_cast<std::size_t>(config_.titan_hexes)) entries.resize(static_cast<std::size_t>(config_.titan_hexes));
            const int n = config_.titan_back;
            config_.titan_back = 0;
            std::vector<std::vector<Action>> openings{plan_maneuver(start)};
            for (const auto& [d, a] : entries) {
                BattleState s = start;
                apply(s, a);
                openings.push_back(plan_maneuver(s));
                openings.back().insert(openings.back().begin(), a);
            }
            config_.titan_back = n;
            const std::uint64_t base = rng_();
            std::size_t best = 0;
            double best_value = -std::numeric_limits<double>::infinity();
            for (std::size_t o = 0; o < openings.size(); ++o) {
                BattleState end = start;
                for (const Action& a : openings[o]) apply(end, a);
                double v = 0;
                for (int k = 0; k < n; ++k) v += playout(end, me, base + static_cast<std::uint64_t>(k), false);
                if (v > best_value) best_value = v, best = o;
            }
            return openings[best];
        }
    holding_ = false;
    std::vector<Plan> plans;
    one_ply_plans(start, {}, config_.maneuver_orderings, plans);
    if (config_.playouts > 0) {
        // Variety matters more than polish here: the playouts do the judging.
        one_ply_plans(start, {}, 4, plans);
        for (const Style& style : {Style{2.0, 0.5}, Style{4.0, 0.2}, Style{1.0, 0.0},    // press forward
                                   Style{0.3, 2.0}, Style{0.1, 3.0}, Style{1.0, 3.0},    // hold back
                                   Style{-1.0, 1.0}})                                    // keep away
            one_ply_plans(start, style, 3, plans);
    }
    std::sort(plans.begin(), plans.end(), [](const Plan& a, const Plan& b) { return a.value > b.value; });
    if (config_.playouts == 0 || plans.size() == 1) return plans.front().actions;

    // Only the most promising by one-ply value are examined in depth.
    if (plans.size() > static_cast<std::size_t>(config_.candidates)) plans.resize(static_cast<std::size_t>(config_.candidates));

    // Every candidate faces the same dice, so the comparison is between
    // placements and not between rolls.
    // A defender that hangs back by its own edge is waiting: for its reinforcement in
    // round 4, or for the attacker's time to run out. The playouts do not see that waiting
    // pays - in them the attacker always charges next turn - so there the one-ply ranking,
    // which closes, is leant on. Against the waiting defenders of the tests the muster
    // happens in one battle in ten, from one in two, and the deep attacker's first blow
    // comes by round 3 in 20 battles of 20, from 4; against defenders that come out the
    // wins are the same and the outcome -3.2 +- 1.8 (1800 battles each way of the suite).
    bool hurry = me == Side::Attacker;
    for (int i = 0; i < start.unit_count && hurry; ++i) {
        const Unit& u = start.units[i];
        if (!u.alive || u.side != Side::Defender || u.hex < 0) continue;
        int depth = 99;
        for (int h : kEntryHexes[static_cast<std::size_t>(start.entry_side(Side::Defender))])
            if (h >= 0) depth = std::min(depth, hex_range(u.hex, h) - 1);
        if (depth > 1) hurry = false;
    }
    // The defender's other way to fight: take up a position where few can strike it at once and
    // on bad terms (ai/formations.h), and stand there. These plans are judged as they are meant,
    // by playouts in which the defender stays put; the planner chooses again every round, so it
    // leaves the position when coming out looks better. On small defences with a muster to
    // wait for: +1.8% wins +- 0.4 and +2.5 +- 0.5 of outcome over ten such battles, 1500 each
    // way (+10% in a Swamp of Ogres and Trolls with an Angel against them); level on the suite
    // of large battles (+0.2 +- 0.2); the defender's maneuvers take up to 2.4 times as long.
    // Ganging up (E047): the greedy placements bring creatures to whatever each likes best; these bring them to one enemy.
    if (config_.focus > 0)
        for (int i = 0; i < start.unit_count; ++i)
            if (start.units[i].side != me && fighting(start.units[i]) && start.units[i].hex >= 0) one_ply_plans(start, Style{1, 1, i}, 1, plans);
    // Going down fighting (with `wounds`): one placement in which every creature goes where it can do most harm now,
    // whatever becomes of it. The other placements are built by an evaluation that will not walk a creature into a
    // blow it does not survive - not even when it is being shot dead where it stands (a last Cyclops against
    // Gorgons, 16 December game). The playouts judge this one as they judge the rest.
    // ponytail: each creature for itself, the Titan left out; no thought of who strikes first or of ganging up.
    if (W().wounds > 0) {
        BattleState s = start;
        std::vector<Action> actions;
        for (Action a = hold_step(s); a.kind == Action::Reinforce || a.kind == Action::Summon; a = hold_step(s)) actions.push_back(a), apply(s, a);
        const auto harm = [&](const BattleState& at, int unit) {
            if (at.units[unit].hex < 0) return -1e9;
            double best = -99;
            for (int e = 0; e < at.unit_count; ++e) {
                const Unit& foe = at.units[e];
                if (foe.side == me || !fighting(foe) || foe.hex < 0) continue;
                best = std::max(best, can_melee(at, unit, e) ? 100 + strike_dice(at, unit, e) * (7 - strike_number(at, unit, e)) / 6.0 / (foe.power - foe.hits)
                                                             : -static_cast<double>(hex_range(at.units[unit].hex, foe.hex)));
            }
            return best;
        };
        for (int i = 0; i < s.unit_count; ++i) {
            if (s.units[i].side != me || !fighting(s.units[i]) || s.units[i].type == Creature::Titan) continue;
            double best = harm(s, i);
            Action move{Action::DoneManeuver};
            const std::uint32_t mask = reachable(s, i);
            for (int h = 0; h < kBattleHexCount; ++h) {
                if (!(mask & (1u << h))) continue;
                BattleState at = s;
                const Action a{Action::Move, static_cast<std::int8_t>(i), static_cast<std::int8_t>(h)};
                apply(at, a);
                if (const double v = harm(at, i); v > best) best = v, move = a;
            }
            if (move.kind == Action::Move) actions.push_back(move), apply(s, move);
        }
        // Whatever is still off the field comes on (the Titan in round 1): left off, it is slain (22 December game, land 127).
        for (Action a = hold_step(s); a.kind != Action::DoneManeuver; a = hold_step(s)) actions.push_back(a), apply(s, a);
        actions.push_back({Action::DoneManeuver});
        apply(s, actions.back());
        plans.push_back({std::move(actions), s, evaluate(s, me)});
    }
    const std::size_t free_plans = plans.size();
    if (config_.positions && me == Side::Defender) {
        BattleState t = start;
        std::vector<Action> opening;
        // The muster first, as in every plan: the new creature takes its place in the position.
        for (Action a = hold_step(t); a.kind == Action::Reinforce || a.kind == Action::Summon; a = hold_step(t)) opening.push_back(a), apply(t, a);
        const auto add = [&](std::vector<Action> actions, BattleState end) {
            actions.push_back({Action::DoneManeuver});
            apply(end, actions.back());
            const auto same = [&](const Plan& p) { return p.end.unit_count == end.unit_count && std::memcmp(p.end.occupant, end.occupant, sizeof end.occupant) == 0; };
            if (std::none_of(plans.begin() + static_cast<std::ptrdiff_t>(free_plans), plans.end(), same)) plans.push_back({std::move(actions), end, evaluate(end, me)});
        };
        for (const Formation& f : defensive_formations(t, me, 3)) {
            // Only where the ground does give the better of the exchange: elsewhere standing still
            // is no plan, whatever playouts against a headlong attacker make of it.
            if (f.exchange <= 0 && !f.slots.empty()) continue;
            // The creatures that go furthest move first, so that none is in another's way.
            std::vector<std::size_t> order(f.units.size());
            for (std::size_t k = 0; k < order.size(); ++k) order[k] = k;
            const auto depth = [&](int hex) {
                int d = 99;
                for (int h : kEntryHexes[static_cast<std::size_t>(t.entry_side(me))])
                    if (h >= 0) d = std::min(d, hex_range(hex, h));
                return d;
            };
            std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return depth(f.hexes[a]) > depth(f.hexes[b]); });
            BattleState s = t;
            std::vector<Action> actions = opening;
            bool made = true;
            for (std::size_t k : order) {
                if (s.units[f.units[k]].hex == f.hexes[k]) continue;
                if (!(reachable(s, f.units[k]) & (1u << f.hexes[k]))) {
                    made = false;
                    break;
                }
                actions.push_back({Action::Move, static_cast<std::int8_t>(f.units[k]), static_cast<std::int8_t>(f.hexes[k])});
                apply(s, actions.back());
            }
            if (made) add(std::move(actions), s);
        }
        // And staying exactly where it is, on the same condition.
        BattleState s = t;
        std::vector<Action> actions = opening;
        for (Action a = hold_step(s); a.kind != Action::DoneManeuver; a = hold_step(s)) actions.push_back(a), apply(s, a);
        const Formation here = standing_formation(s, me);
        if (!here.units.empty() && (here.exchange > 0 || here.slots.empty())) add(std::move(actions), s);
    }

    const std::uint64_t base = rng_();
    std::size_t best = 0;
    double best_value = -std::numeric_limits<double>::infinity();
    if (config_.tree > 0) {
        plans.push_back(stand_plan(start));
        if (me == Side::Defender && start.round == 1)
            for (int k = 0; k < config_.tree_random; ++k) {
                BattleState s = start;
                std::vector<Action> actions, legal;
                for (;;) {
                    legal_actions(s, legal);
                    std::erase_if(legal, [&](const Action& a) { return a.kind != Action::Move || s.units[a.unit].hex >= 0; });
                    if (legal.empty()) break;
                    actions.push_back(legal[rng_() % legal.size()]), apply(s, actions.back());
                }
                actions.push_back({Action::DoneManeuver}), apply(s, actions.back());
                plans.push_back({std::move(actions), s, 0});
            }
        // The round-4 reinforcement is not passed up: where any placement brings it on, only those are weighed. (27 December game,
        // Tundra: the best-rated placement left a Giant unmustered - the charge for risk falls on a creature once it is on the
        // field and not on one left off; fought on 16 times, margin 36 against 69 with the Giant.)
        if (const auto arrives = [&](const Plan& p) { return p.end.reinforced && !start.reinforced; }; std::any_of(plans.begin(), plans.end(), arrives))
            std::erase_if(plans, [&](const Plan& p) { return !arrives(p); });
        if (config_.explore > 0 && uniform01(rng_) < config_.explore) return plans[rng_() % plans.size()].actions;
        if (audit) {
            const int deep = (me == Side::Defender && config_.tree_defend > 0 ? config_.tree_defend : config_.tree) - 1;
            const double inf = std::numeric_limits<double>::infinity();
            for (const Plan& p : plans) audit->rated.emplace_back(p.end, tree_value(p.end, {}, me, deep, -inf, inf));
            if (audit->also) audit->rated.emplace_back(*audit->also, tree_value(*audit->also, {}, me, deep, -inf, inf));
        }
        for (std::size_t i = 0; i < plans.size(); ++i) {
            const int deep = (me == Side::Defender && config_.tree_defend > 0 ? config_.tree_defend : config_.tree) - 1;
            const double v = tree_value(plans[i].end, {}, me, deep, best_value, std::numeric_limits<double>::infinity());
            if (v > best_value) best_value = v, best = i;
        }
        holding_ = false;
        return plans[best].actions;
    }
    for (std::size_t i = 0; i < plans.size(); ++i) {
        const Plan& p = plans[i];
        double total = 0;
        for (int k = 0; k < config_.playouts; ++k) total += playout(p.end, me, base + static_cast<std::uint64_t>(k), i >= free_plans);
        if (hurry) total += config_.playouts * 2.0 * (p.value - plans.front().value);
        // Holding must look better by six points a playout: the playouts' attacker comes on
        // headlong, one creature at a time, and so flatters a defender that waits (measured: 0, 4, 8).
        if (i >= free_plans) total -= config_.playouts * 6.0;
        if (total > best_value) best_value = total, best = i;
    }
    holding_ = best >= free_plans;
    return plans[best].actions;
}

Action BattleAi::choose_strike(const BattleState& s, int depth, bool fewest_first) const {
    std::vector<Action> actions;
    legal_actions(s, actions);
    const Side me = acting(s);
    if (s.pending == Pending::None) {
        if (const Action* forced = forced_strike(s, actions)) return *forced;
        if (fewest_first) {  // then the creature with fewest targets: those with most to choose from strike knowing the rest
            int count[kMaxUnits] = {}, pick = -1;
            for (const Action& a : actions)
                if (a.kind == Action::Strike) ++count[a.unit];
            for (int i = 0; i < kMaxUnits; ++i)
                if (count[i] > 0 && (pick < 0 || count[i] < count[pick])) pick = i;
            std::erase_if(actions, [&](const Action& a) { return a.kind == Action::Strike && a.unit != pick; });
        }
    }
    Action best = actions.front();
    double best_value = -std::numeric_limits<double>::infinity();
    for (const Action& a : actions) {
        double v;
        if (a.kind == Action::DoneStrikes) {
            v = value(s, me);
        } else {
            BattleState next = s;
            apply(next, a);
            v = strike_value(next, me, depth);
        }
        if (v > best_value) best_value = v, best = a;
    }
    return best;
}

Action BattleAi::choose(const BattleState& s) {
    g_weights = config_.weights;
    if (s.phase != Phase::Maneuver) return choose_strike(s, config_.strike_depth);
    if (config_.hold) return hold_step(s);
    if (plan_.empty() || !same_point(expected_, s)) {
        plan_ = plan_maneuver(s);
        maneuver_ = plan_;
        std::reverse(plan_.begin(), plan_.end());
    }
    const Action a = plan_.back();
    plan_.pop_back();
    expected_ = s;
    apply(expected_, a);
    return a;
}

void play_out(BattleState& s, BattleAi& attacker, BattleAi& defender, std::mt19937_64& dice) {
    while (s.phase != Phase::Over) {
        const Actor actor = to_act(s);
        if (actor == Actor::Chance) apply(s, chance_outcome(s, uniform01(dice)));
        else apply(s, (actor == Actor::Attacker ? attacker : defender).choose(s));
    }
}

}  // namespace bh
