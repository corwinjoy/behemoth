# E126 — a muster weighed by what it leads to, only where the best on offer is a dead end

## Big run

First machine (192 threads), 24 December 01:31–02:14 UTC, build 73c9665 (tests passed). No verdict.

All three trials were stopped early by `tools/trial.sh` as behind, in the lone-`+x` line-up; the
second line-up was not played, so there is no margin. Even is 32.5; a share is ± 1.21 at 1,500
games and ± 0.86 at 3,000.

| `+x` setting | Games played | Lone `+x` seat | The two plain seats | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `muster_potential=0.5` | 1,500 | 28.0 | 35.1 / 33.9 | 63 | 488 |
| `muster_potential=1` | 3,000 | 27.4 | 35.9 / 33.7 | 63 | 480, 479 |
| `muster_potential=1,muster_safe=1` | 3,000 | 29.8 | 33.8 / 33.3 | 62 to 64 | 499, 488 |

Each is behind as the lone `+x` seat, by 3.7, 5.9 and 3.1 standard errors; E124 had the same
settings at 25.9, 23.5 and 26.5 after 1,500 games.
