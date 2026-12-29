#include "engine/battle.h"

#include "engine/masterboard.h"

#include <algorithm>
#include <cassert>
#include <cstdlib>

namespace bh {
namespace {

constexpr int kImpassable = 99;

constexpr std::uint32_t bit(int i) { return 1u << static_cast<unsigned>(i); }
constexpr int opposite(int side) { return (side + 3) % 6; }

const CreatureInfo& ci(const Unit& u) { return info(u.type); }
bool native(const CreatureInfo& c, HexTerrain t) { return (c.native & native_bit(t)) != 0; }

int neighbor(int hex, int side) { return kBattleHexNeighbor[static_cast<std::size_t>(hex)][static_cast<std::size_t>(side)]; }

// Hazard on side `k` of `hex` as recorded on that hex (i.e. `hex` is the high side)...
Hexside own_side(const Battleland& m, int hex, int k) { return m.side[hex][k]; }
// ...and as recorded on the hex across it.
Hexside far_side(const Battleland& m, int hex, int k) {
    const int n = neighbor(hex, k);
    return n < 0 ? Hexside::None : m.side[n][opposite(k)];
}
bool cliff(const Battleland& m, int hex, int k) {
    return own_side(m, hex, k) == Hexside::Cliff || far_side(m, hex, k) == Hexside::Cliff;
}

// Side of `from` that faces the adjacent hex `to`, or -1.
int side_towards(int from, int to) {
    for (int k = 0; k < 6; ++k)
        if (neighbor(from, k) == to) return k;
    return -1;
}

// --- straight-line geometry -------------------------------------------------
// Hex centres on a grid where a column step is 1 and a row step is 2, so that
// the half-row offset of odd columns stays integral. A line that runs exactly
// along a hexside can pass either side of it: `left` picks which.

int col(int hex) { return kBattleHexXY[static_cast<std::size_t>(hex)][0]; }
int row2(int hex) {
    const auto& xy = kBattleHexXY[static_cast<std::size_t>(hex)];
    return 2 * xy[1] + (xy[0] & 1);
}

// The hexside through which the straight path from `from` towards `to` leaves `from`.
int direction(int from, int to, bool left) {
    const int dx = col(to) - col(from);
    const int dy = row2(to) - row2(from);  // twice the true distance
    const int slope = 3 * dx;              // twice 1.5 * dx
    if (dx >= 0) {
        if (dy > slope) return 3;
        if (dy == slope) return left ? 2 : 3;
        if (dy < -slope) return 0;
        if (dy == -slope) return left ? 0 : 1;
        if (dy > 0) return 2;
        if (dy < 0) return 1;
        return left ? 1 : 2;
    }
    if (dy < slope) return 0;
    if (dy == slope) return left ? 5 : 0;
    if (dy > -slope) return 3;
    if (dy == -slope) return left ? 3 : 4;
    if (dy > 0) return 4;
    if (dy < 0) return 5;
    return left ? 4 : 5;
}

// True if the path runs along hexsides, so that two routes exist.
bool two_paths(int from, int to) {
    const int dx = col(to) - col(from);
    const int dy = row2(to) - row2(from);
    return dy == 0 || std::abs(dy) == 3 * std::abs(dx);
}

// For a path with a single route: which way it bends around hex corners.
bool bends_left(int from, int to) {
    const double ratio = (col(to) - col(from)) / ((row2(to) - row2(from)) / 2.0);
    return ratio >= 1.5 || (ratio >= 0 && ratio <= 0.75) || (ratio >= -1.5 && ratio <= -0.75);
}

bool los_blocked_dir(const BattleState& s, int from, int to, bool left) {
    const Battleland& m = s.map();
    const int strike_elevation = std::min(m.elevation[from], m.elevation[to]);
    bool striker_atop = false, striker_atop_cliff = false, striker_atop_wall = false;
    bool mid_obstacle = false, mid_cliff = false, mid_unit = false;
    int obstacles = 0, walls = 0;

    for (int cur = from; cur != to;) {
        const int d = direction(cur, to, left);
        const int next = neighbor(cur, d);
        if (next < 0) return true;
        const Hexside here = own_side(m, cur, d);   // cur is the high side
        const Hexside there = far_side(m, cur, d);  // next is the high side
        const auto steep = [](Hexside h) { return h == Hexside::Cliff || h == Hexside::Dune; };

        if (cur == from) {
            if (here != Hexside::None) {
                striker_atop = true;
                ++obstacles;
                if (here == Hexside::Cliff) striker_atop_cliff = true;
                if (here == Hexside::Wall) striker_atop_wall = true, ++walls;
            }
            if (there != Hexside::None) {
                mid_obstacle = true;
                ++obstacles;
                if (steep(there)) mid_cliff = true;
                if (there == Hexside::Wall) return true;  // shooting up at the foot of a wall
            }
        } else if (next == to) {
            bool target_atop = false, target_atop_cliff = false, target_atop_wall = false;
            if (here != Hexside::None) {
                mid_obstacle = true;
                ++obstacles;
                if (steep(here)) mid_cliff = true;
                if (here == Hexside::Wall) return true;
            }
            if (there != Hexside::None) {
                target_atop = true;
                ++obstacles;
                if (there == Hexside::Cliff) target_atop_cliff = true;
                if (there == Hexside::Wall) target_atop_wall = true, ++walls;
            }
            if (mid_unit && !target_atop_cliff) return true;
            if (mid_cliff && (!striker_atop_cliff || !target_atop_cliff)) return true;
            if (mid_obstacle && !striker_atop && !target_atop) return true;
            if (obstacles >= 3 && (!striker_atop || !target_atop) && !striker_atop_cliff && !target_atop_cliff)
                return true;
            if (walls >= 2 && !striker_atop_wall && !target_atop_wall) return true;
            return false;
        } else {
            if (mid_unit) return true;
            if (here != Hexside::None || there != Hexside::None) {
                mid_obstacle = true;
                ++obstacles;
                if (steep(here) || steep(there)) mid_cliff = true;
            }
        }

        if (m.terrain[next] == HexTerrain::Tree) return true;
        // A unit in the way blocks, unless it is below the line of fire or
        // at the foot of the cliff the striker stands on.
        if (s.occupant[next] >= 0 && m.elevation[next] >= strike_elevation &&
            (!striker_atop_cliff || cur != from))
            mid_unit = true;
        cur = next;
    }
    return false;
}

int brambles_dir(const BattleState& s, int from, int to, bool left) {
    int count = 0;
    for (int cur = from;;) {
        cur = neighbor(cur, direction(cur, to, left));
        if (cur < 0) return kImpassable;
        if (cur == to) return count;
        if (s.map().terrain[cur] == HexTerrain::Brambles) ++count;
    }
}

// Bramble hexes strictly between the two, along the route the shot takes.
int brambles_between(const BattleState& s, int from, int to) {
    if (!two_paths(from, to)) return brambles_dir(s, from, to, bends_left(from, to));
    if (los_blocked_dir(s, from, to, true)) return brambles_dir(s, from, to, false);
    if (los_blocked_dir(s, from, to, false)) return brambles_dir(s, from, to, true);
    return std::min(brambles_dir(s, from, to, true), brambles_dir(s, from, to, false));
}

// --- movement ---------------------------------------------------------------

// Cost for the creature to enter `hex` across its side `from_side` (-1 when
// entering from off the board). Flyers pay this only where they land.
int entry_cost(const Battleland& m, const CreatureInfo& c, int hex, int from_side) {
    const HexTerrain t = m.terrain[hex];
    const bool is_native = native(c, t);
    if (t == HexTerrain::Tree) return kImpassable;
    if ((t == HexTerrain::Bog || t == HexTerrain::Volcano) && !is_native) return kImpassable;
    int cost = 1;
    if (from_side >= 0 && !c.flies) {
        if (cliff(m, hex, from_side)) return kImpassable;
        const Hexside h = own_side(m, hex, from_side);
        const bool climbs = m.elevation[hex] > m.elevation[neighbor(hex, from_side)];
        if (climbs && (h == Hexside::Wall || (h == Hexside::Slope && !c.native_slope))) ++cost;
    }
    if (!is_native && (t == HexTerrain::Brambles || t == HexTerrain::Drift || (t == HexTerrain::Sand && !c.flies)))
        ++cost;
    return std::min(cost, 2);  // slowing effects do not add up
}

bool can_fly_over(const Battleland& m, const CreatureInfo& c, int hex) {
    return m.terrain[hex] != HexTerrain::Volcano || native(c, HexTerrain::Volcano);
}

// Depth-first walk. `left[hex]` is the most movement any path so far had
// remaining there (after landing, or while flying over): arriving with no
// more than that cannot reach anything new.
void explore(const BattleState& s, const CreatureInfo& c, int hex, int from_side, int moves, std::uint32_t& mask,
             std::int8_t* left) {
    int remaining = -1;
    if (c.flies) {
        if (s.occupant[hex] < 0 && entry_cost(s.map(), c, hex, from_side) <= moves) mask |= bit(hex);
        if (moves > 1 && can_fly_over(s.map(), c, hex)) remaining = moves - 1;
    } else if (s.occupant[hex] < 0) {
        const int cost = entry_cost(s.map(), c, hex, from_side);
        if (cost <= moves) {
            mask |= bit(hex);
            remaining = moves - cost;
        }
    }
    if (remaining <= left[hex]) return;
    left[hex] = static_cast<std::int8_t>(remaining);
    for (int k = 0; k < 6; ++k)
        if (k != from_side && neighbor(hex, k) >= 0) explore(s, c, neighbor(hex, k), opposite(k), remaining, mask, left);
}

// --- strikes ----------------------------------------------------------------

bool enemies(const Unit& a, const Unit& b) { return a.side != b.side; }

bool adjacent_in_contact(const BattleState& s, const Unit& a, const Unit& b) {
    const int k = side_towards(a.hex, b.hex);
    return k >= 0 && !cliff(s.map(), a.hex, k);
}

bool can_melee(const BattleState& s, const Unit& a, const Unit& b) {
    return b.alive && b.hex >= 0 && !b.slain() && enemies(a, b) && adjacent_in_contact(s, a, b);
}

// Excess hits may not be carried up across a dune unless the original
// target was itself struck up across a dune.
bool carry_allowed_towards(const BattleState& s, const Unit& striker, const Unit& target, const Unit& victim) {
    const Battleland& m = s.map();
    const int k = side_towards(striker.hex, victim.hex);
    if (far_side(m, striker.hex, k) != Hexside::Dune) return true;
    return own_side(m, target.hex, side_towards(target.hex, striker.hex)) == Hexside::Dune;
}

int count_alive(const BattleState& s, Side side) {
    int n = 0;
    for (int i = 0; i < s.unit_count; ++i) n += s.units[i].alive && s.units[i].side == side;
    return n;
}

bool titan_lost(const BattleState& s, Side side) {
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].type == Creature::Titan && s.units[i].side == side && !s.units[i].alive) return true;
    return false;
}

