#include "ai/formations.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace bh {
namespace {

constexpr int kFar = 99;
constexpr int kBeam = 48;
constexpr double kArrivalWeight = 2.0;  // points a round of the enemy's approach is worth
constexpr double kUnreachable = 30.0;   // a formation no enemy can strike at all

std::uint32_t bit(int i) { return 1u << static_cast<unsigned>(i); }

// The battle with nobody on the field, to stand single creatures on.
BattleState cleared(const BattleState& s) {
    BattleState p = s;
    for (int i = 0; i < p.unit_count; ++i) p.units[i].hex = kOffboard, p.units[i].moved = false;
    std::fill(std::begin(p.occupant), std::end(p.occupant), std::int8_t{-1});
    p.pending = Pending::None;
    return p;
}

void stand(BattleState& p, int unit, int hex) {
    if (p.units[unit].hex >= 0) p.occupant[p.units[unit].hex] = -1;
    p.units[unit].hex = static_cast<std::int8_t>(hex);
    if (hex >= 0) p.occupant[hex] = static_cast<std::int8_t>(unit);
}

struct Analysis {
    const BattleState& s;
    Side me;
    std::vector<int> mine, foes;
    // For each foe: the rounds it needs to reach each hex over an empty field (kFar: never).
    std::array<std::array<std::int8_t, kBattleHexCount>, kMaxUnits> rounds{};
    // Expected points of damage in one strike: [foe][its hex][my unit][its hex], and the other way.
    std::vector<float> dealt_, taken_;
    BattleState probe;

    Analysis(const BattleState& state, Side side) : s(state), me(side), probe(cleared(state)) {
        for (int i = 0; i < s.unit_count; ++i)
            if (s.units[i].alive && !s.units[i].slain()) (s.units[i].side == me ? mine : foes).push_back(i);
        dealt_.assign(static_cast<std::size_t>(kMaxUnits) * kBattleHexCount * kMaxUnits * kBattleHexCount, -1.0f);
        taken_ = dealt_;
        for (int j : foes) approach(j);
    }

    void approach(int j) {
        auto& r = rounds[static_cast<std::size_t>(j)];
        r.fill(static_cast<std::int8_t>(kFar));
        BattleState p = probe;
        std::vector<int> frontier{s.units[j].hex};
        if (s.units[j].hex >= 0) r[static_cast<std::size_t>(s.units[j].hex)] = 0;
        for (int round = 1; round <= 7 && !frontier.empty(); ++round) {
            std::vector<int> next;
            for (int from : frontier) {
                stand(p, j, from);
                const std::uint32_t mask = reachable(p, j);
                for (int h = 0; h < kBattleHexCount; ++h)
                    if (mask & bit(h) && r[static_cast<std::size_t>(h)] == kFar) r[static_cast<std::size_t>(h)] = static_cast<std::int8_t>(round), next.push_back(h);
            }
            frontier = next;
        }
    }

    static std::size_t at(int a, int ha, int b, int hb) {
        return ((static_cast<std::size_t>(a) * kBattleHexCount + static_cast<std::size_t>(ha)) * kMaxUnits + static_cast<std::size_t>(b)) * kBattleHexCount + static_cast<std::size_t>(hb);
    }
    // What `striker` on `from` does to `target` on `to` in one strike, in points (hits x the target's skill).
    float blow(std::vector<float>& memo, int striker, int from, int target, int to) {
        float& v = memo[at(striker, from, target, to)];
        if (v >= 0) return v;
        stand(probe, striker, from);
        stand(probe, target, to);
        const int dice = strike_dice(probe, striker, target);
        const int number = strike_number(probe, striker, target);
        const Unit& t = probe.units[target];
        v = static_cast<float>(std::min<double>(dice * (7 - number) / 6.0, t.power - t.hits) * info(t.type).skill);
        stand(probe, striker, kOffboard);
        stand(probe, target, kOffboard);
        return v;
    }
    float dealt(int foe, int from, int unit, int to) { return blow(dealt_, foe, from, unit, to); }
    float taken(int unit, int from, int foe, int to) { return blow(taken_, unit, from, foe, to); }

