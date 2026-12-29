#include "engine/state_text.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>
#include <vector>

#include "engine/names.h"

namespace bh {
namespace {

const char* const kStageNames[] = {"Setup", "Split", "Roll", "Move", "PickEngagement", "Flee", "AttackerConcede",
                                   "DefenderConcede", "Battle", "Acquire", "Summon", "Reinforce", "Muster", "Over"};
const char* const kEntryNames[] = {"TopDefense", "Right", "RightDefense", "Bottom", "LeftDefense", "Left"};
const char* const kPhaseNames[] = {"Maneuver", "Strike", "StrikeBack", "Over"};
const char* const kPendingNames[] = {"None", "Roll", "Carry"};
const char* const kSideNames[] = {"Attacker", "Defender"};

template <std::size_t N>
int find_name(const char* const (&names)[N], std::string_view word) {
    for (std::size_t i = 0; i < N; ++i)
        if (same_name(word, names[i])) return static_cast<int>(i);
    return -1;
}

std::size_t at(int i) { return static_cast<std::size_t>(i); }
const char* creature(int c) { return kCreatures[at(c)].name; }

const char* const kFromSide[] = {"", "the right", "", "below", "", "the left"};
// "a Troll", "an Ogre".
std::string a_creature(int c) { return std::string(std::strchr("AEIOU", creature(c)[0]) ? "an " : "a ") + creature(c); }

// What the caretaker holds if nothing has gone astray: all there is, less what stands on the board.
Counts stock_left(const GameState& s) {
    Counts stock = full_stock();
    for (const Legion& l : s.legions)
        if (l.owner >= 0)
            for (int c = 0; c < kCreatureCount; ++c) stock[at(c)] = static_cast<std::uint8_t>(stock[at(c)] - l.creatures[at(c)]);
    return stock;
}

int legions_of(const GameState& s, int player) {
    int n = 0;
    for (const Legion& l : s.legions) n += l.owner == player;
    return n;
}

// Turns a player has completed before player-turn `turn`, if nobody has missed one.
int turns_before(int turn, int player, int players) { return turn - 2 >= player ? (turn - 2 - player) / players + 1 : 0; }

std::string unit_text(const BattleState& b, int u) {
    const Unit& unit = b.units[u];
    std::string text = creature(static_cast<int>(unit.type));
    if (unit.hex >= 0) text += std::string(" on ") + kBattleHexLabel[static_cast<std::size_t>(unit.hex)];
    return text;
}

}  // namespace

std::string action_text(const GameState& s, const GameAction& a) {
    using A = GameAction;
    const auto land = [](int l) { return std::to_string(kLands[static_cast<std::size_t>(l)].label); };
    switch (a.kind) {
    case A::InitialSplit:
    case A::Split: {
        std::string text = a.kind == A::Split ? "Split off" : "Titan with";
        for (int k = 0; k < a.part_size; ++k) text += std::string(" ") + creature(static_cast<int>(a.part[static_cast<std::size_t>(k)]));
        return text;
    }
    case A::DoneSplitting: return "Done splitting";
    case A::Roll: return "Roll " + std::to_string(a.value);
    case A::Mulligan: return "Mulligan: roll again";
    case A::Move: {
        std::string text = (a.teleport ? "Teleport to " : "Move to ") + land(a.land);
        if (enemy_at(s, a.land, s.mover) >= 0) text += std::string(", attacking from ") + kFromSide[a.value];
        return text;
    }
    case A::DoneMoving: return "Done moving";
    case A::Engage: return "Resolve the engagement in " + land(a.land);
    case A::Flee: return "Flee";
    case A::Concede: return "Concede";
    case A::Fight: return s.stage == Stage::Flee ? "Stand and fight" : "Fight";
    case A::Acquire: return std::string("Take an ") + creature(a.value);
    case A::Summon: return std::string("Summon the ") + creature(a.value) + " from " + land(s.legions[a.legion].land);
    case A::Muster: return "Muster " + a_creature(a.value) + " in " + land(s.legions[a.legion].land);
    case A::Decline: return "Decline";
    case A::DoneMustering: return "Done mustering";
    case A::Battle: break;
    }
    const BattleState& b = s.battle;
    const Action& x = a.battle;
    switch (x.kind) {
    case Action::Move: return unit_text(b, x.unit) + " to " + kBattleHexLabel[static_cast<std::size_t>(x.target)];
    case Action::DoneManeuver: return "Done moving";
    case Action::Strike:
        return unit_text(b, x.unit) + " strikes " + unit_text(b, x.target) + ": " + std::to_string(x.dice) + " dice, " +
               std::to_string(x.strike_number) + "+";
    case Action::DoneStrikes: return "Done striking";
    case Action::Hits: return std::to_string(x.target) + (x.target == 1 ? " hit" : " hits");
    case Action::Carry: return "Carry the excess to " + unit_text(b, x.target);
    case Action::NoCarry: return "No carry";
    case Action::Summon: return std::string("Summon the ") + creature(x.target) + " from " + land(s.legions[a.legion].land);
    case Action::Reinforce: return "Reinforce with " + a_creature(x.target);
    }
    return "?";
}


std::vector<std::string> action_lines(const GameState& s, const std::vector<GameAction>& actions) {
    const int actor = to_act(s);
    std::vector<std::string> lines;
    std::map<std::string, int> times;
    for (const GameAction& a : actions) {
        std::string line = actor < 0 ? "dice" : kPlayerName[at(actor)];
        // The legion, for what could be said of several: where it stands and what is in it.
        if (a.kind == GameAction::Split || a.kind == GameAction::Move) {
            line += " " + std::to_string(kLands[s.legions[a.legion].land].label) + " (";
            for (int c = 0, n = 0; c < kCreatureCount; ++c)
                for (int k = 0; k < s.legions[a.legion].creatures[at(c)]; ++k) line += (n++ ? " " : "") + std::string(creature(c));
            line += ")";
        }
        line += ": " + action_text(s, a);
        // Still the same (two legions alike on one land, two Ogres yet to enter the battle): the second, the third.
        const int k = ++times[line];
        lines.push_back(k > 1 ? line + " #" + std::to_string(k) : line);
    }
    return lines;
}

bool find_action(const GameState& s, std::string_view line, GameAction& out) {
    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.remove_suffix(1);
    std::size_t i = 0;  // past the number: "812. "
    while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
    std::size_t d = i;
    while (d < line.size() && std::isdigit(static_cast<unsigned char>(line[d]))) ++d;
    if (d > i && d + 1 < line.size() && line[d] == '.' && line[d + 1] == ' ') i = d + 2;
    line.remove_prefix(i);
    std::vector<GameAction> actions;
    legal_actions(s, actions);
    const std::vector<std::string> lines = action_lines(s, actions);
    for (std::size_t k = 0; k < actions.size(); ++k)
        if (lines[k] == line) return out = actions[k], true;
    return false;
}

// A record line without its number, or numbers: a game loaded and saved again was written "1. 1. Red: ..." (the loaded
// lines kept their numbers and got new ones), which nothing could read back (29 December).
static std::string_view unnumbered(std::string_view line) {
    for (;;) {
        std::size_t d = 0;
        while (d < line.size() && std::isdigit(static_cast<unsigned char>(line[d]))) ++d;
        if (d == 0 || d + 1 >= line.size() || line[d] != '.' || line[d + 1] != ' ') return line;
        line.remove_prefix(d + 2);
    }
}

std::string record_text(const std::string& start, const std::vector<std::string>& moves, bool seen) {
    std::string text = std::string("record") + (seen ? " seen" : "") + "\n" + start + "moves\n";
    for (std::size_t i = 0; i < moves.size(); ++i) text += std::to_string(i + 1) + ". " + std::string(unnumbered(moves[i])) + "\n";
    return text + "end record\n";
}

bool read_record(std::string_view text, std::string& start, std::vector<std::string>& moves, bool& seen) {
    std::istringstream lines{std::string(text)};
    int part = 0;  // 1: the start, 2: the moves
    start.clear(), moves.clear();
    for (std::string line; std::getline(lines, line);) {
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
        if (part == 0 && line == "log") return false;
        if (part == 0 && (line == "record" || line == "record seen")) part = 1, seen = line != "record";
        else if (part == 1 && line == "moves") part = 2;
        else if (part == 1) start += line + "\n";
        else if (part == 2 && line == "end record") return true;
        else if (part == 2 && !line.empty() && line[0] != '#')
            moves.push_back(unnumbered(line).size() == line.size() ? line : std::to_string(moves.size() + 1) + ". " + std::string(unnumbered(line)));
    }
    return false;
}

std::string to_text(const GameState& s) {
    std::ostringstream out;
    out << "behemoth 1\n";
    out << "game turn=" << s.turn << " stage=" << kStageNames[static_cast<int>(s.stage)] << " mover=" << kPlayerName[at(s.mover)];
    if (s.roll) out << " roll=" << static_cast<int>(s.roll);
    if (s.teleport_used) out << " teleport_used";
    if (s.summoned) out << " summoned";
    if (s.winner != -1) out << " winner=" << kPlayerName[at(s.winner)];
    out << "\n";
    for (int p = 0; p < s.player_count; ++p) {
        const PlayerState& x = s.players[p];
        out << "player " << kPlayerName[at(p)] << " tower=" << kLands[x.tower].label << " score=" << x.score << " turns=" << static_cast<int>(x.turns);
        if (x.markers != kMarkersEach - legions_of(s, p)) out << " markers=" << static_cast<int>(x.markers);
        if (!x.alive) out << " dead";
        if (x.mulligan_used) out << " mulligan_used";
        out << "\n";
    }
    int next = 0;  // the slot a legion gets if none is named
    for (int i = 0; i < kMaxLegions; ++i) {
        const Legion& l = s.legions[i];
        if (l.owner < 0) continue;
        out << "legion " << kPlayerName[at(l.owner)] << " " << kLands[l.land].label << ":";
        for (int c = 0; c < kCreatureCount; ++c)
            for (int k = 0; k < l.creatures[at(c)]; ++k) out << " " << creature(c);
        if (l.moved) out << " moved";
        if (l.mustered) out << " mustered";
        if (l.teleported) out << " teleported";
        if (l.start_land != l.land) out << " from=" << kLands[l.start_land].label;
        if (l.entry_side) out << " entered=" << kEntryNames[l.entry_side];
        if (i != next) out << " slot=" << i;
        next = i + 1;
        out << "\n";
    }
    if (s.stock != stock_left(s)) {
        out << "stock";
        for (int c = 0; c < kCreatureCount; ++c) out << " " << creature(c) << "=" << static_cast<int>(s.stock[at(c)]);
        out << "\n";
    }
    // The engagement in hand - or what is left of the last one, kept so that a saved game is the same game.
    if (s.attacker != -1 || s.defender != -1 || s.victor != -1 || s.donor != -1 || s.defender_owner || s.acquire_next || s.acquire_last ||
        s.may_summon || s.may_reinforce || s.dying || s.battle_units) {
        out << "engagement attacker=" << static_cast<int>(s.attacker) << " defender=" << static_cast<int>(s.defender)
            << " defender_owner=" << kPlayerName[at(s.defender_owner)];
        if (s.victor != -1) out << " victor=" << static_cast<int>(s.victor);
        if (s.donor != -1) out << " donor=" << static_cast<int>(s.donor);
        if (s.acquire_next) out << " acquire_next=" << s.acquire_next;
        if (s.acquire_last) out << " acquire_last=" << s.acquire_last;
        if (s.may_summon) out << " may_summon";
        if (s.may_reinforce) out << " may_reinforce";
        if (s.dying) out << " dying=" << static_cast<int>(s.dying);
        if (s.battle_units) out << " battle_units=" << static_cast<int>(s.battle_units);
        out << "\n";
    }
    if (s.stage != Stage::Battle) return out.str();
    const BattleState& b = s.battle;
    out << "battle terrain=" << kTerrainName[at(static_cast<int>(b.terrain))] << " side=" << kEntryNames[static_cast<int>(b.attacker_side)]
        << " round=" << static_cast<int>(b.round) << " phase=" << kPhaseNames[static_cast<int>(b.phase)]
        << " active=" << kSideNames[static_cast<int>(b.active)];
    if (b.pending != Pending::None) out << " pending=" << kPendingNames[static_cast<int>(b.pending)];
    const std::pair<const char*, bool> flags[] = {{"time_loss", b.time_loss}, {"summon_angel", b.summon_angel}, {"summon_archangel", b.summon_archangel},
                                                  {"defender_lost_unit", b.defender_lost_unit}, {"summon_window", b.summon_window},
                                                  {"summon_window_used", b.summon_window_used}, {"summoned", b.summoned},
                                                  {"reinforced", b.reinforced}, {"ranged", b.ranged}};
    for (const auto& [name, on] : flags)
        if (on) out << " " << name;
    if (b.reinforcements) {
        out << " reinforcements=";
        bool first = true;
        for (int c = 0; c < kCreatureCount; ++c)
            if (b.reinforcements >> c & 1) out << (first ? "" : ",") << creature(c), first = false;
    }
    if (b.arrival != -1) out << " arrival=" << static_cast<int>(b.arrival);
    if (b.striker != -1) out << " striker=" << static_cast<int>(b.striker);
    if (b.target != -1) out << " target=" << static_cast<int>(b.target);
    if (b.dice) out << " dice=" << static_cast<int>(b.dice);
    if (b.strike_number) out << " strike_number=" << static_cast<int>(b.strike_number);
    if (b.excess) out << " excess=" << static_cast<int>(b.excess);
    out << "\n";
    for (int i = 0; i < b.unit_count; ++i) {
        const Unit& u = b.units[i];
        out << "unit " << kSideNames[static_cast<int>(u.side)] << " " << creature(static_cast<int>(u.type));
        if (u.hex >= 0) out << " hex=" << kBattleHexLabel[at(u.hex)];
        if (u.power != info(u.type).power) out << " power=" << static_cast<int>(u.power);
        if (u.hits) out << " hits=" << static_cast<int>(u.hits);
        if (!u.alive) out << " dead";
        if (u.moved) out << " moved";
        if (u.struck) out << " struck";
        out << "\n";
    }
    return out.str();
}

std::string from_text(std::string_view text, GameState& out) {
    GameState s{};
    for (Legion& l : s.legions) l = Legion{};
    s.stage = Stage::Split;
    s.turn = 1;
    s.winner = s.attacker = s.defender = s.victor = s.donor = -1;
    s.battle.arrival = s.battle.striker = s.battle.target = -1;
    bool headed = false, stocked = false, battle = false;
    bool turns_given[kMaxPlayers] = {}, markers_given[kMaxPlayers] = {};
    int next_slot = 0, line_number = 0;
    std::string error;
    const auto fail = [&](const std::string& what) {
        if (error.empty()) error = "line " + std::to_string(line_number) + ": " + what;
        return false;
    };
    // A whole number within bounds, or the line fails.
    const auto number = [&](const std::string& key, const std::string& value, long low, long high, long& n) {
        char* end = nullptr;
        n = std::strtol(value.c_str(), &end, 10);
        if (value.empty() || *end || n < low || n > high)
            return fail(key + "=" + value + ": a number from " + std::to_string(low) + " to " + std::to_string(high) + " is wanted");
        return true;
    };
    const auto player = [&](const std::string& word, int& p) {
        p = find_name(kPlayerName, word);
        if (p < 0 || p >= kMaxPlayers) return fail("'" + word + "' is not a player (Red, Blue, Green, Gold, Black, Brown, in turn order)");
        return true;
    };
    const auto land = [&](const std::string& word, int& l) {
        char* end = nullptr;
        const long label = std::strtol(word.c_str(), &end, 10);
        l = word.empty() || *end ? -1 : find_land(static_cast<int>(label));
        if (l < 0) return fail("'" + word + "' is not a land of the masterboard");
        return true;
    };

    bool skipping = false;
    std::istringstream lines{std::string(text)};
    for (std::string line; error.empty() && std::getline(lines, line);) {
        ++line_number;
        std::istringstream in(line);
        std::vector<std::string> words;
        for (std::string w; in >> w;) words.push_back(w);
        if (words.empty() || words[0][0] == '#') continue;
        const std::string& kind = words[0];
        if (kind == "log") break;  // the rest is the window's
        if (kind == "record") skipping = true;  // how the game came here: read_record
        if (skipping) {
            skipping = !(words.size() == 2 && words[1] == "record" && kind == "end");
            continue;
        }
        if (kind == "knowledge" || kind == "humans" || kind == "shown") continue;  // likewise
        if (!headed) {
            if (kind != "behemoth" || words.size() != 2 || words[1] != "1") fail("the first line must be 'behemoth 1'");
            headed = true;
            continue;
        }
        // The words after the first `skip`: key=value pairs and bare flags.
        const auto each = [&](std::size_t skip, const auto& take) {
            for (std::size_t i = skip; i < words.size() && error.empty(); ++i) {
                const std::size_t eq = words[i].find('=');
                const std::string key = words[i].substr(0, eq), value = eq == std::string::npos ? "" : words[i].substr(eq + 1);
                if (!take(key, value, eq != std::string::npos) && error.empty()) fail("'" + words[i] + "' is not understood in a " + kind + " line");
            }
        };
        long n = 0;
        int p = 0, l = 0;
        if (kind == "game") {
            each(1, [&](const std::string& k, const std::string& v, bool has) {
                if (k == "turn") return number(k, v, 0, 65535, n) && (s.turn = static_cast<std::uint16_t>(n), true);
                if (k == "stage") {
                    const int stage = find_name(kStageNames, v);
                    if (stage < 0) return fail("'" + v + "' is not a stage");
                    s.stage = static_cast<Stage>(stage);
                    return true;
                }
                if (k == "mover") return player(v, p) && (s.mover = static_cast<std::int8_t>(p), true);
                if (k == "roll") return number(k, v, 0, 6, n) && (s.roll = static_cast<std::uint8_t>(n), true);
                if (k == "winner") return player(v, p) && (s.winner = static_cast<std::int8_t>(p), true);
                if (k == "teleport_used" && !has) return s.teleport_used = true;
                if (k == "summoned" && !has) return s.summoned = true;
                return false;
            });
        } else if (kind == "player") {
            if (words.size() < 2 || !player(words[1], p)) { fail("a player line names the player: player Red tower=100"); continue; }
            if (p != s.player_count) { fail("players come in turn order: Red, Blue, Green, Gold, Black, Brown"); continue; }
            ++s.player_count;
            PlayerState& x = s.players[p];
            x = {0, 255, 0, 0, true, false};
            each(2, [&](const std::string& k, const std::string& v, bool has) {
                if (k == "tower") {
                    if (!land(v, l)) return false;
                    if (kLands[at(l)].terrain != Terrain::Tower) return fail(v + " is not a Tower");
                    x.tower = static_cast<std::uint8_t>(l);
                    return true;
                }
                if (k == "score") return number(k, v, 0, 100000, n) && (x.score = static_cast<int>(n), true);
                if (k == "turns") return number(k, v, 0, 255, n) && (x.turns = static_cast<std::uint8_t>(n), turns_given[p] = true);
                if (k == "markers") return number(k, v, 0, kMaxLegions, n) && (x.markers = static_cast<std::uint8_t>(n), markers_given[p] = true);
                if (k == "dead" && !has) return x.alive = false, true;
                if (k == "mulligan_used" && !has) return x.mulligan_used = true;
                return false;
            });
            if (error.empty() && x.tower == 255) fail("a player needs its Tower: tower=100");
        } else if (kind == "legion") {
            // legion Green 3: Ogre Ogre Troll moved
            if (words.size() < 3 || !player(words[1], p)) { fail("a legion line reads: legion Red 14: Ogre Ogre Troll"); continue; }
            std::string where = words[2];
            if (!where.empty() && where.back() == ':') where.pop_back();
            if (!land(where, l)) continue;
            Legion x{};
            x.owner = static_cast<std::int8_t>(p);
            x.land = x.start_land = static_cast<std::uint8_t>(l);
            long slot = -1;
            each(3, [&](const std::string& k, const std::string& v, bool has) {
                if (k == ":") return true;
                if (!has && find_creature(k) >= 0) return ++x.creatures[at(find_creature(k))], true;
                if (k == "moved" && !has) return x.moved = true;
                if (k == "mustered" && !has) return x.mustered = true;
                if (k == "teleported" && !has) return x.teleported = true;
                if (k == "from") return land(v, l) && (x.start_land = static_cast<std::uint8_t>(l), true);
                if (k == "entered") {
                    const int side = find_name(kEntryNames, v);
                    if (side != 1 && side != 3 && side != 5) return fail("entered= takes Right, Bottom or Left");
                    x.entry_side = static_cast<std::uint8_t>(side);
                    return true;
                }
                if (k == "slot") return number(k, v, 0, kMaxLegions - 1, slot);
                return false;
            });
            if (!error.empty()) continue;
            if (slot < 0) slot = next_slot;
            if (slot >= kMaxLegions || s.legions[slot].owner >= 0) { fail("no room for this legion (slot " + std::to_string(slot) + ")"); continue; }
            if (x.height() < 1 || x.height() > kMaxLegion) { fail("a legion holds 1 to 7 creatures"); continue; }
            s.legions[slot] = x;
            next_slot = static_cast<int>(slot) + 1;
        } else if (kind == "stock") {
            stocked = true;
            each(1, [&](const std::string& k, const std::string& v, bool) {
                const int c = find_creature(k);
                return c >= 0 && number(k, v, 0, 255, n) && (s.stock[at(c)] = static_cast<std::uint8_t>(n), true);
            });
        } else if (kind == "engagement") {
            each(1, [&](const std::string& k, const std::string& v, bool has) {
                if (k == "attacker") return number(k, v, -1, kMaxLegions - 1, n) && (s.attacker = static_cast<std::int8_t>(n), true);
                if (k == "defender") return number(k, v, -1, kMaxLegions - 1, n) && (s.defender = static_cast<std::int8_t>(n), true);
                if (k == "victor") return number(k, v, -1, kMaxLegions - 1, n) && (s.victor = static_cast<std::int8_t>(n), true);
                if (k == "donor") return number(k, v, -1, kMaxLegions - 1, n) && (s.donor = static_cast<std::int8_t>(n), true);
                if (k == "defender_owner") return player(v, p) && (s.defender_owner = static_cast<std::int8_t>(p), true);
                if (k == "acquire_next") return number(k, v, 0, 32767, n) && (s.acquire_next = static_cast<std::int16_t>(n), true);
                if (k == "acquire_last") return number(k, v, 0, 32767, n) && (s.acquire_last = static_cast<std::int16_t>(n), true);
                if (k == "dying") return number(k, v, 0, 63, n) && (s.dying = static_cast<std::uint8_t>(n), true);
                if (k == "battle_units") return number(k, v, 0, kMaxUnits, n) && (s.battle_units = static_cast<std::uint8_t>(n), true);
                if (k == "may_summon" && !has) return s.may_summon = true;
                if (k == "may_reinforce" && !has) return s.may_reinforce = true;
                return false;
            });
        } else if (kind == "battle") {
            battle = true;
            BattleState& b = s.battle;
            const std::map<std::string, bool*> flags = {{"time_loss", &b.time_loss}, {"summon_angel", &b.summon_angel}, {"summon_archangel", &b.summon_archangel},
                                                        {"defender_lost_unit", &b.defender_lost_unit}, {"summon_window", &b.summon_window},
                                                        {"summon_window_used", &b.summon_window_used}, {"summoned", &b.summoned},
                                                        {"reinforced", &b.reinforced}, {"ranged", &b.ranged}};
            each(1, [&](const std::string& k, const std::string& v, bool has) {
                if (!has) return flags.count(k) && (*flags.at(k) = true);
                int i = -1;
                if (k == "terrain") return (i = find_terrain(v)) >= 0 ? (b.terrain = static_cast<Terrain>(i), true) : fail("'" + v + "' is not a terrain");
                if (k == "side") return (i = find_name(kEntryNames, v)) == 1 || i == 3 || i == 5 ? (b.attacker_side = static_cast<EntrySide>(i), true) : fail("side= takes Right, Bottom or Left");
                if (k == "phase") return (i = find_name(kPhaseNames, v)) >= 0 ? (b.phase = static_cast<Phase>(i), true) : fail("'" + v + "' is not a phase");
                if (k == "active") return (i = find_name(kSideNames, v)) >= 0 ? (b.active = static_cast<Side>(i), true) : fail("active= takes Attacker or Defender");
                if (k == "pending") return (i = find_name(kPendingNames, v)) >= 0 ? (b.pending = static_cast<Pending>(i), true) : fail("'" + v + "' is not None, Roll or Carry");
                if (k == "round") return number(k, v, 1, 7, n) && (b.round = static_cast<std::uint8_t>(n), true);
                if (k == "reinforcements") {
                    std::istringstream list(v);
                    for (std::string name; std::getline(list, name, ',');) {
                        if (find_creature(name) < 0) return fail("'" + name + "' is not a creature");
                        b.reinforcements |= 1u << find_creature(name);
                    }
                    return true;
                }
                if (k == "arrival") return number(k, v, -1, kMaxUnits - 1, n) && (b.arrival = static_cast<std::int8_t>(n), true);
                if (k == "striker") return number(k, v, -1, kMaxUnits - 1, n) && (b.striker = static_cast<std::int8_t>(n), true);
                if (k == "target") return number(k, v, -1, 127, n) && (b.target = static_cast<std::int8_t>(n), true);
                if (k == "dice") return number(k, v, 0, 255, n) && (b.dice = static_cast<std::uint8_t>(n), true);
                if (k == "strike_number") return number(k, v, 0, 7, n) && (b.strike_number = static_cast<std::uint8_t>(n), true);
                if (k == "excess") return number(k, v, 0, 255, n) && (b.excess = static_cast<std::uint8_t>(n), true);
                return false;
            });
        } else if (kind == "unit") {
            // unit Attacker Ogre hex=A2 hits=3
            BattleState& b = s.battle;
            const int side = words.size() > 2 ? find_name(kSideNames, words[1]) : -1, type = words.size() > 2 ? find_creature(words[2]) : -1;
            if (side < 0 || type < 0) { fail("a unit line reads: unit Attacker Ogre hex=A2"); continue; }
            if (b.unit_count >= kMaxUnits) { fail("too many units"); continue; }
            Unit& u = b.units[b.unit_count++];
            u = Unit{static_cast<Creature>(type), static_cast<Side>(side), kOffboard, static_cast<std::uint8_t>(kCreatures[at(type)].power), 0, true, false, false};
            each(3, [&](const std::string& k, const std::string& v, bool has) {
                if (k == "hex") return find_hex(v) >= 0 ? (u.hex = static_cast<std::int8_t>(find_hex(v)), true) : fail("'" + v + "' is not a hex of the battlefield");
                if (k == "power") return number(k, v, 1, 255, n) && (u.power = static_cast<std::uint8_t>(n), true);
                if (k == "hits") return number(k, v, 0, 255, n) && (u.hits = static_cast<std::uint8_t>(n), true);
                if (k == "dead" && !has) return u.alive = false, true;
                if (k == "moved" && !has) return u.moved = true;
                if (k == "struck" && !has) return u.struck = true;
                return false;
            });
        } else {
            fail("'" + kind + "' is not a kind of line (game, player, legion, stock, engagement, battle, unit)");
        }
    }
    if (!error.empty()) return error;
    line_number = 0;
    const auto wrong = [&](const std::string& what) { return "the game as a whole: " + what; };
    if (!headed) return wrong("the first line must be 'behemoth 1'");
    if (s.player_count < 2) return wrong("at least two players are wanted");
    if (s.mover < 0 || s.mover >= s.player_count) return wrong("the mover is not one of the players");
    if (s.winner >= s.player_count || s.defender_owner >= s.player_count) return wrong("a player is named who is not in the game");
    if (s.stage == Stage::Move && (s.roll < 1 || s.roll > 6)) return wrong("stage=Move needs the roll: roll=1 to roll=6");
    for (int i = 0; i < kMaxLegions; ++i)
        if (s.legions[i].owner >= s.player_count) return wrong("a legion belongs to a player who is not in the game");
    for (int p = 0; p < s.player_count; ++p) {
        if (!turns_given[p]) s.players[p].turns = static_cast<std::uint8_t>(std::min(255, turns_before(s.turn, p, s.player_count)));
        if (!markers_given[p]) {
            if (legions_of(s, p) > kMarkersEach) return wrong("a player has more than twelve legions");
            s.players[p].markers = static_cast<std::uint8_t>(kMarkersEach - legions_of(s, p));
        }
    }
    if (!stocked) {
        const Counts all = full_stock();
        Counts used{};
        for (const Legion& l : s.legions)
            if (l.owner >= 0)
                for (int c = 0; c < kCreatureCount; ++c) {
                    used[at(c)] = static_cast<std::uint8_t>(used[at(c)] + l.creatures[at(c)]);
                    if (used[at(c)] > all[at(c)]) return wrong(std::string("there are only ") + std::to_string(all[at(c)]) + " of the " + creature(c));
                }
        s.stock = stock_left(s);
    }
    const auto in_use = [&](int legion) { return legion >= 0 && s.legions[legion].owner >= 0; };
    const bool engaged = s.stage == Stage::Flee || s.stage == Stage::AttackerConcede || s.stage == Stage::DefenderConcede || s.stage == Stage::Battle;
    if (engaged && (!in_use(s.attacker) || !in_use(s.defender))) return wrong("this stage needs an engagement line naming the two legions' slots");
    if (s.stage == Stage::Acquire && !in_use(s.victor)) return wrong("stage=Acquire needs the victor's slot in the engagement line");
    if ((s.stage == Stage::Battle) != battle) return wrong("a battle line goes with stage=Battle, and only with it");
    BattleState& b = s.battle;
    std::fill(std::begin(b.occupant), std::end(b.occupant), std::int8_t{-1});
    for (int i = 0; i < b.unit_count; ++i) {
        const Unit& u = b.units[i];
        if (!u.alive || u.hex < 0) continue;
        if (b.occupant[u.hex] >= 0) return wrong(std::string("two units stand on ") + kBattleHexLabel[at(u.hex)]);
        b.occupant[u.hex] = static_cast<std::int8_t>(i);
    }
    if (b.arrival >= b.unit_count || (b.pending != Pending::None && (b.striker >= b.unit_count))) return wrong("the battle names a unit that is not there");
    out = s;
    return "";
}

}  // namespace bh
