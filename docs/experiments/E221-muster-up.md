# E221: `muster_up` (the user's muster and split doctrine) in games

## Question

`muster_up` (1 January, from the user's game; on in the GUI's players, untested in games): a third Centaur, Ogre or
Gargoyle, or a third Cyclops that fills the legion, yields to something stronger; a legion keeps to the kind it holds; a
six-high fighting legion takes no filler; the split sends off the pair that musters up alone. Does it cost or gain
games, and does intent's muster half (`intent=6,intent_part=2`, level in E216) move the lines more with it?

A muster policy alters play from the opening: a game trial. Its no-filler part is a narrower `muster_skip` (E196:
-2.7 ± 1.7).

## Test (one machine; pull and rebuild first; planner rows about 1.5 hours, lookahead rows about 10)

Planner against planner, with the risk term in every row (E219: +6.7), 2,000 games a line-up, both seed sets:

    for seed in "" "--seed 9"; do
      for r in "a risk_model=1,risk_titan=1,risk_vacate=1" "b risk_model=1,risk_titan=1,risk_vacate=1,muster_up=1" \
               "c risk_model=1,risk_titan=1,risk_vacate=1,muster_up=1,intent=6,intent_part=2"; do
        set -- $r; TRIAL_CHUNKS=1 tools/trial.sh E221-$1${seed:+-s9} "$2" 2000 ai $seed
      done
    done

The lines, every seat the same, 3,000 games each (`lines:` rows of the summary):

    for r in "b risk_model=1,risk_titan=1,risk_vacate=1,muster_up=1" "c risk_model=1,risk_titan=1,risk_vacate=1,muster_up=1,intent=6,intent_part=2"; do
      set -- $r; build/release/game_sim --players ai+x,ai+x,ai+x --games 3000 --seed 3 --x "$2" > docs/experiments/results/E221-lines-$1.log 2>&1
    done

Then the lookahead player, 1,000 games a line-up, both seed sets (about 5 hours each):

    TRIAL_CHUNKS=2 tools/trial.sh E221-look "muster_up=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E221-look-s9 "muster_up=1" 1000 ai+r+h --seed 9

Record seat shares, first out, mean length, and the `lines:` rows. Numbers only.

## What would mean what

Rows b and c are read less row a (shared seeds). Not behind by two errors over both seed sets: it stays in the GUI's
players, and row c is the start of the next intent. Ahead by two errors in the lookahead rows: a default. Behind: find
which of its four parts costs, starting with the no-filler part.

## Results

## Verdict

(open)
