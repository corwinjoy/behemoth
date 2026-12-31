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

Second machine, 31 December, build `889c66f` (192 threads, ctest passed, six-game check at `--rollouts 8` ran).
Log: `results/E195-leaf.log`.

| Line-up (usual seeds) | Games | Wins by seat | Lone seat | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `+x`, plain, plain | 1,000 | 27.9 / 34.6 / 34.7 | `+x` 27.9 +- 1.5 | 5.7 and 4.7 (parts of 500: 2,851 s and 2,367 s) | 74 and 71 player-turns |
| `+x`, `+x`, plain | not played | | | | |

`trial.sh` ruled the trial behind at the end of the first line-up (the lone `+x` seat 3.1 errors below the even 32.5)
and did not play the second, so there is no margin. The lone `+x` seat was at 28.2 +- 2.1 after 500 games. By the
file's rule the seed 9 trial was not run. The whole run took 5,224 s. No reference run of the plain player was made
on this build, so the seconds a game have nothing beside them here.

## Verdict

**Behind; deleted** (31 December). The lone `+x` seat took 27.9 ± 1.5 against an even 32.5, three errors down, and
`trial.sh` stopped the trial there. Scoring the battle tree's leaves by the one-ply evaluation loses games, as the
mixed battle-suite result of E098 half suggested. `tree_leaf`, `battle_tree_leaf` and `--x-tree-leaf` are removed.
