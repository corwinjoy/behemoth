# E219: the planner's risk fixes in games, and the battle estimates against fights played

## Question

Two things from the user's game of 1 January (E218).

1. **`risk_vacate`, `risk_summon`.** The planner's risk term (`risk_model`) counted the danger where a legion moves to with
   the legion still on its old land, blocking the enemy's way past it (a Titan on 8 attacked 9 rated level with running;
   with the fix 148 against 398). `risk_summon` counts the attacker's Angel. Both are on in the GUI's Planner AI at the
   user's word. Do they cost or gain games, planner against planner?
2. **The estimates.** On 33 Titan-defender scenarios at 30 fights each (laptop) the fitted model overrates the attacker by
   6 points (0.355 against 0.292 played) and the quick playouts are level on average (0.278) but say 0.00 in 12 scenarios,
   three of which the full player won 13%, 43% and 90% of the time. At size: how far is each estimate from fights played,
   and is the playouts' 0.00 wrong often enough to matter?

## Test A (one machine; pull and rebuild first; about 1.5 hours)

`risk_vacate` acts only with `risk_model`, which the plain planner does not have, so the reference row a has it too and
the fixes are read as rows b and c less row a (shared seeds: not independent of each other).

    for seed in "" "--seed 9"; do
      for r in "a risk_model=1,risk_titan=1" "b risk_model=1,risk_titan=1,risk_vacate=1" \
               "c risk_model=1,risk_titan=1,risk_vacate=1,risk_summon=1"; do
        set -- $r; TRIAL_CHUNKS=1 tools/trial.sh E219-$1${seed:+-s9} "$2" 2000 ai $seed
      done
    done

Record for each row and seed set: both line-ups' seat shares, first out, mean length. `trial.sh` stops a row three errors
behind after its first line-up; record what it played.

## Test B (one machine; pull and rebuild first; about 1 hour)

    tools/titan_calibrate.sh E219-titan tests/scenarios/sampled-titan.txt 300
    tools/titan_calibrate.sh E219-all tests/scenarios/sampled.txt 300

Each plays 300 fights a scenario (a share +- 2.9 points), one `battle_lab` a scenario, all at once, and writes a table
under `docs/experiments/results/`. If `sampled.txt` has more scenarios than the machine has threads it takes
correspondingly longer; cap it at the first 180 with `head` into a scratch file if so. Record the two tables and, for
each: the mean of every column, the mean absolute difference of `model_att` and of `playout_att` from `played_att`, and the
count of scenarios with `playout_att` under 0.05 and `played_att` 20 or more.

## What would mean what

- **A.** b or c two errors ahead of a over both seed sets: a candidate default for any player with `risk_model`. Level:
  they stay in the Planner AI (a bug fix). Behind: the fix is right about reach and the risk term is wrong elsewhere;
  look at its squared chance before anything else.
- **B.** The playouts at 0.00 where the full player wins a fifth or more in over a tenth of scenarios: the hold
  branch of the estimator (`may_hold`) is the lookahead's blind spot and is to be mended there. The model off by more
  than 10 points on average: refit on today's battle player. Otherwise neither is the fault and the pin rule (E218 step
  2) uses the model as it is.

## Results

### Test A (second machine)

Build `de6c827` (192 threads, ctest passed), 06:10 to 07:30 UTC, 2 January. Every seat the planner `ai`; the `+x`
seats have the row's settings; 2,000 games a line-up, so a seat's share is +- 1.05 and a margin +- 1.49 (+- 1.05
over both seed sets). No row was stopped. Logs: `results/E219-{a,b,c}.log` and `-s9`. Numbers only.

