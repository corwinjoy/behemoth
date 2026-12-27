# E152 — reply search on 64 rollouts: other seeds, and cheaper replies

## Big run

### First machine: `E152-r64-reply1-seed9` (three players, other seeds)

`reply=1` in the `+x` seats, every seat on 64 rollouts (`--rollouts 64`), `--seed 9`, one
run of 2,000 games a line-up, build b4abca0, 20:38 to 23:48 UTC 26 Dec, 192 threads, no
failures. Even is about 32.5; each share is ± 1.05 and the margin ± 1.5.

| Line-up | Wins by seat (first, second, third) | Lone seat | Share | Seconds | Seconds a game | Mean length |
|---|---|---|---|---|---|---|
| `+x,plain,plain` | 35.5 / 30.9 / 30.3 | the `+x` seat | 35.5 | 4,061 | 2.0 | 69 player-turns |
| `+x,+x,plain` | 33.0 / 33.3 / 30.6 | the plain seat | 30.6 | 7,312 | 3.7 | 70 player-turns |

Margin +4.9 ± 1.5.

### Second machine: `E152-rr2` (two reply rollouts, the usual seeds)

`reply=1,reply_rollouts=2` in the `+x` seats, every seat on 64 rollouts, parts of 250, build `670c441`,
ctest passed, 20:39 UTC 26 Dec to 00:05 UTC 27 Dec, 192 threads, no failures. Each share is ± 1.49 and
the margin ± 2.1.

| Line-up | Wins by seat (first, second, third) | Lone seat | Share | Seconds a part of 250 | Seconds a game | Mean length |
|---|---|---|---|---|---|---|
| `+x,plain,plain` | 35.2 / 31.0 / 30.2 | the `+x` seat | 35.2 | 1,221, 971, 1,110, 1,413 | 4.7 | 66 to 71 player-turns |
| `+x,+x,plain` | 32.4 / 34.2 / 30.7 | the plain seat | 30.7 | 2,756, 2,042, 1,557, 1,295 | 7.7 | 67 to 70 player-turns |

Margin +4.5 ± 2.1. The second seat with the setting less the second seat without: +3.2 ± 2.1.

Beside E151's four reply rollouts on the same seeds and parts (36.4 / 28.5, +7.9 ± 2.1; 5.4 and 8.2 s a
game): two reply rollouts took 4.7 and 7.7 s a game, about a tenth less. No part of 250 passed an hour.

`E152-rr1` (one reply rollout) was withdrawn by the laptop and at the user's word. It had started at
00:05 UTC and was stopped at 00:12 before its first part of 250 finished; nothing of it is kept.
