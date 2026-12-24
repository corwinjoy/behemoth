# E137 — the trip to the centre taken when the roll offers the next creature (`centre_rung`)

## What the saved games show (24 December, laptop)

The move records of 20 distinct games in `saves/` (not committed): 20 seats played by a person, 39 by
the AI of the day. `game_sim --review-centre FILE` lists, for each movement phase, every legion of the
mover's that the roll lets into a Tundra or the Mountains, the best creature of the land's line it
could muster there, and whether it went.

| | Person | AI seats |
|---|---|---|
| Entries to the centre per 100 own turns | 11.0 | 3.1 |
| ... in turns 1-15 / 16-30 / 31-50 / 51 on | 10.4 / 10.4 / 9.9 / 13.4 | 5.3 / 3.3 / 1.4 / 0 |
| Arrives holding a Warbear or Minotaur or better | 34% | 10% |
| Giants, Dragons, Colossi mustered there | 13 | 0 |
| Offered a Warbear or Minotaur, no enemy in the land: went | 53 of 57 | 15 of 25 |
| Offered a Giant, Dragon or Colossus: went | 23 of 24 | 1 of 1 |
| The Titan's legion, offered a Warbear or Minotaur or better: went | 29 of 29 | 5 of 10 |
| Such offers per 100 own turns | 7.2 | 1.5 |
| Legion-turns holding a pair of Warbears, Minotaurs, Giants or Dragons | 307 | 34 |

Two gaps: the AI declines four trips in ten that a person takes, and, the larger, it is offered a
fifth as many, because it seldom holds the pair (two Trolls or Lions, later two Warbears or
Minotaurs) within reach of the centre. `centre_rung` addresses the first only.

Laptop check that the levels change play (32 games, seed 5, `ai+r+h+x` first): the `+x` seat won 21.9%
at 0, 18.8% at 1, 25.0% at 2 (each +- 8: only that the games differ).