    // Judges the units standing on these hexes (parallel lists; a partial formation will do).
    Formation judge(const std::vector<int>& units, const std::vector<int>& hexes) {
        Formation f;
        f.units = units, f.hexes = hexes;
        std::uint32_t held = 0, around = 0;
        for (int h : hexes) held |= bit(h);
        for (int h : hexes) around |= contact_hexes(s, h);
        around &= ~held;
        // Every way an enemy could come to strike: (foe, slot), with what it deals and what it takes there.
        struct Way {
            int foe, slot;
            double deals, takes;
        };
        std::vector<Way> ways;
        for (int h = 0; h < kBattleHexCount; ++h) {
            if (!(around & bit(h))) continue;
            bool open = false;
            for (int j : foes) {
                if (rounds[static_cast<std::size_t>(j)][static_cast<std::size_t>(h)] == kFar) continue;
                open = true;
                Way w{j, h, 0, 0};
                for (std::size_t k = 0; k < hexes.size(); ++k) {
                    if (!(contact_hexes(s, hexes[k]) & bit(h))) continue;
                    w.deals = std::max<double>(w.deals, dealt(j, h, units[k], hexes[k]));
                    w.takes += taken(units[k], hexes[k], j, h);
                }
                ways.push_back(w);
            }
            if (open) f.slots.push_back(h);
        }
        if (ways.empty()) {
            f.score = kUnreachable;
            return f;
        }
        // The enemy fills the slots, each creature where it does best, one to a slot.
        std::sort(ways.begin(), ways.end(), [](const Way& a, const Way& b) { return a.deals - a.takes > b.deals - b.takes; });
        std::uint32_t slot_used = 0, foe_used = 0;
        std::vector<Way> placed;
        for (const Way& w : ways) {
            if (slot_used & bit(w.slot) || foe_used & bit(w.foe)) continue;
            slot_used |= bit(w.slot), foe_used |= bit(w.foe);
            placed.push_back(w);
        }
        double deals = 0, takes = 0, arrival = 0;
        for (const Way& w : placed) deals += w.deals, arrival += rounds[static_cast<std::size_t>(w.foe)][static_cast<std::size_t>(w.slot)];
        // Each of the side's creatures strikes once: the enemy next to it that it hurts most.
        for (std::size_t k = 0; k < hexes.size(); ++k) {
            double best = 0;
            for (const Way& w : placed)
                if (contact_hexes(s, hexes[k]) & bit(w.slot)) best = std::max<double>(best, taken(units[k], hexes[k], w.foe, w.slot));
            takes += best;
        }
        f.engaged = static_cast<int>(placed.size());
        f.exchange = takes - deals;
        f.arrival = arrival / static_cast<double>(placed.size());
        f.score = f.exchange + kArrivalWeight * f.arrival;
        return f;
    }
};

}  // namespace

std::vector<Formation> defensive_formations(const BattleState& s, Side side, int count) {
    Analysis a(s, side);
    if (a.mine.empty() || a.foes.empty()) return {};
    // The strongest are placed first: the ground is chosen around them.
    std::stable_sort(a.mine.begin(), a.mine.end(), [&](int x, int y) { return s.units[x].value() > s.units[y].value(); });
    std::vector<Formation> beam(1);
    for (int u : a.mine) {
        std::uint32_t reach = reachable(s, u);
        if (s.units[u].hex >= 0) reach |= bit(s.units[u].hex);
        std::vector<Formation> next;
        for (const Formation& f : beam) {
            std::uint32_t used = 0;
            for (int h : f.hexes) used |= bit(h);
            // (A hex another creature stands on is not in reach, so nobody takes the place of one
            // that moves away; whether the moves can be made in some order is for the planner to try.)
            for (int h = 0; h < kBattleHexCount; ++h) {
                if (!(reach & bit(h)) || used & bit(h)) continue;
                std::vector<int> units = f.units, hexes = f.hexes;
                units.push_back(u), hexes.push_back(h);
                next.push_back(a.judge(units, hexes));
            }
        }
        if (next.empty()) return {};
        std::stable_sort(next.begin(), next.end(), [](const Formation& x, const Formation& y) { return x.score > y.score; });
        if (next.size() > kBeam) next.resize(kBeam);
        beam = std::move(next);
    }
    // One of each set of hexes: who stands where within it has been settled by the score.
    std::vector<Formation> out;
    std::vector<std::uint32_t> seen;
    for (const Formation& f : beam) {
        std::uint32_t held = 0;
        for (int h : f.hexes) held |= bit(h);
        if (std::find(seen.begin(), seen.end(), held) != seen.end()) continue;
        seen.push_back(held);
        out.push_back(f);
        if (static_cast<int>(out.size()) == count) break;
    }
    return out;
}

Formation standing_formation(const BattleState& s, Side side) {
    Analysis a(s, side);
    std::vector<int> units, hexes;
    for (int i : a.mine)
        if (s.units[i].hex >= 0) units.push_back(i), hexes.push_back(s.units[i].hex);
    if (units.empty() || a.foes.empty()) return {};
    return a.judge(units, hexes);
}

}  // namespace bh
