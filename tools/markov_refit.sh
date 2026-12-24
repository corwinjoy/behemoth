#!/bin/sh
# markov_refit.sh [GAMES] [MATCH]: E131. The judging network refitted with a legion's discounted musters ahead
# (muster_value) in place of its terrain, against the same refit without it: the same GAMES (default 20000) games
# recorded both ways, each fitted by the loop's extras-lam recipe, each network then set against the built-in judge
# over MATCH (default 4000) games a line-up. Log: docs/experiments/results/E131-markov.log.
# Environment: NAME (default E131) names the log and networks; SCALE=TOP,TITAN,TITAN_KEEP (E132) is game_sim's
# --markov-scale for the markov recording and its network's games; KINDS (default "plain markov") which to do.
games=${1:-20000}; match=${2:-4000}
G=build/release/game_sim; PY=train/.venv/bin/python; S=ai+r+h
NAME=${NAME:-E131}; KINDS=${KINDS:-plain markov}; scale=; [ -n "$SCALE" ] && scale="--markov-scale $SCALE"
D=train/data/markov-$NAME; N=docs/experiments/results/$NAME-nets; L=docs/experiments/results/$NAME-markov.log
mkdir -p $D $N; : > $L
say() { echo "$(date -u '+%m-%d %H:%M')  $*" >> $L; }
for kind in $KINDS; do
    flag=; [ $kind = markov ] && flag="--record-markov $scale"
    t=$(date +%s)
    $G --players $S,$S --games $((games / 5)) --seed 4131 --record-net $D/$kind-2p $flag > /dev/null 2>&1
    $G --players $S,$S,$S --games $((games * 3 / 5)) --seed 4131 --record-net $D/$kind-3p $flag > /dev/null 2>&1
    $G --players $S,$S,$S,$S --games $((games / 5)) --seed 4131 --record-net $D/$kind-4p $flag > /dev/null 2>&1
    say "recorded $kind: $games games in $(( $(date +%s) - t )) s"
    flag=; [ $kind = markov ] && flag=--markov
    say "fit $kind: $($PY train/standing_net.py $D/$kind-2p $D/$kind-3p $D/$kind-4p --no-inc --save $N/$kind.net --extras --lam 0.7 $flag 2>&1 | grep -o "[0-9]* positions\|held-out log-loss [0-9.]*" | tail -2 | tr '\n' ' ')"
done
for kind in $KINDS; do
    for players in "$S+n,$S,$S" "$S+n,$S+n,$S"; do
        t=$(date +%s)
        say "$kind.net, $players: $($G --players $players --games $match --seed 5131 --net $N/$kind.net $scale 2>&1 | grep " wins " | sed 's/.*wins *\([0-9.]*\)%.*/\1/' | tr '\n' ' ') ($(( $(date +%s) - t )) s)"
    done
done
