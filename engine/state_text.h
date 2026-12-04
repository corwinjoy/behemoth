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

#include "engine/game.h"

namespace bh {

inline constexpr const char* kPlayerName[kMaxPlayers] = {"Red", "Blue", "Green", "Gold", "Black", "Brown"};  // in turn order

std::string to_text(const GameState&);
// Empty if `out` was read; otherwise what is wrong, and on which line.
std::string from_text(std::string_view text, GameState& out);

}  // namespace bh
