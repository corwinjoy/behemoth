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

Run 13 to 14 December on the build before whole turns were on by
default, and not as queued: 2,000 games a side on every position that
differs was on course for 30 hours (19 positions in 22 minutes;
[results/E012-mine-planner-big.log](results/E012-mine-planner-big.log)),
so at the user's word it was done in two stages.

| Stage | Positions | Result |
|---|---|---|
| Mined (`--games 2000 --seed 12`) | 1,595 | |
| Screened, 300 games a side ([log](results/E012-screen-planner-300.log)); stopped by hand at 1,246 | 1,246 | 853 with a different turn, 137 with a gap of 8 or more and over two standard errors |
| Those 137 played again, 1,000 games a side, ± 2.2 ([log](results/E012-verify-planner-big.log)) | 137 | 89 keep a gap of 8 or more: the lookahead's turn better in 68, the planner's in 21; 38 are 15 or more; 20 fall under 4 |

The 89 are in `tests/positions/mined-planner-big/` (a directory of its
own, so the labelled ones in `mined-planner/` were not written over),
with both turns and the shares in their notes; g15 and g19 there are
also in the first, 2,000-game log. None is labelled.

**How sure the lookahead must be** (14 December, build cf1509b, whole
turns on by default): `tools/trial.sh E012-doubt "$x" 6000 ai+r+h` for
each setting, four parts, ± 0.6 a seat, an even seat about 32.5;
[results/E012-doubt.log](results/E012-doubt.log).

| Setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `stop_doubt=1.5` | 32.6 | 32.8 / 32.3 | 32.9 / 32.6 | 32.2 |
| `stop_doubt=2` | 32.9 | 32.1 / 32.8 | 32.9 / 32.8 | 32.1 |
| `stop_doubt=2.5` | 33.0 | 32.4 / 32.2 | 33.2 / 32.2 | 32.1 |
| `doubt=1.5` | 30.3 | 33.4 / 34.1 | not played (behind) | |
| `doubt=2` | 27.6 (1,500 games, ± 1.2; stopped as behind) | 37.5 / 33.1 | not played | |

`stop_doubt` is level at all three weights; `doubt` is behind, the more
the higher.

**Settings scored on the positions** (14 December, at the user's word;
build 2b8f2a7). `tools/screen.py` (new, written on the big machine): on
each of the 90 positions of `tests/positions/mined-planner-big/` the
player with the settings makes the turn 8 times, and each turn is worth
the mover's share of wins when played out (500 games, `ai+r`), kept in a
cache. Settings with whole-game results were scored to see whether the
two agree; [results/E012-screen-calibration.log](results/E012-screen-calibration.log)
has the means, the differences below are paired by position.

| Setting | Against | Difference | Whole games |
|---|---|---|---|
| `ground=0.6` | `joint=0` | +1.04 ± 0.38 | real player level; planner alone ahead |
| `ground=0.3` | `joint=0` | +0.64 ± 0.28 | the same |
| `support=1` | `joint=0` | +0.40 ± 0.52 | level |
| `policy_decisive=1` | `joint=0` | +0.19 ± 0.29 | level (three players) |
| `hunt=1` | `joint=0` | +0.00 ± 0.32 | level |
| `decisive=1,policy_decisive=0,hunt=0.5` | `joint=0` | −0.10 ± 0.30 | lone +x 34.0, lone plain 31.7 |
| `prospect=2` | `joint=0` | −0.27 ± 0.46 | lone +x 31.5 |
| `support=2` | `joint=0` | −0.64 ± 0.56 | real player level; planner alone behind |
| `joint=1,joint_rounds=3,joint_top=4` | `joint=0` | −0.76 ± 0.84 | ahead (item 10; item 17) |
| the same, `joint_rounds=5` | `joint=0` | −0.74 ± 0.84 | ahead (item 9) |
| the same, `joint_finalists=8` | `joint=0` | −0.80 ± 0.79 | ahead (item 11) |
| the same, `joint_finalists=2` | `joint=0` | −1.11 ± 0.84 | level (item 11) |
| the same, `joint_rounds=1` | `joint=0` | −1.40 ± 0.86 | behind (item 9) |
| `doubt=2` | whole turns | −1.08 ± 0.40 | lone +x 27.6 |
| `doubt=1.5` | whole turns | −0.38 ± 0.34 | lone +x 30.3 |
| `stop_doubt=2` | whole turns | 0.00 (no turn of the 720 differs) | level |

`joint=2` now scores exactly as `joint=1` (the pair code is gone), so
the whole-turn rows were run as `joint=2` and are `joint=1` in effect.
Fifteen settings took three and a half hours beside other trials (1,505
turns played out); the last three, with the cache filled, four minutes.
The positions were chosen by the old lookahead's turns differing from
the planner's by a wide gap, which may favour `joint=0` as a baseline.
`stop_doubt=2` changing no turn on top of whole turns was not looked
into.

### The 90 positions labelled, and the benchmark scored (15 December)

Build 90e6b56 (tests pass; lone-Titan check Red 0.0%, Blue 99.0%).
`tools/label.py 1000` over the 74 positions the laptop had not been through
(`results/E012-label.log`; run as four at once on disjoint files, through
`python3` since the script is not executable; just under two hours). With the
laptop's 16, of the 90:

