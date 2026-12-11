// A game as text that a person can read and write: saved games, snapshots
// and hand-made scenarios (docs/SAVE_FORMAT.md). One thing per line:
//
//   behemoth 1
//   game turn=21 stage=Move mover=Green roll=3
//   player Red tower=600 score=24
//   legion Green 3: Ogre Ogre Troll
//
// Lines of the kinds `knowledge`, `humans` and `shown`, and everything
// from a line `log` on, belong to the program that wrote the file and are
// passed over here.
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "engine/game.h"

namespace bh {

inline constexpr const char* kPlayerName[kMaxPlayers] = {"Red", "Blue", "Green", "Gold", "Black", "Brown"};  // in turn order

std::string to_text(const GameState&);
// Empty if `out` was read; otherwise what is wrong, and on which line.
std::string from_text(std::string_view text, GameState& out);

// A game record: the position a game began from and every action since, the
// dice among them, one to a line, so that a game can be played over to any
// point - with what each player had seen by then - and a position from it kept
// as a test case. In a file it stands between the lines `record` and `end record`:
//
//   record
//   behemoth 1
//   ...                       (the position at the start)
//   moves
//   1. Red: Titan with Centaur Centaur Gargoyle
//   2. dice: Roll 3
//   3. Red 600 (Centaur Centaur Gargoyle Titan): Move to 134
//   end record
//
// What an action is called ("Move to 134"), and the lines of a record for the
// legal actions of a position, no two alike: who acts and, for a legion's split
// or move, where it stands and what is in it.
std::string action_text(const GameState&, const GameAction&);
std::vector<std::string> action_lines(const GameState&, const std::vector<GameAction>& legal);
// The legal action of `s` that a record's line names (its number may be left out).
bool find_action(const GameState& s, std::string_view line, GameAction& out);
// `seen`: the game began with every legion seen by all (taken up from a position without a record).
std::string record_text(const std::string& start, const std::vector<std::string>& moves, bool seen);
// False if `text` holds no whole record.
bool read_record(std::string_view text, std::string& start, std::vector<std::string>& moves, bool& seen);

}  // namespace bh
