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

## Added at the user's request (29 December): did the AI go in for the kill?

Not in the block. Second machine, build `7017aa6`. The position replayed with the game record kept:
`game_sim --players ai+r+h,ai+r+h,ai+r+h --from <position> --first "<move>" --games 5 --seed 1000+100k --threads 1
--turns 40 --verbose`, k = 0 to 95, for each of the two moves. `--verbose` records the first game of a run only, so
this is **96 games an arm**, each cut off at player-turn 40; "five rounds" below is player-turns 23 to 37. A share
of 96 has an error of up to 5 points (2 to 3 for the small shares here). Counts are from the records' engagement
lines and legion lists (script kept on the second machine only).

The legions: Red's blocker in 40, Cyclops Gargoyle Gargoyle (42 points); Green's Titan legion in 38, Angel Angel
Titan (Green has 114 points); Red's Titan legion in 138, Cyclops Ranger Titan Troll Troll Warbear.

| Within five rounds | Blocker stays (the person's) | Moves to 140 (the lookahead's) |
|---|---|---|
| Red's Titan legion attacks Green's Titan | 0 of 96 | 0 of 96 |
| Any Red legion attacks Green's Titan (first attack on it) | 2 (Ogre and Troll legions; the Titan survived both) | 1 (survived) |
| Blue attacks Green's Titan (first attack on it) | 7 (dead in 6) | 6 (dead in 4) |
| Green's Titan dead by player-turn 38 | 7 (7.3%) | 10 (10.4%) |
| Red's Titan dead by player-turn 38 | 8 (8.3%) | 4 (4.2%) |
| Blue's Titan dead by player-turn 38 | 7 (7.3%) | 3 (3.1%) |
| Green's Titan legion no longer in 38 at player-turn 25 | 66 (68.8%) | 74 (77.1%) |
| Green's Titan legion attacks the three (Cyclops Gargoyle Gargoyle) | 6 (4 of them at player-turn 24) | 1 |
| ... and the three are gone, Green's legion still Angel Angel Titan | 6 of 6 | 1 of 1 |
| Blue attacks the three | 19 (19.8%) | 58 (60.4%) |

- With the default player in Red's seat the blocker is not followed up: Red's Titan legion did not attack Green's
  Titan in any of the 192 games.
- With the default player in Green's seat the block does not hold: Green's Titan legion has left 38 a round later
  in 69% of games with the blocker in place (77% without it), and where it attacked the blocker it destroyed it
  without loss every time.
- So the play-on above compares the two moves without the attack the person's move was preparing.

The user's reading (29 December): the trap was not tested, since the AI did not go in for the kill.
