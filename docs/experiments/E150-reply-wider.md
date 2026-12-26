# E150: reply search with both opponents' replies, and the same compute spent on rollouts

The block is in `BIG_MACHINE.md`. This file has the second machine's part so far; the first machine's
rows (`horizon=2,reply=2` and `horizon=2`) are to be added to the table. No verdict here.

## Second machine: `rollouts=64` (build `5498bbd`, ctest passed, 26 December 14:04 to 14:36 UTC)

Run as written, with the seconds of each run added to the two-player log.

### Two players (`results/E150-r64-2p.log`, 1,000 games each way)

| `+x` seat | `+x` wins | plain wins | seconds | s a game |
|---|---|---|---|---|
| first  | 49.5 | 47.0 | 244 | 0.24 |
| second | 50.9 | 45.7 | 252 | 0.25 |
| both   | 50.2 | 46.4 | | |

Margin **+3.9 +- 2.2** over 2,000 games (1.7 standard errors). E149's `reply=1` on the same line-ups
and seeds: 53.0 against 43.9, +9.2 +- 2.2, at 0.94 to 0.96 s a game.

### Three players (`results/E150-r64.log`, 1,000 games a line-up, the usual seeds)

| line-up | seat 1 | seat 2 | seat 3 | s a game |
|---|---|---|---|---|
| `+x`, plain, plain | **35.9** | 31.1 | 29.3 | 0.67 |
| `+x`, `+x`, plain  | 34.7 | 33.1 | **28.9** | 0.71 |

Lone `+x` 35.9, lone plain 28.9: margin **+7.0 +- 2.1** (3.3 standard errors). Parts of 250 games took
153 to 190 s; none came near an hour.

Wins by seat: the first seat is high and the third low in both line-ups (35.9 and 34.7; 29.3 and 28.9),
and the second seat moves 2.0 points when it is given the setting (31.1 to 33.1, each +- 1.5). So most
of the +7.0 is the first seat against the third on these seeds, the pattern that did not repeat on other
seeds for `titan_dent=1`, the 0.35 weights and `prey_doubt=1` (E136, E139). The seat-2 difference, the
one number here that compares the same seat with and without the setting, is +2.0 +- 2.1. A rerun with
`--seed 9` would say which it is; it was not in the block and was not run.

### Beside E149 (same seeds, 1,000 games a line-up)

| setting | players | lone `+x` | lone plain | margin | s a game |
|---|---|---|---|---|---|
| `reply=1` (E149)   | 2 | 53.0 | 43.9 | +9.2 +- 2.2 | 0.95 |
| `rollouts=64`      | 2 | 50.2 | 46.4 | +3.9 +- 2.2 | 0.25 |
| `reply=1` (E149, first machine) | 3 | 33.3 | 30.8 | +2.5 +- 2.1 | 2.1 / 4.4 |
| `rollouts=64`      | 3 | 35.9 | 28.9 | +7.0 +- 2.1 | 0.67 / 0.71 |
| `horizon=2,reply=2` (first machine) | 3 | 29.6 | 34.3 | -4.7 +- 2.1 | 2.3 / 4.8 |
| `horizon=2` (first machine) | 3 | 29.0 | 36.0 | -7.0 +- 2.1 | 0.58 / 0.62 |

`rollouts=64` is far cheaper than `reply=1`: about a quarter of its time in two players and a third to a
sixth in three, so it is not "the same compute" as the reply search but a good deal less.

### First machine: `E150-h2r2` and `E150-h2`

Three players, 1,000 games a line-up in parts of 250, build 21a604a, 14:05 to 16:21 UTC
26 Dec, 192 threads, no failures; both trials played in full. Each share is ± 1.49.
Seconds a part of 250: `horizon=2,reply=2` 545, 684, 524, 515 (lone `+x`) and 984, 1,417,
1,145, 1,225 (lone plain); `horizon=2` 155, 136, 149, 139 and 139, 164, 176, 136.
Mean length 66 to 74 player-turns with `horizon=2,reply=2`, 62 to 69 with `horizon=2`.
