// The game for Godot: a `Behemoth` object holds one game and answers with
// plain Dictionaries and Arrays, so the scripts never see engine types.
//
//   var game = Behemoth.new()
//   game.new_game(PackedInt32Array([600, 400, 200]), seed)
//   game.state()      -> everything on the table
//   game.actions()    -> what the player to act may do, each with a `text`
//   game.apply(i)     -> do the i-th of those
//   game.ai_choice()  -> the index the AI would pick
//   game.chance_choice() -> a dice outcome, sampled
#include <optional>
#include <algorithm>
#include <array>
#include <cstring>
#include <utility>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "ai/formations.h"
#include "ai/legion_info.h"
#include "ai/master_ai.h"
#include "engine/names.h"
#include "engine/state_text.h"

using namespace godot;

namespace {

const char* kStageName[] = {"Setup", "Split", "Roll", "Move", "PickEngagement", "Flee", "AttackerConcede",
                            "DefenderConcede", "Battle", "Acquire", "Summon", "Reinforce", "Muster", "Over"};
const char* kHexTerrainName[] = {"Plains", "Tree", "Brambles", "Drift", "Volcano", "Bog", "Sand", "Tower"};
const char* kSideName[] = {"", "the right", "", "below", "", "the left"};

const char* creature_name(int c) { return bh::kCreatures[static_cast<std::size_t>(c)].name; }
// "a Troll", "an Ogre".
std::string a_creature(int c) { return std::string(std::strchr("AEIOU", creature_name(c)[0]) ? "an " : "a ") + creature_name(c); }

std::string legion_text(const bh::GameState& s, int i) {
    const bh::Legion& l = s.legions[i];
    std::string text;
    for (int c = 0; c < bh::kCreatureCount; ++c)
        for (int k = 0; k < l.creatures[static_cast<std::size_t>(c)]; ++k) text += (text.empty() ? "" : " ") + std::string(creature_name(c));
    return text;
}

std::string unit_text(const bh::BattleState& b, int u) {
    const bh::Unit& unit = b.units[u];
    std::string text = creature_name(static_cast<int>(unit.type));
    if (unit.hex >= 0) text += std::string(" on ") + bh::kBattleHexLabel[static_cast<std::size_t>(unit.hex)];
    return text;
}

std::string action_text(const bh::GameState& s, const bh::GameAction& a) {
    using A = bh::GameAction;
    const auto land = [](int l) { return std::to_string(bh::kLands[static_cast<std::size_t>(l)].label); };
    switch (a.kind) {
    case A::InitialSplit:
    case A::Split: {
        std::string text = a.kind == A::Split ? "Split off" : "Titan with";
        for (int k = 0; k < a.part_size; ++k) text += std::string(" ") + creature_name(static_cast<int>(a.part[static_cast<std::size_t>(k)]));
        return text;
    }
    case A::DoneSplitting: return "Done splitting";
    case A::Roll: return "Roll " + std::to_string(a.value);
    case A::Mulligan: return "Mulligan: roll again";
    case A::Move: {
        std::string text = (a.teleport ? "Teleport to " : "Move to ") + land(a.land);
        if (bh::enemy_at(s, a.land, s.mover) >= 0) text += std::string(", attacking from ") + kSideName[a.value];
        return text;
    }
    case A::DoneMoving: return "Done moving";
    case A::Engage: return "Resolve the engagement in " + land(a.land);
    case A::Flee: return "Flee";
    case A::Concede: return "Concede";
    case A::Fight: return s.stage == bh::Stage::Flee ? "Stand and fight" : "Fight";
    case A::Acquire: return std::string("Take an ") + creature_name(a.value);
    case A::Summon: return std::string("Summon the ") + creature_name(a.value) + " from " + land(s.legions[a.legion].land);
    case A::Muster: return "Muster " + a_creature(a.value) + " in " + land(s.legions[a.legion].land);
    case A::Decline: return "Decline";
    case A::DoneMustering: return "Done mustering";
    case A::Battle: break;
    }
    const bh::BattleState& b = s.battle;
    const bh::Action& x = a.battle;
    switch (x.kind) {
    case bh::Action::Move: return unit_text(b, x.unit) + " to " + bh::kBattleHexLabel[static_cast<std::size_t>(x.target)];
    case bh::Action::DoneManeuver: return "Done moving";
    case bh::Action::Strike:
        return unit_text(b, x.unit) + " strikes " + unit_text(b, x.target) + ": " + std::to_string(x.dice) + " dice, " +
               std::to_string(x.strike_number) + "+";
    case bh::Action::DoneStrikes: return "Done striking";
    case bh::Action::Hits: return std::to_string(x.target) + (x.target == 1 ? " hit" : " hits");
    case bh::Action::Carry: return "Carry the excess to " + unit_text(b, x.target);
    case bh::Action::NoCarry: return "No carry";
    case bh::Action::Summon: return std::string("Summon the ") + creature_name(x.target) + " from " + land(s.legions[a.legion].land);
    case bh::Action::Reinforce: return "Reinforce with " + a_creature(x.target);
    }
    return "?";
}

}  // namespace

