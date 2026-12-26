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

### Second machine: `E152-rr2` and `E152-rr1` (cheaper replies, the usual seeds) — in progress

Build `670c441`, ctest passed, started 20:39 UTC 26 Dec. State at 23:58 UTC; the finished table replaces
this. `E152-rr1` has not started.

`reply=1,reply_rollouts=2`, every seat on 64 rollouts, parts of 250:

| Line-up | Games | Wins by seat (first, second, third) | Lone seat | Share | Seconds a part of 250 |
|---|---|---|---|---|---|
| `+x,plain,plain` | 1,000 | 35.2 / 31.0 / 30.2 | the `+x` seat | 35.2 ± 1.49 | 1,221, 971, 1,110, 1,413 |
| `+x,+x,plain` | 750 of 1,000 | 31.7 / 34.4 / 31.2 | the plain seat | 31.2 ± 1.72 | 2,756, 2,042, 1,557 |

Margin so far +4.0 ± 2.3. The parts take about as long as E151's with 4 reply rollouts (1,013 to 2,616 s).
