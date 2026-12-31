# E190: a floor under the Titan legion's own attacks

**Question.** With three or more players in, should the Titan's own legion refuse an attack the battle estimate gives
less than a set chance of winning? The user: "A human wouldn't attack unless they had maybe at least 60% chance of
winning", and a win that leaves a thin Titan legion among two others is often a long-term loss (E156, E188).

**Setting.** `titan_floor=F` (0 = off): such an attack is taken out of the candidate moves, unless it is the only
move there is. On at 0.6 for the GUI's player at the user's word.

**Found on the way (30 December).** The margins `titan_doubt`, `prey_doubt`, `lost_doubt`, `hold_doubt` ask a move to
beat the alternative by a number of the lookahead's standard errors. On shared dice that error is often 0, and when
every plan the AI considers includes the attack the marked plan is itself the baseline. `titan_doubt=2` did not stop
the Warlock attack of E188 for both reasons; a first form of the floor as a huge doubt did not either. This may be
part of why those margins tested level.

**Checked on the laptop.** `saves/turn 38 2026-12-29T12-10-37.behemoth` move 570 (the E188 attack, estimate 0.75):
floor 0.6 attacks, floor 0.8 teleports the Titan to its Tower. Quick games: `titan_floor=0` 0 of 24 differ, `titan_floor=0.6` 17 of 24. Tests and the decision cases pass.

**Not a case:** the 29 December evening game, turn 20 (a last legion attacking a Titan seven, 0 wins in 100 replays)
was a forced move: one legion, one land in reach.

## Test (a position test; about 2 hours a value)

    d=train/data/diverge/E190-60; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "titan_floor=0.6" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E190-60 30 --threads 6

and the same with 0.75 (`E190-75`). Report the count that differed, the median turn, the mean with its error, and the
positions beyond 14 either way.

**What would mean what.** A mean beyond two errors ahead: default at that value. Level: stays in the GUI's player
only, at the user's word. Behind by two errors: say so to the user before removing it from the GUI's player.

## Results

Third machine, build 679f839, 192 threads; ctest passes.

**`titan_floor=0.6`, mining** (400 games, seed 3, 2,365 s): **328 of 400** differ: Move 317, Split 10, Flee 1; median
turn **19** (3 to 100).

So far (11:03 UTC): the play-on (48 positions, 30 games each way, `--threads 6`, 32 at once) started 08:22 and has
26 of 48 positions done after 2.7 hours, so about 5 hours a value here and 10 for the block, against the 4 queued.
Running on: each value is under the 6-hour mark.

## Verdict