class Behemoth : public RefCounted {
    GDCLASS(Behemoth, RefCounted)

public:
    void new_game(const PackedInt32Array& towers, int seed) {
        std::vector<int> t;
        for (int i = 0; i < towers.size(); ++i) t.push_back(towers[i]);
        state_ = bh::new_game(t);
        seat(static_cast<int>(t.size()), seed);
    }

    // The dice, the estimator and an AI for every seat; nothing known or marked.
    void seat(int players, int seed) {
        rng_.seed(static_cast<std::uint64_t>(seed));
        estimator_ = std::make_shared<bh::BattleEstimator>(12);
        ais_.clear();
        for (int p = 0; p < players; ++p) {
            bh::MasterAiConfig config = bh::MasterAiConfig::strong();  // about 0.4 s a turn
            config.seed = config.battle.seed = static_cast<std::uint64_t>(seed) * 100 + static_cast<std::uint64_t>(p);
            // Sees what a player sees: its own legions, and of the others what the rules have shown.
            config.hidden = true;
            config.me = p;
            ais_.push_back(std::make_unique<bh::MasterAi>(config, estimator_));
        }
        clear_undo();
        mark_.reset();
        tracker_ = bh::LegionTracker(), guess_ = {};
        started_ = true;
    }

    // A battle on its own, for the battle simulator: the two legions are
    // put on the first land of the terrain and the battle begins. The
    // attacker is player 0. False if a name is unknown or a legion is not
    // of one to seven creatures.
    bool new_battle(const String& terrain, int side, const PackedStringArray& attacker, const PackedStringArray& defender, int seed) {
        const int t = bh::find_terrain(terrain.utf8().get_data());
        if (t < 0 || attacker.size() < 1 || attacker.size() > bh::kMaxLegion || defender.size() < 1 || defender.size() > bh::kMaxLegion) return false;
        bh::GameState s = bh::new_game({200, 100});
        int land = 0;
        while (static_cast<int>(bh::kLands[static_cast<std::size_t>(land)].terrain) != t) ++land;
        const PackedStringArray* lists[2] = {&attacker, &defender};
        for (int p = 0; p < 2; ++p) {
            bh::Legion& l = s.legions[p];
            l = bh::Legion{};
            l.owner = static_cast<std::int8_t>(p);
            l.land = l.start_land = static_cast<std::uint8_t>(land);
            for (int i = 0; i < lists[p]->size(); ++i) {
                const int c = bh::find_creature((*lists[p])[i].utf8().get_data());
                if (c < 0) return false;
                ++l.creatures[static_cast<std::size_t>(c)];
            }
        }
        const auto entry = static_cast<bh::EntrySide>(side == 1 || side == 5 ? side : 3);
        s.legions[0].entry_side = static_cast<std::uint8_t>(entry);
        s.legions[0].moved = true;
        s.mover = 0;
        s.turn = 1;
        s.attacker = 0;
        s.defender = 1;
        s.defender_owner = 1;
        s.battle = bh::start_battle(bh::battle_setup(s, 0, 1, entry));
        s.battle_units = s.battle.unit_count;
        s.donor = -1;
        s.stage = bh::Stage::Battle;
        state_ = s;
        rng_.seed(static_cast<std::uint64_t>(seed));
        estimator_ = std::make_shared<bh::BattleEstimator>(12);
        ais_.clear();
        for (int p = 0; p < 2; ++p) {
            bh::MasterAiConfig config;
            config.seed = config.battle.seed = static_cast<std::uint64_t>(seed) * 100 + static_cast<std::uint64_t>(p);
            config.battle = bh::BattleAiConfig::deep();  // one battle: it can afford to think
            config.battle.seed = config.seed;
            ais_.push_back(std::make_unique<bh::MasterAi>(config, estimator_));
        }
        clear_undo();
        mark_.reset();
        tracker_ = bh::LegionTracker(), guess_ = {};
        started_ = true;
        return true;
    }

