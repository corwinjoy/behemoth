# E179: hold-to-strike two turns ahead

Two flagged splits (28 December games, turn 33 of the 19:08 game and turn 27 of the 19:57 game) shed two creatures
a turn before the seven attacked: no enemy was within one roll, so `split_strike` had nothing to hold for.
`strike_turns=2` also holds for an enemy the seven could stand on after two of its moves, counted as one roll in six
for the prize. Shown to act on the laptop (see the commit). A rule that fires in some positions: a position test.

- Ahead by two errors over 48 spread positions: adopt. Level or behind: delete, and with E173 and E178 decide whether
  the hold goes altogether.
- The limit applies in full: the play-on's players may not make the attack two turns on (E178 says how often).

## Results

(the first machine fills this in)
