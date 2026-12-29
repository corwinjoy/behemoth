# E179: hold-to-strike two turns ahead

Two flagged splits (28 December games, turn 33 of the 19:08 game and turn 27 of the 19:57 game) shed two creatures
a turn before the seven attacked: no enemy was within one roll, so `split_strike` had nothing to hold for.
`strike_turns=2` also holds for an enemy the seven could stand on after two of its moves, counted as one roll in six
for the prize. Shown to act on the laptop (see the commit). A rule that fires in some positions: a position test.

- Ahead by two errors over 48 spread positions: adopt. Level or behind: delete, and with E173 and E178 decide whether
  the hold goes altogether.
- The limit applies in full: the play-on's players may not make the attack two turns on (E178 says how often).

## Results

First machine, 29 December, 11:44 to 14:00 UTC. Build 58ad87e (the faster
build), tests pass. Run as queued: mined on seed 3, 48 positions drawn from
the whole list (`SPREAD=1`), 30 games either way.

| Test | Differed (of 400) | Stage of the difference | Median turn, all / the 48 | Mean difference | Ahead / behind by more than 14 | Time |
|---|---|---|---|---|---|---|
| `strike_turns=2` against the default | 396 | 215 Move, 181 Split (the 48: 25 Move, 23 Split) | 11 (6 to 42) / 11 (8 to 32) | -1.8 ± 1.8 | 2 / 10 | mining 137 s, play-on 8,017 s |

Four of the 48 were exactly level. Furthest ahead: g185 +26.7 (turn 12),
g265 +26.7 (turn 10), g55 +13.4 (turn 16); furthest behind: g100 -30.0
(turn 13), g245 -23.4 (turn 10), g303 -20.0 (turn 11). One position's
difference is about ±12 points at 30 games; the error is from the
positions' spread.

It differs in nearly every game and early (median turn 11), more often at
the Move stage than at Split. E178 (same build): of 384 sevens held under
the present rule, 79 attacked on the turn of the hold and 13 on their
owner's next turn.

No verdict.
