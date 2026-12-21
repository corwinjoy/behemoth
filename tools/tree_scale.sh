#!/bin/sh
# How much better does a side fight with a deeper tree and more placements at every node (E104)?
# The +x player with the tree DEPTH deep (DEFEND as defender) and --x-tree-wide WIDE, against the
# game's own (4 deep, 6 as defender, wide 0), each way over a set of battles.
#
#   tools/tree_scale.sh NAME BATTLES DEPTH DEFEND WIDE SET...
#   tools/tree_scale.sh E104 20 6 8 2 --suite tests/scenarios/titan-defence.txt
#   tools/tree_scale.sh E104 40 4 6 3 "plains left A: angel lion | D: titan troll"
#
# Appends to docs/experiments/results/NAME.log one block: the settings, then battle_lab's
# comparison ("first player" is the +x player; its wins as attacker and as defender, its edge).
name=$1; n=$2; d=$3; dd=$4; w=$5; shift 5
out=docs/experiments/results/$name.log
{
  echo "== depth $d/$dd wide $w, $n battles each way: $*"
  /usr/bin/time -f "   %e s" build/release/battle_lab --batch "$n" --compare --attacker deep+x --defender deep \
    --base-tree 4,6 --x-tree "$d" --x-tree-defend "$dd" --x-tree-risk 0.5 --x-tree-wide "$w" "$@" 2>&1 | tail -5
} >> "$out"
tail -6 "$out"
