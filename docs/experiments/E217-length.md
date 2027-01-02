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

Third machine, build 0850993, started 2 Jan 00:35 UTC.

**Timing.** Row a took 88 minutes (look 400 games 4,215 s, planner 2,000 games 1,038 s), so the five
rows take about 7.3 hours here, not 3: done about 08:00 UTC. Running on; the laptop may cut rows.

**So far (row a, `caution_titan=1.5`)**, beside E215's yardstick (same seed 3, no setting):

| | Look: length | Titan's own attack (3 seats) | within a round after | inner ring /100 | draws | Planner: length | Titan's own attack | within a round | inner ring | draws |
|---|---|---|---|---|---|---|---|---|---|---|
| E215 yardstick | 71 | 10.0 / 11.0 / 9.8 | 10.2 / 10.7 / 11.7 | 9.1 / 9.0 / 8.9 | 3.2 | 69 | 8.2 / 8.5 / 8.9 | 8.4 / 7.6 / 8.7 | 9.9 / 10.2 / 10.0 | 2.1 |
| a `caution_titan=1.5` | 73 | 16.8 / 9.8 / 10.0 | 11.8 / 12.0 / 11.0 | 8.9 / 8.4 / 9.2 | 5.2 | 69 | 9.6 / 11.2 / 10.2 | 9.9 / 10.1 / 10.8 | 10.1 | 2.6 |

Look: 400 games (a share's error about ± 1.5 to 2 at 10%); yardstick 600. Planner: 2,000 games
(± 0.7); yardstick 3,000. Full rows in `scratchpad` until the end, then `results/E217-*.log`.

## Verdict

(open)
