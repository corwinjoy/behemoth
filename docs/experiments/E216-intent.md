# E216: intent - legions with a line follow the board-wide plan (`intent`)

Step 1 of the plan of 1 January. Yardstick and method: [E215](E215-line-value.md).

## The question

Does a player whose line legions score both their quiet moves and their muster by the board-wide growth plan follow
muster lines as a person does, and at what cost in games? Tested first **planner against planner** (`ai`, no rollouts):
there the ranking is the decision, so no judge overrules it, and a game costs about 53 thread-seconds, a fourteenth of
the trial player's.

On record, and how this differs: the plan as a credit in the lookahead's ranking (E185, E186: level; the judge picks
the move); the plan overriding every legion's quiet move in the lookahead player (E199: -8); the plan's muster alone
(E214b: -5, the move did not follow). Not on record: move and muster together, only for legions that hold a line, with
the planner's own risk term, in the planner-only player.

## The setting

`intent=N` (off at 0), `intent_weight` (1). A legion has a **role** when it holds a line asset (`role()` in
`ai/master_ai.cpp`: two Lions, Trolls or Cyclops, three Centaurs, Ogres, Rangers or Gorgons, or any creature above
those). For such a legion:
- **Move** (`rank_moves`): the recruit's worth and the ground term are replaced by `planned_growth` N musters deep for
  arriving at the land (its muster included) or for staying. The risk, hunt and attack terms are as before.
- **Muster** (`choose_muster`): the creature the plan takes on that land.
- Splits and the rollouts' inner players are not changed yet.

## Checks (laptop, 1 January)

`intent=0` plays the same 48 games as the plain planner (identical summary). Tests pass.

The yardstick, 48 planner-only games with every seat the same (per seat per game):

| Player | Inner-ring moves per 100 phases | Warbear | Minotaur | Unicorn | Behemoth | Serpent | Giant | Dragon | Colossus | Hydra | Length |
|---|---|---|---|---|---|---|---|---|---|---|---|
| The person (saved games) | 23.9 | 1.73 | 2.70 | 2.20 | 1.83 | 0.77 | 0.40 | 0.37 | 0.17 | 0.53 | 23 phases a seat |
| Planner | 11.1 | 1.33 | 1.17 | 0.66 | 0.99 | 0.36 | 0.10 | 0.05 | 0.01 | 0.38 | 24 |
| Planner, `intent=6` | 12.3 | 1.31 | 1.34 | 0.79 | **2.02** | **0.75** | **0.28** | **0.28** | 0.12 | 0.62 | 24 |
| Planner, `muster_future=4` | 8.8 | 1.00 | 0.92 | 0.49 | 0.95 | 0.18 | 0.09 | 0.05 | | | 22 |
| the same with `route_entry=0.5` | 10.8 | 1.09 | 1.21 | 0.51 | 1.01 | 0.29 | 0.08 | 0.13 | | | 23 |
| the same with `risk_model`, `risk_titan` | 9.6 | 1.03 | 0.90 | 0.47 | 0.86 | 0.17 | 0.06 | 0.06 | | | 21 |

Intent is the first setting to move the tops of the lines: Behemoths and Serpents double to the person's level, Giants
and Dragons rise three to five times. Moves into the inner ring, Warbears, Minotaurs and Unicorns barely move.

**Strength, a first look (laptop, 144 planner-only games a line-up, a share +- 3.9):**

| Line-up | `+x` seats | Plain seats | First out, `+x` / plain |
|---|---|---|---|
| `+x`, plain, plain | 25.7 | 33.3, 36.8 | 38.9 / 33.3, 27.8 |
| `+x`, `+x`, plain | 27.8, 26.4 | 43.1 | 38.2, 38.2 / 23.6 |

Behind as built, by about 8 points, and out first more often: the pattern of E199. Length is unchanged (68 to 70
player-turns). So the lines are reached (yardstick above) and the seat still loses; which half costs, and whether the
risk term can buy it back, is the machine's test. `intent_part` (1: the move only, 2: the muster only) was added for it.

## Test (first machine; pull and rebuild first; about 2 hours)

Planner against planner, 2,000 games a line-up (a share +- 1.05, the margin +- 1.5; about 10 minutes a trial):

    for r in "a intent=6" "b intent=6,intent_part=1" "c intent=6,intent_part=2" "d intent=6,intent_weight=0.5" \
             "e intent=6,intent_weight=0.25" "f intent=6,caution=1.2" "g intent=6,risk_model=1" "h intent=3"; do
      set -- $r; TRIAL_CHUNKS=1 tools/trial.sh E216-$1 "$2" 2000 ai
    done

