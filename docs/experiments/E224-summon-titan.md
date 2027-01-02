# E224: the attacker's Angel in the risk to the Titan's legion only (`risk_summon_titan`)

## Question

`risk_summon` (E219 c) let the planner's risk term count the Angel or Archangel an attacker can summon, for every legion:
4.5 +- 1.5 points behind the same planner without it (too cautious everywhere). The user, 2 January: count it only when
the legion at risk holds the Titan, the one loss that ends the game (their game of 1 January: a Titan in reach of a
seven rated sure to lose, which came with an Archangel and killed it).

`risk_summon_titan=1`: in `exposure()`, with `risk_model`, the battle model's summon input is set for an attacker with
room and an Angel or Archangel elsewhere (or within 25 points of being awarded one), only when the defender holds the
Titan. Off by default.

## Pilot (laptop, 2 January)

- Acts: 369 of 400 planner games differ from the base `risk_model=1,risk_titan=1,risk_vacate=1`, all at a Move, median
  game turn 19 (quartiles 11 and 32). With `risk_summon_titan=0`: 0 of 100 differ.
- That is nearly every game, and a planner game is cheap, so a game trial (CLAUDE.md), not a position test.

## Test (one machine; pull and rebuild first; about 1 hour)

As E219 A: each row against the plain planner, the setting read as row d less row a (shared seeds).

    for seed in "" "--seed 9"; do
      for r in "a risk_model=1,risk_titan=1,risk_vacate=1" \
               "d risk_model=1,risk_titan=1,risk_vacate=1,risk_summon_titan=1"; do
        set -- $r; TRIAL_CHUNKS=1 tools/trial.sh E224-$1${seed:+-s9} "$2" 2000 ai $seed
      done
    done

Record for each row and seed set: both line-ups' seat shares, first out, mean length, and the "put out in its Titan's
own attack / within a round after one" lines.

## What would mean what

- d two errors ahead of a over both seed sets (margin error about +- 1.5 a row): into the GUI's Planner AI, and a
  lookahead trial beside E222's rows.
- Level: the user's call for the Planner AI (it answers a loss they saw); not a default.
- Behind: deleted; the caution costs more than the Titans it saves even here.

## Results

(open)

## Verdict

(open)
