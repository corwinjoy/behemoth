# E210: pinning rangestrikers

31 December 2026. The user's idea: units moved up to hold the enemy's rangestrikers in contact, where they cannot shoot,
"seems to make a big difference in the battles I've tried".

## What the AI has

Nothing on purpose. An enemy in contact drops out of the threat term for a turn (weight 0.35), and in the tree a
rangestriker in contact does not shoot; but no placement is built to pin. Not tried before (no record).

## The setting

`BattleWeights::pin` (`battle_lab --xw pin=W`, `game_sim --x battle_pin=W`), off. In the one-ply evaluation, each enemy
rangestriker in contact is credited `W` quarters of its worth, and each of the player's own so held charged the same.
Pilot (laptop, Rangers attacking, 200 battles, +x defending): it acts; defender wins 7.5% at 0, 4.5% at 2 (± 2).

## Test

The three rangestriker sets of E188, the +x player on each side in turn, 400 battles a scenario, at 0, 1, 2 and 4.
24 single-thread runs at once; about an hour and a half.

    L="build/release/battle_lab --seed 21 --game-stakes 50 --base-tree 4,6 --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5 --batch 400"
    for set in ranger_attack warlock_attack warlock_defend; do for w in 0 1 2 4; do
      $L --attacker deep --defender deep+x --xw pin=$w --suite tests/battles/$set.txt > docs/experiments/results/E210-$set-def-$w.log 2>&1 &
      $L --attacker deep+x --defender deep --xw pin=$w --suite tests/battles/$set.txt > docs/experiments/results/E210-$set-att-$w.log 2>&1 &
    done; done; wait
    grep -H "attacker wins\|defender wins\|time loss" docs/experiments/results/E210-*.log

Record attacker wins, defender wins and time losses for each of the 24 runs.

## What would mean what

A win share over about 4,000 battles is within 0.8. The +x side's wins up by 2 or more at some weight in at least
four of the six cells, and down by 2 in none: a candidate for a game trial. Otherwise level, and deleted.

## Results

(the big machine's table)

## Verdict

(open)
