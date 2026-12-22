#!/bin/sh
# A Titan legion against attackers that cannot win but can hurt it (E098): every battle of
# tests/scenarios/titan-defence.txt fought BATTLES times, the game's tree player attacking
# and the same player with the options under trial (+x) defending.
#
#   tools/titan_defence.sh NAME BATTLES [+x options of battle_lab]
#   tools/titan_defence.sh E098-leaf 300 --x-tree-leaf
#
# One line a battle in docs/experiments/results/NAME.log: the share of battles the attacker
# wins, the defender's creatures lost, the share of each kind that died (Tit: the Titan);
# then the means. A share over 300 battles has a standard error of up to 2.9 points.
set -e
name=$1; n=$2; shift 2
out=docs/experiments/results/$name.log; mkdir -p docs/experiments/results
lab=$(pwd)/build/release/battle_lab
grep -v '^#' "${SUITE:-tests/scenarios/titan-defence.txt}" | grep . | tr '\n' '\0' | xargs -0 -P "$(nproc)" -I{} sh -c '
  o=$("$1" --batch "$2" --tree-all --attacker "$5" --defender deep+x --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5 $3 "$4" 2>&1)
  echo "$4 ; attacker wins $(echo "$o" | awk "/attacker wins/{print \$3}") ; $(echo "$o" | grep -o "defender [0-9.]*\$") ;$(echo "$o" | sed -n "s/.*defender dead, of those that fought://p")"
' sh "$lab" "$n" "$*" {} "${ATT:-deep}" | sort > "$out"
awk -F';' '{ for (i = 1; i <= NF; i++) if (match($i, /Tit [0-9]+%/)) { t += substr($i, RSTART + 4, RLENGTH - 5); k++ } if (match($0, /defender [0-9.]+ ;/)) l += substr($0, RSTART + 9, RLENGTH - 11) }
  END { printf "mean over %d battles: Titan dead %.1f%%, creatures lost %.2f\n", k, t / k, l / k }' "$out" >> "$out"
cat "$out"
