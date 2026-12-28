#include "engine/game.h"

#include <algorithm>
#include <cassert>

namespace bh {
namespace {

using C = Creature;

constexpr std::size_t idx(C c) { return static_cast<std::size_t>(c); }
constexpr std::size_t idx(int i) { return static_cast<std::size_t>(i); }
const CreatureInfo& ci(int c) { return kCreatures[idx(c)]; }
const Land& land_of(const Legion& l) { return kLands[l.land]; }

bool has_lord(const Legion& l) { return l.count(C::Titan) || l.count(C::Angel) || l.count(C::Archangel); }

// --- legions come and go ------------------------------------------------------

int free_slot(const GameState& s) {
    for (int i = 0; i < kMaxLegions; ++i)
        if (s.legions[i].owner < 0) return i;
    return -1;
}

// The marker goes back to its owner; the creatures are the caller's business.
void free_legion(GameState& s, int i) {
    Legion& l = s.legions[i];
    ++s.players[l.owner].markers;
    l = Legion{};
}

// Dead creatures are gone for good, except lords and demi-lords, which go
// back to the caretaker. The Titan never does.
void bury(GameState& s, int creature, int n) {
    const CreatureInfo& c = ci(creature);
    if ((c.lord || c.demilord) && creature != static_cast<int>(C::Titan))
        s.stock[idx(creature)] = static_cast<std::uint8_t>(s.stock[idx(creature)] + n);
}

void destroy_legion(GameState& s, int i) {
    Legion& l = s.legions[i];
    if (l.count(C::Titan)) s.dying = static_cast<std::uint8_t>(s.dying | (1u << l.owner));
    for (int c = 0; c < kCreatureCount; ++c) bury(s, c, l.creatures[idx(c)]);
    free_legion(s, i);
}

// Where a player's legions and its enemies' stand, for moves_for.
struct Occupancy {
    LandMask enemy, own;
    std::uint8_t own_count[kLandCount] = {};
    Occupancy(const GameState& s, int player) {
        for (const Legion& l : s.legions) {
            if (l.owner < 0) continue;
            if (l.owner == player) own.set(idx(l.land)), ++own_count[idx(l.land)];
            else enemy.set(idx(l.land));
        }
    }
};

Moves moves_for(const GameState& s, int i, const Occupancy& o) {
    const Legion& l = s.legions[i];
    LandMask own = o.own;  // the other legions of the owner
    if (o.own_count[idx(l.land)] == 1) own.reset(idx(l.land));
    // No second legion into a land where one is already engaged.
    Moves m = legion_moves(l.land, s.roll, o.enemy & ~own, o.enemy & own);
    m.ends &= ~own;
    return m;
}

// `can[i]`: whether unmoved legion i has a normal move.
bool may_stop_moving(const GameState& s, const bool* can) {
    bool any_moved = false, any_can = false;
    for (int i = 0; i < kMaxLegions; ++i) {
        const Legion& l = s.legions[i];
        if (l.owner != s.mover) continue;
        any_moved |= l.moved;
        any_can = any_can || (!l.moved && can[i]);
    }
    if (!any_moved && any_can) return false;
    // Legions split this turn and still stacked: one of them must have left
    // if any of them can.
    for (int i = 0; i < kMaxLegions; ++i) {
        const Legion& l = s.legions[i];
        if (l.owner != s.mover || l.moved || legion_at(s, l.land, s.mover, i) < 0) continue;
        bool one_left = false;
        for (const Legion& o : s.legions) one_left |= o.owner == s.mover && o.moved && o.start_land == l.land;
        if (!one_left && can[i]) return false;
    }
    return true;
}

// Adds legion i's moves; whether it has a normal one.
bool add_moves(const GameState& s, int i, const Occupancy& occupancy, std::vector<GameAction>& out) {
    const Legion& l = s.legions[i];
    const auto li = static_cast<std::int8_t>(i);
    const Moves m = moves_for(s, i, occupancy);
    for (int d = 0; d < kLandCount; ++d) {
        const auto di = static_cast<std::int8_t>(d);
        if (m.ends[idx(d)]) out.push_back({GameAction::Move, li, di});
        if (!m.sides[idx(d)]) continue;
        for (std::uint8_t side = 0; side < 6; ++side)
            if (m.sides[idx(d)] & (1u << side)) out.push_back({GameAction::Move, li, di, side});
    }
    const bool normal = m.ends.any() || m.engagements.any();
    if (s.roll != 6 || s.teleport_used) return normal;
    const LandMask enemy = occupancy.enemy, own = occupancy.own;
    if (land_of(l).terrain == Terrain::Tower && has_lord(l)) {
        const LandMask reach = tower_teleport_reach(l.land) & ~enemy & ~own;
        for (int d = 0; d < kLandCount; ++d)
            if (reach[idx(d)]) out.push_back({GameAction::Move, li, static_cast<std::int8_t>(d), 0, true});
    }
    if (l.count(C::Titan) && s.players[l.owner].score >= 400) {
        for (int d = 0; d < kLandCount; ++d) {
            if (!enemy[idx(d)] || own[idx(d)]) continue;
            const bool tower = kLands[idx(d)].terrain == Terrain::Tower;
            for (std::uint8_t side : {std::uint8_t{1}, std::uint8_t{3}, std::uint8_t{5}})
                if (!tower || side == 3) out.push_back({GameAction::Move, li, static_cast<std::int8_t>(d), side, true});
        }
    }
    return normal;
}

// --- splitting ----------------------------------------------------------------

// Every way of taking `want` more creatures of type `c` or later from `left`.
void parts(const Counts& left, int c, int want, GameAction& a, const Counts& whole, std::vector<GameAction>& out) {
    if (want == 0) {
        // A split and its mirror image are the same split: keep one.
        Counts part{};
        for (int k = 0; k < a.part_size; ++k) ++part[idx(a.part[idx(k)])];
        Counts rest = whole;
        int rest_size = 0;
        for (int k = 0; k < kCreatureCount; ++k) rest_size += rest[idx(k)] = static_cast<std::uint8_t>(whole[idx(k)] - part[idx(k)]);
        if (a.part_size < rest_size || part >= rest) out.push_back(a);
        return;
    }
    for (; c < kCreatureCount; ++c) {
        if (!left[idx(c)]) continue;
        Counts next = left;
        --next[idx(c)];
        a.part[a.part_size++] = static_cast<C>(c);
        parts(next, c, want - 1, a, whole, out);
        --a.part_size;
    }
}

void add_splits(const GameState& s, int i, std::vector<GameAction>& out) {
    const Legion& l = s.legions[i];
    const int h = l.height();
    for (int size = 2; size <= h - 2 && 2 * size <= h; ++size) {
        GameAction a{GameAction::Split, static_cast<std::int8_t>(i)};
        parts(l.creatures, 0, size, a, l.creatures, out);
    }
}

// --- turn order ---------------------------------------------------------------

void start_turn(GameState& s, int player) {
    s.mover = static_cast<std::int8_t>(player);
    for (Legion& l : s.legions) {
        l.moved = l.mustered = l.teleported = false;
        l.start_land = l.land;
    }
    s.teleport_used = s.summoned = false;
    s.roll = 0;
    s.attacker = s.defender = s.victor = -1;
    s.stage = s.players[player].turns == 0 ? Stage::Roll : Stage::Split;  // no split on the first turn
}

void end_turn(GameState& s) {
    ++s.players[s.mover].turns;
    int next = s.mover;
    do next = (next + 1) % s.player_count;
    while (!s.players[next].alive);
    ++s.turn;
    start_turn(s, next);
}

bool engagement_pending(const GameState& s) {
    for (const Legion& l : s.legions)
        if (l.owner == s.mover && enemy_at(s, l.land, s.mover) >= 0) return true;
    return false;
}

// --- engagements --------------------------------------------------------------

std::uint32_t muster_choices(const GameState& s, int i) {
    const Legion& l = s.legions[i];
    if (l.mustered || l.height() >= kMaxLegion) return 0;
    return muster_options(l.creatures, land_of(l).terrain, s.stock);
}

// A legion of the mover's that could send an angel: not the one fighting,
// and not one with an engagement of its own still to resolve.
bool can_donate(const GameState& s, int i, C type, int attacker) {
    const Legion& l = s.legions[i];
    return l.owner == s.mover && i != attacker && l.count(type) > 0 && enemy_at(s, l.land, s.mover) < 0;
}
bool can_donate(const GameState& s, int i, C type) { return can_donate(s, i, type, s.attacker); }

bool any_donor(const GameState& s, C type, int attacker) {
    for (int i = 0; i < kMaxLegions; ++i)
        if (can_donate(s, i, type, attacker)) return true;
    return false;
}

void add_acquire_options(const GameState& s, std::vector<GameAction>& out) {
    if (s.victor < 0 || s.acquire_next > s.acquire_last || s.legions[s.victor].height() >= kMaxLegion) return;
    for (C c : {C::Angel, C::Archangel})
        if (s.stock[idx(c)] > 0 && (c == C::Angel || s.acquire_next % 5 == 0))
            out.push_back({GameAction::Acquire, s.victor, -1, static_cast<std::uint8_t>(c)});
}

void add_summon_options(const GameState& s, std::vector<GameAction>& out) {
    if (s.legions[s.victor].height() >= kMaxLegion) return;
    for (int i = 0; i < kMaxLegions; ++i)
        for (C c : {C::Angel, C::Archangel})
            if (can_donate(s, i, c)) out.push_back({GameAction::Summon, static_cast<std::int8_t>(i), -1, static_cast<std::uint8_t>(c)});
}

void add_musters(const GameState& s, int i, std::vector<GameAction>& out) {
    const std::uint32_t options = muster_choices(s, i);
    for (int c = 0; c < kCreatureCount; ++c)
        if (options & (1u << c)) out.push_back({GameAction::Muster, static_cast<std::int8_t>(i), -1, static_cast<std::uint8_t>(c)});
}

// A player whose Titan is gone loses everything: each remaining legion is
// worth half its value to whoever it is engaged with, otherwise to the
// slayer, who also takes the markers.
thread_local int g_half_points[kMaxPlayers] = {};

void eliminate(GameState& s, int defender_owner) {
    int half[kMaxPlayers] = {};
    for (int p = 0; p < s.player_count; ++p) {
        if (!(s.dying & (1u << p))) continue;
        int slayer = p == s.mover ? defender_owner : s.mover;
        if (slayer < 0 || (s.dying & (1u << slayer))) slayer = -1;
        for (int i = 0; i < kMaxLegions; ++i) {
            if (s.legions[i].owner != p) continue;
            const int foe = enemy_at(s, s.legions[i].land, p);
            const int receiver = foe >= 0 ? s.legions[foe].owner : slayer;
            if (receiver >= 0) half[receiver] += legion_value(s, i);
            destroy_legion(s, i);
        }
        if (slayer >= 0) s.players[slayer].markers = static_cast<std::uint8_t>(s.players[slayer].markers + s.players[p].markers);
        s.players[p].markers = 0;
        s.players[p].alive = false;
    }
    for (int p = 0; p < s.player_count; ++p)
        if (s.players[p].alive) s.players[p].score += half[p] / 2, g_half_points[p] += half[p] / 2;  // no angels for these (rulebook 19.4)
    s.dying = 0;
}

// The engagement is settled; whatever its winner is still entitled to
// comes next, then the next engagement or the mustering.
void advance(GameState& s) {
    std::vector<GameAction> options;
    while (s.victor >= 0 && s.acquire_next <= s.acquire_last) {
        add_acquire_options(s, options);
        if (!options.empty()) {
            s.stage = Stage::Acquire;
            return;
        }
        ++s.acquire_next;  // no room, or none left in the stacks
    }
    if (s.may_summon) {
        add_summon_options(s, options);
        if (!options.empty()) {
            s.stage = Stage::Summon;
            return;
        }
        s.may_summon = false;
    }
    if (s.may_reinforce) {
        if (muster_choices(s, s.victor)) {
            s.stage = Stage::Reinforce;
            return;
        }
        s.may_reinforce = false;
    }

    const int defender_owner = s.defender_owner;
    if (s.dying) eliminate(s, defender_owner);
    s.attacker = s.defender = s.victor = -1;
    int alive = 0, last = -1;
    for (int p = 0; p < s.player_count; ++p)
        if (s.players[p].alive) ++alive, last = p;
    if (alive <= 1) {
        s.stage = Stage::Over;
        s.winner = static_cast<std::int8_t>(alive == 1 ? last : -1);
    } else if (!s.players[s.mover].alive) {
        end_turn(s);
    } else {
        s.stage = engagement_pending(s) ? Stage::PickEngagement : Stage::Muster;
    }
}

// `victor` is a legion index or -1 (nobody left standing).
void settle(GameState& s, int victor, int points, bool may_summon, bool may_reinforce) {
    s.victor = static_cast<std::int8_t>(victor);
    s.acquire_next = 1, s.acquire_last = 0;
    if (victor >= 0) {
        PlayerState& p = s.players[s.legions[victor].owner];
        s.acquire_next = static_cast<std::int16_t>(p.score / 100 + 1);
        p.score += points;
        s.acquire_last = static_cast<std::int16_t>(p.score / 100);
    }
    s.may_summon = may_summon && victor >= 0 && !s.summoned;
    s.may_reinforce = may_reinforce && victor >= 0 && !(s.dying & (1u << s.mover));
    advance(s);
}

void start_battle_in(GameState& s) {
    s.battle = start_battle(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)));
    s.battle_units = s.battle.unit_count;
    s.donor = -1;
    s.stage = Stage::Battle;
}

