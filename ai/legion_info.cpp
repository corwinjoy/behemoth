#include "ai/legion_info.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace bh {

namespace {

using C = Creature;
constexpr std::size_t at(int i) { return static_cast<std::size_t>(i); }

bool is_lord(int c) { return kCreatures[at(c)].lord; }

}  // namespace

std::pair<int, int> shown_to_muster(const Legion& l, Terrain terrain, int creature) {
    const auto has = [&](C c) { return l.count(c); };
    if (terrain == Terrain::Tower) {
        if (creature == static_cast<int>(C::Warlock)) return {static_cast<int>(has(C::Warlock) ? C::Warlock : C::Titan), 1};
        if (creature == static_cast<int>(C::Guardian)) {
            if (has(C::Guardian)) return {creature, 1};
            for (int c = 0; c < kCreatureCount; ++c)
                if (l.creatures[at(c)] >= 3 && !kCreatures[at(c)].lord) return {c, 3};
        }
        return {-1, 0};
    }
    const MusterTree& tree = kMusterTrees[static_cast<std::size_t>(terrain)];
    int step = 0;
    while (step < tree.size && static_cast<int>(tree.step[step].creature) != creature) ++step;
    for (int i = step; i < tree.size; ++i)
        if (has(tree.step[i].creature)) return {static_cast<int>(tree.step[i].creature), 1};
    if (step > 0 && step < tree.size) return {static_cast<int>(tree.step[step - 1].creature), tree.step[step].needed};
    return {-1, 0};
}

namespace {

// The part of `parent` a sensible player splits off, `k` creatures (k up to
// 3): the least valuable, a matched pair before a broken one, never a lord.
// False if there is no such part.
bool sensible_part(const Counts& parent, int k, Counts& part) {
    if (k < 1 || k > 3) return false;
    const auto value = [](int c) {
        const CreatureInfo& x = kCreatures[at(c)];
        return x.power * x.skill * (1 + (x.flies ? 0.25 : 0) + (x.rangestrikes ? 0.25 : 0));
    };
    double best = -1e300;
    bool found = false;
    Counts take{};
    // Every multiset of k non-lords the parent holds, by recursion over creatures.
    const auto search = [&](auto& self, int c, int left) -> void {
        if (left == 0) {
            double score = 0;
            bool pair = false;
            for (int d = 0; d < kCreatureCount; ++d) {
                score -= take[at(d)] * value(d);
                pair |= take[at(d)] >= 2;
                if (take[at(d)] == 1 && parent[at(d)] == 2) score -= 10;  // breaks up a pair
            }
            if (pair) score += 20;
            if (score > best) best = score, part = take, found = true;
            return;
        }
        if (c >= kCreatureCount) return;
        const int most = is_lord(c) ? 0 : std::min<int>(parent[at(c)], left);
        for (int n = most; n >= 0; --n) {
            take[at(c)] = static_cast<std::uint8_t>(n);
            self(self, c + 1, left - n);
        }
        take[at(c)] = 0;
    };
    search(search, 0, k);
    return found;
}

}  // namespace

bool LegionTracker::exact(int legion) const { return least_[at(legion)] == most_[at(legion)]; }

void LegionTracker::reveal(const GameState& s, int legion) {
    const Legion& l = s.legions[legion];
    // The pooled total counts what the legion holds; take that out.
    if (pooled_[at(legion)]) {
        for (int c = 0; c < kCreatureCount; ++c) total_[at(l.owner)][at(c)] -= l.creatures[at(c)];
        pooled_[at(legion)] = false;
    }
    least_[at(legion)] = most_[at(legion)] = l.creatures;
    guess_[at(legion)] = l.creatures, guessed_[at(legion)] = true;
}

void LegionTracker::change(int legion, int owner, int creature, int by) {
    std::uint8_t& lo = least_[at(legion)][at(creature)];
    std::uint8_t& hi = most_[at(legion)][at(creature)];
    lo = static_cast<std::uint8_t>(std::max(0, lo + by));
    hi = static_cast<std::uint8_t>(std::max(0, hi + by));
    if (pooled_[at(legion)]) total_[at(owner)][at(creature)] += by;
    if (guessed_[at(legion)]) {
        const int g = guess_[at(legion)][at(creature)] + by;
        if (g < 0) guessed_[at(legion)] = false;
        else guess_[at(legion)][at(creature)] = static_cast<std::uint8_t>(g);
    }
}

