# E217: are the games too short for a line to pay? Caution, the Titan, and game length

The user, 1 January: a big part of the problem could be that the games are short, because the battle player defends
its Titan badly and the masterboard player attacks with its Titan too readily. Beside E215 (the yardstick) and E216
(intent).

## The question

With every seat made more careful, do games get longer, and do the muster lines then appear by themselves (the
`lines:` rows of E215)? And what does the same care cost a lone seat?

On record: the lookahead player's games are shorter than the planner's (53 against 72 player-turns, E215, 16 and 48
games) and it enters the inner ring less (6.7 against 11.1 per 100 phases; a person 23.9). `caution_titan` as a lone
seat was level (E117, +0.8 +- 0.86). Battle `titan_kill=1000`: fewer Titans dead in battle suites (E208), level as a
lone seat (E211). None of these was read for game length or lines with every seat changed.

## Test (third machine; pull and rebuild first; about 3 hours)

Every seat the same. Lookahead player, 400 games a row (about 26 minutes each); planner, 2,000 games (about 10):

    for r in "a caution_titan=1.5" "b caution_titan=3" "c caution=1.2" "d battle_titan_kill=1000" "e caution_titan=3,battle_titan_kill=1000"; do
      set -- $r
      build/release/game_sim --players ai+r+h+x,ai+r+h+x,ai+r+h+x --games 400 --seed 3 --x "$2" 2>&1 | tail -12 | tee docs/experiments/results/E217-look-$1.log
      build/release/game_sim --players ai+x,ai+x,ai+x --games 2000 --seed 3 --x "$2" 2>&1 | tail -12 | tee docs/experiments/results/E217-plan-$1.log
    done

