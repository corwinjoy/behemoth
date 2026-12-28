# E172: a blocker left beside an enemy Titan

Second machine, build `7017aa6`, `D=tests/positions/blocks tools/flagged_playon.sh E172-block 1000` (seed 7, the
default player in every seat). 5,992 s for the two runs (3.0 s a game). No verdict.

Position `2026-12-23T20-28-31` (23 December game, turn 22): Red's Cyclops and two Gargoyles in 40 beside Green's
Titan legion in 38. Red's share of wins over 1,000 games after each; a share's error is 1.3 points here, the
difference 1.8.

| Red's move | Red wins |
|---|---|
| The lookahead's: 40 (Cyclops Gargoyle Gargoyle) moves to 140 | 20.8 |
| The person's: the three stay (Done moving) | 22.3 |
| **Difference, the lookahead's less the person's** | **-1.5 +- 1.8** |

How often Green's Titan is dead within five turns after each: **the log does not give it** (the script keeps only
each run's wins line).

Log: `results/E172-block.log`. E170 and E171, queued after this, moved to the third machine on 28 December and
were not started here.

## Reading (laptop, 28 December)

Level: leaving the blocker beside the Titan is 1.5 +- 1.8 ahead of the lookahead's move. One position does not
show a gain to credit, so the denial credit (idea 34) is not built on it. It waits for a position where blocking
swings the game by more than two errors.
