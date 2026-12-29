#include "engine/masterboard.h"

#include <vector>

namespace bh {
namespace {

const Land& land(int i) { return kLands[static_cast<std::size_t>(i)]; }

// Every path a roll can take from a land, worked out once: the lands in order and, for each, the side of its
// battleland an attacker arriving that way comes in on. A path that runs out of arrows early is kept as far as it goes.
struct Path {
    std::uint8_t n = 0, land[6], side[6];
};
using Paths = std::array<std::array<std::vector<Path>, 7>, kLandCount>;

// `came_from` is the land just left (-1 on the first step).
void trace(int at, int came_from, int steps, Path p, std::vector<Path>& out) {
    const Land& l = land(at);
    bool has_block = false, led_on = false;
    for (Gate g : l.exit) has_block |= g == Gate::Block;
    for (std::size_t k = 0; k < 6; ++k) {
        const Gate g = l.exit[k];
        if (g == Gate::None) continue;
        if (came_from < 0) {
            // First step: a Block is compulsory; otherwise any sign will do.
            if (has_block && g != Gate::Block) continue;
        } else {
            // Passing through: only arrows lead on, and never back.
            if (g != Gate::Arrow && g != Gate::Arrows) continue;
            if (l.neighbor[k] == came_from) continue;
        }
        const int next = l.neighbor[k];
        Path q = p;
        q.land[q.n] = static_cast<std::uint8_t>(next);
        // The battleland is oriented by the side the land's label is on.
        q.side[q.n++] = static_cast<std::uint8_t>(
            land(next).terrain == Terrain::Tower ? 3 : (6 + static_cast<int>(k + 3) % 6 - land(next).label_side) % 6);
        led_on = true;
        if (steps == 1) out.push_back(q);
        else trace(next, at, steps - 1, q, out);
    }
    if (!led_on && p.n > 0) out.push_back(p);
}

const std::vector<Path>& paths(int from, int roll) {
    static const Paths all = [] {
        Paths a;
        for (int f = 0; f < kLandCount; ++f)
            for (int r = 1; r <= 6; ++r) trace(f, -1, r, {}, a[static_cast<std::size_t>(f)][static_cast<std::size_t>(r)]);
        return a;
    }();
    return all[static_cast<std::size_t>(from)][static_cast<std::size_t>(roll)];
}

}  // namespace

LandMask lands_entered(int from, int roll, const LandMask& enemy) {
    LandMask out;
    for (const Path& p : paths(from, roll))
        for (int i = 0; i < p.n; ++i) {
            out.set(p.land[i]);
            if (enemy[p.land[i]]) break;
        }
    return out;
}

int find_land(int label) {
    for (int i = 0; i < kLandCount; ++i)
        if (land(i).label == label) return i;
    return -1;
}

Moves legion_moves(int from, int roll, const LandMask& enemy, const LandMask& closed) {
    Moves out;
    for (const Path& p : paths(from, roll))
        for (int i = 0; i < p.n; ++i) {
            const std::size_t n = p.land[i];
            if (closed[n]) break;
            if (enemy[n]) {
                out.engagements.set(n);
                out.sides[n] = static_cast<std::uint8_t>(out.sides[n] | (1u << p.side[i]));
                break;
            }
            if (i + 1 == roll) out.ends.set(n);
        }
    return out;
}

void normal_moves(int from, int roll, const LandMask& enemy, LandMask& ends, LandMask& engagements) {
    const Moves m = legion_moves(from, roll, enemy, {});
    ends = m.ends;
    engagements = m.engagements;
}

LandMask tower_teleport_reach(int tower) {
    LandMask seen, frontier;
    seen.set(static_cast<std::size_t>(tower));
    frontier = seen;
    for (int step = 0; step < 6; ++step) {
        LandMask next;
        for (int i = 0; i < kLandCount; ++i) {
            if (!frontier[static_cast<std::size_t>(i)]) continue;
            for (int n : land(i).neighbor)
                if (n >= 0 && !seen[static_cast<std::size_t>(n)]) next.set(static_cast<std::size_t>(n));
        }
        seen |= next;
        frontier = next;
    }
    for (int i = 0; i < kLandCount; ++i)
        if (land(i).terrain == Terrain::Tower) seen.set(static_cast<std::size_t>(i));
    seen.reset(static_cast<std::size_t>(tower));
    return seen;
}

std::uint32_t muster_options(const Counts& legion, Terrain terrain, const Counts& stock) {
    const auto has = [&](Creature c) { return legion[static_cast<std::size_t>(c)]; };
    const auto bit = [](Creature c) { return 1u << static_cast<unsigned>(c); };
    std::uint32_t options = 0;

    if (terrain == Terrain::Tower) {
        options = bit(Creature::Centaur) | bit(Creature::Gargoyle) | bit(Creature::Ogre);
        if (has(Creature::Titan) || has(Creature::Warlock)) options |= bit(Creature::Warlock);
        bool three_alike = false;
        for (int c = 0; c < kCreatureCount; ++c)
            three_alike |= legion[static_cast<std::size_t>(c)] >= 3 && !kCreatures[static_cast<std::size_t>(c)].lord;
        if (three_alike || has(Creature::Guardian)) options |= bit(Creature::Guardian);
    } else {
        const MusterTree& tree = kMusterTrees[static_cast<std::size_t>(terrain)];
        bool holds_this_or_higher = false;
        for (int i = tree.size - 1; i >= 0; --i) {
            const Creature c = tree.step[i].creature;
            holds_this_or_higher |= has(c) > 0;  // like or lesser: one is enough
            const bool up = i > 0 && has(tree.step[i - 1].creature) >= tree.step[i].needed;
            if (holds_this_or_higher || up) options |= bit(c);
        }
    }
    for (int c = 0; c < kCreatureCount; ++c)
        if (stock[static_cast<std::size_t>(c)] == 0) options &= ~(1u << static_cast<unsigned>(c));
    return options;
}

Counts full_stock() {
    Counts stock{};
    for (std::size_t c = 0; c < stock.size(); ++c) stock[c] = kCreatures[c].count;
    return stock;
}

}  // namespace bh
