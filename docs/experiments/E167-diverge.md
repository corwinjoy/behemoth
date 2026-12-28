# E167: rules measured where they change the decision - timing note, part-way

Second machine, build `b83d7b6`. No verdict. **For the laptop: as written this block takes days; see Timing.**

## The check

`--x "muster_pick=4" --diverge train/data/diverge/aa --games 200 --seed 3`: **0 lines** in `playon.txt` (no file
written), 2,526 s. Passed.

## `muster_rule=1`

`--diverge ... --games 400 --seed 3`: **395 of 400 games differed**, in 202 s. With 395 positions found in 202 s,
nearly all are in the opening turns (the first lines of `playon.txt` are the starting legions' first moves).

## Timing

- As written (`D=$d tools/flagged_playon.sh E167-muster_rule_1 100`, one position after another): the first
  position's first 100 games were still playing after 915 s, by then on 3 threads with the machine otherwise idle.
  At 30 minutes or more a position, 395 positions is about 200 hours.
- Run instead, from 15:01 UTC: the same script, games and seed over the same `playon.txt`, split into 32 parts run
  at once with `--threads 6` each (`tools/flagged_playon.sh E167-muster_rule_1-cN 100 --threads 6`); the lines are
  to be merged back in `playon.txt`'s order. All 192 threads are busy.
- After 41 minutes (15:42 UTC) none of the 32 first runs of 100 games had ended. At E158's cost of about 750
  thread-seconds a game, a run of 100 games on 6 threads is about 3.5 hours and the 790 runs about **85 hours** for
  this rule alone; the split rules and E170 would be as much again each if they differ in as many games.

Nothing else is chained behind it: the split rules, E172, E170 and E171 are held until this is cut down or
reordered. A sample of the positions (the parts finish a position at a time, so any prefix is one), fewer games a
position, or positions taken only after some turn would each shorten it.
