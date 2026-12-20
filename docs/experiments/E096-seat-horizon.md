# E096 — rollouts that end at the same seat whoever is put out

**Question.** The lookahead's rollouts run a fixed number of player-turns past the mover's
(`horizon`, 1). The turn counter skips players who are out, so a candidate that puts out the next
player in seat order has the player after that take a turn inside its horizon, while its rivals'
rollouts end before that turn. Does ending every rollout at the same seat (`seat_horizon=1`) help?

**Where it came from.** `tests/positions/play-1219/kill-637.behemoth` (the 57-turn game of 19
December, move 637): Blue, a person, attacked Green's Titan legion with Ranger Ranger Ranger Troll
Troll Troll and put Green out; the review rated that turn -175 +- 42 against one without the attack.

**What the rollouts do there** (8 rollouts a candidate, instrumented):

| rollouts end | after the attack | without it |
|---|---|---|
| by turns (as now) | 2 players in, Red has moved, Blue to move: judge 0.63 to 0.68 | 3 in, Red to move: about 0.70 to 0.75 |
| by seat (`seat_horizon=1`) | 2 in, Red to move: 0.52 to 0.63 | 3 in, Red to move: 0.65 to 0.73 |

So the turn Red gets is not what marks the attack down: the judge itself puts Blue lower alone
with Red than with Green still in, and lower again with Red to move.

## Laptop play-outs from kill-637 (160 games each, `ai+r` in every seat, 20 December)

| Blue's turn | Red wins | Blue wins | Green wins | first out |
|---|---|---|---|---|
| with the attack on Green's Titan | 36.9% | 59.4% | 0% | Green 100% |
| the same turn without it | 15.6% | 78.1% | 3.1% | Red 56%, Green 41% |

Blue wins 18.7 +- 5.1 points less after the attack: the review's -175 +- 42 thousandths is what
the games give. For the AI's own play the kill was the worse move; with Green in, Red is the one
put out first more often than not. (The first run of 16 each: 6 and 14 of 16.)

## The Titan legion's attack at move 801, played on (160 games each, 20 December)

`tests/positions/play-1219/titan-801.behemoth`: two players left; the person attacked Red's
Cyclops Cyclops Gargoyle Gargoyle Gorgon in the Brush with Behemoth Cyclops Gorgon Lion Lion Titan.
The review had the turn -178 +- 83. The other moves of the turn the same in both:

| Blue's turn | Blue wins | Red wins | Blue put out, on average |
|---|---|---|---|
| with the Titan legion's attack | 51.9% | 45.0% | player-turn 50 |
| without it | 66.9% | 26.9% | player-turn 62 |

15.0 +- 5.4 points less after the attack: again what the lookahead said. Both of the person's
moves the lookahead rated far behind are worse for the AI's own play; the person won after both.

## Big run

Second machine, 20 December, build `7278c6d` (the code of `6b58e43`), 192 threads.
`tools/trial.sh E096-seat "seat_horizon=1" 3000 ai+r+h`, three players, 3,000 a line-up. A share is
± 0.86 (even is about 32.5); the margin is the lone new seat's share less the lone old seat's.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `seat_horizon=1` | 32.7 | 31.0 | +1.7 | 1,532 |

**The margin is the seeds' seat skew, not the setting.** Wins by seat, first / second / third:

| line-up | wins by seat |
|---|---|
| `+x`, plain, plain | 32.7 / 33.6 / 30.9 |
| `+x`, `+x`, plain | 32.7 / 33.4 / 31.0 |

The two line-ups share their seeds and differ only in the second seat's setting, and their figures
differ by 0.0, 0.2 and 0.1: the setting changed the winner in a handful of the 3,000 games. The third
seat is plain in both and at 31 in both; the first is `+x` in both and at 32.7 in both. So +1.7 is
the first seat's share less the third's in this sample (1.1 standard errors of two seats' difference,
± 1.5), and says nothing either way about `seat_horizon`. As in E083, the same games with no seat
changed would show the setting's effect game for game; with so few games changed it would be too
small for a trial of this size to measure.

The trial ran at 3.9 games a second.

Log: `results/E096-seat.log`.

## Verdict (20 December)

Level: the setting changed the winner in a handful of 3,000 games, and the +1.7 is the seeds' seat skew. `seat_horizon` is deleted.
