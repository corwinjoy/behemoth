# Behemoth

A modern implementation of the Titan board game: a rules engine, AI
opponents and a desktop GUI.

- **Engine** (`engine/`): the full game for 2 to 6 players, in
  dependency-free C++20.
- **AI** (`ai/`): a battle player, and a masterboard player that looks
  ahead by rollouts judged by a small neural network.
- **GUI** (`gui/`): a Godot 4 front end with the masterboard, battles, a
  battle simulator and AI hints.

## Play

On Linux, from a fresh clone:

    ./build.sh      # builds everything; downloads Godot into gui/.tools if you have none
    ./run.sh        # starts the game

On Windows, or to do it by hand: [gui/README.md](gui/README.md).

## Build and test

    cmake --preset release        # or: dev (Debug + sanitizers)
    cmake --build --preset release
    ctest --preset release

Needs CMake 3.24+ and a C++20 compiler (GCC, Clang or MSVC). This builds
the libraries, the tests and the command-line tools below into
`build/release/`.

## Command-line tools

Each prints its options with `--help`.

**`battle_lab`** sets up one battle to watch, play, or run many times. A
scenario is `<terrain> <left|bottom|right> A[score]: creatures | D[score]:
creatures | options`; players are `human`, `random`, `fast` or `deep`.

    build/release/battle_lab "mountains bottom A[300]: titan lion lion minotaur | D: troll troll ranger | summon=angel reinforce=troll"
    build/release/battle_lab --attacker human "tower bottom A: ogre ogre lion | D: centaur gargoyle"
    build/release/battle_lab --batch 100000 "plains left A: lion lion | D: troll ranger"

**`game_sim`** plays whole games between AI players and reports who wins.

    build/release/game_sim --players ai,ai,ai --games 1 --verbose        # watch one game
    build/release/game_sim --players model+r,model,model --games 600     # lookahead against the one-turn planner
    build/release/game_sim --explain saves/game.behemoth --at 40         # what the AI saw and thought at move 40

| Player | Is |
|---|---|
| `random` | moves at random |
| `ai` | the one-turn planner, battles estimated by playouts |
| `model` | the same with the fitted battle model: much faster |
| `+r` | adds lookahead by rollouts |
| `+h` | sees only what the rules show of other legions |
| `+x` | has the change under trial (`--x name=value`) |

**`battle_gen`** plays recorded battles many times to make training data
(below); **`legion_sim`** musters legions without fighting, for sampling
match-ups (`--help` on each, and DESIGN.md §6.3).

## Changing the AI

To measure a change, play it against the current player (the full rule is
in [CONTRIBUTING.md](CONTRIBUTING.md)):

    build/release/game_sim --players model+r+x,model+r,model+r --games 3000 --x name=value
    build/release/battle_lab --suite tests/scenarios/sampled.txt --batch 6 --compare --attacker deep --defender fast

## Retraining the models

The AI's three fitted models are checked in as generated tables
(`ai/*_generated.inc`); retraining is only needed after changing how the
AI plays. Python needs `numpy`, `scikit-learn` and, for the networks,
`torch`.

**Position network** (each player's chance of winning; DESIGN.md §6.5):

    build/release/game_sim --players model,model,model --games 100000 --record-net train/data/att
    build/release/game_sim --players model+r,model+r,model+r --games 10000 --rollouts 4 --record-net train/data/att_n1
    python train/standing_net.py train/data/att train/data/att_n1      # writes ai/standing_net_generated.inc

**Linear position estimate** (the `+l` players' judge):

    build/release/game_sim --players model,model,model --games 30000 --record train/data/standing.tsv
    python train/standing_model.py train/data/standing.tsv             # writes ai/standing_generated.inc

**Battle-outcome model** (how a battle ends, from its setup; DESIGN.md §6.3):

    build/release/game_sim --players model,model,model --games 30000 --record-battles train/data/battles/setups.tsv
    build/release/battle_gen --setups train/data/battles/setups.tsv --plays 8 --player fast --out train/data/battles/fast8.tsv
    python train/battle_net.py train/data/battles/fast8.tsv --epochs 20 --layers 2 --width 64 --products 0 --export 1
                                                                       # writes ai/battle_net_generated.inc

## Documentation

| | |
|---|---|
| [gui/README.md](gui/README.md) | Installing, building and using the GUI |
| [docs/AI.md](docs/AI.md) | How the AI plays: the algorithms and where they are |
| [docs/MASTERBOARD_RESEARCH.md](docs/MASTERBOARD_RESEARCH.md) | Research and plan for multi-legion strategy |
| [docs/design/](docs/design/README.md) | The design as built, section by section |
| [docs/design/history/](docs/design/history/README.md) | How each part came about: every trial up to December 2026 with its numbers |
| [docs/experiments/](docs/experiments/README.md) | The research plan and the record of trials since |
| [docs/rules/RULES.md](docs/rules/RULES.md) | The rules as implemented |
| [docs/SAVE_FORMAT.md](docs/SAVE_FORMAT.md) | Saved games and snapshots |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to contribute and how AI changes are measured |
| [docs/RELEASING.md](docs/RELEASING.md) | Outline for making release binaries |

## Licence

GPL-2.0-only (see [LICENSE](LICENSE)), as is
[Colossus](https://github.com/cleka/colossus-titan), from which the static
data and the artwork come. "Titan" is a trademark of its owner; this
project is not affiliated with it.
