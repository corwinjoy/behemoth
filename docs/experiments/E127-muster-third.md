# E127 — a third Lion, Troll or Cyclops when nothing threatens, and steering to where it pays

## Big run

First machine (192 threads), 24 December 04:09–09:18 UTC, build 59e7a5c (tests passed). No verdict.

All four trials played both line-ups in full, 6,000 games each; no failures. Even is 32.5; a share
is ± 0.61 and the margin ± 0.86.

| `+x` setting | Lone `+x` seat | Lone plain seat | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `muster_third=1` | 32.5 | 31.7 | +0.8 | 66 to 68 | 517 to 555 |
| `muster_third=1,muster_future=3` | 31.4 | 32.6 | -1.2 | 66 to 68 | 534 to 576 |
| `muster_third=1,muster_future=5` | 31.2 | 31.6 | -0.4 | 65 to 67 | 545 to 590 |
| `muster_third=1,muster_future=5,ground=0.6` | 31.8 | 33.2 | -1.4 | 66 to 69 | 553 to 615 |

Every margin is under two standard errors, so all four are level; the rule alone is the only one
on the ahead side, and the two nearest to behind (1.4 and 1.6 standard errors) both add
`muster_future`.