void LegionTracker::tighten(const GameState& s) {
    for (int round = 0; round < 3; ++round) {
        // A legion holds exactly its height.
        for (int i = 0; i < kMaxLegions; ++i) {
            const Legion& l = s.legions[i];
            if (l.owner < 0) continue;
            const int h = l.height();
            int lo = 0, hi = 0;
            for (int c = 0; c < kCreatureCount; ++c) lo += least_[at(i)][at(c)], hi += most_[at(i)][at(c)];
            for (int c = 0; c < kCreatureCount; ++c) {
                const int a = least_[at(i)][at(c)], b = most_[at(i)][at(c)];
                least_[at(i)][at(c)] = static_cast<std::uint8_t>(std::max(a, std::min(b, h - (hi - b))));
                most_[at(i)][at(c)] = static_cast<std::uint8_t>(std::max(a, std::min(b, h - (lo - a))));
            }
        }
        // A player has one Titan, whatever else is known of its total: no legion holds two (two
        // parts that might each have had it, joined again), and once it is seen, no other holds it.
        for (int p = 0; p < s.player_count; ++p) {
            const std::size_t titan = at(static_cast<int>(C::Titan));
            int seen = -1;
            for (int i = 0; i < kMaxLegions; ++i)
                if (s.legions[i].owner == p && least_[at(i)][titan]) seen = i;
            for (int i = 0; i < kMaxLegions; ++i)
                if (s.legions[i].owner == p) most_[at(i)][titan] = seen < 0 ? std::min<std::uint8_t>(most_[at(i)][titan], 1) : i == seen;
        }
        // A player's pooled legions hold exactly its total.
        for (int p = 0; p < s.player_count; ++p) {
            if (!total_known_[at(p)]) continue;
            for (int c = 0; c < kCreatureCount; ++c) {
                int lo = 0, hi = 0;
                for (int i = 0; i < kMaxLegions; ++i)
                    if (pooled_[at(i)] && s.legions[i].owner == p) lo += least_[at(i)][at(c)], hi += most_[at(i)][at(c)];
                const int t = total_[at(p)][at(c)];
                for (int i = 0; i < kMaxLegions; ++i) {
                    if (!pooled_[at(i)] || s.legions[i].owner != p) continue;
                    const int a = least_[at(i)][at(c)], b = most_[at(i)][at(c)];
                    least_[at(i)][at(c)] = static_cast<std::uint8_t>(std::max(a, std::min(b, t - (hi - b))));
                    most_[at(i)][at(c)] = static_cast<std::uint8_t>(std::max(a, std::min(b, t - (lo - a))));
                }
            }
        }
        // What is known exactly leaves the pool.
        for (int i = 0; i < kMaxLegions; ++i)
            if (pooled_[at(i)] && s.legions[i].owner >= 0 && exact(i)) {
                for (int c = 0; c < kCreatureCount; ++c) total_[at(s.legions[i].owner)][at(c)] -= least_[at(i)][at(c)];
                pooled_[at(i)] = false;
            }
    }
}

