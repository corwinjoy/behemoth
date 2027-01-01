# E196: two of the GUI player's untested rules from positions (`muster_skip`, `hopeless_any`)

Both are on in the GUI's player at the user's word after the 27 December game and neither has evidence
(OVERVIEW.md section 8). Each fires in a minority of games, so a game trial cannot see it (E161: `hopeless_any=1`
-1.9 +- 2.1 at 1,000 games, seat shares nearly the same in both line-ups; `muster_skip` was never played). This is
the position test of CLAUDE.md for each, separately.

- `muster_skip=1`: a legion of five or more musters no lone creature weaker than everything it holds (a Tower
  creature into a strong five wastes the space).
- `hopeless_any=1`: the "hopeless defence" flee test is made whatever the flee formula says (two Gargoyles that
  stood against a Titan's five).

## Test (two position tests; about 2 hours each)

    for s in muster_skip hopeless_any; do
      d=train/data/diverge/E196-$s; mkdir -p $d
      build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "$s=1" --diverge $d --games 400 --seed 3
      D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E196-$s 30 --threads 6
    done

For each: the count that differed, by stage, the median turn, the mean with its error, and the positions beyond 14
either way. If fewer than 32 games differ for a setting, play on from all of them and say so.

**What would mean what.** Beyond two errors ahead: default for every player. Level: stays in the GUI's player as the
user's rule, with these numbers in its comment. Behind by two errors: out of the GUI's player after telling the user.

## Results

Second machine, build `eb377f1` (192 threads, ctest passed). Numbers only.

### `muster_skip=1` (31 December; log `results/E196-muster_skip.log`)

| Measure | Result |
|---|---|
| Games of 400 that differed | 315 (313 at a Muster, 2 at a Reinforce) |
| Median turn of those | 35 (13 to 90) |
| Positions played on | 48, spread (median turn 34), 30 games each way |
| Mean difference, the setting's choice less the default's | **-2.70 +- 1.72** (1.6 errors) |
| Positions ahead / behind by more than 14 | 2 / 7 |

Mining took 729 s and the play-ons 5,330 s.

What differs at the first differing muster, counted over all 315 positions by land (the default's creature, then the
setting's): Lion to Ranger 50, Centaur to Gargoyle 47, Troll to Ranger 45, Centaur to nothing 36, Cyclops to Gorgon
32, Lion to nothing 30, Troll to nothing 25, Gargoyle to nothing 16, Gargoyle to Gorgon 15, Centaur to Warlock 14.
So in more than half of the differences the setting musters another creature in place of the skipped one, not
nothing. A turn's line holds every legion's muster, so some of these are other legions in the same turn.

### `hopeless_any=1` (31 December to 1 January; log `results/E196-hopeless_any.log`)

| Measure | Result |
|---|---|
| Games of 400 that differed | 250 (all at a Flee decision: the setting flees, the default stands and fights) |
| Median turn of those | 28 (11 to 130) |
| Positions played on | 48, spread (median turn 25), 30 games each way |
| Mean difference, the setting's choice less the default's | **-1.39 +- 1.61** (0.9 errors) |
| Positions ahead / behind by more than 14 | 2 / 6 |

Mining took 2,640 s and the play-ons 7,989 s.

## Verdict
