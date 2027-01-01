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

### Big run (first machine)

Build 0cf95de. The Test section as written, 24 single-thread runs at once, beside E211's first trial on the same
machine; 05:01 to 08:08 UTC on 1 January, 3 hours 7 minutes. Each cell: attacker wins % / defender wins % / time loss %.

| Set | `+x` side | `pin=0` | `pin=1` | `pin=2` | `pin=4` |
|---|---|---|---|---|---|
| ranger_attack | attacker | 90.40 / 5.08 / 0.28 | 92.53 / 3.40 / 0.28 | 92.35 / 3.67 / 0.17 | 92.90 / 3.23 / 0.25 |
| ranger_attack | defender | 90.40 / 5.08 / 0.28 | 88.45 / 5.92 / 0.30 | 89.42 / 5.12 / 0.40 | 89.60 / 5.30 / 0.20 |
| warlock_attack | attacker | 74.22 / 10.53 / 6.62 | 73.12 / 10.72 / 7.22 | 74.35 / 10.90 / 6.58 | 75.47 / 7.60 / 7.85 |
| warlock_attack | defender | 74.22 / 10.53 / 6.62 | 73.53 / 11.07 / 7.00 | 72.78 / 11.50 / 7.03 | 74.40 / 10.03 / 7.15 |
| warlock_defend | attacker | 24.31 / 39.25 / 23.72 | 24.66 / 39.81 / 23.25 | 24.44 / 39.59 / 22.16 | 25.69 / 39.00 / 22.88 |
| warlock_defend | defender | 24.31 / 39.25 / 23.72 | 25.66 / 36.66 / 24.09 | 22.69 / 39.44 / 25.19 | 24.59 / 36.50 / 26.47 |

## Verdict

**Level, to be deleted** (1 January). By the rule above: the `+x` side's wins are up by 2 or more in one cell of six
(the Rangers attacking: 90.4 to 92.5, 92.4, 92.9), within 1.5 in the other five, and defending with Warlocks they fall
(39.25 to 36.5 at `pin=4`). A person's gain from pinning rangestrikers is not reproduced by this weight.