    Dictionary state() const {
        Dictionary d;
        if (!started_) return d;
        const bh::GameState& s = state_;
        d["stage"] = kStageName[static_cast<int>(s.stage)];
        d["actor"] = bh::to_act(s);
        d["mover"] = s.mover;
        d["roll"] = s.roll;
        d["turn"] = s.turn;
        d["winner"] = s.winner;
        d["attacker"] = s.attacker;
        d["defender"] = s.defender;
        Array players;
        for (int p = 0; p < s.player_count; ++p) {
            Dictionary x;
            x["score"] = s.players[p].score;
            x["tower"] = bh::kLands[s.players[p].tower].label;
            x["markers"] = s.players[p].markers;
            x["alive"] = s.players[p].alive;
            x["titan_power"] = bh::titan_power_of(s, p);
            players.push_back(x);
        }
        d["players"] = players;
        Dictionary stock;  // what is left in the caretaker's stacks
        for (int c = 0; c < bh::kCreatureCount; ++c) stock[creature_name(c)] = s.stock[static_cast<std::size_t>(c)];
        d["stock"] = stock;
        Array legions;
        for (int i = 0; i < bh::kMaxLegions; ++i) {
            const bh::Legion& l = s.legions[i];
            if (l.owner < 0) continue;
            Dictionary x;
            x["id"] = i;
            x["owner"] = l.owner;
            x["land"] = l.land;
            x["moved"] = l.moved;
            x["height"] = l.height();
            Array creatures;
            for (int c = 0; c < bh::kCreatureCount; ++c)
                for (int k = 0; k < l.creatures[static_cast<std::size_t>(c)]; ++k) creatures.push_back(creature_name(c));
            x["creatures"] = creatures;
            // What everyone has seen of it (Colossus' rules: shown to muster, mustered, acquired,
            // the lord that teleports, everything once it has fought; a split hides it again).
            Array known, guess;
            for (int c = 0; c < bh::kCreatureCount; ++c) {
                for (int k = 0; k < tracker_.least(i)[static_cast<std::size_t>(c)]; ++k) known.push_back(creature_name(c));
                for (int k = tracker_.least(i)[static_cast<std::size_t>(c)]; k < guess_[static_cast<std::size_t>(i)][static_cast<std::size_t>(c)]; ++k)
                    guess.push_back(creature_name(c));
            }
            x["guess"] = guess;  // the likeliest filling of the rest
            x["known"] = known;
            legions.push_back(x);
        }
        d["legions"] = legions;
        if (s.stage == bh::Stage::Battle) {
            const bh::BattleState& b = s.battle;
            Dictionary battle;
            battle["terrain"] = bh::kTerrainName[static_cast<std::size_t>(b.terrain)];
            battle["round"] = b.round;
            battle["attacker_turn"] = b.active == bh::Side::Attacker;
            battle["striking"] = b.phase != bh::Phase::Maneuver;
            battle["attacker_side"] = static_cast<int>(b.attacker_side);
            battle["defender_owner"] = s.defender_owner;
            // What the defender could muster in round 4 (nothing, for many a legion on foreign ground).
            PackedStringArray musters;
            for (int c = 0; c < bh::kCreatureCount; ++c)
                if (b.reinforcements >> c & 1 && !b.reinforced) musters.push_back(creature_name(c));
            battle["musters"] = musters;
            Array units;
            for (int i = 0; i < b.unit_count; ++i) {
                const bh::Unit& u = b.units[i];
                if (!u.alive) continue;
                Dictionary x;
                x["id"] = i;
                x["creature"] = creature_name(static_cast<int>(u.type));
                x["attacker"] = u.side == bh::Side::Attacker;
                x["hex"] = u.hex;
                x["hits"] = u.hits;
                x["power"] = u.power;
                x["skill"] = bh::info(u.type).skill;
                x["flies"] = bh::info(u.type).flies;
                x["rangestrikes"] = bh::info(u.type).rangestrikes;
                x["moved"] = u.moved;
                x["struck"] = u.struck;
                units.push_back(x);
            }
            battle["units"] = units;
            d["battle"] = battle;
        }
        return d;
    }

