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

(none yet)

## Verdict

(open)
