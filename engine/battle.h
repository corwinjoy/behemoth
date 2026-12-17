// The tactical battle (RULES.md section 8) as a state machine:
//
//     to_act(state)         who decides next - a side, or Chance for dice
//     legal_actions(state)  everything that actor may do
//     apply(state, action)  do it
//
// The engine never rolls dice: when a strike needs resolving the actor is
// Chance and the legal actions are the possible hit counts, each with a
// probability(). A game samples one, a search enumerates them.
//
// BattleState is a plain value: copy it freely.
#pragma once

#include <cstdint>
#include <vector>

#include "engine/data.h"

namespace bh {

enum class Side : std::uint8_t { Attacker, Defender };
constexpr Side other(Side s) { return s == Side::Attacker ? Side::Defender : Side::Attacker; }

inline constexpr int kMaxLegion = 7;
inline constexpr int kMaxUnits = 16;  // 7 per side, plus one summoned / reinforced each
inline constexpr int kBattleRounds = 7;
inline constexpr int kOffboard = -1;

constexpr std::uint32_t creature_bit(Creature c) { return 1u << static_cast<unsigned>(c); }

struct BattleSetup {
    Terrain terrain = Terrain::Plains;
    EntrySide attacker_side = EntrySide::Bottom;  // forced to Bottom in the Tower
    std::vector<Creature> attacker, defender;
    int attacker_score = 0, defender_score = 0;   // sets Titan power
    bool summon_angel = false, summon_archangel = false;  // available to the attacker
    std::uint32_t reinforcements = 0;  // creature_bit()s the defender may muster in round 4
};

struct Unit {
    Creature type;
    Side side;
    std::int8_t hex;     // kOffboard until it enters
    std::uint8_t power;  // differs from the table only for the Titan
    std::uint8_t hits;
    bool alive;          // false once removed from the battle
    bool moved;
    bool struck;

    bool slain() const { return hits >= power; }  // stays on its hex until the strike phase ends
    int value() const { return power * info(type).skill; }
};

enum class Phase : std::uint8_t { Maneuver, Strike, StrikeBack, Over };
enum class Pending : std::uint8_t { None, Roll, Carry };

struct BattleState {
    Terrain terrain;
    EntrySide attacker_side;
    std::uint8_t round;  // 1..7
    Phase phase;
    Pending pending;
    Side active;         // whose maneuver this half-round is; that side strikes first
    bool time_loss;

    std::uint8_t unit_count;
    Unit units[kMaxUnits];
    std::int8_t occupant[kBattleHexCount];  // unit index, or -1

    // Summoning (attacker) and reinforcing (defender).
    bool summon_angel, summon_archangel;
    std::uint32_t reinforcements;
    bool defender_lost_unit;  // a defending creature has been slain
    bool summon_window;       // attacker may summon during this maneuver
    bool summon_window_used;
    bool summoned, reinforced;
    std::int8_t arrival;      // unit summoned / mustered this maneuver, or -1

    // The strike being resolved while pending != None.
    std::int8_t striker, target;
    std::uint8_t dice, strike_number, excess;
    bool ranged;

    const Battleland& map() const { return kBattlelands[static_cast<int>(terrain)]; }
    EntrySide entry_side(Side s) const {
        const int a = static_cast<int>(attacker_side);
        return static_cast<EntrySide>(s == Side::Attacker ? a : (a + 3) % 6);
    }
};

struct Action {
    enum Kind : std::uint8_t {
        Move,          // unit -> hex `target`
        DoneManeuver,
        Strike,        // unit strikes unit `target` rolling `dice` at `strike_number`
        DoneStrikes,
        Hits,          // chance: `target` dice hit
        Carry,         // excess hits go to unit `target`
        NoCarry,
        Summon,        // attacker brings on creature `target` (Angel or Archangel)
        Reinforce,     // defender musters creature `target`
    };
    Kind kind;
    std::int8_t unit = -1;
    std::int8_t target = -1;
    std::uint8_t dice = 0;
    // May be higher than needed, and `dice` lower: declared so that excess
    // hits can carry over to a harder target (rulebook 12.4, 12.5).
    std::uint8_t strike_number = 0;

    bool operator==(const Action&) const = default;
};

enum class Actor : std::uint8_t { Attacker, Defender, Chance, Nobody };

struct BattleResult {
    bool attacker_eliminated, defender_eliminated;
    bool time_loss;  // attacker ran out of rounds: defender wins, no points
    bool attacker_titan_dead, defender_titan_dead;
    int attacker_points, defender_points;
};

BattleState start_battle(const BattleSetup&);
Actor to_act(const BattleState&);
std::uint32_t reinforcements_now(const BattleState&);  // what the defender's living creatures may muster in round 4
void legal_actions(const BattleState&, std::vector<Action>& out);  // clears `out` first
double probability(const BattleState&, const Action& chance_action);
// The chance outcome selected by a uniform random number u in [0, 1).
Action chance_outcome(const BattleState&, double u);
void apply(BattleState&, const Action&);
BattleResult result(const BattleState&);  // meaningful once phase == Over

// --- rules queries, also used by tests and the battle lab ---------------------

int titan_power(int score);
int hex_range(int hex1, int hex2);  // counts both end hexes; adjacent = 2
bool los_blocked(const BattleState&, int hex1, int hex2);
bool in_contact(const BattleState&, int unit, bool count_slain);
// Bitmask of the units `unit` could make a normal (adjacent) strike on now.
std::uint32_t melee_targets(const BattleState&, int unit);
// Bitmask of the hexes from which a unit on `hex` can be struck (adjacent, no cliff between).
std::uint32_t contact_hexes(const BattleState&, int hex);
// True if `striker` could make a normal (adjacent) strike on `target` now.
bool can_melee(const BattleState&, int striker, int target);
// Bitmask of hexes the unit could move to now.
std::uint32_t reachable(const BattleState&, int unit);
// A unit not in contact with anyone can only rangestrike.
bool can_rangestrike(const BattleState&, int striker, int target);
int strike_dice(const BattleState&, int striker, int target);
int strike_number(const BattleState&, int striker, int target);
// Bitmask of units that excess hits from this strike could be carried to.
std::uint32_t carry_targets(const BattleState&, int striker, int target, int dice, int strike_number);

// For tests and the battle lab: an empty battle to place units into.
BattleState empty_battle(Terrain, EntrySide attacker_side = EntrySide::Bottom);
int add_unit(BattleState&, Side, Creature, int hex, int titan_score = 0);

}  // namespace bh
