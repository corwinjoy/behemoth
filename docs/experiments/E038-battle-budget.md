# E038 — what limits the battle AI: playouts, candidates, or neither

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. A diagnostic, not a trial of a setting.

## Big run, second machine

Machine B (192 threads), 16 December 09:51 to 10:04 UTC, build dc616c0 (tests pass), the twelve
commands as the queue has them, `--batch 20` in all. Nothing failed. Log, with each run's output in
full: `results/E038-battle-budget.log`.

Every run is 6,000 battles each way round over the 300 scenarios of `tests/scenarios/sampled.txt`,
against the deep player as it is (16 playouts a placement, 12 placements). The *edge* is half the
difference between the `+x` player's wins as attacker and the other's as attacker in the same
battles; the standard error follows it.

| First player | Attacker wins: first / second player | Edge, wins | Edge, outcome score | Seconds |
|---|---|---|---|---|
| 16 playouts (the check) | 48.0% / 48.0% | 0.0% +- 0.0 | 0.0 +- 0.0 | 36 |
| `fast`, the one-ply player | 40.3% / 57.7% | -8.7% +- 0.3 | -74.6 +- 2.8 | 18 |
| 1 playout | 44.1% / 54.0% | -5.0% +- 0.3 | -41.3 +- 2.8 | 19 |
| 4 playouts | 45.1% / 50.2% | -2.5% +- 0.3 | -20.4 +- 2.6 | 23 |
| 64 playouts | 48.7% / 46.1% | +1.3% +- 0.3 | +10.5 +- 2.4 | 88 |
| 256 playouts | 49.3% / 45.7% | +1.8% +- 0.3 | +12.1 +- 2.5 | 299 |
| 2 placements | 46.2% / 48.1% | -1.0% +- 0.3 | -21.8 +- 2.6 | 23 |
| 4 placements | 46.7% / 47.2% | -0.3% +- 0.3 | -7.4 +- 2.4 | 27 |
| 24 placements | 48.4% / 48.3% | 0.0% +- 0.1 | +3.3 +- 1.3 | 39 |
| 48 placements | 48.4% / 48.3% | 0.0% +- 0.1 | +3.3 +- 1.3 | 40 |
| 64 playouts, 48 placements | 49.4% / 46.4% | +1.5% +- 0.3 | +13.6 +- 2.5 | 100 |
| 16 playouts, holding a position (`--positions-trial`) | 49.5% / 48.0% | +0.8% +- 0.1 | +2.7 +- 1.0 | 34 |

What it shows:

- The check is exactly 0.
- **Playouts:** the edge rises at each step, -5.0, -2.5, 0, +1.3, +1.8; the step from 64 to 256 is
  within two standard errors (0.5 +- 0.4 in wins, 1.6 +- 3.5 in score, taking the two runs as
  independent).
- **Placements:** 2 are behind in wins and score, 4 in score only (3.1 standard errors). 24 are
  level in wins and 2.5 standard errors ahead in score. 48 printed the same figures as 24.
- **Both:** 64 playouts with 48 placements is level with 64 playouts alone.
- **Holding a position** is ahead in wins, and 2.7 standard errors ahead in score.

Why 48 is the same as 24: `--x-candidates` only caps a list that `plan_maneuver` builds in a fixed
number of ways (`ai/battle_ai.cpp`), so the likely reason is that the list does not reach past 24.
That was read from the code, not measured.