void LegionTracker::observe(const GameState& before, const GameAction& a, const GameState& after) {
    using A = GameAction;
    const auto created = [&](int i) { return before.legions[i].owner < 0 && after.legions[i].owner >= 0; };
    const auto freed = [&](int i) { return before.legions[i].owner >= 0 && after.legions[i].owner != before.legions[i].owner; };

    if (a.kind == A::InitialSplit) {
        const int p = before.mover;
        Counts start{};
        start[at(static_cast<int>(C::Titan))] = start[at(static_cast<int>(C::Angel))] = 1;
        start[at(static_cast<int>(C::Centaur))] = start[at(static_cast<int>(C::Gargoyle))] = start[at(static_cast<int>(C::Ogre))] = 2;
        for (int c = 0; c < kCreatureCount; ++c) total_[at(p)][at(c)] = start[at(c)];
        total_known_[at(p)] = true;
        for (int i = 0; i < kMaxLegions; ++i)
            if (created(i)) least_[at(i)] = {}, most_[at(i)] = start, pooled_[at(i)] = true;
        tighten(after);
        return;
    }

    if (a.kind == A::Split) {
        const int parent = a.legion;
        const int hp = before.legions[parent].height();
        const Counts lo = least_[at(parent)], hi = most_[at(parent)];
        // The guess: what was known or guessed of the parent, split sensibly.
        const bool known = exact(parent) || guessed_[at(parent)];
        const Counts whole = exact(parent) ? lo : guess_[at(parent)];
        guessed_[at(parent)] = false;
        for (int i = 0; i < kMaxLegions; ++i) {
            if (!created(i) || !known) continue;
            const int hj = after.legions[i].height();
            Counts small{};
            if (!sensible_part(whole, std::min(hj, hp - hj), small)) continue;
            Counts big = whole;
            for (int c = 0; c < kCreatureCount; ++c) big[at(c)] = static_cast<std::uint8_t>(big[at(c)] - small[at(c)]);
            const bool child_small = hj <= hp - hj;
            guess_[at(i)] = child_small ? small : big, guessed_[at(i)] = true;
            guess_[at(parent)] = child_small ? big : small, guessed_[at(parent)] = true;
        }
        if (!pooled_[at(parent)]) {  // it was known whole: now the two parts are pooled together
            for (int c = 0; c < kCreatureCount; ++c) total_[at(before.legions[parent].owner)][at(c)] += lo[at(c)];
            pooled_[at(parent)] = true;
        }
        for (int i = 0; i < kMaxLegions; ++i) {
            if (!created(i)) continue;
            const int hj = after.legions[i].height();
            for (int c = 0; c < kCreatureCount; ++c) {
                least_[at(i)][at(c)] = static_cast<std::uint8_t>(std::max(0, lo[at(c)] - (hp - hj)));
                most_[at(i)][at(c)] = static_cast<std::uint8_t>(std::min<int>(hi[at(c)], hj));
                least_[at(parent)][at(c)] = static_cast<std::uint8_t>(std::max(0, lo[at(c)] - hj));
                most_[at(parent)][at(c)] = static_cast<std::uint8_t>(std::min<int>(hi[at(c)], hp - hj));
            }
            pooled_[at(i)] = true;
        }
        tighten(after);
        return;
    }

    if (a.kind == A::DoneMoving) {  // parts of a split that stayed together are one legion again
        for (int j = 0; j < kMaxLegions; ++j) {
            if (!freed(j)) continue;
            const int into = legion_at(after, before.legions[j].land, before.legions[j].owner);
            if (into < 0) continue;
            const int p = before.legions[j].owner;
            for (int k : {j, into})
                if (!pooled_[at(k)]) {  // a whole-known part joins the pool
                    for (int c = 0; c < kCreatureCount; ++c) total_[at(p)][at(c)] += least_[at(k)][at(c)];
                    pooled_[at(k)] = true;
                }
            for (int c = 0; c < kCreatureCount; ++c) {
                least_[at(into)][at(c)] = static_cast<std::uint8_t>(least_[at(into)][at(c)] + least_[at(j)][at(c)]);
                most_[at(into)][at(c)] = static_cast<std::uint8_t>(most_[at(into)][at(c)] + most_[at(j)][at(c)]);
                guess_[at(into)][at(c)] = static_cast<std::uint8_t>(guess_[at(into)][at(c)] + guess_[at(j)][at(c)]);
            }
            guessed_[at(into)] = guessed_[at(into)] && guessed_[at(j)];
            pooled_[at(j)] = false, guessed_[at(j)] = false;
            least_[at(j)] = most_[at(j)] = {};
        }
        tighten(after);
        return;
    }

    // Shown: what qualifies a muster; the lord that teleports.
    if (a.kind == A::Muster) {
        const Legion& l = before.legions[a.legion];
        const auto [shown, count] = shown_to_muster(l, kLands[l.land].terrain, a.value);
        if (count > 0) {
            std::uint8_t& lo = least_[at(a.legion)][at(shown)];
            lo = std::max<std::uint8_t>(lo, static_cast<std::uint8_t>(count));
            most_[at(a.legion)][at(shown)] = std::max(most_[at(a.legion)][at(shown)], lo);
        }
    }
    if (a.kind == A::Move && a.teleport) {
        const Legion& l = before.legions[a.legion];
        const bool titan_attack = before.players[l.owner].score >= 400 && l.count(C::Titan) && enemy_at(before, a.land, l.owner) >= 0;
        const int lord = static_cast<int>(titan_attack ? C::Titan : l.count(C::Angel) ? C::Angel : l.count(C::Archangel) ? C::Archangel : C::Titan);
        std::uint8_t& lo = least_[at(a.legion)][at(lord)];
        lo = std::max<std::uint8_t>(lo, 1);
        most_[at(a.legion)][at(lord)] = std::max(most_[at(a.legion)][at(lord)], lo);
    }

    // A battle shows both legions whole.
    std::array<bool, kMaxLegions> fought{};
    for (const GameState* s : {&before, &after})
        if (s->stage == Stage::Battle)
            for (int i : {static_cast<int>(s->attacker), static_cast<int>(s->defender)})
                if (i >= 0) fought[at(i)] = true;
    // So does an engagement, to the two players in it: they examine each other's
    // legions before the defender decides whether to flee (rulebook 9.1).
    const bool engaged = after.stage == Stage::Flee || after.stage == Stage::AttackerConcede || after.stage == Stage::DefenderConcede;
    if (engaged && observer_ >= 0 && after.attacker >= 0 && after.defender >= 0 &&
        (after.legions[after.attacker].owner == observer_ || after.legions[after.defender].owner == observer_))
        fought[at(after.attacker)] = fought[at(after.defender)] = true;

    for (int i = 0; i < kMaxLegions; ++i) {
        if (freed(i)) {
            const int p = before.legions[i].owner;
            // A legion that is gone: if it was in the pool, the pool loses it -
            // known when it was seen (fought, or the observer was the other
            // side), or when it went by a summons (what left was the angel).
            if (pooled_[at(i)] && after.players[p].alive) {
                const bool other_side = (a.kind == A::Flee || a.kind == A::Concede) && observer_ >= 0 &&
                                        (before.legions[before.attacker].owner == observer_ || before.legions[before.defender].owner == observer_);
                if (fought[at(i)] || other_side || a.kind == A::Summon || a.kind == A::Battle)
                    for (int c = 0; c < kCreatureCount; ++c) total_[at(p)][at(c)] -= before.legions[i].creatures[at(c)];
                else
                    total_known_[at(p)] = false;
            }
            pooled_[at(i)] = guessed_[at(i)] = false;
            least_[at(i)] = most_[at(i)] = {};
            continue;
        }
        if (after.legions[i].owner < 0) continue;
        if (fought[at(i)]) {
            reveal(after, i);
            continue;
        }
        // Every other change in a legion is public: a muster, an angel
        // acquired or summoned in or out.
        for (int c = 0; c < kCreatureCount; ++c) {
            const int by = after.legions[i].creatures[at(c)] - before.legions[i].creatures[at(c)];
            if (by != 0) change(i, after.legions[i].owner, c, by);
        }
    }
    // A player whose Titan has fallen is gone, and with it what was known.
    for (int p = 0; p < after.player_count; ++p)
        if (!after.players[p].alive) total_known_[at(p)] = false;
    tighten(after);
}

