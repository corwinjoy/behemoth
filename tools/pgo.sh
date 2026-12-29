#!/bin/bash
# A profile-guided build of the release tools (on the laptop, 29 December: decisions 6% faster, battles 13%, on top of the plain build): build to record,
# decide two positions and fight a few battles, rebuild using what was recorded. The profile is this machine's and this
# source's: run it again after a pull that changes ai/ or engine/, or build plainly (cmake --build --preset release)
# and lose only the speed.   tools/pgo.sh [JOBS]
set -e
j=${1:-3}; rm -rf build/pgo
cmake --preset release -DBEHEMOTH_PGO=generate > /dev/null && cmake --build --preset release -j $j --target game_sim battle_lab
for f in $(ls tests/positions/flagged/*.behemoth | head -2); do build/release/game_sim --explain "$f" --rollouts 32 --threads 4 > /dev/null; done
build/release/battle_lab --batch 4 --seed 11 --threads 4 --game-stakes 50 --base-tree 4,6 --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5 --attacker deep --defender deep+x "plains right A: cyclops cyclops lion lion | D: titan gargoyle gargoyle centaur centaur lion cyclops" > /dev/null
cmake --preset release -DBEHEMOTH_PGO=use > /dev/null && cmake --build --preset release -j $j
