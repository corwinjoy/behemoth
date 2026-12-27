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

## Reading (laptop, 27 December)

Both runs together: about +2.1 +- 1.2. Ahead by 1.7 standard errors, not proven: in all four line-ups the
gain is the first seat's (33.4, 33.7, 33.8, 34.1) and the second `+x` seat does no better than the plain one
(31.9 and 31.4 against 31.1 and 31.8). Against it, E158's play-on of the one flagged position the rule changes
(Marsh 140) has the attack 4.8 +- 2.2 ahead of not attacking.
`lost_doubt=3` is on for the GUI's player from 27 December at the user's word; it is not the trial default.

A margin of the same kind for wins that leave under half the legion (`costly_doubt`) was built and removed
unrun: on the flagged attack on 21 (`2026-12-22T19-40-41`, a 95% win with the Angel summoned that E158 has 8.7
behind moving away) the lookahead puts the attack 30 +- 7 thousandths above the move to 116, over four standard
errors, and the planner ranks it first, so no margin of a few standard errors changes it. The fault there is
in what the position after the win is judged to be worth.