bool eliminated(const BattleState& s, Side side) { return count_alive(s, side) == 0 || titan_lost(s, side); }

void remove_unit(BattleState& s, Unit& u) {
    if (u.hex >= 0) s.occupant[u.hex] = -1;
    u.hex = kOffboard;
    u.alive = false;
}

void wound(Unit& u, int hits) { u.hits = static_cast<std::uint8_t>(std::min<int>(u.power, u.hits + hits)); }

bool finish_if_decided(BattleState& s) {
    if (!eliminated(s, Side::Attacker) && !eliminated(s, Side::Defender)) return false;
    s.phase = Phase::Over;
    s.pending = Pending::None;
    return true;
}

void begin_maneuver(BattleState& s, Side side) {
    s.active = side;
    s.phase = Phase::Maneuver;
    for (int i = 0; i < s.unit_count; ++i) s.units[i].moved = false;
    // The attacker's one chance to summon: its first maneuver after a
    // strike phase in which a defender died (rulebook 15.3).
    s.summon_window = side == Side::Attacker && s.defender_lost_unit && !s.summon_window_used;
    if (s.summon_window) s.summon_window_used = true;
}

void end_strike_phase(BattleState& s) {
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].alive && s.units[i].slain()) {
            if (s.units[i].side == Side::Defender) s.defender_lost_unit = true;
            remove_unit(s, s.units[i]);
        }
    if (finish_if_decided(s)) return;
    if (s.active == Side::Defender) {
        begin_maneuver(s, Side::Attacker);
    } else if (s.round == kBattleRounds) {
        s.time_loss = true;
        s.phase = Phase::Over;
    } else {
        ++s.round;
        begin_maneuver(s, Side::Defender);
    }
}

