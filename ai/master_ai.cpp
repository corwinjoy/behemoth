#include "ai/master_ai.h"

#include <algorithm>
#include <cmath>
#include <limits>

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

}  // namespace

bool MasterAi::should_flee(const GameState& s) {
    const BattleEstimate e = (*estimator_)(battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side)));
    const double fight = e.defender_left + config_.points * (e.defender_points - e.attacker_points) +
                         config_.enemy_loss * (legion_value(s, s.attacker) - e.attacker_left);
    const double flee = -config_.points * legion_value(s, s.defender) / 2.0;
    return flee > fight;
}

GameAction MasterAi::choose_move(const GameState& s, const std::vector<GameAction>& actions) {
    const int me = s.mover;
    double stay[kMaxLegions];
    bool stay_known[kMaxLegions] = {};
    const auto at_risk = [&](const Legion& l, double strength, double value, int land) {
        return config_.caution * exposure(s, me, strength, value + (l.count(C::Titan) ? config_.titan : 0), land);
    };

    const GameAction* best = nullptr;
    const GameAction* done = nullptr;
    double best_gain = -std::numeric_limits<double>::infinity();
    for (const GameAction& a : actions) {
        if (a.kind == GameAction::DoneMoving) done = &a;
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
        double value;
        if (foe < 0) {
            value = recruit_worth - at_risk(l, mine + recruit_worth, mine + recruit_worth, a.land);
        } else {
            const Legion& f = s.legions[foe];
            const BattleEstimate e = (*estimator_)(battle_setup(s, a.legion, foe, static_cast<EntrySide>(a.value)));
            const double theirs = legion_value(s, foe);
            const bool flees = !f.count(C::Titan) && !f.count(C::Angel) && !f.count(C::Archangel) && e.defender_wins < 0.1;
            if (flees) {
                value = config_.points * theirs / 2 + config_.enemy_loss * theirs + recruit_worth - at_risk(l, mine, mine, a.land);
            } else {
                const double left = e.attacker_left;
                value = (left - legion_value(s, a.legion)) + config_.points * (e.attacker_points - e.defender_points) +
                        config_.enemy_loss * (theirs - e.defender_left) + config_.titan_kill * e.defender_titan_dies * e.defender_titan_dies - config_.titan * e.attacker_titan_dies +
                        e.attacker_wins * (recruit_worth - at_risk(l, left, left, a.land));
            }
        }
        const double gain = value - stay[a.legion];
        if (gain > best_gain) best_gain = gain, best = &a;
    }
    if (best && (best_gain > 0 || !done)) return *best;
    return done ? *done : actions.front();
}

GameAction MasterAi::choose_split(const GameState& s, const std::vector<GameAction>& actions) {
    // Only a full legion splits: it sheds its two least valuable creatures,
    // by preference a matched pair, and never the Titan.
    const GameAction* best = nullptr;
    double best_score = -std::numeric_limits<double>::infinity();
    for (const GameAction& a : actions) {
        if (a.kind != GameAction::Split || a.part_size != 2 || s.legions[a.legion].height() < kMaxLegion) continue;
        if (a.part[0] == C::Titan || a.part[1] == C::Titan) continue;
        const Legion& l = s.legions[a.legion];
        double score = -worth(static_cast<int>(a.part[0]), 0) - worth(static_cast<int>(a.part[1]), 0);
        if (a.part[0] == a.part[1]) score += 20;
        for (int k = 0; k < 2; ++k)
            if (a.part[0] != a.part[1] && l.count(a.part[idx(k)]) == 2) score -= 10;  // breaks up a pair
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

GameAction MasterAi::choose(const GameState& s) {
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    const auto find = [&](GameAction::Kind kind) -> const GameAction* {
        for (const GameAction& a : actions)
            if (a.kind == kind) return &a;
        return nullptr;
    };
    switch (s.stage) {
    case Stage::Setup:
        // The usual division: the Titan with two Centaurs and an Ogre.
        for (const GameAction& a : actions)
            if (a.part[0] == C::Centaur && a.part[1] == C::Centaur && a.part[2] == C::Ogre) return a;
        break;
    case Stage::Split: return choose_split(s, actions);
    case Stage::Move: return choose_move(s, actions);
    case Stage::Flee: return *find(should_flee(s) ? GameAction::Flee : GameAction::Fight);
    case Stage::AttackerConcede:
    case Stage::DefenderConcede: return *find(GameAction::Fight);
    case Stage::Battle: {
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
