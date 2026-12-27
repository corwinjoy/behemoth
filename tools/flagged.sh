#!/bin/bash
# The positions a person flagged in play (tests/positions/flagged: the GUI's Snapshot button, each headed by what
# the AI suggested then), decided again by the GUI's player with and without a setting.
#   tools/flagged.sh NAME "x=settings for the old player" [more game_sim options]
#   tools/flagged.sh E155-reply "reply=0"
# Writes docs/experiments/results/NAME.log: for each position what was flagged, the old player's choice and the
# present player's (seed 1 of each), and CHANGED where they differ.
name=$1; x=$2; shift; shift
out=docs/experiments/results/$name.log
one() {
    f=$1; x=$2; shift; shift
    # --strong: the GUI's player; without it --x does not reach the line read here
    old=$(build/release/game_sim --explain "$f" --strong --x "$x" "$@" 2>/dev/null | grep -m1 "seed 1 chooses" | sed 's/.*chooses: //')
    new=$(build/release/game_sim --explain "$f" --strong "$@" 2>/dev/null | grep -m1 "seed 1 chooses" | sed 's/.*chooses: //')
    [ -n "$new" ] || return 0  # a snapshot this build cannot read
    printf '%s | %s | %s | old: %s | new: %s%s\n' "$(basename "$f" .behemoth)" "$(sed -n 's/^# Snapshot: //p' "$f")" "$(sed -n 's/^# The AI suggested: //p' "$f")" "$old" "$new" "$([ "$old" = "$new" ] || echo ' | CHANGED')"
}

for f in tests/positions/flagged/*.behemoth; do one "$f" "$x" "$@" & [ $(jobs -r | wc -l) -ge ${JOBS:-8} ] && wait; done > "$out"; wait
sort -o "$out" "$out"; cat "$out"; echo "$(grep -c CHANGED "$out") of $(wc -l < "$out") changed"