int new_unit(BattleState& s, Side side, Creature type, int score) {
    assert(s.unit_count < kMaxUnits);
    const int power = type == Creature::Titan ? titan_power(score) : info(type).power;
    s.units[s.unit_count] = Unit{type, side, kOffboard, static_cast<std::uint8_t>(power), 0, true, false, false};
    return s.unit_count++;
}

void add_strikes(const BattleState& s, int ui, int ti, std::vector<Action>& out) {
    const Unit& u = s.units[ui];
    const Unit& t = s.units[ti];
    const int dice = strike_dice(s, ui, ti);
    const int number = strike_number(s, ui, ti);
    const auto strike = [&](int d, int n) {
        return Action{Action::Strike, static_cast<std::int8_t>(ui), static_cast<std::int8_t>(ti),
                      static_cast<std::uint8_t>(d), static_cast<std::uint8_t>(n)};
    };
    const std::size_t first = out.size();
    out.push_back(strike(dice, number));
    // Weaker versions of the strike that widen where excess hits may go.
    const int to_kill = t.power - t.hits;
    for (int vi = 0; vi < s.unit_count; ++vi) {
        const Unit& v = s.units[vi];
        if (vi == ti || !can_melee(s, u, v) || !carry_allowed_towards(s, u, t, v)) continue;
        const Action a = strike(std::min(dice, strike_dice(s, ui, vi)), std::max(number, strike_number(s, ui, vi)));
        if (a.dice > to_kill && std::find(out.begin() + static_cast<std::ptrdiff_t>(first), out.end(), a) == out.end())
            out.push_back(a);
    }
}

}  // namespace