    Array actions() {
        Array out;
        if (!started_) return out;
        bh::legal_actions(state_, actions_);
        const bool hinting = hints_ && state_.stage == bh::Stage::Move;
        for (std::size_t i = 0; i < actions_.size(); ++i) {
            const bh::GameAction& a = actions_[i];
            Dictionary x;
            if (hinting && a.kind == bh::GameAction::Move) {  // hints: the estimator's odds for every attack
                const int foe = bh::enemy_at(state_, a.land, state_.mover);
                if (foe >= 0) {
                    const bh::BattleEstimate e = (*estimator_)(bh::battle_setup(state_, a.legion, foe, static_cast<bh::EntrySide>(a.value)));
                    x["win"] = e.attacker_wins;
                    x["titan_dies"] = e.attacker_titan_dies;  // 0 for a legion without the Titan
                }
            }
            x["text"] = String(action_text(state_, a).c_str());
            const bool battle = a.kind == bh::GameAction::Battle;
            static const char* kinds[] = {"InitialSplit", "Split", "DoneSplitting", "Roll", "Mulligan", "Move", "DoneMoving", "Engage", "Flee",
                                          "Concede", "Fight", "Battle", "Acquire", "Summon", "Muster", "Decline", "DoneMustering"};
            static const char* battle_kinds[] = {"BattleMove", "DoneManeuver", "Strike", "DoneStrikes", "Hits", "Carry", "NoCarry", "BattleSummon", "Reinforce"};
            x["kind"] = battle ? battle_kinds[a.battle.kind] : kinds[a.kind];
            x["legion"] = a.legion;
            x["land"] = a.land;
            if (a.kind == bh::GameAction::Move) {
                // What the legion could muster on arriving, best first (nothing if it has to fight first).
                const bh::Legion& l = state_.legions[a.legion];
                const bool attack = bh::enemy_at(state_, a.land, state_.mover) >= 0;
                Array musters;
                if (!attack && l.height() < bh::kMaxLegion) {
                    const std::uint32_t options = bh::muster_options(l.creatures, bh::kLands[static_cast<std::size_t>(a.land)].terrain, state_.stock);
                    std::vector<int> order;
                    for (int c = 0; c < bh::kCreatureCount; ++c)
                        if (options & (1u << c)) order.push_back(c);
                    const auto worth = [](int c) { return bh::kCreatures[static_cast<std::size_t>(c)].power * bh::kCreatures[static_cast<std::size_t>(c)].skill; };
                    std::stable_sort(order.begin(), order.end(), [&](int p, int q) { return worth(p) > worth(q); });
                    for (int c : order) musters.push_back(creature_name(c));
                }
                x["musters"] = musters;
                x["attack"] = attack;
                x["teleport"] = a.teleport;
            }
            if (a.kind == bh::GameAction::Split || a.kind == bh::GameAction::InitialSplit) {
                Array part;  // what goes to the new legion (at the start: what goes with the Titan)
                for (int k = 0; k < a.part_size; ++k) part.push_back(creature_name(static_cast<int>(a.part[static_cast<std::size_t>(k)])));
                x["part"] = part;
            }
            if (a.kind == bh::GameAction::Muster) {
                const auto [shown, count] = bh::shown_to_muster(state_.legions[a.legion], bh::kLands[state_.legions[a.legion].land].terrain, a.value);
                x["shows"] = count == 0 ? String() : String((std::to_string(count) + " " + creature_name(shown)).c_str());
            }
            if (a.kind == bh::GameAction::Muster || a.kind == bh::GameAction::Acquire) {
                x["creature"] = creature_name(a.value);
                x["worth"] = bh::kCreatures[a.value].power * bh::kCreatures[a.value].skill;
            }
            if (battle && a.battle.kind == bh::Action::Strike) {
                // What the strike is: the dice and number declared, and what they would be
                // without the choice to roll fewer or aim higher for a carry.
                const bh::BattleState& b = state_.battle;
                const bh::Unit& striker = b.units[a.battle.unit];
                const bh::Unit& target = b.units[a.battle.target];
                x["dice"] = a.battle.dice;
                x["number"] = a.battle.strike_number;
                x["plain_dice"] = bh::strike_dice(b, a.battle.unit, a.battle.target);
                x["plain_number"] = bh::strike_number(b, a.battle.unit, a.battle.target);
                x["striker"] = creature_name(static_cast<int>(striker.type));
                x["struck"] = creature_name(static_cast<int>(target.type));
                x["striker_power"] = striker.power;
                x["striker_skill"] = bh::info(striker.type).skill;
                x["struck_skill"] = bh::info(target.type).skill;
                x["ranged"] = !bh::can_melee(b, a.battle.unit, a.battle.target);
                x["by_attacker"] = striker.side == bh::Side::Attacker;
            }
            if (battle && a.battle.kind == bh::Action::Hits) x["hits"] = a.battle.target;
            if (battle && (a.battle.kind == bh::Action::Reinforce || a.battle.kind == bh::Action::Summon))
                x["creature"] = creature_name(a.battle.target);
            if (battle && (a.battle.kind == bh::Action::Reinforce || a.battle.kind == bh::Action::Summon))  // the strongest is listed first
                x["worth"] = bh::kCreatures[static_cast<std::size_t>(a.battle.target)].power * bh::kCreatures[static_cast<std::size_t>(a.battle.target)].skill;
            x["unit"] = battle ? a.battle.unit : -1;
            x["target"] = battle ? a.battle.target : -1;
            out.push_back(x);
        }
        return out;
    }

    void apply(int index) {
        bh::legal_actions(state_, actions_);
        ERR_FAIL_INDEX(index, static_cast<int>(actions_.size()));
        const bh::GameAction a = actions_[static_cast<std::size_t>(index)];
        const bh::GameState before = state_;
        bh::apply(state_, a);
        learn(before, a);
    }

    // What an onlooker knows of each legion (ai/legion_info.h), and its best
    // guess at the rest: the creatures most often there over many draws of
    // what cannot be seen, weighted by how players split.
    void learn(const bh::GameState& before, const bh::GameAction& a) {
        tracker_.observe(before, a, state_);
        for (auto& ai : ais_) ai->observe(before, a, state_);
        estimate();
    }
    void estimate() {
        guess_ = {};
        if (state_.stage == bh::Stage::Battle || state_.stage == bh::Stage::Over) return;  // nothing changes; keep battles quick
        const auto at = [](int c) { return static_cast<std::size_t>(c); };
        constexpr int kDraws = 48;
        std::array<std::array<int, bh::kCreatureCount>, bh::kMaxLegions> seen{};
        std::mt19937_64 rng(static_cast<std::uint64_t>(state_.turn) + 1);
        for (int d = 0; d < kDraws; ++d) {
            const bh::GameState drawn = tracker_.sample(state_, rng, 2.0, 0.8);
            for (int i = 0; i < bh::kMaxLegions; ++i)
                if (state_.legions[i].owner >= 0)
                    for (int c = 0; c < bh::kCreatureCount; ++c) seen[at(i)][at(c)] += drawn.legions[i].creatures[at(c)];
        }
        for (int i = 0; i < bh::kMaxLegions; ++i) {
            if (state_.legions[i].owner < 0) continue;
            bh::Counts& g = guess_[at(i)];
            g = tracker_.least(i);
            int room = state_.legions[i].height();
            for (int c = 0; c < bh::kCreatureCount; ++c) room -= g[at(c)];
            for (; room > 0; --room) {  // the creature furthest short of its average, one at a time
                int best = -1;
                for (int c = 0; c < bh::kCreatureCount; ++c)
                    if (g[at(c)] < tracker_.most(i)[at(c)] && (best < 0 || seen[at(i)][at(c)] - kDraws * g[at(c)] > seen[at(i)][at(best)] - kDraws * g[at(best)]))
                        best = c;
                if (best < 0) break;
                ++g[at(best)];
            }
        }
    }

