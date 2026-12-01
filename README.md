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
the score sets Titan power. Players are `human`, `random`, `fast` (one-ply AI) or `deep`
(AI that judges its placements by playing the battle out); `--help` for the rest.

To measure a change to the AI, play two versions against each other, every battle both
ways round on the same dice:

    build/release/battle_lab --suite tests/scenarios/sampled.txt --batch 6 --compare --attacker deep --defender fast

## GUI

A Godot 4 front end with the masterboard, battles, and AI opponents: see [gui/README.md](gui/README.md).

## Whole games

    build/release/game_sim --players ai,ai,ai --games 1 --verbose     # watch one game's turns and engagements
    build/release/game_sim --players ai,random,random --games 200     # who wins, seats rotated

`ai` is the masterboard AI (DESIGN.md 6.4), `random` moves at random; battles are always
played by the battle AI. `ai+x` turns on an experimental change, for comparing versions.

## Battle-outcome model

A model that predicts how a battle ends from its setup, fitted to battles
played by the AI (DESIGN.md 6.3). The pipeline:

    # 1. Which legions exist: two players muster and split for 12 turns, no fighting
    build/release/legion_sim --games 20000 --turns 12 --out train/data/legions.tsv
    # 2. Play match-ups sampled from them, mostly of similar strength (about 30 min on 14 threads)
    build/release/battle_gen --legions train/data/legions.tsv --matchups 50000 --plays 2 \
        --out train/data/battles_deep.tsv
    # 3. Fit and evaluate (needs PyTorch: python3 -m venv train/.venv && train/.venv/bin/pip install torch numpy)
    build/release/battle_gen --creatures train/creatures.tsv
    train/.venv/bin/python train/battle_model.py train/data/battles_deep.tsv

`legion_sim --ask "centaur centaur lion"` shows what a legion would muster
land by land. Data and fitted weights are not committed; the commands above
reproduce them.

## Licence

GPL-2.0-only, see [LICENSE](LICENSE). Static game data is derived from the
[Colossus](https://github.com/cleka/colossus-titan) project (GPLv2).

Design and plan: [docs/DESIGN.md](docs/DESIGN.md).