// --- rules queries ----------------------------------------------------------

int titan_power(int score) { return 6 + score / 100; }

namespace {
int compute_range(int hex1, int hex2) {
    const int dx = std::abs(col(hex2) - col(hex1));
    const int dy = std::abs(row2(hex2) - row2(hex1));  // twice the true distance
    if (dx >= dy) return dx + 1;
    if (2 * dx >= dy) return dx + 2;
    if (dy >= 4 * dx) return (dy + 1) / 2 + 1;
    return dy / 2 + 2;
}
struct RangeTable {
    std::int8_t range[kBattleHexCount][kBattleHexCount];
    RangeTable() {
        for (int a = 0; a < kBattleHexCount; ++a)
            for (int b = 0; b < kBattleHexCount; ++b) range[a][b] = static_cast<std::int8_t>(compute_range(a, b));
    }
};
const RangeTable kRange;
}  // namespace

int hex_range(int hex1, int hex2) { return kRange.range[hex1][hex2]; }

std::uint32_t melee_targets(const BattleState& s, int unit) {
    const Unit& u = s.units[unit];
    std::uint32_t mask = 0;
    if (u.hex < 0) return 0;
    for (int k = 0; k < 6; ++k) {
        const int n = neighbor(u.hex, k);
        if (n < 0 || s.occupant[n] < 0 || cliff(s.map(), u.hex, k)) continue;
        const Unit& o = s.units[s.occupant[n]];
        if (enemies(u, o) && !o.slain()) mask |= bit(s.occupant[n]);
    }
    return mask;
}

bool los_blocked(const BattleState& s, int hex1, int hex2) {
    if (hex1 == hex2) return false;
    if (two_paths(hex1, hex2)) return los_blocked_dir(s, hex1, hex2, true) && los_blocked_dir(s, hex1, hex2, false);
    return los_blocked_dir(s, hex1, hex2, bends_left(hex1, hex2));
}

bool in_contact(const BattleState& s, int unit, bool count_slain) {
    const Unit& u = s.units[unit];
    if (u.hex < 0) return false;
    for (int k = 0; k < 6; ++k) {
        const int n = neighbor(u.hex, k);
        if (n < 0 || s.occupant[n] < 0 || cliff(s.map(), u.hex, k)) continue;
        const Unit& o = s.units[s.occupant[n]];
        if (enemies(u, o) && (count_slain || !o.slain())) return true;
    }
    return false;
}

std::uint32_t contact_hexes(const BattleState& s, int hex) {
    std::uint32_t mask = 0;
    for (int k = 0; k < 6; ++k)
        if (neighbor(hex, k) >= 0 && !cliff(s.map(), hex, k)) mask |= bit(neighbor(hex, k));
    return mask;
}

bool can_melee(const BattleState& s, int striker, int target) {
    return s.units[striker].hex >= 0 && can_melee(s, s.units[striker], s.units[target]);
}

