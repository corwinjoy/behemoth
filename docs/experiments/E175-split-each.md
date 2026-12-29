# E175 — each split judged by the lookahead with a margin, again, across the whole game

## Big run

First machine, 29 December, 07:28 to 09:17 UTC. Build 1639ec3 (the faster
build: native code, link-time optimisation, the battle move cache), tests
pass. Run as queued: 400 games on seed 5 mined for the first place
`split_each=1,split_doubt=3` plays differently from the default (which now
has `split_prize=20`); 48 positions drawn from the whole list (`SPREAD=1`),
each played on 30 games either way. One position's difference is about
±12 points at 30 games; the errors below are from the positions' spread.

| | Positions | Median turn (range) | Mean difference ± s.e. | Ahead by >14 | Behind by >14 |
|---|---|---|---|---|---|
| Games of the 400 that differed | 384, all at Split | 24 (10 to 87) | | | |
| The 48 played | 48, all at Split | 22 (10 to 87) | +3.2 ± 1.5 | 9 | 1 |
| of them, before turn 20 | 18 | | +5.0 ± 2.7 | 4 | 1 |
| of them, from turn 20 | 30 | | +2.1 ± 1.9 | 5 | 0 |

Five of the 48 were exactly level (three before turn 20, two from it).
Furthest ahead: five positions at +20.0 (g34 and g345 at turn 13, g12 at 14, g121 at 24, g383 at 47);
furthest behind: g366 -26.7 (turn 11), g302 -13.4 (turn 36), g188 -13.4
(turn 40).

Beside it: E169 had the same setting at +5.7 ± 2.0 over 32 positions (seed
3, turns 10 to 16, against a default without `split_prize`); E161's game
trial, 500 games a line-up, was -4.4 ± 3.0.

Time: mining 585 s (E169's, old build, 502 s for the same setting on seed
3); the play-on of 48 positions 5,944 s (E169's of 32 positions, old build,
6,284 s). The first start of the script failed at once on a mistake of the
first machine's (an unset variable in its wrapper); nothing was played and
it was started again within a minute.

No verdict.