void finish_battle(GameState& s) {
    const BattleResult r = result(s.battle);
    // Arrivals first: they are part of their legion now, alive or dead.
    for (int i = s.battle_units; i < s.battle.unit_count; ++i) {
        const Unit& u = s.battle.units[i];
        if (u.side == Side::Attacker) {
            --s.legions[s.donor].creatures[idx(u.type)];
            if (s.legions[s.donor].height() == 0) free_legion(s, s.donor);
            ++s.legions[s.attacker].creatures[idx(u.type)];
            s.summoned = true;
        } else {
            --s.stock[idx(u.type)];
            ++s.legions[s.defender].creatures[idx(u.type)];
            s.legions[s.defender].mustered = true;
        }
    }
    Counts left[2] = {};
    for (int i = 0; i < s.battle.unit_count; ++i)
        if (s.battle.units[i].alive) ++left[static_cast<int>(s.battle.units[i].side)][idx(s.battle.units[i].type)];
    const int legion[2] = {s.attacker, s.defender};
    const bool gone[2] = {r.attacker_eliminated, r.defender_eliminated};
    for (int side = 0; side < 2; ++side) {
        if (gone[side]) {
            destroy_legion(s, legion[side]);
            continue;
        }
        Legion& l = s.legions[legion[side]];
        for (int c = 0; c < kCreatureCount; ++c) bury(s, c, l.creatures[idx(c)] - left[side][idx(c)]);
        l.creatures = left[side];
    }
    const int victor = gone[0] == gone[1] ? -1 : gone[0] ? s.defender : s.attacker;
    settle(s, victor, gone[0] ? r.defender_points : r.attacker_points, victor == s.attacker, victor == s.defender);
}

}  // namespace