std::uint32_t reachable(const BattleState& s, int unit) {
    const Unit& u = s.units[unit];
    const CreatureInfo& c = ci(u);
    std::uint32_t mask = 0;
    if (!u.alive || u.moved || in_contact(s, unit, false)) return 0;
    // The rest depends only on the land, the creature's type, where it stands (or enters from) and which hexes are
    // occupied, and the battle AI asks the same question many times over: remember the answers. The whole key is
    // kept, so a hit is exact.
    // ponytail: direct-mapped and a thread's own, a newer answer overwrites; make it two-way if misses show in a profile
    std::uint64_t key = 1;  // never 0, the empty slot
    for (int h = 0; h < kBattleHexCount; ++h) key = key << 1 | (s.occupant[h] >= 0);
    key = key << 5 | static_cast<std::uint64_t>(u.hex + 1);
    key = key << 8 | static_cast<std::uint64_t>(u.type);
    key = key << 8 | static_cast<std::uint64_t>(s.terrain);
    key = key << 3 | (u.hex >= 0 ? 0u : static_cast<std::uint64_t>(s.entry_side(u.side)));
    key = key << 1 | (u.hex < 0 && s.terrain == Terrain::Tower && u.side == Side::Defender && s.round == 1);
    struct Slot { std::uint64_t key; std::uint32_t mask; };
    thread_local Slot cache[1 << 14];
    Slot& slot = cache[key * 0x9E3779B97F4A7C15ull >> 50];
    if (slot.key == key) return slot.mask;
    slot.key = key;
    std::int8_t left[kBattleHexCount] = {};  // 0: nothing gained by arriving with no movement left
    if (u.hex >= 0) {
        for (int k = 0; k < 6; ++k)
            if (neighbor(u.hex, k) >= 0) explore(s, c, neighbor(u.hex, k), opposite(k), c.skill, mask, left);
    } else if (s.terrain == Terrain::Tower && u.side == Side::Defender && s.round == 1) {
        // The Tower's defender deploys inside the walls instead of entering.
        for (int h : kTowerStartHexes)
            if (s.occupant[h] < 0) mask |= bit(h);
    } else {
        for (int h : kEntryHexes[static_cast<std::size_t>(s.entry_side(u.side))])
            if (h >= 0) explore(s, c, h, -1, c.skill, mask, left);
    }
    return slot.mask = mask;
}

bool can_rangestrike(const BattleState& s, int striker, int target) {
    const Unit& u = s.units[striker];
    const Unit& t = s.units[target];
    const CreatureInfo& c = ci(u);
    if (!c.rangestrikes || u.hex < 0 || !t.alive || t.hex < 0 || t.slain() || !enemies(u, t)) return false;
    if (in_contact(s, striker, true)) return false;
    if (hex_range(u.hex, t.hex) > c.skill) return false;
    if (c.magic_missile) return true;  // ignores range penalty, obstacles and lord immunity
    return hex_range(u.hex, t.hex) >= 3 && !ci(t).lord && !los_blocked(s, u.hex, t.hex);
}

int strike_dice(const BattleState& s, int striker, int target) {
    const Unit& u = s.units[striker];
    const Unit& t = s.units[target];
    const CreatureInfo& c = ci(u);
    const Battleland& m = s.map();
    const int volcano = m.terrain[u.hex] == HexTerrain::Volcano && native(c, HexTerrain::Volcano) ? 2 : 0;
    const int k = side_towards(u.hex, t.hex);
    if (k < 0 || !in_contact(s, striker, true)) return u.power / 2 + volcano;  // rangestrike

    int dice = u.power + volcano;
    const bool dune_native = native(c, HexTerrain::Sand);
    const Hexside down = own_side(m, u.hex, k);
    if (down == Hexside::Dune && dune_native) dice += 2;
    else if (down == Hexside::Slope && c.native_slope) dice += 1;
    else if (!dune_native && far_side(m, u.hex, k) == Hexside::Dune) dice -= 1;
    return dice;
}

