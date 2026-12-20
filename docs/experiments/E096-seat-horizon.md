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
