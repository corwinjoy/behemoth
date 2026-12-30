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

## Verdict
