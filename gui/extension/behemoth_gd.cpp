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
#include <algorithm>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "ai/master_ai.h"
#include "engine/names.h"

using namespace godot;

namespace {

const char* kStageName[] = {"Setup", "Split", "Roll", "Move", "PickEngagement", "Flee", "AttackerConcede",
                            "DefenderConcede", "Battle", "Acquire", "Summon", "Reinforce", "Muster", "Over"};
const char* kHexTerrainName[] = {"Plains", "Tree", "Brambles", "Drift", "Volcano", "Bog", "Sand", "Tower"};
const char* kSideName[] = {"", "the right", "", "below", "", "the left"};

const char* creature_name(int c) { return bh::kCreatures[static_cast<std::size_t>(c)].name; }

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
    case A::Muster: return std::string("Muster a ") + creature_name(a.value) + " in " + land(s.legions[a.legion].land);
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
    case bh::Action::Reinforce: return std::string("Reinforce with a ") + creature_name(x.target);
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
        rng_.seed(static_cast<std::uint64_t>(seed));
        estimator_ = std::make_shared<bh::BattleEstimator>(12);
        ais_.clear();
        for (std::size_t p = 0; p < t.size(); ++p) {
            bh::MasterAiConfig config;
            config.rollouts = 8;  // lookahead: about a tenth of a second per turn
            config.seed = config.battle.seed = static_cast<std::uint64_t>(seed) * 100 + p;
            ais_.push_back(std::make_unique<bh::MasterAi>(config, estimator_));
        }
        undo_.clear();
        started_ = true;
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
        for (std::size_t i = 0; i < actions_.size(); ++i) {
            const bh::GameAction& a = actions_[i];
            Dictionary x;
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
            if (a.kind == bh::GameAction::Muster || a.kind == bh::GameAction::Acquire) {
                x["creature"] = creature_name(a.value);
                x["worth"] = bh::kCreatures[a.value].power * bh::kCreatures[a.value].skill;
            }
            x["unit"] = battle ? a.battle.unit : -1;
            x["target"] = battle ? a.battle.target : -1;
            out.push_back(x);
        }
        return out;
    }

    void apply(int index) {
        bh::legal_actions(state_, actions_);
        ERR_FAIL_INDEX(index, static_cast<int>(actions_.size()));
        bh::apply(state_, actions_[static_cast<std::size_t>(index)]);
    }

    // Taking moves back. The caller remembers the position before any action
    // it may want to undo, and forgets them all once the dice or another
    // player have been involved.
    void push_undo() { undo_.push_back(state_); }
    void clear_undo() { undo_.clear(); }
    int undo_depth() const { return static_cast<int>(undo_.size()); }
    void undo() {
        ERR_FAIL_COND(undo_.empty());
        state_ = undo_.back();
        undo_.pop_back();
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

    String legion_summary(int legion) const { return String(legion_text(state_, legion).c_str()); }

protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("new_game", "towers", "seed"), &Behemoth::new_game);
        ClassDB::bind_method(D_METHOD("state"), &Behemoth::state);
        ClassDB::bind_method(D_METHOD("actions"), &Behemoth::actions);
        ClassDB::bind_method(D_METHOD("apply", "index"), &Behemoth::apply);
        ClassDB::bind_method(D_METHOD("push_undo"), &Behemoth::push_undo);
        ClassDB::bind_method(D_METHOD("clear_undo"), &Behemoth::clear_undo);
        ClassDB::bind_method(D_METHOD("undo_depth"), &Behemoth::undo_depth);
        ClassDB::bind_method(D_METHOD("undo"), &Behemoth::undo);
        ClassDB::bind_method(D_METHOD("muster_chart"), &Behemoth::muster_chart);
        ClassDB::bind_method(D_METHOD("ai_choice"), &Behemoth::ai_choice);
        ClassDB::bind_method(D_METHOD("chance_choice"), &Behemoth::chance_choice);
        ClassDB::bind_method(D_METHOD("lands"), &Behemoth::lands);
        ClassDB::bind_method(D_METHOD("battle_hexes", "terrain"), &Behemoth::battle_hexes);
        ClassDB::bind_method(D_METHOD("legion_summary", "legion"), &Behemoth::legion_summary);
    }

private:
    bool started_ = false;
    bh::GameState state_{};
    std::vector<bh::GameState> undo_;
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
