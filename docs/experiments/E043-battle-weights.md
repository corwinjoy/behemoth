# E043 — the battle player's evaluation weights, one at a time

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

Machine A (192 threads), 16 December 12:40 to 12:50, the binary built at 58c3d46 (later than
`dc616c0`, so not rebuilt), run between two of E041's trials. Each run is the block's command,
`battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --attacker deep+x
--defender deep --xw W`: 6,000 battles each way round over 300 scenarios, the deep player with
one weight changed against the deep player as it is. The edge is how much better the changed
player does than the unchanged one; the standard errors are the program's. Nothing failed.
Log: `results/E043-battle-weights.log`.

| Weight changed | As it is | Edge in wins, % | s.e. | Edge in outcome score | s.e. | Seconds |
|---|---|---|---|---|---|---|
| `healthy=0.3` | 0 | -0.3 | 0.3 | -0.6 | 2.5 | 37 |
| `kill_points=0.25` | 0.5 | +0.0 | 0.3 | -3.7 | 2.3 | 37 |
| `kill_points=1` | 0.5 | -0.5 | 0.3 | -1.7 | 2.3 | 37 |
| `threat=0.2` | 0.35 | +0.5 | 0.3 | +3.7 | 2.5 | 36 |
| `threat=0.5` | 0.35 | -0.8 | 0.3 | -0.1 | 2.5 | 37 |
| `threat=0.7` | 0.35 | -1.4 | 0.3 | -12.8 | 2.6 | 38 |
| `elevation=0.5` | 1.0 | -0.1 | 0.1 | -0.2 | 0.6 | 36 |
| `elevation=2` | 1.0 | +0.1 | 0.1 | +1.2 | 0.6 | 36 |
| `native_ground=1` | 2.0 | +0.0 | 0.2 | -0.9 | 1.3 | 36 |
| `native_ground=4` | 2.0 | -0.5 | 0.2 | -2.5 | 1.4 | 36 |
| `titan_danger=300` | 600 | +0.0 | 0.1 | -3.0 | 2.2 | 36 |
| `titan_danger=1200` | 600 | -0.4 | 0.2 | -3.8 | 2.4 | 36 |
| `titan_exposure=1500` | 3000 | +0.1 | 0.1 | +3.1 | 1.8 | 36 |
| `titan_exposure=6000` | 3000 | +0.1 | 0.1 | +0.5 | 1.1 | 36 |
| `depth=0` | 0.25 | -0.4 | 0.3 | -2.3 | 2.5 | 37 |
| `depth=0.5` | 0.25 | +0.5 | 0.3 | +2.0 | 2.1 | 36 |

The "as it is" column is `BattleWeights` in `ai/battle_ai.h` at this build.

What it shows: no change is ahead by two standard errors on both measures. Behind by two or
more on wins: `threat=0.7` (-1.4, and -12.8 in score), `threat=0.5` (-0.8), `native_ground=4`
(-0.5), `titan_danger=1200` (-0.4). At two standard errors on one measure only: `elevation=2`
in score (+1.2 +- 0.6; +0.1 +- 0.1 in wins). The rest are within two standard errors of zero
on both, `threat=0.2` and `depth=0.5` on the ahead side (+0.5 +- 0.3 in wins each).

## Verdict (16 December, laptop)

The hand-set weights sit on a flat top: no single change is ahead, and the ones that move
anything move it down (more fear of what the enemy can reach, `threat=0.5` and `0.7`). Nothing
changed. With E038 (budget) this leaves the form of the battle player, not its figures: how the
placements are built and who plays the imagined battles (E047).
