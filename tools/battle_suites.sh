#!/bin/bash
# A battle-AI change screened on the battle suites, the change on the defender only: tools/battle_suites.sh NAME FIGHTS "<battle_lab options for the +x player>"
# Every suite twice (the plain defender, then deep+x), all at once; docs/experiments/results/NAME.log gets the lab's summary of each.
name=$1; n=$2; x=$3
out=docs/experiments/results/$name.log; tmp=$(mktemp -d)
L="build/release/battle_lab --seed 5 --game-stakes 50 --base-tree 4,6 --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5 --attacker deep"
for suite in titan-defence titan-rush battles challenges outmatched sampled-titan sampled; do
  f=$n; [[ $suite == sampled* ]] && f=$((n / 4))
  $L --batch $f --defender deep --suite tests/scenarios/$suite.txt > $tmp/$suite.plain 2>&1 &
  $L --batch $f --defender deep+x $x --suite tests/scenarios/$suite.txt > $tmp/$suite.x 2>&1 &
done
wait
for suite in titan-defence titan-rush battles challenges outmatched sampled-titan sampled; do
  for arm in plain x; do echo "== $suite, defender $arm"; grep "battles over\|attacker wins\|defender wins\|time loss\|creatures lost\|dead, of" $tmp/$suite.$arm; done
done > "$out"
cat "$out"