    void set_hints(bool on) { hints_ = on; }

    // For hints in a battle's maneuver: the AI's whole plan for the side to
    // move, made once per maneuver so that it does not shift as the player
    // moves. "moves": unit -> hex for the units it would move and that have
    // not moved; "next": the legal action that is its next step, or -1.
    Dictionary battle_hint() {
        Dictionary d;
        Dictionary moves;
        d["next"] = -1;
        d["moves"] = moves;
        d["hold"] = false;
        d["slots"] = PackedInt32Array();
        d["engaged"] = 0;
        const bh::GameState& s = state_;
        if (!started_ || s.stage != bh::Stage::Battle || s.battle.phase != bh::Phase::Maneuver) return d;
        const int actor = bh::to_act(s);
        if (actor < 0) return d;
        const std::uint64_t key = (static_cast<std::uint64_t>(s.turn) << 32) ^ (static_cast<std::uint64_t>(s.legions[s.attacker].land) << 16) ^
                                  (static_cast<std::uint64_t>(s.battle.round) << 8) ^ static_cast<std::uint64_t>(s.battle.active);
        if (key != battle_plan_key_) {
            ais_[static_cast<std::size_t>(actor)]->choose(s);
            battle_plan_ = ais_[static_cast<std::size_t>(actor)]->battle_ai().maneuver();
            battle_plan_key_ = key;
            // A plan to hold a position: where it would stand, and from where it could then be struck.
            battle_hold_ = bh::Formation{};
            if (ais_[static_cast<std::size_t>(actor)]->battle_ai().holding()) {
                bh::BattleState end = s.battle;
                for (const bh::Action& step : battle_plan_)
                    if (step.kind != bh::Action::DoneManeuver) bh::apply(end, step);
                battle_hold_ = bh::standing_formation(end, s.battle.active);
                battle_holding_ = true;
            } else {
                battle_holding_ = false;
            }
        }
        d["hold"] = battle_holding_;
        PackedInt32Array slots;
        for (int h : battle_hold_.slots) slots.push_back(h);
        d["slots"] = slots;
        d["engaged"] = battle_hold_.engaged;
        bh::legal_actions(s, actions_);
        for (const bh::Action& step : battle_plan_) {
            int index = -1;
            for (std::size_t i = 0; i < actions_.size(); ++i)
                if (actions_[i].kind == bh::GameAction::Battle && actions_[i].battle == step) index = static_cast<int>(i);
            if (step.kind == bh::Action::Move && !s.battle.units[step.unit].moved) moves[step.unit] = step.target;
            if (index >= 0 && int(d["next"]) < 0 && step.kind != bh::Action::DoneManeuver) d["next"] = index;
        }
        if (int(d["next"]) < 0)  // nothing of the plan is left to do (or possible): it would stop
            for (std::size_t i = 0; i < actions_.size(); ++i)
                if (actions_[i].kind == bh::GameAction::Battle && actions_[i].battle.kind == bh::Action::DoneManeuver) d["next"] = static_cast<int>(i);
        return d;
    }

    // The action that moves `legion` where the AI would have it go, or -1 if
    // it would leave it. The same lookahead as ai_choice(), for one legion.
    int legion_hint(int legion) {
        if (!started_ || state_.stage != bh::Stage::Move) return -1;
        bh::GameAction best;
        if (!ais_[static_cast<std::size_t>(state_.mover)]->best_move_for(state_, legion, best)) return -1;
        bh::legal_actions(state_, actions_);
        for (std::size_t i = 0; i < actions_.size(); ++i)
            if (actions_[i] == best) return static_cast<int>(i);
        return -1;
    }

    // The mover's legions that the AI's planner would move, the most to gain first.
    Array move_order() {
        Array out;
        if (!started_ || state_.stage != bh::Stage::Move) return out;
        for (const bh::GameAction& a : ais_[static_cast<std::size_t>(state_.mover)]->move_order(state_)) {
            Dictionary d;
            d["legion"] = a.legion;
            d["land"] = a.land;
            out.push_back(d);
        }
        return out;
    }

