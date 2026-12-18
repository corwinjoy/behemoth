// The whole game (RULES.md sections 2-7 and 9) as a state machine, in the
// same shape as the battle engine:
//
//     to_act(state)         a player index, kChance for dice, kNobody when over
//     legal_actions(state)  everything that actor may do
//     apply(state, action)  do it
//
// A battle is a BattleState held inside the GameState; its actions are passed
// through wrapped in a GameAction. GameState is a plain value: copy it freely.
//
// Not modelled (RULES.md 10): negotiated agreements, concession once a battle
// has begun, and which creatures a player must reveal - the state holds every
// legion's full contents and hiding them is the caller's business.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "engine/battle.h"
#include "engine/masterboard.h"

namespace bh {

inline constexpr int kMaxPlayers = 6;
inline constexpr int kMarkersEach = 12;
inline constexpr int kMaxLegions = kMaxPlayers * kMarkersEach;
inline constexpr int kChance = -1;
inline constexpr int kNobody = -2;

enum class Stage : std::uint8_t {
    Setup,            // each player divides the starting creatures between two legions
    Split,
    Roll,             // chance
    Move,
    PickEngagement,   // mover chooses which engagement to resolve next
    Flee,             // defender: flee or stand
    AttackerConcede,  // mover: concede or fight
    DefenderConcede,  // defender: concede or fight
    Battle,
    Acquire,          // winner: take an Angel / Archangel for points
    Summon,           // winning attacker that has not summoned this turn
    Reinforce,        // winning defender that has not mustered this turn
    Muster,
    Over,
};

struct Legion {
    std::int8_t owner = -1;  // -1: slot not in use
    std::uint8_t land;
    std::uint8_t start_land;  // where it stood when this turn's movement began
    std::uint8_t entry_side;  // EntrySide by which it entered an enemy's land this turn
    bool moved, mustered, teleported;
    Counts creatures;

    int height() const {
        int n = 0;
        for (std::uint8_t c : creatures) n += c;
        return n;
    }
    int count(Creature c) const { return creatures[static_cast<std::size_t>(c)]; }
};

struct PlayerState {
    int score;
    std::uint8_t tower;    // land index
    std::uint8_t markers;  // legion markers not on the board
    std::uint8_t turns;    // turns completed
    bool alive;
    bool mulligan_used;
};

struct GameState {
    std::uint8_t player_count;
    PlayerState players[kMaxPlayers];  // in turn order
    Legion legions[kMaxLegions];
    Counts stock;  // the caretaker's stacks

    Stage stage;
    std::int8_t mover;       // whose turn; during Setup, who divides next
    std::uint8_t roll;
    std::uint16_t turn;      // player-turns begun, from 1
    bool teleport_used;      // one teleport per turn
    bool summoned;           // one summon per engagement phase
    std::int8_t winner;      // once Over: the player left, or -1 for a draw

    // The engagement being resolved.
    std::int8_t attacker, defender;  // legion indices
    std::int8_t defender_owner;      // kept: the legion itself may be gone
    std::int8_t victor;              // legion that won it, or -1
    std::int16_t acquire_next, acquire_last;  // hundreds of points still to be taken as angels
    bool may_summon, may_reinforce;
    std::uint8_t dying;              // bit per player whose Titan has just been lost
    std::int8_t donor;               // legion the angel summoned in this battle comes from
    std::uint8_t battle_units;       // units the battle started with
    BattleState battle;
};

struct GameAction {
    enum Kind : std::uint8_t {
        InitialSplit,   // `part`: the three creatures that go with the Titan
        Split,          // `legion` sheds `part` as a new legion in the same land
        DoneSplitting,
        Roll,           // chance: `value` 1..6
        Mulligan,       // first turn only: roll again
        Move,           // `legion` to `land`; `value` is the EntrySide if that starts an engagement
        DoneMoving,
        Engage,         // resolve the engagement in `land` next
        Flee,
        Concede,
        Fight,          // decline to flee / decline to concede
        Battle,         // `battle`; for a Summon, `legion` is where the angel comes from
        Acquire,        // `value`: Creature (Angel or Archangel)
        Summon,         // after the battle: `value` Creature from `legion`
        Muster,         // `legion` takes Creature `value`
        Decline,        // pass up the angel, summon or reinforcement on offer
        DoneMustering,
    };
    Kind kind;
    std::int8_t legion = -1;
    std::int8_t land = -1;
    std::uint8_t value = 0;
    bool teleport = false;
    std::uint8_t part_size = 0;
    std::array<Creature, 5> part{};
    Action battle{Action::DoneManeuver};

    bool operator==(const GameAction&) const = default;
};

// `towers` are the players' Tower labels (100..600), all different. Players
// are numbered in turn order: highest Tower first.
GameState new_game(const std::vector<int>& towers);

int to_act(const GameState&);
void legal_actions(const GameState&, std::vector<GameAction>& out);  // clears `out` first
double probability(const GameState&, const GameAction& chance_action);
void apply(GameState&, const GameAction&);
// For a table's log: the half points each player has been given for a put-out player's remaining legions,
// which earn no Angels, added up on this thread since the caller last zeroed it. Not part of the game's state.
int* elimination_half_points();

// For simulations that settle battles without playing them: with stage ==
// Battle, mark the units of `battle` that are to die (alive = false), then
// call this to end the battle there and book the result. One side at least
// must be wiped out, unless the attacker is to lose on time.
void end_battle(GameState&, bool time_loss);

// --- queries ----------------------------------------------------------------

int titan_power_of(const GameState&, int player);
int legion_value(const GameState&, int legion);  // points it is worth to whoever destroys it
// The legion (other than `except`) that `player` has in `land`, or -1.
int legion_at(const GameState&, int land, int player, int except = -1);
// The enemy legion of `player` in `land`, or -1.
int enemy_at(const GameState&, int land, int player);

// The battle that `attacker` (a legion of the mover's) entering `defender`'s
// land by `side` would be, with what each could summon or muster.
BattleSetup battle_setup(const GameState&, int attacker, int defender, EntrySide side);

}  // namespace bh
