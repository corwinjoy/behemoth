#!/bin/sh
# Self-play trial of MasterAiConfig::flee_battle and attack_battle (DESIGN.md
# 6.7, "Fleeing" and "Attacks with an Angel to summon"): the lookahead's
# rollouts fight the battle in hand and go on from what it leaves, instead of
# drawing its outcome from the model.
#   flee_battle    at a flee choice, and the lookahead decides rather than
#                  the planner's formula
#   attack_battle  for a move: the battles of the turn in hand
# Each is 1 (fought by the estimate's quick players) or 2 (by the player's
# own battle AI).
#
#   tools/played_battle_trial.sh [GAMES] [GAME_SIM]
#
# Three-player games, every player a hidden-information lookahead player,
# seats rotating. For each setting: one seat with the change (+x) against two
# without, then two with against one without. With no effect every seat wins
# a third; with G games the standard error of one seat's share is about
# 47/sqrt(G) points (0.9 at 3000).
set -e
games=${1:-3000}
sim=${2:-build/release/game_sim}
for x in attack_battle=2 flee_battle=2 flee_battle=2,attack_battle=2 flee_battle=1,attack_battle=1; do
    for players in ai+r+h+x,ai+r+h,ai+r+h ai+r+h+x,ai+r+h+x,ai+r+h; do
        echo "== $x  $players  ($games games)"
        "$sim" --players "$players" --games "$games" --rollouts 16 --x "$x" | tail -5
    done
done