GameState LegionTracker::sample(const GameState& actual, std::mt19937_64& rng, double habit, double trust) const {
    if (habit <= 0) return draw(actual, rng, trust);
    std::vector<GameState> draws;
    std::vector<double> weight;
    double top = -1e300;
    for (int k = 0; k < kHabitDraws; ++k) {
        draws.push_back(draw(actual, rng, trust));
        int together = 0;
        for (int i = 0; i < kMaxLegions; ++i) {
            const Legion& l = draws.back().legions[i];
            if (l.owner < 0 || l.owner == observer_ || exact(i)) continue;
            for (int c = 0; c < kCreatureCount; ++c)
                if (!is_lord(c)) together += std::max(0, l.creatures[at(c)] - 1);
        }
        weight.push_back(habit * together);
        top = std::max(top, weight.back());
    }
    double total = 0;
    for (double& w : weight) total += w = std::exp(w - top);
    double u = std::uniform_real_distribution<double>(0, total)(rng);
    for (int k = 0; k < kHabitDraws; ++k)
        if ((u -= weight[static_cast<std::size_t>(k)]) <= 0) return draws[static_cast<std::size_t>(k)];
    return draws.back();
}

GameState LegionTracker::draw(const GameState& actual, std::mt19937_64& rng, double trust) const {
    GameState b = actual;
    std::bernoulli_distribution believe(trust);
    for (int p = 0; p < actual.player_count; ++p) {
        if (p == observer_ || !actual.players[p].alive) continue;
        std::vector<int> hidden;
        for (int i = 0; i < kMaxLegions; ++i)
            if (actual.legions[i].owner == p && !exact(i)) hidden.push_back(i);
        if (hidden.empty()) continue;
        std::array<Counts, kMaxLegions> fill{};
        std::array<int, kMaxLegions> room{};
        for (int i : hidden) {
            fill[at(i)] = least_[at(i)];
            room[at(i)] = actual.legions[i].height();
            for (int c = 0; c < kCreatureCount; ++c) room[at(i)] -= least_[at(i)][at(c)];
        }
        // The creatures not yet placed: from the player's total if it is
        // known, else from each legion's own upper bounds.
        std::vector<int> pool;
        if (total_known_[at(p)]) {
            for (int c = 0; c < kCreatureCount; ++c) {
                int left = total_[at(p)][at(c)];
                for (int i : hidden)
                    if (pooled_[at(i)]) left -= least_[at(i)][at(c)];
                for (int k = 0; k < left; ++k) pool.push_back(c);
            }
        } else {
            for (int i : hidden)
                for (int c = 0; c < kCreatureCount; ++c)
                    for (int k = least_[at(i)][at(c)]; k < most_[at(i)][at(c)]; ++k) pool.push_back(c);
            // Each legion that might hold the Titan put one in: there is one.
            if (std::erase(pool, static_cast<int>(C::Titan))) pool.push_back(static_cast<int>(C::Titan));
        }
        // Guesses believed, where they fit what is known and what is left.
        if (trust > 0) {
            std::vector<int> count(kCreatureCount, 0);
            for (int c : pool) ++count[at(c)];
            for (int i : hidden) {
                if (!guessed_[at(i)] || !believe(rng)) continue;
                const Counts& g = guess_[at(i)];
                bool fits = true;
                int height = 0;
                for (int c = 0; c < kCreatureCount; ++c) {
                    height += g[at(c)];
                    fits &= g[at(c)] >= least_[at(i)][at(c)] && g[at(c)] <= most_[at(i)][at(c)] &&
                            g[at(c)] - least_[at(i)][at(c)] <= count[at(c)];
                }
                if (!fits || height != actual.legions[i].height()) continue;
                for (int c = 0; c < kCreatureCount; ++c) count[at(c)] -= g[at(c)] - least_[at(i)][at(c)];
                fill[at(i)] = g;
                room[at(i)] = 0;
            }
            pool.clear();
            for (int c = 0; c < kCreatureCount; ++c)
                for (int k = 0; k < count[at(c)]; ++k) pool.push_back(c);
        }
        std::shuffle(pool.begin(), pool.end(), rng);
        std::stable_partition(pool.begin(), pool.end(), is_lord);  // lords first, one to a legion where it can
        std::stable_partition(pool.begin(), pool.end(), [](int c) { return c == static_cast<int>(C::Titan); });  // and the Titan before the Angels: it must be somewhere
        for (int c : pool) {
            std::vector<int> fits, lordless;
            for (int i : hidden) {
                if (room[at(i)] <= 0 || fill[at(i)][at(c)] >= most_[at(i)][at(c)]) continue;
                fits.push_back(i);
                bool lord = false;
                for (int d = 0; d < kCreatureCount; ++d) lord |= is_lord(d) && fill[at(i)][at(d)] > 0;
                if (!lord) lordless.push_back(i);
            }
            // A lord goes with the bulk: to the tallest legion without one. Nobody splits a Titan or an
            // Angel off into a pair, and counting those as likely made thin legions look worth attacking
            // and strong ones look weak (a Titan sent against an Angel and three Trolls, DESIGN 6.7).
            if (is_lord(c) && !lordless.empty()) {
                int top = 0;
                for (int i : lordless) top = std::max(top, actual.legions[i].height());
                std::erase_if(lordless, [&](int i) { return actual.legions[i].height() < top; });
            }
            const std::vector<int>& from = is_lord(c) && !lordless.empty() ? lordless : fits;
            if (from.empty()) continue;
            const int i = from[rng() % from.size()];
            ++fill[at(i)][at(c)];
            --room[at(i)];
        }
        // Room still left (the bounds did not quite meet): any creature the
        // legion could hold more of, else a Centaur.
        for (int i : hidden) {
            for (; room[at(i)] > 0; --room[at(i)]) {
                int pick = static_cast<int>(C::Centaur);
                for (int c = 0; c < kCreatureCount; ++c)
                    if (!is_lord(c) && fill[at(i)][at(c)] < most_[at(i)][at(c)]) { pick = c; break; }
                ++fill[at(i)][at(pick)];
            }
            b.legions[i].creatures = fill[at(i)];
        }
    }
    return b;
}

}  // namespace bh