int strike_number(const BattleState& s, int striker, int target) {
    const Unit& u = s.units[striker];
    const Unit& t = s.units[target];
    const CreatureInfo& c = ci(u);
    const Battleland& m = s.map();
    const int k = side_towards(u.hex, t.hex);
    const bool ranged = k < 0 || !in_contact(s, striker, true);
    const bool target_in_own_brambles = m.terrain[t.hex] == HexTerrain::Brambles &&
                                        native(ci(t), HexTerrain::Brambles) && !native(c, HexTerrain::Brambles);
    int skill = c.skill;
    int number = 0;
    if (!ranged) {
        if (m.terrain[u.hex] == HexTerrain::Brambles && !native(c, HexTerrain::Brambles)) --skill;
        if (m.elevation[u.hex] > m.elevation[t.hex]) {
            if (own_side(m, u.hex, k) == Hexside::Wall) ++skill;  // down from a wall
        } else if (m.elevation[u.hex] < m.elevation[t.hex]) {
            const Hexside up = far_side(m, u.hex, k);
            if (up == Hexside::Wall || (up == Hexside::Slope && !c.native_slope)) --skill;
        }
        number = target_in_own_brambles;
    } else if (!c.magic_missile) {
        const int range = hex_range(u.hex, t.hex);
        if (range >= 4) skill -= range - 3;
        if (!native(c, HexTerrain::Brambles)) skill -= brambles_between(s, u.hex, t.hex);
        // Shooting up at a unit on a tower wall: -1 per level.
        bool on_wall = false;
        for (int j = 0; j < 6; ++j) on_wall |= own_side(m, t.hex, j) == Hexside::Wall;
        if (on_wall) skill -= std::max(0, m.elevation[t.hex] - m.elevation[u.hex]);
        if (m.terrain[t.hex] == HexTerrain::Volcano) --skill;
        number = target_in_own_brambles;
    }
    number += 4 - skill + ci(t).skill;
    return std::clamp(number, 1, 6);
}

std::uint32_t carry_targets(const BattleState& s, int striker, int target, int dice, int number) {
    const Unit& u = s.units[striker];
    const Unit& t = s.units[target];
    std::uint32_t mask = 0;
    for (int vi = 0; vi < s.unit_count; ++vi) {
        const Unit& v = s.units[vi];
        if (vi == target || !can_melee(s, u, v) || !carry_allowed_towards(s, u, t, v)) continue;
        // Only onto a unit this strike was at least hard enough for.
        if (strike_dice(s, striker, vi) >= dice && strike_number(s, striker, vi) <= number) mask |= bit(vi);
    }
    return mask;
}

// --- state machine ----------------------------------------------------------

BattleState empty_battle(Terrain terrain, EntrySide attacker_side) {
    BattleState s{};
    s.terrain = terrain;
    s.attacker_side = terrain == Terrain::Tower ? EntrySide::Bottom : attacker_side;
    assert(static_cast<int>(s.attacker_side) % 2 == 1);  // attackers enter on a wide side
    s.round = 1;
    s.phase = Phase::Maneuver;
    s.pending = Pending::None;
    s.active = Side::Defender;
    std::fill(std::begin(s.occupant), std::end(s.occupant), static_cast<std::int8_t>(-1));
    s.striker = s.target = s.arrival = -1;
    return s;
}

int add_unit(BattleState& s, Side side, Creature type, int hex, int titan_score) {
    const int i = new_unit(s, side, type, titan_score);
    if (hex >= 0) {
        assert(s.occupant[hex] < 0);
        s.units[i].hex = static_cast<std::int8_t>(hex);
        s.occupant[hex] = static_cast<std::int8_t>(i);
    }
    return i;
}

BattleState start_battle(const BattleSetup& setup) {
    assert(!setup.attacker.empty() && setup.attacker.size() <= kMaxLegion);
    assert(!setup.defender.empty() && setup.defender.size() <= kMaxLegion);
    BattleState s = empty_battle(setup.terrain, setup.attacker_side);
    for (Creature c : setup.attacker) new_unit(s, Side::Attacker, c, setup.attacker_score);
    for (Creature c : setup.defender) new_unit(s, Side::Defender, c, setup.defender_score);
    s.summon_angel = setup.summon_angel;
    s.summon_archangel = setup.summon_archangel;
    s.reinforcements = setup.reinforcements;
    return s;
}

Actor to_act(const BattleState& s) {
    if (s.phase == Phase::Over) return Actor::Nobody;
    if (s.pending == Pending::Roll) return Actor::Chance;
    const Side side = s.phase == Phase::StrikeBack ? other(s.active) : s.active;
    return side == Side::Attacker ? Actor::Attacker : Actor::Defender;
}

