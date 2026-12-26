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
