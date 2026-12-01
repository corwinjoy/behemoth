A modern implementation of the Titan board game.

## Build

    cmake --preset dev        # Debug + sanitizers; or: release
    cmake --build --preset dev
    ctest --preset dev

Needs CMake 3.24+ and a C++20 compiler (GCC, Clang or MSVC).

## Battle lab

Set up any battle and watch it, play it, or run it many times:

    build/release/battle_lab "mountains bottom A[300]: titan lion lion minotaur | D: troll troll ranger | summon=angel reinforce=troll"
    build/release/battle_lab --attacker human "tower bottom A: ogre ogre lion | D: centaur gargoyle"
    build/release/battle_lab --batch 100000 "plains left A: lion lion | D: troll ranger"

A scenario is `<terrain> <left|bottom|right> A[score]: creatures | D[score]: creatures | options`;
the score sets Titan power. Players are `human` or `random` for now (`--help` for the rest).

## Legion distribution

Which legions exist when, if two players muster and split without fighting
(input for choosing battles to simulate):

    build/release/legion_sim --games 20000 --turns 16 --out legions.tsv

## Licence

GPL-2.0-only, see [LICENSE](LICENSE). Static game data is derived from the
[Colossus](https://github.com/cleka/colossus-titan) project (GPLv2).

Design and plan: [docs/DESIGN.md](docs/DESIGN.md).
