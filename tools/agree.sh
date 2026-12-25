#!/bin/sh
# agree.sh NAME "x-settings" [extra game_sim options]: how often the player with these settings plays the
# person's turn, over the person's movement phases in tests/games (E147). One line: same / phases.
# ponytail: one game_sim a game, all at once; the review's own table is parsed, nothing else kept; a record that stops replaying (an old rule) counts up to there.
name=$1; x=$2; shift 2
out=docs/experiments/results/$name.log; : > "$out"
for g in tests/games/*.behemoth; do
    build/release/game_sim --review "$g" --rollouts 16 ${x:+--x "$x"} "$@" 2>&1 | awk -v g="$g" '
        /played by a person:/ { split($0, q, "played by a person: "); split(q[2], w, "\."); people = w[1] }
        /^move / && index(people, $5) { n++; s += /plays the same/; a += /PLAYED AHEAD/; b += /PLAYED BEHIND/ }
        END { print g, "person", n + 0, s + 0, a + 0, b + 0 }' >> "$out" &
done; wait
awk -v n="$name" -v x="$x" '{ p += $3; s += $4; a += $5; b += $6 } END { printf "%s  [%s]  same %d of %d phases (%.1f%%), where different: rated ahead %d, behind %d\n", n, x, s, p, p ? 100 * s / p : 0, a, b }' "$out" | tee -a "$out"