Record for each row: both line-ups' seat shares, first out, mean length, and the `lines:` rows (inner-ring moves and
the musters of Warbear, Minotaur, Unicorn, Behemoth, Serpent, Giant, Dragon for the `+x` and the plain seat). `trial.sh`
stops a row that is three errors behind after its first line-up; record what it played.

## What would mean what

- **b against c** says which half costs: the move (legions walked into danger or away from musters now) or the muster
  (a weaker creature taken for the line, and battles lost for it).
- **d, e, f, g** say whether weighing the plan lower against risk, or a better risk term, buys the loss back while the
  `lines:` rows stay above the plain seat's. A row not behind by two errors with the lines still up passes gate 1
  and is repeated on `--seed 9` at 4,000 games.
- **h** (three musters deep): whether a shorter plan keeps the Jungle line at less cost.
- Every row behind with the lines up: following a line costs this player games at this length of game whatever the
  weight. Then the question is the opponent and the game's length (E215), not the rule.

## Results

### Big run (first machine)

Build 11625ac (tests passed). The eight rows as written, 00:07 to 01:04 UTC 2 January, about 6.4 minutes a line-up.
Planner against planner, 2,000 games a line-up (a share ± 1.05).
`trial.sh` stopped seven rows after the first line-up; row c played both.

| Row | `+x` | Line-up | Wins by seat % | First out by seat % | Mean length | Seconds |
|---|---|---|---|---|---|---|
| a | `intent=6` | `+x,plain,plain` | 24.1 / 37.8 / 35.6 | 40.4 / 28.9 / 30.7 | 70 | 386 |
| a | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |
| b | `intent=6,intent_part=1` | `+x,plain,plain` | 25.1 / 36.2 / 36.3 | 38.3 / 30.1 / 31.6 | 69 | 387 |
| b | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |
| c | `intent=6,intent_part=2` | `+x,plain,plain` | 32.0 / 34.0 / 32.2 | 33.6 / 32.8 / 33.6 | 69 | 389 |
| c | `intent=6,intent_part=2` | `+x,+x,plain` | 33.0 / 32.8 / 32.5 | 33.3 / 34.8 / 31.9 | 69 | 386 |
| d | `intent=6,intent_weight=0.5` | `+x,plain,plain` | 21.9 / 39.3 / 36.5 | 40.2 / 28.6 / 31.2 | 69 | 383 |
| d | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |
| e | `intent=6,intent_weight=0.25` | `+x,plain,plain` | 22.1 / 39.7 / 36.0 | 40.2 / 28.9 / 30.9 | 69 | 382 |
| e | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |
| f | `intent=6,caution=1.2` | `+x,plain,plain` | 22.1 / 38.5 / 37.4 | 41.8 / 29.0 / 29.2 | 69 | 373 |
| f | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |
| g | `intent=6,risk_model=1` | `+x,plain,plain` | 24.8 / 36.8 / 36.2 | 42.1 / 28.9 / 28.9 | 65 | 363 |
| g | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |
| h | `intent=3` | `+x,plain,plain` | 26.4 / 37.2 / 34.4 | 38.6 / 30.6 / 30.9 | 69 | 380 |
| h | | `+x,+x,plain` | not played (stopped: three errors behind) | | | |

Row c's margin (lone `+x` seat less lone plain seat): 32.0 - 32.5 = -0.5 ± 1.5.

`trial.sh` keeps only the games, wins and whole-turn lines of `game_sim`'s summary, so its logs have no `lines:`
rows. Each row's line-ups were played again with the command `trial.sh` uses (same build, same default seed) and the
full summary kept in `results/E216-ROW-lines.log`.