    // The engagement being resolved: who, where, what each side stands to
    // gain, and how the estimator thinks a battle would go.
    Dictionary engagement() {
        Dictionary d;
        const bh::GameState& s = state_;
        if (!started_ || s.attacker < 0 || s.defender < 0 || s.legions[s.attacker].owner < 0 || s.legions[s.defender].owner < 0) return d;
        const bh::Legion& a = s.legions[s.attacker];
        const auto side = static_cast<bh::EntrySide>(a.entry_side);
        const bh::BattleSetup setup = bh::battle_setup(s, s.attacker, s.defender, side);
        const bh::BattleEstimate e = (*estimator_)(setup);
        // What can join the battle, and is counted in the estimate.
        d["summon"] = setup.summon_archangel ? "Archangel" : setup.summon_angel ? "Angel" : "";
        d["reinforce"] = setup.reinforcements != 0;
        const bh::Legion& dl = s.legions[s.defender];
        d["lord"] = dl.count(bh::Creature::Titan) || dl.count(bh::Creature::Angel) || dl.count(bh::Creature::Archangel);
        d["attacker"] = s.attacker;
        d["defender"] = s.defender;
        d["land"] = bh::kLands[a.land].label;
        d["terrain"] = bh::kTerrainName[static_cast<std::size_t>(bh::kLands[a.land].terrain)];
        d["side"] = kSideName[static_cast<int>(side)];
        d["attacker_value"] = bh::legion_value(s, s.attacker);
        d["defender_value"] = bh::legion_value(s, s.defender);
        d["attacker_wins"] = e.attacker_wins;
        d["defender_wins"] = e.defender_wins;
        d["attacker_left"] = e.attacker_left;
        d["defender_left"] = e.defender_left;
        return d;
    }

    // What if this legion attacked that one? For weighing a split or a move
    // before it is made. With `believed`, the defender holds what it has been
    // seen to hold and the likeliest rest, not what it really holds. The
    // attacker is taken to enter from below.
    Dictionary matchup(int attacker, int defender, bool believed) {
        Dictionary d;
        if (!started_ || attacker < 0 || defender < 0 || attacker >= bh::kMaxLegions || defender >= bh::kMaxLegions) return d;
        bh::GameState s = state_;
        if (s.legions[attacker].owner < 0 || s.legions[defender].owner < 0 || s.legions[attacker].owner == s.legions[defender].owner) return d;
        if (believed) s.legions[defender].creatures = guess_[static_cast<std::size_t>(defender)];
        const bh::BattleEstimate e = (*estimator_)(bh::battle_setup(s, attacker, defender, bh::EntrySide::Bottom));
        d["terrain"] = bh::kTerrainName[static_cast<std::size_t>(bh::kLands[s.legions[defender].land].terrain)];
        d["attacker_value"] = bh::legion_value(s, attacker);
        d["defender_value"] = bh::legion_value(s, defender);
        d["attacker_wins"] = e.attacker_wins;
        d["defender_wins"] = e.defender_wins;
        d["attacker_left"] = e.attacker_left;
        d["defender_left"] = e.defender_left;
        return d;
    }

    // Taking moves back. The caller remembers the position before any action
    // it may want to undo, and forgets them all once the dice or another
    // player have been involved.
    void push_undo() {
        undo_.push_back(state_), undo_known_.push_back(tracker_);
        for (const auto& ai : ais_) undo_ai_known_.push_back(ai->known());
    }
    void clear_undo() { undo_.clear(), undo_known_.clear(), undo_ai_known_.clear(); }
    int undo_depth() const { return static_cast<int>(undo_.size()); }
    void undo() {
        ERR_FAIL_COND(undo_.empty());
        state_ = undo_.back();
        tracker_ = undo_known_.back();
        undo_.pop_back();
        undo_known_.pop_back();
        for (std::size_t p = ais_.size(); p-- > 0;) {  // pushed in seat order
            ais_[p]->set_known(undo_ai_known_.back());
            undo_ai_known_.pop_back();
        }
        estimate();
    }

    // Fighting a battle over. The caller marks the position as a battle
    // begins; restart_battle goes back to it, whatever has happened since.
    // The dice are not rewound: the battle goes differently.
    void mark_battle() {
        mark_ = Mark{state_, tracker_, {}};
        for (const auto& ai : ais_) mark_->ai_known.push_back(ai->known());
    }
    bool has_battle_mark() const { return mark_.has_value(); }
    void restart_battle() {
        ERR_FAIL_COND(!mark_);
        state_ = mark_->state;
        tracker_ = mark_->known;
        for (std::size_t p = 0; p < ais_.size(); ++p) ais_[p]->set_known(mark_->ai_known[p]);
        clear_undo();
        battle_plan_key_ = ~0ull;
        estimate();
    }

    // Every creature's numbers: name -> power, skill, flies, rangestrikes.
    Dictionary creatures() const {
        Dictionary out;
        for (int c = 0; c < bh::kCreatureCount; ++c) {
            const bh::CreatureInfo& i = bh::kCreatures[static_cast<std::size_t>(c)];
            Dictionary d;
            d["power"] = i.power;
            d["skill"] = i.skill;
            d["flies"] = i.flies;
            d["rangestrikes"] = i.rangestrikes;
            d["count"] = i.count;
            out[creature_name(c)] = d;
        }
        return out;
    }

    // The muster trees as printed on the board: per terrain, each creature
    // and how many of the one before it are needed to muster it.
    Array muster_chart() const {
        Array out;
        for (int t = 0; t < bh::kTerrainCount; ++t) {
            Dictionary row;
            row["terrain"] = bh::kTerrainName[static_cast<std::size_t>(t)];
            Array steps;
            const bh::MusterTree& tree = bh::kMusterTrees[static_cast<std::size_t>(t)];
            for (int i = 0; i < tree.size; ++i) {
                Dictionary step;
                step["creature"] = creature_name(static_cast<int>(tree.step[i].creature));
                step["needed"] = tree.step[i].needed;
                steps.push_back(step);
            }
            row["steps"] = steps;
            out.push_back(row);
        }
        return out;
    }

