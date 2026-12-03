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

    build/release/game_sim --players model+r,model,model --games 600  # lookahead against the one-turn planner

`ai` is the masterboard AI's one-turn planner with battles estimated by playouts, `model`
the same with the fitted battle model (much faster), `random` moves at random; battles are
always played by the battle AI. `+r` adds lookahead by rollouts (DESIGN.md 6.4), `+x` turns
on an experimental change, for comparing versions.

The lookahead judges positions by a fitted estimate of each player's chance of winning:

    build/release/game_sim --players model,model,model --games 30000 --record train/data/standing.tsv
    train/.venv/bin/python train/standing_model.py train/data/standing.tsv   # writes ai/standing_generated.inc

Since the network below became the lookahead's judge, the linear estimate is the `+l`
variant (`model+r+l`). The network reads every legion, lets them attend to one another by
who can reach whom, and gives each player's chance of winning (DESIGN.md 6.5):

    build/release/game_sim --players model,model,model --games 100000 --record-net train/data/att
    build/release/game_sim --players model+r,model+r,model+r --games 10000 --rollouts 4 --record-net train/data/att_n1
    train/.venv/bin/python train/standing_net.py train/data/att train/data/att_n1   # writes ai/standing_net_generated.inc

## Battle-outcome model

A model that predicts how a battle ends from its setup, fitted to battles
played by the AI (DESIGN.md 6.3). The pipeline:

    # 1. Which legions exist: two players muster and split for 12 turns, no fighting
    build/release/legion_sim --games 20000 --turns 12 --out train/data/legions.tsv
    # 2. Play match-ups sampled from them, mostly of similar strength, on every terrain (3 minutes)
    build/release/battle_gen --legions train/data/legions.tsv --matchups 250000 --plays 2 --player fast \
        --out train/data/battles_fast.tsv
    # 3. Compare model families (regressions, boosted trees), and the neural network
    train/.venv/bin/python train/battle_families.py train/data/battles_fast.tsv
    train/.venv/bin/python train/battle_model.py train/data/battles_fast.tsv
    # 4. The model the engine uses is fitted to the battles of real games instead:
    #    record them, play each 8 times, fit, and write ai/battle_net_generated.inc
    build/release/game_sim --players model,model,model --games 30000 --record-battles train/data/battles/setups.tsv
    build/release/battle_gen --setups train/data/battles/setups.tsv --plays 8 --player fast \
        --out train/data/battles/fast8.tsv
    train/.venv/bin/python train/battle_net.py train/data/battles/fast8.tsv \
        --epochs 20 --layers 2 --width 64 --products 0 --export 1

Python needs `numpy`, `scikit-learn` and (for the network only) `torch`.