The `lines:` rows, from the line-ups played again with the full summary (01:05 to 02:03 UTC; the wins by seat
of every replay are identical to the trial's, so these are the same games). Musters are per seat per game; a creature
not printed is 0.

| Row | Line-up | Seat | Inner-ring moves per 100 phases | Warbear | Minotaur | Unicorn | Behemoth | Serpent | Giant | Dragon |
|---|---|---|---|---|---|---|---|---|---|---|
| a | `+x,plain,plain` | `+x` | 11.6 | 1.29 | 1.21 | 0.64 | 1.53 | 0.58 | 0.22 | 0.18 |
| a | `+x,plain,plain` | plain | 10.5 | 1.08 | 1.12 | 0.54 | 1.11 | 0.32 | 0.08 | 0.10 |
| a | `+x,plain,plain` | plain | 10.6 | 1.16 | 1.16 | 0.59 | 1.03 | 0.29 | 0.09 | 0.11 |
| b | `+x,plain,plain` | `+x` | 11.9 | 1.32 | 1.19 | 0.70 | 1.07 | 0.41 | 0.22 | 0.19 |
| b | `+x,plain,plain` | plain | 10.4 | 1.11 | 1.11 | 0.49 | 1.10 | 0.32 | 0.09 | 0.09 |
| b | `+x,plain,plain` | plain | 10.3 | 1.10 | 1.09 | 0.55 | 1.07 | 0.33 | 0.08 | 0.09 |
| c | `+x,plain,plain` | `+x` | 10.1 | 1.11 | 1.07 | 0.52 | 1.40 | 0.48 | 0.10 | 0.09 |
| c | `+x,plain,plain` | plain | 10.1 | 1.06 | 1.06 | 0.47 | 0.97 | 0.25 | 0.07 | 0.08 |
| c | `+x,plain,plain` | plain | 10.4 | 1.16 | 1.11 | 0.56 | 0.93 | 0.26 | 0.08 | 0.08 |
| c | `+x,+x,plain` | `+x` | 10.0 | 1.09 | 1.04 | 0.53 | 1.33 | 0.39 | 0.09 | 0.09 |
| c | `+x,+x,plain` | `+x` | 9.9 | 1.06 | 1.05 | 0.51 | 1.36 | 0.39 | 0.09 | 0.09 |
| c | `+x,+x,plain` | plain | 10.2 | 1.12 | 1.08 | 0.50 | 0.88 | 0.26 | 0.08 | 0.07 |
| d | `+x,plain,plain` | `+x` | 10.9 | 1.18 | 1.09 | 0.51 | 1.32 | 0.47 | 0.15 | 0.15 |
| d | `+x,plain,plain` | plain | 11.0 | 1.20 | 1.19 | 0.58 | 1.12 | 0.29 | 0.09 | 0.11 |
| d | `+x,plain,plain` | plain | 10.5 | 1.13 | 1.16 | 0.59 | 1.07 | 0.31 | 0.10 | 0.10 |
| e | `+x,plain,plain` | `+x` | 10.0 | 1.11 | 1.02 | 0.49 | 1.28 | 0.45 | 0.13 | 0.11 |
| e | `+x,plain,plain` | plain | 11.1 | 1.19 | 1.18 | 0.55 | 1.16 | 0.31 | 0.09 | 0.10 |
| e | `+x,plain,plain` | plain | 11.0 | 1.19 | 1.21 | 0.62 | 1.07 | 0.35 | 0.10 | 0.12 |
| f | `+x,plain,plain` | `+x` | 10.8 | 1.19 | 1.05 | 0.50 | 1.35 | 0.50 | 0.16 | 0.13 |
| f | `+x,plain,plain` | plain | 10.7 | 1.16 | 1.12 | 0.56 | 1.05 | 0.29 | 0.08 | 0.09 |
| f | `+x,plain,plain` | plain | 10.9 | 1.15 | 1.16 | 0.58 | 1.12 | 0.31 | 0.08 | 0.10 |
| g | `+x,plain,plain` | `+x` | 12.9 | 1.30 | 1.20 | 0.60 | 1.39 | 0.43 | 0.23 | 0.19 |
| g | `+x,plain,plain` | plain | 10.0 | 1.01 | 1.03 | 0.46 | 1.08 | 0.26 | 0.05 | 0.10 |
| g | `+x,plain,plain` | plain | 10.2 | 1.02 | 1.03 | 0.46 | 1.09 | 0.29 | 0.07 | 0.07 |
| h | `+x,plain,plain` | `+x` | 10.0 | 0.90 | 1.06 | 0.45 | 1.27 | 0.48 | 0.14 | 0.15 |
| h | `+x,plain,plain` | plain | 10.9 | 1.18 | 1.15 | 0.59 | 1.10 | 0.33 | 0.07 | 0.10 |
| h | `+x,plain,plain` | plain | 10.9 | 1.12 | 1.15 | 0.60 | 1.06 | 0.28 | 0.08 | 0.10 |

## Verdict

(open)
