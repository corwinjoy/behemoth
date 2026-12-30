# E189: the growth count's seven - the shed pair goes on mustering

**Question.** The growth counts (`muster_future`, `planned_growth`) take a legion that reaches seven to lose its two
cheapest creatures and all only they could muster. A split moves a line, it does not destroy it. With `shed_kept=1`
the two shed are counted as a legion of their own that goes on mustering from the same land. Does the muster pick
(`muster_pick=4`, the default) play better with it?

**Why.** 29 December snapshot (`tests/positions/flagged/2026-12-29T21-15-30.behemoth`): Titan, Minotaur, two Rangers,
two Warlocks in 3000 was told to muster a Lion over a second Minotaur. The count had the Lion shed with a Ranger
"saved" (four turns ahead: nothing 37.6, Lion 38.0, Minotaur 34.6). A guard (`muster_skip`) fixed that case; this is
the cause.

**Checked on the laptop (30 December).** Tests pass. `shed_kept=0`: 0 of 24 quick games differ. `shed_kept=1`: 24 of
24 differ, at musters in mid-game (a Cyclops for a Gorgon, a Lion for a Ranger, and the reverse).

**Cost.** Unmeasured in games. The by-turns count now recurses twice at each seven; a twelve-turn `--muster-study`
did not finish in 50 minutes (four turns, the depth the player uses, is instant). **Record seconds a game beside the
reference; if a game takes more than 1.5 times the reference, stop and say so.**

## Test (a game trial if the mining says so; about 5 hours)

    d=train/data/diverge/E189; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "shed_kept=1" --diverge $d --games 400 --seed 3
    TRIAL_CHUNKS=2 tools/trial.sh E189-shed "shed_kept=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E189-shed-s9 "shed_kept=1" 1000 ai+r+h --seed 9

If fewer than 300 of the 400 differ, or the median turn is over 15, run the position test in place of the trials:
`D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E189-shed 30 --threads 6`.

**What would mean what.** Two errors ahead over the two seed sets: confirm at twice the games, then default. Level:
delete (the guard stays). Behind: delete.

## Results

## Verdict