The rows with nothing changed are E215's two yardstick runs (second machine); if they are not recorded yet, run them
here too with `--x "caution=0.595"` (the default's value). Record for each: mean length, the "put out" rows (when, and
in the Titan's own attack or within a round of one), and the `lines:` rows.

## What would mean what

- Length up by a fifth or more and the inner-ring moves and top-of-line musters up with it: the user's reading holds.
  The next trial is that row as a lone seat (what the care costs), and intent measured on top of it.
- Length up and the lines flat: longer games alone do not bring the lines; intent has to.
- Length flat in every row: these settings do not set the game's length; look at who attacks whom at the end instead.

## Results

Third machine, build 0850993, 2 Jan 00:35 to 07:20 UTC (6.75 hours; the queue planned 3). Logs:
`results/E217-look-{a..e}.log`, `results/E217-plan-{a..e}.log`; the rows with nothing changed are E215's
(`results/E215-lines-trial.log`, 600 games, and `results/E215-lines-planner.log`, 3,000 games, second machine, build
04f8515, not rerun). All runs seed 3, every seat the same.

**Lookahead player (`ai+r+h+x` every seat, seed 3).** Seat figures are the mean of the three seats; the per-seat rows are in the logs.

| Row | Games | Mean length | Seat out at turn | Out in Titan's own attack | Within a round after one | Inner ring /100 phases | Draws |
|---|---|---|---|---|---|---|---|
| E215 yardstick | 600 | 71 | 59.3 | 10.3 (10.0 / 11.0 / 9.8) | 10.9 | 9.00 | 3.2 |
| a `caution_titan=1.5` | 400 | 73 | 61.0 | 12.2 (16.8 / 9.8 / 10.0) | 11.6 | 8.83 | 5.2 |
| b `caution_titan=3` | 400 | 73 | 61.3 | 11.2 (13.2 / 12.0 / 8.5) | 12.5 | 8.57 | 2.5 |
| c `caution=1.2` | 400 | 74 | 61.3 | 9.9 (11.0 / 8.8 / 9.8) | 11.3 | 8.73 | 3.8 |
| d `battle_titan_kill=1000` | 400 | 71 | 60.3 | 10.4 (9.8 / 10.0 / 11.5) | 11.5 | 8.77 | 4.0 |
| e `caution_titan=3,battle_titan_kill=1000` | 400 | 71 | 60.0 | 11.6 (11.2 / 11.8 / 11.8) | 11.0 | 8.87 | 4.8 |

Top-of-line musters a game (mean of the three seats):

| Row | Behemoth | Colossus | Dragon | Giant | Hydra | Serpent | Unicorn | Warlock | Griffon | Wyvern |
|---|---|---|---|---|---|---|---|---|---|---|
| E215 yardstick | 1.07 | 0.00 | 0.07 | 0.05 | 0.16 | 0.31 | 0.37 | 1.67 | 0.33 | 0.34 |
| a `caution_titan=1.5` | 1.09 | 0.01 | 0.07 | 0.07 | 0.20 | 0.31 | 0.40 | 1.63 | 0.33 | 0.37 |
| b `caution_titan=3` | 1.12 | 0.01 | 0.06 | 0.05 | 0.20 | 0.34 | 0.38 | 1.62 | 0.38 | 0.36 |
| c `caution=1.2` | 1.16 | 0.00 | 0.05 | 0.05 | 0.22 | 0.37 | 0.37 | 1.70 | 0.36 | 0.37 |
| d `battle_titan_kill=1000` | 1.08 | 0.01 | 0.06 | 0.05 | 0.19 | 0.30 | 0.35 | 1.59 | 0.36 | 0.32 |
| e `caution_titan=3,battle_titan_kill=1000` | 1.04 | 0.00 | 0.05 | 0.04 | 0.21 | 0.30 | 0.38 | 1.62 | 0.38 | 0.36 |

**Planner (`ai+x` every seat, seed 3).** Seat figures are the mean of the three seats; the per-seat rows are in the logs.

| Row | Games | Mean length | Seat out at turn | Out in Titan's own attack | Within a round after one | Inner ring /100 phases | Draws |
|---|---|---|---|---|---|---|---|
| E215 yardstick | 3000 | 69 | 54.7 | 8.5 (8.2 / 8.5 / 8.9) | 8.2 | 10.03 | 2.1 |
| a `caution_titan=1.5` | 2000 | 69 | 55.3 | 10.3 (9.6 / 11.2 / 10.2) | 10.3 | 10.17 | 2.6 |
| b `caution_titan=3` | 2000 | 68 | 54.0 | 12.2 (11.5 / 12.8 / 12.2) | 14.1 | 10.03 | 2.8 |
| c `caution=1.2` | 2000 | 70 | 55.7 | 8.3 (8.3 / 9.2 / 7.4) | 7.7 | 10.57 | 2.5 |
| d `battle_titan_kill=1000` | 2000 | 69 | 55.0 | 7.7 (8.0 / 7.2 / 7.9) | 8.7 | 10.17 | 1.9 |
| e `caution_titan=3,battle_titan_kill=1000` | 2000 | 68 | 54.0 | 11.7 (11.6 / 11.8 / 11.8) | 14.2 | 10.10 | 1.9 |

Top-of-line musters a game (mean of the three seats):

| Row | Behemoth | Colossus | Dragon | Giant | Hydra | Serpent | Unicorn | Warlock | Griffon | Wyvern |
|---|---|---|---|---|---|---|---|---|---|---|
| E215 yardstick | 0.97 | 0.01 | 0.08 | 0.07 | 0.28 | 0.28 | 0.51 | 1.06 | 0.45 | 0.50 |
| a `caution_titan=1.5` | 0.97 | 0.00 | 0.09 | 0.07 | 0.28 | 0.30 | 0.55 | 1.08 | 0.44 | 0.52 |
| b `caution_titan=3` | 0.96 | 0.01 | 0.09 | 0.07 | 0.27 | 0.29 | 0.54 | 1.09 | 0.44 | 0.51 |
| c `caution=1.2` | 0.98 | 0.01 | 0.08 | 0.07 | 0.29 | 0.30 | 0.53 | 1.06 | 0.46 | 0.52 |
| d `battle_titan_kill=1000` | 0.96 | 0.00 | 0.09 | 0.07 | 0.28 | 0.29 | 0.52 | 1.08 | 0.44 | 0.52 |
| e `caution_titan=3,battle_titan_kill=1000` | 0.97 | 0.00 | 0.09 | 0.07 | 0.28 | 0.29 | 0.50 | 1.09 | 0.43 | 0.51 |

**Errors.** `game_sim` prints the mean length as a whole number of player-turns and gives no spread, so no error is
given on length. A share near 10% of games is ± 1.5 for one seat at 400 games and ± 0.9 for the mean of three
(seats of one game are not independent, so that is a lower bound); at 2,000 games ± 0.67 and ± 0.39. Musters are
means a game, printed to two places; no error is given.

**Time a run.** Lookahead 400 games: a 4,213 s, b 4,385, c 4,553, d 3,593, e 3,891 (yardstick 600 games 3,300 s on the
second machine). Planner 2,000 games: 964 to 1,037 s.

## Verdict

(open)