// What the defender may muster in round 4: of what its legion could muster when the battle began
// (`reinforcements`, which knows the caretaker's stacks), what the creatures still alive can muster
// (rulebook: three Cyclops down to one muster no Behemoth).
std::uint32_t reinforcements_now(const BattleState& s) {
    Counts living{};
    for (int i = 0; i < s.unit_count; ++i)
        if (const Unit& u = s.units[i]; u.side == Side::Defender && u.alive && !u.slain()) ++living[static_cast<std::size_t>(u.type)];
    return s.reinforcements & muster_options(living, s.terrain, full_stock());
}

void legal_actions(const BattleState& s, std::vector<Action>& out) {
    out.clear();
    if (s.phase == Phase::Over) return;

    if (s.pending == Pending::Roll) {
        for (int n = 0; n <= s.dice; ++n) out.push_back({Action::Hits, -1, static_cast<std::int8_t>(n)});
        return;
    }
    if (s.pending == Pending::Carry) {
        const std::uint32_t mask = carry_targets(s, s.striker, s.target, s.dice, s.strike_number);
        for (int i = 0; i < s.unit_count; ++i)
            if (mask & bit(i)) out.push_back({Action::Carry, -1, static_cast<std::int8_t>(i)});
        out.push_back({Action::NoCarry});
        return;
    }

    const Side side = s.phase == Phase::StrikeBack ? other(s.active) : s.active;

    if (s.phase == Phase::Maneuver) {
        for (int i = 0; i < s.unit_count; ++i) {
            if (s.units[i].side != side) continue;
            const std::uint32_t mask = reachable(s, i);
            for (int h = 0; h < kBattleHexCount; ++h)
                if (mask & bit(h)) out.push_back({Action::Move, static_cast<std::int8_t>(i), static_cast<std::int8_t>(h)});
        }
        const bool room = count_alive(s, side) < kMaxLegion;
        if (side == Side::Attacker && s.summon_window && !s.summoned && room) {
            if (s.summon_angel) out.push_back({Action::Summon, -1, static_cast<std::int8_t>(Creature::Angel)});
            if (s.summon_archangel) out.push_back({Action::Summon, -1, static_cast<std::int8_t>(Creature::Archangel)});
        }
        if (side == Side::Defender && s.round == 4 && !s.reinforced && room) {
            for (int c = 0; c < kCreatureCount; ++c)
                if (reinforcements_now(s) & bit(c)) out.push_back({Action::Reinforce, -1, static_cast<std::int8_t>(c)});
        }
        out.push_back({Action::DoneManeuver});
        return;
    }

    // Strike phases. Every unit in contact must strike; rangestrikes are
    // optional and open only to the side that just maneuvered.
    bool must_strike = false;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (!u.alive || u.side != side || u.hex < 0 || u.struck) continue;
        const std::size_t before = out.size();
        for (int j = 0; j < s.unit_count; ++j)
            if (can_melee(s, u, s.units[j])) add_strikes(s, i, j, out);
        if (out.size() != before) {
            must_strike = true;
        } else if (s.phase == Phase::Strike) {
            for (int j = 0; j < s.unit_count; ++j)
                if (can_rangestrike(s, i, j))
                    out.push_back({Action::Strike, static_cast<std::int8_t>(i), static_cast<std::int8_t>(j),
                                   static_cast<std::uint8_t>(strike_dice(s, i, j)),
                                   static_cast<std::uint8_t>(strike_number(s, i, j))});
        }
    }
    if (!must_strike) out.push_back({Action::DoneStrikes});
}

double probability(const BattleState& s, const Action& a) {
    assert(s.pending == Pending::Roll && a.kind == Action::Hits);
    const double p = (7 - s.strike_number) / 6.0;
    const int n = s.dice, k = a.target;
    double result = 1;  // C(n, k) p^k (1-p)^(n-k)
    for (int i = 0; i < k; ++i) result *= p * (n - i) / (i + 1);
    for (int i = 0; i < n - k; ++i) result *= 1 - p;
    return result;
}

Action chance_outcome(const BattleState& s, double u) {
    assert(s.pending == Pending::Roll);
    Action a{Action::Hits, -1, 0};
    for (int n = 0; n < s.dice; ++n) {
        a.target = static_cast<std::int8_t>(n);
        u -= probability(s, a);
        if (u < 0) return a;
    }
    a.target = static_cast<std::int8_t>(s.dice);
    return a;
}