    int ai_choice() {
        bh::legal_actions(state_, actions_);
        const int actor = bh::to_act(state_);
        ERR_FAIL_COND_V(actor < 0, 0);
        const bh::GameAction pick = ais_[static_cast<std::size_t>(actor)]->choose(state_);
        for (std::size_t i = 0; i < actions_.size(); ++i)
            if (actions_[i] == pick) return static_cast<int>(i);
        return 0;
    }

    int chance_choice() {
        bh::legal_actions(state_, actions_);
        double u = bh::uniform01(rng_);
        std::size_t k = 0;
        for (; k + 1 < actions_.size(); ++k)
            if ((u -= bh::probability(state_, actions_[k])) < 0) break;
        return static_cast<int>(k);
    }

    // The board: every land with its place on the grid and its signs.
    Array lands() const {
        Array out;
        for (int i = 0; i < bh::kLandCount; ++i) {
            const bh::Land& l = bh::kLands[static_cast<std::size_t>(i)];
            Dictionary x;
            x["label"] = l.label;
            x["terrain"] = bh::kTerrainName[static_cast<std::size_t>(l.terrain)];
            x["x"] = l.x;
            x["y"] = l.y;
            PackedInt32Array exits, neighbors;
            for (int k = 0; k < 6; ++k) {
                exits.push_back(static_cast<int>(l.exit[static_cast<std::size_t>(k)]));
                neighbors.push_back(l.neighbor[static_cast<std::size_t>(k)]);
            }
            x["exits"] = exits;  // 0 none, 1 block, 2 arch, 3 arrow, 4 triple arrow
            x["neighbors"] = neighbors;
            out.push_back(x);
        }
        return out;
    }

    // The battle map for a terrain: hexes by column and row, with hazards.
    Array battle_hexes(const String& terrain) const {
        Array out;
        const int t = bh::find_terrain(terrain.utf8().get_data());
        ERR_FAIL_COND_V(t < 0, out);
        const bh::Battleland& m = bh::kBattlelands[static_cast<std::size_t>(t)];
        for (int h = 0; h < bh::kBattleHexCount; ++h) {
            Dictionary x;
            x["label"] = bh::kBattleHexLabel[static_cast<std::size_t>(h)];
            x["col"] = bh::kBattleHexXY[static_cast<std::size_t>(h)][0];
            x["row"] = bh::kBattleHexXY[static_cast<std::size_t>(h)][1];
            x["terrain"] = kHexTerrainName[static_cast<int>(m.terrain[h])];
            x["elevation"] = m.elevation[h];
            PackedInt32Array sides;
            for (int k = 0; k < 6; ++k) sides.push_back(static_cast<int>(m.side[h][k]));
            x["sides"] = sides;  // 0 none, 1 dune, 2 cliff, 3 slope, 4 wall
            out.push_back(x);
        }
        return out;
    }

    // A game to take up again, as text (engine/state_text.h, docs/SAVE_FORMAT.md): the
    // position, then what has been seen of every legion by the onlooker and by each
    // seat's AI. ponytail: that knowledge is the trackers as they lie in memory, in
    // hex - for this build only; a file without it (or with another build's) is
    // loaded with every legion seen. The dice are not kept.
    String save_game() const {
        std::string text = bh::to_text(state_);
        text += "# What each player has seen of the others' legions (an onlooker first). Not for editing:\n"
                "# delete these lines and every legion counts as seen.\n";
        std::vector<bh::LegionTracker> known{tracker_};
        for (const auto& ai : ais_) known.push_back(ai->known());
        for (const bh::LegionTracker& k : known) {
            text += "knowledge ";
            const auto* bytes = reinterpret_cast<const unsigned char*>(&k);
            for (std::size_t i = 0; i < sizeof k; ++i) text += "0123456789abcdef"[bytes[i] >> 4], text += "0123456789abcdef"[bytes[i] & 15];
            text += "\n";
        }
        return String(text.c_str());
    }
    // Empty if the game was loaded; otherwise what is wrong with the text.
    String load_game(const String& text, int seed) {
        static_assert(std::is_trivially_copyable_v<bh::LegionTracker>);
        const std::string all = text.utf8().get_data();
        bh::GameState s;
        const std::string error = bh::from_text(all, s);
        if (!error.empty()) return String(error.c_str());
        std::vector<bh::LegionTracker> known;
        std::istringstream lines(all);
        for (std::string line; std::getline(lines, line) && line != "log";) {
            if (line.rfind("knowledge ", 0) != 0) continue;
            while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
            const std::string hex = line.substr(10);
            bh::LegionTracker k;
            if (hex.size() != 2 * sizeof k || hex.find_first_not_of("0123456789abcdef") != std::string::npos) continue;
            auto* bytes = reinterpret_cast<unsigned char*>(&k);
            const auto digit = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
            for (std::size_t i = 0; i < sizeof k; ++i) bytes[i] = static_cast<unsigned char>(digit(hex[2 * i]) << 4 | digit(hex[2 * i + 1]));
            known.push_back(k);
        }
        const std::size_t n = static_cast<std::size_t>(s.player_count);
        state_ = s;
        seat(s.player_count, seed);
        if (known.size() == n + 1) {
            tracker_ = known[0];
            for (std::size_t p = 0; p < n; ++p) ais_[p]->set_known(known[p + 1]);
        } else {
            tracker_.reveal_all(s);
            for (std::size_t p = 0; p < n; ++p) {
                bh::LegionTracker k(static_cast<int>(p));
                k.reveal_all(s);
                ais_[p]->set_known(k);
            }
        }
        estimate();
        return String();
    }