void end_battle(GameState& s, bool time_loss) {
    s.battle.phase = Phase::Over;
    s.battle.time_loss = time_loss;
    finish_battle(s);
}

// --- queries --------------------------------------------------------------------

BattleSetup battle_setup(const GameState& s, int attacker, int defender, EntrySide side) {
    const Legion& a = s.legions[attacker];
    const Legion& d = s.legions[defender];
    BattleSetup setup;
    setup.terrain = land_of(d).terrain;
    setup.attacker_side = side;
    for (int c = 0; c < kCreatureCount; ++c) {
        setup.attacker.insert(setup.attacker.end(), a.creatures[idx(c)], static_cast<C>(c));
        setup.defender.insert(setup.defender.end(), d.creatures[idx(c)], static_cast<C>(c));
    }
    setup.attacker_score = s.players[a.owner].score;
    setup.defender_score = s.players[d.owner].score;
    setup.summon_angel = !s.summoned && any_donor(s, C::Angel, attacker);
    setup.summon_archangel = !s.summoned && any_donor(s, C::Archangel, attacker);
    // Not muster_choices: a legion seven high now may have room by round 4,
    // and the battle itself asks for room among the living.
    setup.reinforcements = d.mustered ? 0 : muster_options(d.creatures, land_of(d).terrain, s.stock);
    return setup;
}

