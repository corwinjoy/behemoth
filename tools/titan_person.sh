#!/bin/bash
# Two Titan defences a person won, refought (E168): the game's defender as it is, after the person's first maneuver, and
# after the person's first two.   tools/titan_person.sh NAME FIGHTS     -> docs/experiments/results/NAME.log
name=$1; n=$2; out=docs/experiments/results/$name.log; tmp=$(mktemp -d)
L="build/release/battle_lab --batch $n --seed 5 --game-stakes 50 --tree-all --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5 --attacker deep --defender deep+x --x-titan-back 16 --x-titan-hexes 4"
T1="1:Ranger>B4,1:Warbear>C5,1:Warbear>E4,1:Ranger>D5,1:Warlock>F3,1:Titan>E5"; T2="2:Ranger@D5>B4,2:Warlock@F3>D5,2:Titan@E5>D6,2:Warbear@E4>E5"
E1="1:Warbear>B4,1:Warbear>B3,1:Angel>B1,1:Titan>B2,1:Giant>A2,1:Giant>A1"; E2="2:Warbear@B3>C4,2:Warbear@B4>C5,2:Giant@A2>B3,2:Titan@B2>A2,2:Giant@A1>B2"
grep -v '^#' tests/scenarios/titan-person.tsv | sed -n 1p > $tmp/tundra.tsv; grep -v '^#' tests/scenarios/titan-person.tsv | sed -n 2p > $tmp/land8.tsv
one() { $L "${@:3}" --setups $tmp/$1.tsv > $tmp/$1.$2 2>&1; }
one tundra own & one tundra r1 --d-script "$T1" & one tundra r12 --d-script "$T1,$T2" &
one land8 own & one land8 r1 --d-script "$E1" & one land8 r12 --d-script "$E1,$E2" &
wait
for b in tundra land8; do for arm in own r1 r12; do echo "== $b, defender: $arm"; grep "attacker wins\|defender wins\|time loss\|creatures lost\|defender dead" $tmp/$b.$arm; done; done > "$out"
cat "$out"
