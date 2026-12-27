# E156: refit the judging network on the reply-search player's games

The block is in `BIG_MACHINE.md`. Second machine, loop `R2`, build `6ce140c`, ctest passed, started
27 December 05:27 UTC for 60 hours. No verdict here.

## Timing of the first 1,000 games (noted 06:00 UTC 27 December)

The first batch is the 8,000 two-player games (20% of 40,000). `game_sim` prints nothing until a batch
ends, so the count is read from the size of `g0-2p.pos`, at 270.7 bytes a game (E145's 20,000 two-player
games made 5,413,968 bytes). It is an estimate: the new player's games may differ in length.

- **About 1,000 two-player games after 1,628 s**: 1.6 s a game, 0.62 games a second, 192 threads.
- The rate was the same over the next four minutes (0.63 games a second).

At that rate the 8,000 two-player games take about 3.6 hours (to about 09:00 UTC). The three-player
(24,000) and four-player (8,000) games are not timed yet. If three seats cost 3 to 5 s a game as the
block expects, the three-player batch alone takes 20 to 33 hours, and the first generation's recording
35 to 50 of the 60 hours, more if four players are slower still. The three-player rate will be added
here once that batch has run for half an hour.

## Changed block (27 December): the loop stopped, the built-in judge audited on the new player's games

The loop was stopped at 06:41 UTC, 74 minutes in, while still recording its two-player games; it had fitted
nothing. What it recorded is kept in `train/data/loop/R2/`.

### Two players (`results/E156-audit-2p.log`)

**Not run as written.** `train/data/loop/R2/g0-2p` was cut off mid-write when the loop was stopped, and
`standing_net.py` refused it ("the three files do not match": 282,624 legions on file against 282,382 the
positions call for). Run instead on a copy cut back to the last whole game all five files cover,
`train/data/e156-2p-cut`: 31,056 positions from 2,550 games (5 positions dropped). `--extras` matched.

- Held-out log-loss of the built-in judge (`gen2.net`) on these positions: **0.5646**; knowing nothing: 0.6931.
- By the judge's chance in tenths, every gap is within its error (largest -1.5 +- 3.9 and +1.5 +- 3.9).
- The largest gaps (the judge's chance less the share won, in points; held-out positions):

| Group | Positions | Judge's chance | Share won | Gap |
|---|---|---|---|---|
| Titan legion's height 1 | 17 | 31.3 | 64.7 | -33.4 +- 26.6 |
| Titan legion's height 2 | 86 | 49.9 | 67.4 | -17.5 +- 8.9 |
| Titan legion's height 3 | 89 | 43.5 | 59.6 | -16.0 +- 7.2 |
| Thin Titan legion (3 or fewer) and 5 or more legions | 113 | 54.7 | 72.6 | -17.9 +- 9.3 |
| Titan legion's height 5 | 1,234 | 45.5 | 42.7 | +2.8 +- 1.5 |
| 3 to 4 legions | 1,714 | 42.8 | 40.5 | +2.3 +- 1.4 |

Every other group is under two of its errors. The three thin-Titan rows are largely the same positions.

### Three players (`results/E156-audit-3p.log`)

Recording 2,000 games (seed 77) since 06:41 UTC; added here when it ends.
