#!/bin/sh
# Self-play trial of MasterAiConfig::flee_battle (DESIGN.md 6.7, "Fleeing"):
# at a flee choice the lookahead decides, each rollout playing the battle at
# hand (1: by the estimate's quick players, 2: by the player's own battle AI)
# and going on from what is left, instead of fleeing by the planner's formula.
#
#   tools/flee_trial.sh [GAMES] [GAME_SIM]
#
# Three-player games, every player a hidden-information lookahead player,
# seats rotating. For each mode: one seat with the change (+x) against two
# without, then two with against one without. With no effect every seat wins
# a third; with G games the standard error of one seat's share is about
# 47/sqrt(G) points (0.9 at 3000).
set -e
games=${1:-3000}
sim=${2:-build/release/game_sim}
for mode in 1 2; do
    for players in ai+r+h+x,ai+r+h,ai+r+h ai+r+h+x,ai+r+h+x,ai+r+h; do
        echo "== flee_battle=$mode  $players  ($games games)"
        "$sim" --players "$players" --games "$games" --rollouts 16 --x flee_battle=$mode | tail -5
    done
done
