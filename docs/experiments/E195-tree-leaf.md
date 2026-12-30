# E195: the battle tree's leaves scored by position, in games (`battle_tree_leaf`)

OVERVIEW section 8, item 3: the one battle-defence option on record that was never played in games. The battle tree
scores its leaves by material; with `battle_tree_leaf=1` it scores them by the one-ply evaluation (what the enemy can
reach next, a Titan's danger and exposure, ground).

On record (E098, 20 December, the Titan-defence suite, 20 battles): fewer of the defender's creatures lost (2.03
against 3.01) but its Titan dead more often (25.4% against 20.6%); the game trial was "not started". E084 and E114
are the reason to play it: the suites and the games have disagreed in sign before.

## Laptop pilot (30 December)

Six games at `--rollouts 8`, every seat with the setting: 235 s and 54 player-turns without, 308 s and 73 with: 4.35
against 4.2 seconds a player-turn, so no measurable cost, and the games differ (the setting acts). The default value
is the reference run itself.

## Test (a game trial; 2.5 hours, 5 with seed 9)

    TRIAL_CHUNKS=2 tools/trial.sh E195-leaf "battle_tree_leaf=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E195-leaf-s9 "battle_tree_leaf=1" 1000 ai+r+h --seed 9

Run seed 9 unless the first was stopped as behind. Record both line-ups by seat and seconds a game.

**What would mean what.** Two errors ahead over both seed sets: a candidate, to confirm at twice the games. Level or
behind: the setting and its code are deleted, and item 3 of the overview loses this option.

## Results

## Verdict