    String legion_summary(int legion) const { return String(legion_text(state_, legion).c_str()); }

protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("new_game", "towers", "seed"), &Behemoth::new_game);
        ClassDB::bind_method(D_METHOD("new_battle", "terrain", "side", "attacker", "defender", "seed"), &Behemoth::new_battle);
        ClassDB::bind_method(D_METHOD("state"), &Behemoth::state);
        ClassDB::bind_method(D_METHOD("save_game"), &Behemoth::save_game);
        ClassDB::bind_method(D_METHOD("load_game", "text", "seed"), &Behemoth::load_game);
        ClassDB::bind_method(D_METHOD("actions"), &Behemoth::actions);
        ClassDB::bind_method(D_METHOD("apply", "index"), &Behemoth::apply);
        ClassDB::bind_method(D_METHOD("set_hints", "on"), &Behemoth::set_hints);
        ClassDB::bind_method(D_METHOD("battle_hint"), &Behemoth::battle_hint);
        ClassDB::bind_method(D_METHOD("legion_hint", "legion"), &Behemoth::legion_hint);
        ClassDB::bind_method(D_METHOD("engagement"), &Behemoth::engagement);
        ClassDB::bind_method(D_METHOD("move_order"), &Behemoth::move_order);
        ClassDB::bind_method(D_METHOD("matchup", "attacker", "defender", "believed"), &Behemoth::matchup);
        ClassDB::bind_method(D_METHOD("push_undo"), &Behemoth::push_undo);
        ClassDB::bind_method(D_METHOD("clear_undo"), &Behemoth::clear_undo);
        ClassDB::bind_method(D_METHOD("undo_depth"), &Behemoth::undo_depth);
        ClassDB::bind_method(D_METHOD("undo"), &Behemoth::undo);
        ClassDB::bind_method(D_METHOD("mark_battle"), &Behemoth::mark_battle);
        ClassDB::bind_method(D_METHOD("has_battle_mark"), &Behemoth::has_battle_mark);
        ClassDB::bind_method(D_METHOD("restart_battle"), &Behemoth::restart_battle);
        ClassDB::bind_method(D_METHOD("muster_chart"), &Behemoth::muster_chart);
        ClassDB::bind_method(D_METHOD("creatures"), &Behemoth::creatures);
        ClassDB::bind_method(D_METHOD("ai_choice"), &Behemoth::ai_choice);
        ClassDB::bind_method(D_METHOD("chance_choice"), &Behemoth::chance_choice);
        ClassDB::bind_method(D_METHOD("lands"), &Behemoth::lands);
        ClassDB::bind_method(D_METHOD("battle_hexes", "terrain"), &Behemoth::battle_hexes);
        ClassDB::bind_method(D_METHOD("legion_summary", "legion"), &Behemoth::legion_summary);
    }

private:
    bool started_ = false;
    bool hints_ = false;
    std::vector<bh::Action> battle_plan_;  // the AI's maneuver for battle_hint, and the maneuver it is for
    std::uint64_t battle_plan_key_ = ~0ull;
    bh::Formation battle_hold_;  // if that maneuver is to hold a position: the position
    bool battle_holding_ = false;
    bh::GameState state_{};
    std::vector<bh::GameState> undo_;
    bh::LegionTracker tracker_;  // what everyone has seen of each legion
    std::array<bh::Counts, bh::kMaxLegions> guess_{};  // seen plus the likeliest rest
    std::vector<bh::LegionTracker> undo_known_;
    std::vector<bh::LegionTracker> undo_ai_known_;  // each AI's, ais_.size() per undo step
    struct Mark {
        bh::GameState state;
        bh::LegionTracker known;
        std::vector<bh::LegionTracker> ai_known;
    };
    std::optional<Mark> mark_;  // the start of the last battle marked
    std::vector<bh::GameAction> actions_;
    std::mt19937_64 rng_;
    std::shared_ptr<bh::BattleEstimator> estimator_;
    std::vector<std::unique_ptr<bh::MasterAi>> ais_;
};

namespace {
void initialize(ModuleInitializationLevel level) {
    if (level == MODULE_INITIALIZATION_LEVEL_SCENE) GDREGISTER_CLASS(Behemoth);
}
void uninitialize(ModuleInitializationLevel) {}
}  // namespace

extern "C" GDExtensionBool GDE_EXPORT behemoth_library_init(GDExtensionInterfaceGetProcAddress get_proc_address,
                                                           GDExtensionClassLibraryPtr library,
                                                           GDExtensionInitialization* initialization) {
    GDExtensionBinding::InitObject init(get_proc_address, library, initialization);
    init.register_initializer(initialize);
    init.register_terminator(uninitialize);
    init.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init.init();
}
