#!/bin/sh
# A Titan legion against attackers that cannot win but can hurt it (E098): every battle of
# tests/scenarios/titan-defence.txt fought BATTLES times, the game's tree player attacking
# and the same player with the options under trial (+x) defending.
#
#   tools/titan_defence.sh NAME BATTLES [+x options of battle_lab]
#   tools/titan_defence.sh E098-leaf 300 --x-tree-leaf
#   SIDE=attacker ATT=hunter STAKES=50 SUITE=tests/scenarios/titan-hunt-attack.txt tools/titan_defence.sh E208-a 200
#     (SIDE: which side is the +x player and holds the Titan; ATT: who plays the other; STAKES: the Titan's worth beyond its points - 50 as in a game, the lab's 1,000 by default)
#
# One line a battle in docs/experiments/results/NAME.log: the share of battles the attacker
# wins, the defender's creatures lost, the share of each kind that died (Tit: the Titan);
# then the means. A share over 300 battles has a standard error of up to 2.9 points.
set -e
name=$1; n=$2; shift 2
out=docs/experiments/results/$name.log; mkdir -p docs/experiments/results
lab=$(pwd)/build/release/battle_lab
grep -v '^#' "${SUITE:-tests/scenarios/titan-defence.txt}" | grep . | tr '\n' '\0' | xargs -0 -P "$(nproc)" -I{} sh -c '
  if [ "$6" = attacker ]; then who="--attacker deep+x --defender $5"; else who="--attacker $5 --defender deep+x"; fi
  lab="$1 --batch $2 --game-stakes $7 --tree-all $who --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5 $3"
  case "$4" in  # a row with tabs is a battle from a saved game, as --setups reads it (tools/person_titan.py)
    *"	"*) f=$(mktemp); printf "%s\n" "$4" | cut -f1-8 > "$f"; s=$(printf "%s" "$4" | cut -f9)
      # SCRIPT=1: the other side opens with the recorded maneuvers of the person (the ninth field of the row), then plays on itself
      if [ -n "$SCRIPT" ] && [ -n "$s" ]; then [ "$6" = attacker ] && lab="$lab --d-script $s" || lab="$lab --a-script $s"; fi
      o=$($lab --setups "$f" 2>&1); rm -f "$f";;
    *) o=$($lab "$4" 2>&1);;
  esac
  echo "$4 ; attacker wins $(echo "$o" | awk "/attacker wins/{print \$3}") ; time loss $(echo "$o" | awk "/time loss/{print \$3}") ; $6 $(echo "$o" | sed -n "s/.*creatures lost: attacker \([0-9.]*\).*defender \([0-9.]*\).*/\1 \2/p" | cut -d" " -f$([ "$6" = attacker ] && echo 1 || echo 2)) ;$(echo "$o" | sed -n "s/.*$6 dead, of those that fought://p")"
' sh "$lab" "$n" "$*" {} "${ATT:-deep}" "${SIDE:-defender}" "${STAKES:-1000}" | sort > "$out"
awk -F';' '{ for (i = 1; i <= NF; i++) if (match($i, /Tit [0-9]+%/)) { t += substr($i, RSTART + 4, RLENGTH - 5); k++ } if (match($0, /(attacker|defender) [0-9.]+ ;/)) l += substr($0, RSTART + 9, RLENGTH - 11); if (match($0, /attacker wins [0-9.]+/)) w += substr($0, RSTART + 14, RLENGTH - 14) }
  END { printf "mean over %d battles: Titan dead %.1f%%, creatures lost %.2f, attacker wins %.1f%%\n", k, t / k, l / k, w / NR }' "$out" >> "$out"
cat "$out"