void apply(BattleState& s, const Action& a) {
    switch (a.kind) {
    case Action::Move: {
        Unit& u = s.units[a.unit];
        assert(reachable(s, a.unit) & bit(a.target));
        if (u.hex >= 0) s.occupant[u.hex] = -1;
        u.hex = a.target;
        s.occupant[a.target] = a.unit;
        u.moved = true;
        break;
    }
    case Action::Summon:
        s.arrival = static_cast<std::int8_t>(new_unit(s, Side::Attacker, static_cast<Creature>(a.target), 0));
        s.summoned = true;
        break;
    case Action::Reinforce:
        s.arrival = static_cast<std::int8_t>(new_unit(s, Side::Defender, static_cast<Creature>(a.target), 0));
        s.reinforced = true;
        break;
    case Action::DoneManeuver:
        // A summoned angel or reinforcement that was not brought on was
        // never summoned or mustered at all (it is always the newest unit).
        if (s.arrival >= 0 && s.units[s.arrival].hex < 0) {
            --s.unit_count;
            (s.active == Side::Attacker ? s.summoned : s.reinforced) = false;
        }
        s.arrival = -1;
        // Anything else still off the board by now is eliminated.
        for (int i = 0; i < s.unit_count; ++i) {
            Unit& u = s.units[i];
            if (u.alive && u.side == s.active && u.hex < 0) remove_unit(s, u);
        }
        s.summon_window = false;
        if (finish_if_decided(s)) break;
        for (int i = 0; i < s.unit_count; ++i) {
            Unit& u = s.units[i];
            u.struck = false;
            if (u.alive && u.hex >= 0 && s.map().terrain[u.hex] == HexTerrain::Drift && !native(ci(u), HexTerrain::Drift))
                wound(u, 1);
        }
        s.phase = Phase::Strike;
        break;
    case Action::Strike:
        s.units[a.unit].struck = true;
        s.striker = a.unit;
        s.target = a.target;
        s.dice = a.dice;
        s.strike_number = a.strike_number;
        s.ranged = !in_contact(s, a.unit, true);
        s.pending = Pending::Roll;
        break;
    case Action::Hits: {
        Unit& t = s.units[s.target];
        const int taken = std::min<int>(a.target, t.power - t.hits);
        wound(t, taken);
        s.excess = static_cast<std::uint8_t>(a.target - taken);
        const bool carry = s.excess > 0 && !s.ranged && carry_targets(s, s.striker, s.target, s.dice, s.strike_number);
        s.pending = carry ? Pending::Carry : Pending::None;
        break;
    }
    case Action::Carry: {
        Unit& v = s.units[a.target];
        const int taken = std::min<int>(s.excess, v.power - v.hits);
        wound(v, taken);
        s.excess = static_cast<std::uint8_t>(s.excess - taken);
        if (s.excess == 0 || !carry_targets(s, s.striker, s.target, s.dice, s.strike_number)) s.pending = Pending::None;
        break;
    }
    case Action::NoCarry:
        s.pending = Pending::None;
        break;
    case Action::DoneStrikes:
        if (s.phase == Phase::Strike) s.phase = Phase::StrikeBack;
        else end_strike_phase(s);
        break;
    }
}

BattleResult result(const BattleState& s) {
    BattleResult r{};
    r.time_loss = s.time_loss;
    r.attacker_titan_dead = titan_lost(s, Side::Attacker);
    r.defender_titan_dead = titan_lost(s, Side::Defender);
    r.attacker_eliminated = s.time_loss || eliminated(s, Side::Attacker);
    r.defender_eliminated = eliminated(s, Side::Defender);
    if (s.time_loss || r.attacker_eliminated == r.defender_eliminated) return r;
    // The winner scores the loser's dead. After a Titan's death its
    // surviving companions do not count (rulebook 19.3).
    const Side loser = r.attacker_eliminated ? Side::Attacker : Side::Defender;
    int points = 0;
    for (int i = 0; i < s.unit_count; ++i)
        if (s.units[i].side == loser && !s.units[i].alive) points += s.units[i].value();
    (loser == Side::Attacker ? r.defender_points : r.attacker_points) = points;
    return r;
}

}  // namespace bh
