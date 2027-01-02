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

Second machine, 2 January 2027, build `cecb52d` (192 threads, ctest passed). Numbers only.

### Planner rows (08:48 to 10:25 UTC; logs `results/E221-{a,b,c}.log` and `-s9`)

Every seat the planner `ai`; the `+x` seats have the row's settings; 2,000 games a line-up (a seat's share +- 1.05, a
margin +- 1.49, +- 1.05 over both seed sets). No row was stopped. R is `risk_model=1,risk_titan=1,risk_vacate=1`.

| Row | Seeds | `+x`, plain, plain: wins by seat | first out by seat | `+x`, `+x`, plain: wins by seat | first out by seat | Mean length | Margin |
|---|---|---|---|---|---|---|---|
| a R | usual | 35.8 / 29.8 / 32.2 | 32.4 / 35.1 / 32.5 | 35.1 / 33.1 / 29.1 | 32.4 / 32.6 / 35.0 | 68, 66 | +6.7 |
| a | 9 | 35.1 / 32.1 / 30.4 | 31.9 / 33.2 / 35.0 | 34.2 / 35.1 / 28.9 | 32.2 / 31.9 / 35.9 | 67, 66 | +6.2 |
| b R + `muster_up=1` | usual | 37.0 / 29.6 / 30.7 | 31.9 / 34.5 / 33.6 | 35.4 / 33.0 / 29.1 | 32.1 / 32.6 / 35.2 | 68, 66 | +7.9 |
| b | 9 | 36.0 / 30.9 / 30.9 | 31.6 / 34.4 / 34.1 | 34.2 / 35.0 / 28.7 | 33.8 / 31.8 / 34.5 | 67, 66 | +7.3 |
| c b + `intent=6,intent_part=2` | usual | 34.6 / 30.4 / 32.8 | 34.4 / 33.6 / 31.9 | 36.3 / 33.3 / 28.2 | 33.5 / 32.5 / 34.0 | 67, 66 | +6.4 |
| c | 9 | 36.5 / 30.6 / 30.6 | 32.9 / 33.0 / 34.1 | 33.4 / 33.1 / 31.3 | 33.0 / 34.0 / 33.0 | 68, 66 | +5.2 |

The margin is the lone `+x` seat's share less the lone plain seat's, against the plain planner. Row a repeats E219's
row b exactly (same settings, same seeds).

| Row | Margin over both seed sets (+- 1.05) | Less row a |
|---|---|---|
| a | +6.45 | |
| b | +7.6 | +1.15 |
| c | +5.8 | -0.65 |

Rows share seeds, so the differences from row a are not independent draws; as unpaired differences each would be
+- 1.5.

### The lines (every seat the same, 3,000 games, `--seed 3`; logs `results/E221-lines-{b,c}.log`)

Mean of the three seats. The plain planner's column is E215's run (`results/E215-lines-planner.log`, build `04f8515`),
which has no risk term, so it is not row a.

| Measure | Plain planner (E215) | b | c |
|---|---|---|---|
| Mean length, player-turns | 69 | 65 | 66 |
| Moves into the inner ring per 100 movement phases | 10.0 | 10.6 | 10.5 |
| Musters a game: Cyclops | 7.95 | 7.82 | 8.23 |
| Ranger | 7.56 | 7.39 | 7.25 |
| Troll | 6.13 | 5.86 | 5.99 |
| Gorgon | 5.85 | 5.81 | 5.04 |
| Lion | 5.83 | 5.47 | 5.60 |
| Gargoyle | 3.79 | 3.97 | 3.91 |
| Centaur | 1.89 | 1.49 | 1.82 |
| Ogre | 1.61 | 1.16 | 1.18 |
| Guardian | 1.48 | 1.41 | 1.50 |
| Warbear | 1.08 | 0.93 | 0.99 |
| Minotaur | 1.07 | 0.91 | 0.97 |
| Warlock | 1.06 | 1.02 | 1.10 |
| Behemoth | 0.97 | 0.91 | 1.29 |
| Unicorn | 0.51 | 0.45 | 0.44 |
| Wyvern | 0.50 | 0.46 | 0.54 |
| Griffon | 0.45 | 0.40 | 0.46 |
| Hydra | 0.28 | 0.21 | 0.28 |
| Serpent | 0.28 | 0.24 | 0.37 |
| Dragon | 0.08 | 0.07 | 0.07 |
| Giant | 0.07 | 0.06 | 0.07 |

### Lookahead rows

`muster_up=1` on the lookahead player (`ai+r+h`) against the plain one, 1,000 games a line-up in two parts, build
`cecb52d`. A share is +- 1.5, the margin +- 2.1. E224's planner trials ran on the same machine from 12:18 to 13:45 UTC,
so the seconds a game do not compare.

| Seeds | `+x,plain,plain` wins by seat | `+x,+x,plain` wins by seat | Margin | First out, line-up 1 | First out, line-up 2 | Mean length |
|---|---|---|---|---|---|---|
| usual | 33.8 / 31.3 / 32.3 | 30.9 / 34.9 / 31.7 | **+2.1** | 34.1 / 32.4 / 33.5 | 34.9 / 30.6 / 34.5 | 74, 73 |
| seed 9 | 31.7 / 31.5 / 33.6 | 31.8 / 33.4 / 32.4 | **-0.7** | 31.9 / 35.5 / 32.6 | 32.5 / 34.4 / 33.1 | 71, 73 |

By part (500 games): the lone `+x` seat 37.6 then 30.0; the lone plain seat 34.6 then 28.8.

Over both seed sets: **+0.7 +- 1.5**. Seed 9 ran 14:05 to 16:47 UTC with the machine to itself (4,960 and 4,729 s a
line-up).

## Verdict

(open)
