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

## The same on every land (24 December, laptop)

`--review-centre` also prints, for each legion-turn, the best creature the roll offered on any land
free of enemies ("U" lines) and what the land the legion ended in offered. Took: mustered that
creature or one of as many points. Same 20 games.

| Best creature on offer | Person: took / mustered nothing | AI seats: took / mustered nothing |
|---|---|---|
| Gargoyle, Centaur, Ogre | 104 of 137 (76%) / 24% | 122 of 228 (54%) / 46% |
| Lion, Troll, Cyclops | 494 of 579 (85%) / 10% | 658 of 933 (71%) / 24% |
| Ranger, Gorgon | 196 of 226 (87%) / 13% | 222 of 265 (84%) / 15% |
| Minotaur, Warbear | 82 of 89 (92%) / 6% | 28 of 38 (74%) / 16% |
| Unicorn, Behemoth, Griffon, Wyvern | 107 of 127 (84%) / 13% | 29 of 42 (69%) / 24% |
| Giant, Dragon, Serpent, Hydra, Colossus | 52 of 56 (93%) / 7% | 9 of 11 (82%) / 18% |

The centre is one case of a general one: with a Lion, Troll or Cyclops on offer the AI's legion
mustered nothing on 24% of turns and the person's on 10%; and a creature above a Ranger or Gorgon was
on offer on 21% of the person's legion-turns (272 of 1,267) and 6% of the AI's (91 of 1,614). Moves
per 100 own turns: 191 by the person, 134 by the AI. Musters per 100 own turns: Lion 15.8 and 8.9,
Minotaur 5.6 and 1.5, Warbear 3.1 and 0.5, Unicorn 4.7 and 0.1, Behemoth 3.8 and 1.1.

## Big run

Second machine (192 threads), 24 December 23:04 to 25 December 01:25 UTC, build `8adcd0d` (tests
passed). `tools/trial.sh NAME "x=..." 6000 ai+r+h` as queued. No verdict.

Both trials played both line-ups in full, 6,000 games each; no failures. Even is 32.5; a share is
+- 0.61 and the margin +- 0.86.

| `+x` setting | Lone `+x` seat | Lone plain seat | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `centre_rung=1` | 32.6 | 31.8 | +0.8 | 67 to 68 | 509 to 531 |
| `centre_rung=2` | 31.6 | 32.6 | -1.0 | 67 to 68 | 512 to 575 |

Both margins are under two standard errors (0.9 and 1.2).

Wins by seat, per cent:

| `+x` setting | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| `centre_rung=1` | 32.6 / 32.7 / 30.9 | 31.0 / 32.9 / 31.8 |
| `centre_rung=2` | 31.6 / 33.4 / 31.3 | 31.8 / 31.7 / 32.6 |

The line-ups differ by seat in both trials (by up to 1.7), so the settings change games.

The logs are `results/E137-rung1.log` and `results/E137-rung2.log`.

## Verdict (laptop, 25 December)

Level against the present player at both settings (+0.8 and -1.0, +- 0.86). **Not made the default.**
The setting is kept for now, not deleted: it is on for the GUI's player at the user's word (25
December, to try in play), and E138's loop, where every seat plays it and the judging network is refit
to those games, is the fairer test of it. It goes or stays on E138's result and the user's word.