| Outcome | Positions |
|---|---|
| A label (43 `# want:`, 5 `# avoid:`) | 48 |
| No one legion carries the gap | 31 |
| The two noted turns are level now | 11 |

The labelled positions of all four sets scored (`results/E012-bench.log`;
`tools/bench.py 32 --player ai+r+x`, 59 positions, 32 samples each; the share
of sampled turns that are right):

| `--x` | Score |
|---|---|
| `doubt=1` (the standard player) | 65% |
| `decisive=1,policy_decisive=0,hunt=0.5` | 66% |
| `decisive=1,hunt=0.5` | 68% |
| `horizon=6` | 64% |

`bench.py` prints no error; the four are within 4 points of one another.

## Verified and labelled (13 December)
The big machine played both turns of each find out again, 3,000 games a
side ([results/E012-verify-planner.log](results/E012-verify-planner.log)):
g43 +21.4, g40 −12.0, g2 +10.2, g0 −9.0, g19 −7.0, g5 +6.8, g36 +4.5,
g1 +1.0 (± 1.2; + is the lookahead's turn better). Seven of eight are
real; g1 was chance.

The deciding move, by forcing it and playing on (600 games, ± 2;
laptop, the mover's share of wins):

| Position | Deciding move | With / without | Label | Standard player makes the right turn |
|---|---|---|---|---|
| g43 | Centaur Centaur Lion Lion to 34, beside the lone Angel and Titan | 53.2 / 40.8 | want | 94% |
| g2 | Angel Griffon Titan to 113 (the planner leaves it) | 54.2 / 44.2 | want | 100% |
| g19 | The Titan's legion to 39 (the planner: 41) | 36.0 / 44.7 | avoid | 6% |
| g0 | Two Gargoyles attack Green's six-high Titan legion | 23.8 / 33.4 | avoid | 0% |
| g40 | none singly: the lookahead ends the movement with four legions unmoved. Added to its turn one at a time: Lion Lion Minotaur to 17 gives 35.2, the Minotaur legion to 31 gives 33.7, the other two 28.3 and 27.2, against 30.7 for its turn and 42.7 for the planner's | 42.7 / 30.7 (whole turns) | want, the two that help | 44% |

Forcing one move and letting the lookahead finish the turn does not
isolate anything where the lookahead is the one at fault (it makes its
mistake anyway); those were found by forcing the whole of the planner's
turn with one move changed.

## What the lookahead's mistakes are
Two of the three are the same thing: **a candidate that is offered again
at every step of the turn and has only to beat the planner's turn by one
standard error once.**

- **g40, ending the movement.** `game_sim --explain ... --first "the two
  moves made"` shows it chosen at +91 ± 75 thousandths over the planner's
  turn. The standard player stops with three legions or fewer moved, of
  six, in 8 turns of 16.
- **g0, a hopeless attack.** The estimate gives the Gargoyles no chance
  (attacker wins 0.00) and the planner scores it −43.5, but in rollouts
  its gain is +18 ± 26, −15 ± 55: a battle sets the dice of the rollout
  apart from the planner's, so the pairing is lost and the error is ten
  times a quiet move's (± 4). Offered three times a turn, it gets through.
- g19 is not that: a different land for the Titan's legion, chosen on a
  small paired gain.

Trial settings, on the nine labelled positions (`tools/bench.py`, 16
samples; the five of E011 and g0, g19, g2, g43):

| Player | Score | g0 | g19 | g2 | g43 | 499 | 578 |
|---|---|---|---|---|---|---|---|
| `ai+r` | 58% | 0 | 6 | 100 | 94 | 6 | 25 |
| `doubt=2` (every candidate must beat the planner by two errors) | 64% | 50 | 44 | 81 | 31 | 0 | 81 |
| `stop_doubt=2` (new: only ending the movement must) | 58% | 0 | 6 | 100 | 94 | 6 | 25 |
| `joint=1,joint_rounds=3,joint_top=4` (E002's whole turns: one decision a turn) | 56% | 31 | 62 | 50 | 25 | 0 | 44 |
| the same with `decisive=1,policy_decisive=0,hunt=0.5` | 67% | 25 | 75 | 50 | 44 | 94 | 19 |

`doubt=2` mends the positions where the lookahead is wrong and spoils
those where it is right: a trade, not a fix. The whole-turn player, which
decides once a turn and so offers nothing twice, is the same trade by
another road: it stops early at g40 in 1 turn of 16 and does better at
g0, g19 and 578, but stays nearer the planner's turn and so misses the
two moves the planner does not make (g2, g43). Those two belong in the
planner: a Titan's legion worth moving, and a legion brought beside a
lone Titan. `stop_doubt` (new, off by
default) is the narrow one: at 3 the standard player's early stops at
g40 go (all six legions moved, 16 turns of 16), and no labelled position
changes.

In whole games (laptop, `ai+r`, 1,500 games a line-up, ± 1.2;
even is 32.5):

| Setting | Lone +x | Lone plain |
|---|---|---|
| `stop_doubt=3` | 29.4 | 32.9 |
| `stop_doubt=2` | 32.0 | 30.2 |

Behind at 3, level to a little ahead at 2: not settled at this size.
Queued for the big machine with `doubt` 1.5 and 2.

## Verdict
The method works: planner against lookahead, verified at 3,000 games,
gives labelled positions at about one in eight mined (5 labelled of
42). The benchmark is ten positions. Mining at scale is the
big machine's.
