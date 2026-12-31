#!/bin/bash
# Do the flagged attacks and splits pay when the game is played on (E158)? For each line of
# tests/positions/flagged/playon.txt the game is played GAMES times after the AI's suggestion and after the
# alternative, the default player in every seat, and the mover's share of wins compared.
#
#   [D=DIR] [MAX=positions] [P=at once] [CONT=settings] tools/flagged_playon.sh NAME GAMES [more game_sim options]
# CONT: each first move is also played on with the mover's seat as +x with these settings (the others as before): the
# four-way test of a first move against its continuation (PLAN_DEC31 step 2).
#
# docs/experiments/results/NAME.log: a line a position, then the mean difference. A share over 1000 games has
# a standard error of up to 1.6 points, a difference 2.2.
name=$1; n=$2; shift 2
out=docs/experiments/results/$name.log; : > "$out"
G=${G:-build/release/game_sim}; D=${D:-tests/positions/flagged}  # D: another directory with a playon.txt (game_sim --diverge writes one: the --x choice first, the default's second)
P=${P:-1}; MAX=${MAX:-100000}; tmp=$(mktemp -d)  # P positions at once (give each --threads), the first MAX only
i=0
while IFS='|' read -r f ai alt; do
  i=$((i + 1))
  (
  who=${ai%% *}; who=${who%:}
  seat=$(grep '^player' "$D/$f.behemoth" | grep -n "^player $who" | head -1 | cut -d: -f1)  # a snapshot lists the players twice
  seats=$(grep '^player' "$D/$f.behemoth" | cut -d' ' -f2 | sort -u | wc -l | awk '{ s = "ai+r+h"; for (i = 1; i < $1; i++) s = s ",ai+r+h"; print s }')
  share() { $G --players "$seats" --from "$D/$f.behemoth" --first "$1" --games "$n" --seed 7 "${@:2}" 2>&1 < /dev/null | grep ' wins ' | sed -n "${seat}p" | sed 's/.*wins *\([0-9.]*\)%.*/\1/'; }
  a=$(share "$ai" "$@"); b=$(share "$alt" "$@")
  if [ -n "$CONT" ]; then  # the four-way test (PLAN_DEC31 step 2): the same two first moves with the mover's seat playing on as +x with CONT
    plain=$seats; seats=$(echo "$seats" | awk -F, -v s="$seat" '{ for (i = 1; i <= NF; i++) printf "%s%s%s", $i, i == s ? "+x" : "", i < NF ? "," : "\n" }')
    ac=$(share "$ai" "$@" --x "$CONT"); bc=$(share "$alt" "$@" --x "$CONT"); seats=$plain
    echo "$f ; suggested $a ; alternative $b ; diff $(echo "$a $b" | awk '{ printf "%+.1f", $1 - $2 }') ; cont-suggested $ac ; cont-alternative $bc ; cont-diff $(echo "$ac $bc" | awk '{ printf "%+.1f", $1 - $2 }') ; $ai  |  $alt" > $tmp/$(printf %05d $i)
  else
  echo "$f ; suggested $a ; alternative $b ; diff $(echo "$a $b" | awk '{ printf "%+.1f", $1 - $2 }') ; $ai  |  $alt" > $tmp/$(printf %05d $i)
  fi
  ) &
  [ $(jobs -rp | wc -l) -ge $P ] && wait -n
done < <(grep -v '^#' $D/playon.txt | if [ -n "$SPREAD" ]; then shuf --random-source="$0"; else cat; fi | head -$MAX)  # SPREAD=1: MAX drawn from the whole list (it is in turn order), the same draw every run
wait; cat $tmp/* > "$out"
[ -n "$CONT" ] && awk -F';' '{ split($2, a, " "); split($3, b, " "); split($5, c, " "); split($6, d, " "); k++; A += a[2]; B += b[2]; C += c[2]; D += d[2]; x = (c[2] - d[2]) - (a[2] - b[2]); X += x; XX += x * x }
  END { printf "four-way over %d positions (mover\x27s share): first move, baseline on %+.2f; first move, CONT on %+.2f; CONT after the alternative %+.2f; CONT after the suggestion %+.2f; interaction %+.2f +- %.2f\n", k, (A - B) / k, (C - D) / k, (D - B) / k, (C - A) / k, X / k, (k > 1 ? sqrt((XX / k - (X / k) ^ 2) / (k - 1)) : 0) }' "$out" >> "$out"
awk -F';' '{ split($4, d, " "); k++; t += d[2] } END { printf "mean over %d positions: the suggestion ahead of the alternative by %+.2f points\n", k, t / k }' "$out" >> "$out"
cat "$out"