| Row | Seeds | `+x`, plain, plain: wins by seat | first out by seat | `+x`, `+x`, plain: wins by seat | first out by seat | Mean length | Margin |
|---|---|---|---|---|---|---|---|
| a `risk_model=1,risk_titan=1` | usual | 37.0 / 29.4 / 31.4 | 32.6 / 34.5 / 32.9 | 34.8 / 33.2 / 29.8 | 32.8 / 33.0 / 34.2 | 68, 67 | +7.2 |
| a | 9 | 35.1 / 31.9 / 30.7 | 32.0 / 33.1 / 34.9 | 34.0 / 35.2 / 28.9 | 33.0 / 32.2 / 34.9 | 67, 66 | +6.2 |
| b a + `risk_vacate=1` | usual | 35.8 / 29.8 / 32.2 | 32.4 / 35.1 / 32.5 | 35.1 / 33.1 / 29.1 | 32.4 / 32.6 / 35.0 | 68, 66 | +6.7 |
| b | 9 | 35.1 / 32.1 / 30.4 | 31.9 / 33.2 / 35.0 | 34.2 / 35.1 / 28.9 | 32.2 / 31.9 / 35.9 | 67, 66 | +6.2 |
| c b + `risk_summon=1` | usual | 33.9 / 31.1 / 32.5 | 31.9 / 34.4 / 33.7 | 34.0 / 32.4 / 31.6 | 30.9 / 34.0 / 35.0 | 69, 69 | +2.3 |
| c | 9 | 33.5 / 32.7 / 31.6 | 33.0 / 34.3 / 32.8 | 32.4 / 33.4 / 31.4 | 34.0 / 31.9 / 34.1 | 69, 69 | +2.1 |

The margin is the lone `+x` seat's share less the lone plain seat's, against the plain planner.

| Row | Margin over both seed sets (+- 1.05) | Less row a |
|---|---|---|
| a | +6.7 | |
| b | +6.45 | -0.25 |
| c | +2.2 | -4.5 |

Rows share seeds, so the differences from row a are not independent draws; as unpaired differences each would be
+- 1.5. Row b's seed 9 shares are within 0.3 of row a's in every seat of both line-ups. Each trial took 766 to 798 s
(about 0.2 s a game).

### Test B (first machine)

Build 8aa11fa (tests passed; the log's header shows 91cf1c7, a queue-file commit made after the build). 06:11 to 07:15 UTC
2 January. `sampled.txt` has 300 scenarios and the machine 192 threads, so, as the block says, the second table is its
first 180 scenarios. The tables: `results/E219-titan.tsv` (107 scenarios, 32 minutes) and `results/E219-all.tsv` (180
scenarios, 32 minutes); 300 fights a scenario; no blank cells. The estimates are fractions, the played columns per cent;
the differences below are in points with the estimates times 100.

| | `sampled-titan` (107) | `sampled`, first 180 |
|---|---|---|
| mean `model_att` | 0.474 | 0.525 |
| mean `model_def` | 0.423 | 0.396 |
| mean `model_mutual` | 0.059 | 0.050 |
| mean `model_time` | 0.044 | 0.030 |
| mean `playout_att` | 0.344 | 0.503 |
| mean `playout_def` | 0.629 | 0.460 |
| mean `played_att` | 43.72 | 51.06 |
| mean `played_def` | 42.76 | 39.52 |
| mean `played_time` | 8.14 | 4.63 |
| mean `played_mutual` | 5.38 | 4.80 |
| mean abs. difference, `model_att` from `played_att` | 6.2 | 6.2 |
| mean abs. difference, `playout_att` from `played_att` | 14.9 | 12.9 |
| scenarios with `playout_att` under 0.05 and `played_att` 20 or more | 8 of 107 | 8 of 180 |

## Verdict

(Laptop, 2 January.)

- **`risk_model` with `risk_titan`: +6.7 ± 1.05 against the plain planner** over both seed sets. The planner's risk term
  is a real gain at planner level; it stays in the Planner AI.
- **`risk_vacate`: level** (-0.25 against row a; seed 9 shares within 0.3 in every seat). It is a correction of an
  error (the mover's own land was counted as blocking), has a unit test, and costs nothing: kept, and to be made the
  default behaviour of the risk term.
- **`risk_summon`: behind by 4.5 ± 1.5** against row a on both seed sets. Counting the attacker's Angel makes every
  legion look more exposed and the planner too timid. To come out of the Planner AI (the user to be told first); the
  summon stays only inside `pin_titan`'s condition, where it is what makes the rule see the user's trap.
- **Estimates.** The fitted model is off by 6.2 points a scenario on both sets and unbiased enough (0.474 against 43.7
  played on Titan defences): no refit. The quick playouts are off by 14.9 on Titan defences and underrate the attacker
  by 9 points there (0.344 against 43.7); in 8 of 107 they say under 5% where 20% or more was played. That is the
  defender-stands-back branch: the next fix is there.