int titan_power_of(const GameState& s, int player) { return titan_power(s.players[player].score); }

int legion_value(const GameState& s, int i) {
    const Legion& l = s.legions[i];
    int total = 0;
    for (int c = 0; c < kCreatureCount; ++c) {
        const int power = c == static_cast<int>(C::Titan) ? titan_power_of(s, l.owner) : ci(c).power;
        total += l.creatures[idx(c)] * power * ci(c).skill;
    }
    return total;
}

int legion_at(const GameState& s, int land, int player, int except) {
    for (int i = 0; i < kMaxLegions; ++i)
        if (i != except && s.legions[i].owner == player && s.legions[i].land == land) return i;
    return -1;
}

int enemy_at(const GameState& s, int land, int player) {
    for (int i = 0; i < kMaxLegions; ++i)
        if (s.legions[i].owner >= 0 && s.legions[i].owner != player && s.legions[i].land == land) return i;
    return -1;
}

// --- state machine ----------------------------------------------------------------

GameState new_game(const std::vector<int>& towers) {
    assert(towers.size() >= 2 && towers.size() <= kMaxPlayers);
    GameState s{};
    for (Legion& l : s.legions) l = Legion{};
    std::vector<int> order = towers;
    std::sort(order.rbegin(), order.rend());
    s.player_count = static_cast<std::uint8_t>(order.size());
    s.stock = full_stock();
    for (std::size_t p = 0; p < order.size(); ++p) {
        assert(find_land(order[p]) >= 0 && kLands[idx(find_land(order[p]))].terrain == Terrain::Tower);
        s.players[p] = {0, static_cast<std::uint8_t>(find_land(order[p])), kMarkersEach, 0, true, false};
    }
    s.stage = Stage::Setup;
    s.mover = 0;
    s.winner = -1;
    s.attacker = s.defender = s.victor = s.donor = -1;
    return s;
}

