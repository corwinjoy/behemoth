# E151: reply search on top of 64 rollouts, and its compute spent on rollouts

The block is in `BIG_MACHINE.md`. Second machine, build `d70ac03`, ctest passed, 26 December 14:45 to
20:31 UTC. Run as written. No verdict here.

## Two players (1,000 games each way; a margin has +- 2.2)

| setting | `+x` first | `+x` second | `+x` both | plain both | margin | s a game |
|---|---|---|---|---|---|---|
| `reply=1` (E149)                    | 52.6 / 44.3 | 53.4 / 43.4 | 53.0 | 43.9 | +9.2 | 0.94 / 0.96 |
| `rollouts=64` (E150)                | 49.5 / 47.0 | 50.9 / 45.7 | 50.2 | 46.4 | +3.9 | 0.24 / 0.25 |
| `rollouts=256` (`E151-r256-2p`)     | 49.7 / 47.1 | 53.0 / 44.4 | 51.4 | 45.8 | **+5.6** | 0.35 / 0.33 |
| `reply=1`, every seat on 64 rollouts (`E151-r64-reply1-2p`) | 49.4 / 47.4 | 52.8 / 43.1 | 51.1 | 45.3 | **+5.9** | 1.56 / 1.88 |

In the last row the plain seat has 64 rollouts too, so its margin is the reply search over a 64-rollout
player, not over the default player. In all three rows run here and in E150 the `+x` seat's lead is
smaller in the first seat (2.0 to 2.6) than in the second (5.2 to 9.7); in E149 it was the same in both.

## Three players

| setting | games a line-up | seeds | lone `+x` | lone plain | margin | s a game |
|---|---|---|---|---|---|---|
| `rollouts=64` (E150)                          | 1,000 | usual  | 35.9 | 28.9 | +7.0 +- 2.1 | 0.67 / 0.71 |
| `rollouts=64` (`E151-r64-seed9`)              | 4,000 | `--seed 9` | 33.9 | 30.1 | **+3.8 +- 1.05** | 0.36 / 0.38 |
| `reply=1`, every seat on 64 rollouts (`E151-r64-reply1`) | 1,000 | usual | 36.4 | 28.5 | **+7.9 +- 2.1** | 5.4 / 8.2 |

Wins by seat:

| run | line-up | seat 1 | seat 2 | seat 3 |
|---|---|---|---|---|
| `rollouts=64`, seed 9   | `+x`, plain, plain | **33.9** | 31.2 | 31.4 |
|                         | `+x`, `+x`, plain  | 34.4 | 32.4 | **30.1** |
| `reply=1` on 64 rollouts | `+x`, plain, plain | **36.4** | 30.0 | 30.5 |
|                         | `+x`, `+x`, plain  | 34.9 | 33.6 | **28.5** |

- `rollouts=64` on other seeds: +3.8 is 3.6 standard errors. With E150's +7.0 +- 2.1 on the usual
  seeds, the two runs weighted by their games give +4.4 +- 0.94. Seat 2 with the setting less seat 2
  without: +1.2 +- 1.05 here (+2.0 +- 2.1 in E150).
- `reply=1` on 64 rollouts is on the usual seeds only, where the first seat was high in E150 whatever
  sat there; seat 2 with the setting less seat 2 without is +3.6 +- 2.1. It has not been run on other
  seeds.
- Time: the parts of 250 games of `reply=1` on 64 rollouts took 1,013 to 2,616 s (4 to 10.5 s a game);
  none passed an hour. The whole trial took 3 h 47 min.
- `rollouts=64` took 0.36 s a game in one run of 4,000 and 0.67 in parts of 250: the same setting, the
  short parts use the 192 threads less well. Seconds a game compare only between runs of the same size.
