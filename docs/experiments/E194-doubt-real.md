# E194: the doubt margins made real (`doubt_alt`, `doubt_floor`)

**The fault (found 30 December while building E190).** A marked move (the Titan's own attack, an attack on a Titan's
legion, an attack the estimate calls lost) must beat the alternative by `N x` the lookahead's standard error. Two
things stop that from acting:

1. The whole-turn search keeps as finalists only turns that screened ahead of the turn in hand. When the turn in hand
   holds the marked attack and no unmarked turn screened ahead, there is nothing to measure the margin against, and the
   attack stands. `doubt_alt=1`: the best unmarked turn of the screening joins the finalists anyway.
2. The rollouts of two turns share dice, so the error of their difference is small and often exactly 0, and N times 0
   is 0. `doubt_floor=f`: for a marked move the error is taken as at least f (in shares of a win; 0.01 is one point).

The GUI's player has `titan_doubt=2,prey_doubt=1,lost_doubt=3`; the trial player has none of them. The test is head
to head: those three margins as the baseline on both sides, and the fix on top.

On record: the margins themselves were level in games (E091, E092 Titan attack; E128 prey; E160 lost attacks,
+2.3 ± 2.1 on the usual seeds). Those measured the margins as they then acted.

## Laptop checks

Build and unit tests pass. 24 quick games (`--rollouts 8`), the three margins as the baseline on both sides: the
baseline against itself 0 differ; `doubt_alt=1` 23 of 24; `doubt_floor=0.01` 23 of 24; both 24 of 24. So each acts in
nearly every game, which itself shows how seldom the margins acted before.

## Test (two position tests, about 2 hours each)

    B="titan_doubt=2,prey_doubt=1,lost_doubt=3"
    d=train/data/diverge/E194-alt; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --base-x "$B" --x "$B,doubt_alt=1" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E194-alt 30 --threads 6 --base-x "$B"
    d=train/data/diverge/E194-floor; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --base-x "$B" --x "$B,doubt_floor=0.01" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E194-floor 30 --threads 6 --base-x "$B"

Report for each: the count that differed, by stage, the median turn, the mean with its error, and the positions beyond
14 either way.

If the mining shows 300 or more of 400 differing at a median turn of 15 or under, say so: a game trial is then the
better test and the laptop will write one.

**What would mean what.** Ahead by two errors: the fix goes into the GUI's player and the three margins are tried
again as a default. Level: the margins stay as they are (the fix is deleted). Behind: the margins as written are too
strong once they act; say so to the user, since the GUI's player has them.

## Results

## Verdict
