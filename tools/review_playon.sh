#!/bin/sh
# review_playon.sh NAME GAMES DIR...: each DIR holds one saved game gone over on the laptop (game_sim --review --review-out DIR:
# after-N-played.behemoth and after-N-lookahead.behemoth for each turn where the person and the lookahead differ, review.txt,
# and seat: the person's seat, 1 to 3). The game is played on GAMES times from each, the AI in every seat.
# One line a turn in docs/experiments/results/NAME.log: the person's win share after their turn and after the lookahead's. (E122)
name=$1; games=$2; shift 2
out=docs/experiments/results/$name.log; : > "$out"
for d in "$@"; do
    seat=$(cat "$d/seat")
    echo "#### $d (the person's seat: $seat)" >> "$out"
    for p in "$d"/after-*-played.behemoth; do
        n=$(basename "$p" | cut -d- -f2)
        line="move $n:"
        for k in played lookahead; do
            w=$(build/release/game_sim --from "$d/after-$n-$k.behemoth" --players ai+r,ai+r,ai+r --games "$games" --seed 7 2>&1 | grep " wins " | sed -n "${seat}p" | sed 's/.*wins *\([0-9.]*\)%.*/\1/')
            line="$line $k $w"
        done
        echo "$line  | $(grep -A1 "^move $n," "$d/review.txt" | tr '\n' ' ' | cut -c1-110)" >> "$out"
    done
done
