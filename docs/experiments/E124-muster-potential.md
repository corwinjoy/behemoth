# E124 — a muster weighed by what it leads to

## Big run

First machine (192 threads), 24 December 00:51–01:17 UTC, build 9587bb7 (tests passed). No verdict.

All three trials were stopped early by `tools/trial.sh` as behind, after the first part
(1,500 games) of the lone-`+x` line-up; the second line-up was not played, so there is no margin.
Even is 32.5; the share is ± 1.21 at 1,500 games.

| `+x` setting | Lone `+x` seat | The two plain seats | Mean length, player-turns | Seconds, the part of 1,500 |
|---|---|---|---|---|
| `muster_potential=0.5` | 25.9 | 36.9 / 33.7 | 64 | 509 |
| `muster_potential=1` | 23.5 | 38.1 / 34.3 | 64 | 511 |
| `muster_potential=1,muster_safe=1` | 26.5 | 36.1 / 33.5 | 64 | 471 |

Each is five to seven standard errors under even as the lone `+x` seat.

## Verdict (24 December)

Far behind: the lone seat with it wins 25.9, 23.5 and 26.5 against an even 32.5, with or without
the threat condition. Weighing every muster by what it leads to takes the lower creature across
the board (a third Ogre before a Troll, a third Centaur before a Lion), and climbing the tree now
is worth more than completing a set. The setting is narrowed to the case it was meant for - the
creature worth most on offer leads nowhere (a Gorgon, a Ranger) - and tried again as E126.
