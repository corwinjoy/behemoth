# E153: the faster reply

The block is in `BIG_MACHINE.md`. No verdict here.

## Big run

### Second machine: `E153-fast-seed9` (three players, other seeds)

`reply=1` in the `+x` seats, every seat on 64 rollouts, `--seed 9`, one run of 2,000 games a line-up,
build `a24b913`, ctest passed, 00:29 to 02:34 UTC 27 Dec, 192 threads, no failures. Each share is
± 1.05 and a margin ± 1.5. The E152 rows are the first machine's `E152-r64-reply1-seed9`, the same
command before the faster reply.

| Run | Line-up | Wins by seat (first, second, third) | Lone seat | Share | Seconds | Seconds a game | Mean length |
|---|---|---|---|---|---|---|---|
| E152 (before) | `+x,plain,plain` | 35.5 / 30.9 / 30.3 | the `+x` seat | 35.5 | 4,061 | 2.0 | 69 |
| E152 (before) | `+x,+x,plain` | 33.0 / 33.3 / 30.6 | the plain seat | 30.6 | 7,312 | 3.7 | 70 |
| E153 (faster reply) | `+x,plain,plain` | 34.0 / 30.4 / 31.6 | the `+x` seat | 34.0 | 2,396 | 1.2 | 68 |
| E153 (faster reply) | `+x,+x,plain` | 34.6 / 31.7 / 29.8 | the plain seat | 29.8 | 5,128 | 2.6 | 70 |

Margin **+4.2 ± 1.5** (2.8 standard errors); before the faster reply +4.9 ± 1.5. The difference between
the two, -0.7 ± 2.1. The second seat with the setting less the second seat without: +1.3 ± 1.5
(before: +2.4 ± 1.5).

Time: 41% less with one `+x` seat (2,396 s against 4,061) and 30% less with two (5,128 against 7,312).
The two runs were on different machines of the same kind.

### First machine: `E153-fast` (three players, usual seeds)

`reply=1` in the `+x` seats, every seat on 64 rollouts, 1,000 games a line-up in parts of 250,
build f09fd73, ctest passed, 00:29 to 02:59 UTC 27 Dec, 192 threads, no failures. Each share is
± 1.49 and a margin ± 2.1. The E151 rows are the second machine's `E151-r64-reply1`, the same
command before the faster reply.

| Run | Line-up | Wins by seat (first, second, third) | Lone seat | Share | Seconds a part of 250 | Seconds a game | Mean length |
|---|---|---|---|---|---|---|---|
| E151 (before) | `+x,plain,plain` | 36.4 / 30.0 / 30.5 | the `+x` seat | 36.4 | 1,093, 2,177, 1,013, 1,140 | 5.4 | 66 to 71 |
| E151 (before) | `+x,+x,plain` | 34.9 / 33.6 / 28.5 | the plain seat | 28.5 | 2,616, 1,653, 2,461, 1,478 | 8.2 | 67 to 71 |
| E153 (faster reply) | `+x,plain,plain` | 35.4 / 32.6 / 28.8 | the `+x` seat | 35.4 | 551, 799, 873, 759 | 3.0 | 64 to 70 |
| E153 (faster reply) | `+x,+x,plain` | 34.8 / 34.9 / 27.3 | the plain seat | 27.3 | 1,427, 1,219, 1,065, 2,385 | 6.1 | 68 to 71 |

Margin +8.1 ± 2.1; before the faster reply +7.9 ± 2.1.

The last part (2,385 s) ran for about 20 minutes on a single thread: one game outlasted the rest.
Without that part the second line-up is 4.9 seconds a game.
