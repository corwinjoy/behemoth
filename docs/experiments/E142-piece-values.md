# E142 — battle values of the creatures from designed battles

At the user's word (25 December): piece value from first principles. Worth today is power x skill,
times 1.25 for a flyer and again for a rangestriker (`worth()` in `ai/master_ai.cpp`); the planner,
the flee and attack scoring and the stakes the battle player is given all use it.

`tools/piece_values.py`: legions of 3 to 7 creatures of one to three kinds, every kind but the Titan
as likely as any other, the defender redrawn until its points are 0.7 to 1.4 of the attacker's; the
land drawn as the masterboard has them (18 Brush ... 3 Tundra), the side at random; both sides the
game's battle player (tree 4 and 6 deep, risk 0.5), four battles a line-up. A logistic regression of
who won (a mutual kill a half, a time loss the defender's) on the difference in counts of each kind,
the difference in points standing on native ground, and the land. Values are printed in points: the
weights scaled to best match power x skill; +- from 20 bootstrap refits.

Limits: the values are of creatures as this battle player plays them; no Titan; one weight for native
ground whatever the ground; additive, so a legion of many small creatures against a few large ones of
the same points shows as the small ones being worth less.

## Laptop check (25 December, 1,600 battles, 9 minutes)

Attacker won 50.7%. Largest moves from power x skill, value / points: Colossus 1.29, Archangel 1.27,
Giant 1.13 above; Ogre 0.41, Lion 0.64, Troll 0.66, Centaur 0.66, Warbear 0.71, Cyclops 0.73 below
(each +- about 0.1). Ten points on native ground: +1.2 points. The Tower costs the attacker 26 points.
Too few battles to use; the big run is queued (first machine).

## Big run

First machine (192 threads), 25 December 03:57-04:47 UTC, build 657f7d8 (tests passed), as queued:
`tools/piece_values.py E142-values --battles 200000`. Wall time 3,000 s (50 minutes). No verdict.

50000 line-ups, 200000 battles; attacker won 48.8%. One point is 0.0850 of log-odds.
| Creature | Power x skill | Worth today | Battle value | +- | Value / points |
|---|---|---|---|---|---|
| Colossus | 40 | 40 | 48.3 | 0.3 | 1.21 |
| Archangel | 36 | 45 | 44.5 | 0.3 | 1.23 |
| Serpent | 36 | 36 | 34.2 | 0.2 | 0.95 |
| Giant | 28 | 35 | 32.6 | 0.3 | 1.17 |
| Hydra | 30 | 37.5 | 31.2 | 0.3 | 1.04 |
| Dragon | 27 | 40.5 | 27.6 | 0.2 | 1.02 |
| Angel | 24 | 30 | 25.4 | 0.2 | 1.06 |
| Unicorn | 24 | 24 | 23.5 | 0.2 | 0.98 |
| Warlock | 20 | 25 | 22.4 | 0.1 | 1.12 |
| Behemoth | 24 | 24 | 20.4 | 0.2 | 0.85 |
| Guardian | 24 | 30 | 20.1 | 0.1 | 0.84 |
| Griffon | 20 | 25 | 19.0 | 0.1 | 0.95 |
| Wyvern | 21 | 26.25 | 17.1 | 0.2 | 0.81 |
| Gorgon | 18 | 27 | 16.7 | 0.1 | 0.93 |
| Minotaur | 16 | 20 | 16.1 | 0.1 | 1.01 |
| Ranger | 16 | 24 | 15.8 | 0.1 | 0.99 |
| Warbear | 18 | 18 | 13.1 | 0.1 | 0.73 |
| Cyclops | 18 | 18 | 12.8 | 0.1 | 0.71 |
| Troll | 16 | 16 | 10.2 | 0.1 | 0.64 |
| Lion | 15 | 15 | 9.9 | 0.1 | 0.66 |
| Centaur | 12 | 12 | 8.4 | 0.1 | 0.70 |
| Gargoyle | 12 | 15 | 7.6 | 0.1 | 0.64 |
| Ogre | 12 | 12 | 6.1 | 0.1 | 0.51 |

Ten points of creatures on their native ground: +1.5 points (+- 0.0).
The attacker's edge by land, in points: brush -0, desert -1, hills -5, jungle -3, marsh -2, mountains -6, plains +0, swamp -3, tower -21, tundra +1, woods -1

The rows are `results/E142-values.tsv` (50,000 line-ups), the output `results/E142-values.log`.

## Consistency checks on the big run (laptop, 25 December; `tools/piece_values_check.py`)

- **Stable.** Fitted to each half of the line-ups apart, no value moves by more than 0.7 points.
- **By ground.** On Plains and Tower every value is 1 to 3 points higher than on the other lands (the
  same scale, a steeper curve: less is left to the ground); the order hardly changes.
- **Every muster line rises**: Ogre 6.1 < Troll 10.2 < Wyvern 17.1 < Hydra 31.2; Troll < Warbear 13.1 <
  Giant 32.6 < Colossus 48.3; Lion 9.9 < Minotaur 16.1 < Dragon 27.6; Lion < Griffon 19.0 < Hydra;
  Lion < Ranger 15.8; Cyclops 12.8 < Gorgon 16.7; Cyclops < Behemoth 20.4 < Serpent 34.2.
- **A formula fits all 23 within 9%**: value = 0.13 x power^1.47 x skill^1.84, x 1.04 for a flyer,
  x 1.16 for a rangestriker. Furthest off: Warlock 1.09, Minotaur 1.08, Cyclops 1.08 above; Dragon 0.92,
  Hydra 0.93 below. Skill counts for more than power (Centaur 3-4 8.4 against Ogre 6-2 6.1), and both
  more than in proportion: strength in one creature beats the same points in several.
- **How well each rule tells who won** (log-loss over the 200,000 battles, the summed difference refitted
  with the ground terms): power x skill 0.5113; worth today (the quarter more for flying and for
  rangestriking) 0.5277, worse than plain points; the formula 0.3919; the 23 free values 0.3779.

The formula also gives the Titan a value from its power (skill 4): about 23 at power 6, 35 at 8, 49 at 10.
Nothing needed adjusting by hand. No verdict on use yet: step 2 (these values in `worth()` and the
muster calculation, then a game trial) waits on the user.
