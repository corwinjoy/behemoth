#!/bin/sh
# A self-play trial of one change, the way CONTRIBUTING.md asks: one seat
# with it (+x) against two without, then two with against one without.
#
#   tools/trial.sh NAME "x=settings" [GAMES] [BASE] [more game_sim options]
#   tools/trial.sh E002-joint "joint=2" 3000 model+r --rollouts 16
#
# BASE is the player every seat is (default model+r: lookahead, battles by
# the fitted model, the quick one; ai+r+h for the real thing, hidden).
# Output goes to the screen and to docs/experiments/results/NAME.log, which is committed with the
# experiment: quote its lines in the experiment's file.
# With no effect every seat wins a third; one seat's share has a standard
# error of about 47/sqrt(GAMES) points (0.9 at 3000).
set -e
name=$1; x=$2; games=${3:-3000}; base=${4:-model+r}
[ $# -ge 2 ] || { sed -n 2,13p "$0"; exit 2; }
shift; shift; [ $# -gt 0 ] && shift; [ $# -gt 0 ] && shift
out=docs/experiments/results; mkdir -p $out
{
    echo "# $(date -Is)  $(git rev-parse --short HEAD)$(git diff --quiet || echo +dirty)  $(nproc) threads"
    for players in "$base+x,$base,$base" "$base+x,$base+x,$base"; do
        echo "== --x $x  $players  $games games  $*"
        build/release/game_sim --players "$players" --games "$games" "$@" --x "$x" | grep -E "games,|wins|whole-turn"
    done
} | tee -a "$out/$name.log"
