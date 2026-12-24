#!/bin/sh
# Is a person's turn ahead of the lookahead's in play, whatever the rollouts say (E113)? Every movement
# phase of a saved game in which the person and the lookahead player differ is played on GAMES times from
# each of the two turns, the AI in every seat, and the mover's share of wins compared.
#
#   tools/turn_playouts.sh NAME GAMES SAVE...
#
# docs/experiments/results/NAME.log: a line a turn - the share after the turn played, after the
# lookahead's, the difference, legions moved by each, whether each moved its Titan's legion - then means.
# A share over 1000 games has a standard error of up to 1.6 points, a difference 2.2.
set -e
name=$1; n=$2; shift 2
out=docs/experiments/results/$name.log; mkdir -p docs/experiments/results; : > "$out"
G=${G:-build/release/game_sim}
for save in "$@"; do
  d=$(mktemp -d)
  $G --review "$save" --review-out "$d" --rollouts ${ROLLOUTS:-16} > "$d/review.txt"
  who=$(sed -n 's/^humans //p' "$save" | cut -d' ' -f1)
  for p in "$d"/after-*-played.behemoth; do
    grep -q "^# $who played" "$p" || continue
    l=${p%-played.behemoth}-lookahead.behemoth
    # ATTACKS=1 (E134): only the turns in which one of the two attacks and the other does not
    [ -n "$ATTACKS" ] && [ "$(sed -n 2p "$p" | grep -c attacks)" = "$(sed -n 2p "$l" | grep -c attacks)" ] && continue
    seat=$(grep '^player' "$p" | grep -n "^player $who" | cut -d: -f1)
    seats=$(grep -c '^player' "$p" | awk '{ s = "ai+r"; for (i = 1; i < $1; i++) s = s ",ai+r"; print s }')
    share() { $G --players "$seats" --from "$1" --games "$n" 2>&1 | grep ' wins ' | sed -n "${seat}p" | sed 's/.*wins *\([0-9.]*\)%.*/\1/'; }
    turn() { sed -n 2p "$1" | awk -F': ' '{ m = split($0, a, " -> "); print m - 1, ($0 ~ /Titan[^;]*->/ ? "T" : "-") }' ; }
    a=$(share "$p"); b=$(share "$l")
    echo "$(basename "$save" .behemoth) $(basename "$p" -played.behemoth) ; played $a ; lookahead $b ; diff $(echo "$a $b" | awk '{ printf "%+.1f", $1 - $2 }') ; moved $(turn "$p") / $(turn "$l") ; attacks $(sed -n 2p "$p" | grep -c attacks) / $(sed -n 2p "$l" | grep -c attacks)" | tee -a "$out"
  done
done
awk -F';' '{ split($4, d, " "); split($5, m, " "); k++; t += d[2]; if (m[2] > m[5]) { mk++; mt += d[2] } if (m[3] == "T" && m[6] == "-") { tk++; tt += d[2] } }
  END { printf "mean over %d turns: played ahead of the lookahead by %+.2f points; %d turns where the person moved more legions %+.2f; %d where only the person moved the Titan%s legion %+.2f\n", k, t / k, mk, mk ? mt / mk : 0, tk, "\047s", tk ? tt / tk : 0 }' "$out" | tee -a "$out"
