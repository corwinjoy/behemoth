# E204: the reply searched only where it can reach us (`reply_near`)

The user's refinement to [PLAN_SEARCH.md](PLAN_SEARCH.md), 31 December: a legion can be attacked by few enemy
legions, often none, so the search need not look at every counter-move.

## Question

In a rollout the next opponent's whole movement is decided by a small search (E149 to E153, +4.2 to +4.9), wherever
its legions stand; the only saving is that a position is searched once. Most of a game's time goes there. Does the
reply keep its worth when it is searched only if the replying player can move a legion onto one of the chooser's on
the roll it got, and left to the planner otherwise? What the opponent does out of reach is the same for every
candidate compared, on the same dice.

Not on record: E152 cut the reply's rollouts (level, little time saved), E153 its battles (level, 30 to 41% saved).
Neither chose *which* replies to search.

What it may lose: a reply that matters without contact - a block, a move away from the chooser's threat, a muster
toward a later attack.

## The setting

`reply_near` (off by default; `MasterAi::rollout`). The chooser's own turn under `follow` is not pruned.

## Acts, and cost (laptop, 16 games, three players, every seat, seed 3)

| Setting | Seconds | Mean length | Seconds a player-turn | Replies |
|---|---|---|---|---|
| `reply_near=0` | 530 | 53 | 10.0 | all searched |
| `reply_near=1` | 460 | 69 | 6.7 | 1,749,951 left to the planner, 319,978 searched (15%) |

The games differ (wins by seat 18.8 / 37.5 / 43.8 against 12.5 / 50.0 / 37.5), so it acts; at its default the
condition is not evaluated. The counts are of rollout steps, repeats of a position included, so the share of
*searches* saved is not 85%; the time a player-turn is about a third less, on 16 games of different lengths.

## Test

A game trial: it alters most turns from the opening on.

    TRIAL_CHUNKS=2 tools/trial.sh E204-near "reply_near=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E204-near-s9 "reply_near=1" 1000 ai+r+h --seed 9
    for x in reply_near=0 reply_near=1; do echo "== $x"; /usr/bin/time -f "%e s" build/release/game_sim --players ai+r+h+x,ai+r+h+x,ai+r+h+x --games 384 --seed 5 --x $x 2>&1 | grep -E "games,|wins|reply_near| s$"; done | tee docs/experiments/results/E204-time.log

About 2.5 hours a trial and half an hour for the timing pair.

## What would mean what

This is a change for speed, so the bar is not a gain:

- Margin over both seed sets within one error of level or ahead (+- 1.5), and a quarter or more off the seconds a
  player-turn: adopted as the default; the time goes to every later trial, and to `follow` if E203 wants it.
- Behind by two errors over both seed sets (about 3 points): the reply out of reach matters; deleted. The next cut
  is then finer (search only the replying legions in reach, not the whole turn).
- Between: a repeat at twice the games, since 30% of the time is worth about a point (E151: 64 rollouts against
  16, +3.8).

## Results

### Big run (first machine)

Build db19191 (`ctest` passed). `+x` is `reply_near=1` against the default player, 1,000 games a line-up in two
parts; even is about 32.5, a share ± 1.49, a margin ± 2.1.

| Trial | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length |
|---|---|---|---|---|---|
| usual seeds | `+x,plain,plain` | 32.2 / 34.3 / 30.8 | 32.2 (`+x`) | 4.8 | 71, 72 |
| usual seeds | `+x,+x,plain` | 30.2 / 32.5 / 34.2 | 34.2 (plain) | 4.8 | 69, 70 |
| `--seed 9` | `+x,plain,plain` | 31.0 / 33.7 / 32.9 | 31.0 (`+x`) | 4.4 | 71 |
| `--seed 9` | `+x,+x,plain` | 35.9 / 30.2 / 31.4 | 31.4 (plain) | 5.3 | 71 |

Margins: usual seeds -2.0 ± 2.1 (16:23 to 19:04 UTC); seed 9 -0.4 ± 2.1 (19:04 to 21:46 UTC, each line-up one run
of 1,000); the two together -1.2 ± 1.5. Both trials played in full, no failures.

The timing pair (384 games, every seat `+x`, `--seed 5`, one run each on 192 threads, 21:46 to 22:51 UTC):

| Setting | Seconds | Mean length (player-turns) | Wins by seat | `reply_near:` line |
|---|---|---|---|---|
| `reply_near=0` | 2,075 | 71 | 31.0 / 31.5 / 33.6 | (none printed) |
| `reply_near=1` | 1,813 | 71 | 32.0 / 32.6 / 32.0 | replies left to the planner (no contact) 40,037,304, searched 9,403,426 (19%) |

1,813 is 12.6% less than 2,075. Each figure is the elapsed time of one run, its last games' wait included.

## Verdict

**Not adopted; deleted** (31 December). -2.0 ± 2.1 on the usual seeds, -0.4 ± 2.1 on seed 9, -1.2 ± 1.5 together:
level within one error. The timing pair saved 12.6% (1,813 s against 2,075 s), half the quarter set as the bar. The
81% of replies left to the planner were the cheap ones; the 19% still searched, where a legion can be reached, hold
the cost. The finer cut (only the replying legions in reach) and the empty-board optimum as the rollouts' policy were
not tried.