int to_act(const GameState& s) {
    switch (s.stage) {
    case Stage::Over: return kNobody;
    case Stage::Roll: return kChance;
    case Stage::Flee:
    case Stage::DefenderConcede:
    case Stage::Reinforce: return s.defender_owner;
    case Stage::Acquire: return s.legions[s.victor].owner;
    case Stage::Battle:
        switch (to_act(s.battle)) {
        case Actor::Attacker: return s.mover;
        case Actor::Defender: return s.defender_owner;
        default: return kChance;
        }
    default: return s.mover;
    }
}

void legal_actions(const GameState& s, std::vector<GameAction>& out) {
    out.clear();
    switch (s.stage) {
    case Stage::Over: break;
    case Stage::Setup:
        // Three of the six starting creatures go with the Titan.
        for (int c = 0; c <= 2; ++c)
            for (int g = 0; g <= 2 && c + g <= 3; ++g) {
                const int o = 3 - c - g;
                if (o > 2) continue;
                GameAction a{GameAction::InitialSplit};
                for (int k = 0; k < c; ++k) a.part[a.part_size++] = C::Centaur;
                for (int k = 0; k < g; ++k) a.part[a.part_size++] = C::Gargoyle;
                for (int k = 0; k < o; ++k) a.part[a.part_size++] = C::Ogre;
                out.push_back(a);
            }
        break;
    case Stage::Split:
        if (s.players[s.mover].markers > 0 && free_slot(s) >= 0)
            for (int i = 0; i < kMaxLegions; ++i)
                if (s.legions[i].owner == s.mover) add_splits(s, i, out);
        out.push_back({GameAction::DoneSplitting});
        break;
    case Stage::Roll:
        for (std::uint8_t r = 1; r <= 6; ++r) out.push_back({GameAction::Roll, -1, -1, r});
        break;
    case Stage::Move: {
        bool any_moved = false, can[kMaxLegions] = {};
        const Occupancy occupancy(s, s.mover);
        for (int i = 0; i < kMaxLegions; ++i) {
            const Legion& l = s.legions[i];
            if (l.owner != s.mover) continue;
            any_moved |= l.moved;
            if (!l.moved) can[i] = add_moves(s, i, occupancy, out);
        }
        const PlayerState& p = s.players[s.mover];
        if (p.turns == 0 && !p.mulligan_used && !any_moved) out.push_back({GameAction::Mulligan});
        if (may_stop_moving(s, can)) out.push_back({GameAction::DoneMoving});
        break;
    }
    case Stage::PickEngagement:
        for (int i = 0; i < kMaxLegions; ++i) {
            const Legion& l = s.legions[i];
            if (l.owner == s.mover && enemy_at(s, l.land, s.mover) >= 0)
                out.push_back({GameAction::Engage, -1, static_cast<std::int8_t>(l.land)});
        }
        break;
    case Stage::Flee:
        out.push_back({GameAction::Flee});
        out.push_back({GameAction::Fight});
        break;
    case Stage::AttackerConcede:
    case Stage::DefenderConcede:
        out.push_back({GameAction::Fight});
        out.push_back({GameAction::Concede});
        break;
    case Stage::Battle: {
        std::vector<Action> actions;
        legal_actions(s.battle, actions);
        for (const Action& b : actions) {
            GameAction a{GameAction::Battle};
            a.battle = b;
            if (b.kind != Action::Summon) {
                out.push_back(a);
                continue;
            }
            for (int i = 0; i < kMaxLegions; ++i)
                if (can_donate(s, i, static_cast<C>(b.target))) {
                    a.legion = static_cast<std::int8_t>(i);
                    out.push_back(a);
                }
        }
        break;
    }
    case Stage::Acquire:
        add_acquire_options(s, out);
        out.push_back({GameAction::Decline});
        break;
    case Stage::Summon:
        add_summon_options(s, out);
        out.push_back({GameAction::Decline});
        break;
    case Stage::Reinforce:
        add_musters(s, s.victor, out);
        out.push_back({GameAction::Decline});
        break;
    case Stage::Muster:
        for (int i = 0; i < kMaxLegions; ++i)
            if (s.legions[i].owner == s.mover && s.legions[i].moved) add_musters(s, i, out);
        out.push_back({GameAction::DoneMustering});
        break;
    }
}

