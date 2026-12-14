#!/bin/sh
# A self-play trial of one change, the way CONTRIBUTING.md asks: one seat
# with it (+x) against two without, then two with against one without.
#
#   tools/trial.sh NAME "x=settings" [GAMES] [BASE] [more game_sim options]
#   tools/trial.sh E006-ground "ground=0.3" 3000 model+r --rollouts 16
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
# Stopping early: the games are played in TRIAL_CHUNKS parts (default 4; 1,
# or a --seed of your own, plays them in one). After each part the seat that
# decides the line-up (the lone +x, then the lone plain) is looked at over
# the parts so far, against an even share of 32.5 (2.4% of games are drawn):
#   behind  the +x side is worse by 3 standard errors: the line-up stops,
#           and when it is the first, the second is not played;
#   level   its share and 2 standard errors either way lie within
#           TRIAL_BAND points of even (default 1: a gain of a point is worth having,
#           so this stops only runs of about 9,000 games or more).
# Three errors, not two, because looking four times finds more by luck.
chunks=${TRIAL_CHUNKS:-4}; band=${TRIAL_BAND:-1}
case " $* " in *" --seed "*) chunks=1;; esac
part=$((games / chunks))
{
    echo "# $(date -Is)  $(git rev-parse --short HEAD)$(git diff --quiet || echo +dirty)  $(nproc) threads"
    lineup=1
    for players in "$base+x,$base,$base" "$base+x,$base+x,$base"; do
        echo "== --x $x  $players  $games games  $*"
        sum=0; c=1; verdict=
        while [ $c -le $chunks ]; do
            lines=$(build/release/game_sim --players "$players" --games "$part" $([ $chunks -gt 1 ] && echo "--seed $c") "$@" --x "$x" | grep -E "games,|wins|whole-turn")
            echo "$lines"
            # the deciding seat's share in this part: the first wins line, or in the second line-up the last
            share=$(echo "$lines" | grep wins | sed -n "$([ $lineup = 1 ] && echo 1p || echo '$p')" | sed 's/.*wins *\([0-9.]*\)%.*/\1/')
            sum=$(echo "$sum $share" | awk '{print $1 + $2}')
            verdict=$(echo "$sum $c $part $lineup $band" | awk '{
                p = $1 / $2; se = 47 / sqrt($2 * $3); d = p - 32.5; if ($4 == 2) d = -d   # d: how far the +x side is ahead
                v = d < -3 * se ? "behind" : (d < 0 ? -d : d) + 2 * se < $5 ? "level" : ""
                printf "%s %.1f %.2f", v == "" ? "-" : v, p, se }')
            [ $chunks -gt 1 ] && echo "  so far: $((c * part)) games, the $([ $lineup = 1 ] && echo "lone +x" || echo "lone plain") seat ${verdict#* } (share, +- error)"
            case $verdict in -*) ;; *) [ $c -lt $chunks ] && echo "  stopped early: ${verdict%% *}"; break;; esac
            c=$((c + 1))
        done
        case $verdict in behind*) [ $lineup = 1 ] && { echo "  the second line-up is not played"; break; };; esac
        lineup=2
    done
} | tee -a "$out/$name.log"
