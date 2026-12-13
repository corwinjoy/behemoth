# E012 — Positions mined from self-play

Status: running (13 December). A measure, not a change to the AI.

## Question
The benchmark (E011) has three positions, all from one two-player game.
Can the AI find more itself, in three-player midgames, without a person's
game to compare against?

## Method (the user's idea)
1. `game_sim --players ai+r,ai+r,ai+r --games N --mine DIR`: each game
   stops at one movement phase of rounds 11 to 15 (the roll made) and is
   written to DIR as a position.
2. `tools/mine.py GAMES OUT POSITIONS`: a shallow player (16 rollouts,
   three turns ahead) and a deep one (64 rollouts, four turns ahead) each
   make the turn four times. If the turn each makes most often is one the
   other never makes, both turns are played out to the end, GAMES times,
   by the standard player in every seat.
3. A gap of 8 points or more (and two standard errors) is a tricky
   position: copied to OUT with both turns and the shares in its notes.
4. Each still needs E011's last two steps before it is a benchmark
   position: the move that carries the gap isolated, and `want:` /
   `avoid:` lines written.

A gap in the deep player's favour is a position the standard player gets
wrong and more search gets right: a target for cheaper ways to the same
turn. A gap the other way is a position where more search does harm: a
fault in the rollouts or the judge.

## Small run
[results/E012-mine-small.log](results/E012-mine-small.log): 26 positions,
300 games a side. The shallow and the deep player made the same turn at
20; the six that differed were all within five points. **No finds:** more
search seldom changes the turn, and when it does the turns are about as
good. The pairing has a low yield; at the big machine's scale it may
still find a few.

A second pairing, `MINE_SHALLOW=ai`: the planner alone against the
standard lookahead. 578 was such a case (the planner right, the
lookahead overruling it).
[results/E012-mine-planner.log](results/E012-mine-planner.log).

**Eight finds from 42 positions** (300 games a side; kept in
`tests/positions/mined-planner/`, not yet verified):

| Position | Mover | After the planner's turn | After the lookahead's | What differs |
|---|---|---|---|---|
| g43 | Red | 31.3 | 56.0 | the planner moves a Titan legion of Angel and Titan; the lookahead leaves it and moves others |
| g5 | Green | 21.7 | 33.7 | the lookahead attacks a Tower with three Rangers and drops two other moves |
| g36 | Red | 24.7 | 34.3 | the lookahead leaves one legion where it is |
| g1 | Blue | 65.0 | 73.3 | the lookahead moves four more legions |
| g2 | Green | 47.3 | 55.7 | the lookahead moves the Titan's legion too, and one legion elsewhere |
| g19 | Green | 43.0 | 28.7 | **lookahead worse:** Titan's legion to 39 instead of 41 |
| g40 | Red | 42.3 | 29.3 | **lookahead worse:** it ends the movement after two legions; the planner moves six |
| g0 | Red | 32.7 | 21.7 | **lookahead worse:** it adds an attack by two Gargoyles |

This pairing finds things: about one position in five. In three of the
eight the lookahead overrules a better planner turn, as at 578, and in
g40 by ending the movement early, the same fault. Expect two or so of
the eight to be chance; the big machine verifies at 3,000 games.

## Big run
Queued in [BIG_MACHINE.md](BIG_MACHINE.md): 2,000 games mined, 2,000
games a side.

## Verdict
None yet.
