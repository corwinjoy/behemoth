# E160 — an attack the estimate calls lost must clearly pay

## Big run

### First machine (27 Dec, 14:13 to 17:45 UTC)

Build 89d4512, 192 threads, against the default player (64 rollouts, one
searched reply, muster picked four turns ahead), 1,000 games a line-up, 250 a
part. Even is 32.5; a share is ± 1.49 and a margin ± 2.1. Played in full, no
failures.

| `+x` | lone `+x` seat | lone plain seat | margin |
|---|---|---|---|
| `lost_doubt=3` | 33.4 | 31.1 | +2.3 ± 2.1 |

| line-up | wins by seat | seconds a part | seconds a game |
|---|---|---|---|
| `+x,plain,plain` | 33.4 / 32.1 / 31.7 | 2,271, 1,476, 1,267, 1,442 | 6.5 |
| `+x,+x,plain` | 33.7 / 31.9 / 31.1 | 1,467, 1,437, 1,526, 1,829 | 6.3 |

Mean length 69 to 75 player-turns a part.

### First machine, repeat on seed 9 (27 Dec, 17:51 to 22:19 UTC)

The same binary (built at 89d4512; the log's header shows bfde17b, the claim
commit), `--seed 9`, 2,000 games a line-up in one run each. A share is ± 1.05
and a margin ± 1.5. Played in full, no failures.

| `+x` | seeds | lone `+x` seat | lone plain seat | margin |
|---|---|---|---|---|
| `lost_doubt=3` | usual, 1,000 a line-up | 33.4 | 31.1 | +2.3 ± 2.1 |
| `lost_doubt=3` | `--seed 9`, 2,000 a line-up | 33.8 | 31.8 | +2.0 ± 1.5 |

| line-up (seed 9) | wins by seat | seconds | seconds a game |
|---|---|---|---|
| `+x,plain,plain` | 33.8 / 31.6 / 31.3 | 7,986 | 4.0 |
| `+x,+x,plain` | 34.1 / 31.4 / 31.8 | 8,062 | 4.0 |

Mean length 70 and 71 player-turns.

No verdict.