double probability(const GameState& s, const GameAction& a) {
    return s.stage == Stage::Roll ? 1.0 / 6 : probability(s.battle, a.battle);
}

int* elimination_half_points() { return g_half_points; }

void apply(GameState& s, const GameAction& a) {
    switch (a.kind) {
    case GameAction::InitialSplit: {
        PlayerState& p = s.players[s.mover];
        Legion with_titan{}, with_angel{};
        with_titan.owner = with_angel.owner = s.mover;
        with_titan.land = with_angel.land = with_titan.start_land = with_angel.start_land = p.tower;
        with_titan.creatures[idx(C::Titan)] = with_angel.creatures[idx(C::Angel)] = 1;
        with_angel.creatures[idx(C::Centaur)] = with_angel.creatures[idx(C::Gargoyle)] = with_angel.creatures[idx(C::Ogre)] = 2;
        for (int k = 0; k < a.part_size; ++k) {
            ++with_titan.creatures[idx(a.part[idx(k)])];
            --with_angel.creatures[idx(a.part[idx(k)])];
        }
        for (C c : {C::Titan, C::Angel, C::Centaur, C::Centaur, C::Gargoyle, C::Gargoyle, C::Ogre, C::Ogre}) --s.stock[idx(c)];
        s.legions[free_slot(s)] = with_titan;
        s.legions[free_slot(s)] = with_angel;
        p.markers = static_cast<std::uint8_t>(p.markers - 2);
        if (++s.mover == s.player_count) {
            s.turn = 1;
            start_turn(s, 0);
        }
        break;
    }
    case GameAction::Split: {
        Legion& from = s.legions[a.legion];
        Legion part{};
        part.owner = from.owner;
        part.land = from.land;
        part.start_land = from.start_land;
        for (int k = 0; k < a.part_size; ++k) {
            ++part.creatures[idx(a.part[idx(k)])];
            --from.creatures[idx(a.part[idx(k)])];
        }
        s.legions[free_slot(s)] = part;
        --s.players[s.mover].markers;
        break;
    }
    case GameAction::DoneSplitting: s.stage = Stage::Roll; break;
    case GameAction::Roll:
        s.roll = a.value;
        s.stage = Stage::Move;
        break;
    case GameAction::Mulligan:
        s.players[s.mover].mulligan_used = true;
        s.stage = Stage::Roll;
        break;
    case GameAction::Move: {
        Legion& l = s.legions[a.legion];
        l.land = static_cast<std::uint8_t>(a.land);
        l.entry_side = a.value;
        l.moved = true;
        l.teleported = a.teleport;
        s.teleport_used |= a.teleport;
        break;
    }
    case GameAction::DoneMoving:
        // Split legions that never separated are one legion again.
        for (int i = 0; i < kMaxLegions; ++i) {
            if (s.legions[i].owner != s.mover) continue;
            for (int j; (j = legion_at(s, s.legions[i].land, s.mover, i)) >= 0;) {
                for (int c = 0; c < kCreatureCount; ++c)
                    s.legions[i].creatures[idx(c)] = static_cast<std::uint8_t>(s.legions[i].creatures[idx(c)] + s.legions[j].creatures[idx(c)]);
                free_legion(s, j);
            }
        }
        s.stage = engagement_pending(s) ? Stage::PickEngagement : Stage::Muster;
        break;
    case GameAction::Engage:
        s.attacker = static_cast<std::int8_t>(legion_at(s, a.land, s.mover));
        s.defender = static_cast<std::int8_t>(enemy_at(s, a.land, s.mover));
        s.defender_owner = s.legions[s.defender].owner;
        s.stage = has_lord(s.legions[s.defender]) ? Stage::AttackerConcede : Stage::Flee;
        break;
    case GameAction::Flee: {
        const int points = legion_value(s, s.defender) / 2;
        destroy_legion(s, s.defender);
        settle(s, s.attacker, points, false, false);
        break;
    }
    case GameAction::Fight:
        if (s.stage == Stage::Flee) s.stage = Stage::AttackerConcede;
        else if (s.stage == Stage::AttackerConcede) s.stage = Stage::DefenderConcede;
        else start_battle_in(s);
        break;
    case GameAction::Concede: {
        const bool by_attacker = s.stage == Stage::AttackerConcede;
        const int loser = by_attacker ? s.attacker : s.defender;
        const int points = legion_value(s, loser);
        destroy_legion(s, loser);
        // Rule 14.2: an attacker that concedes before placing its creatures leaves the defender no reinforcement, and this
        // concession is always before (there is none once the battle is on).
        settle(s, by_attacker ? s.defender : s.attacker, points, !by_attacker, false);
        break;
    }
    case GameAction::Battle:
        if (a.battle.kind == Action::Summon) s.donor = a.legion;
        apply(s.battle, a.battle);
        if (s.battle.phase == Phase::Over) finish_battle(s);
        break;
    case GameAction::Acquire:
        --s.stock[a.value];
        ++s.legions[s.victor].creatures[a.value];
        ++s.acquire_next;
        advance(s);
        break;
    case GameAction::Summon:
        --s.legions[a.legion].creatures[a.value];
        if (s.legions[a.legion].height() == 0) free_legion(s, a.legion);
        ++s.legions[s.victor].creatures[a.value];
        s.summoned = true;
        s.may_summon = false;
        advance(s);
        break;
    case GameAction::Muster:
        --s.stock[a.value];
        ++s.legions[a.legion].creatures[a.value];
        s.legions[a.legion].mustered = true;
        if (s.stage == Stage::Reinforce) {
            s.may_reinforce = false;
            advance(s);
        }
        break;
    case GameAction::Decline:
        if (s.stage == Stage::Acquire) ++s.acquire_next;
        else if (s.stage == Stage::Summon) s.may_summon = false;
        else s.may_reinforce = false;
        advance(s);
        break;
    case GameAction::DoneMustering: end_turn(s); break;
    }
}

}  // namespace bh
