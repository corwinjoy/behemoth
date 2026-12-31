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

**`titan_floor=0.6`, play-on** (48 positions drawn from the whole list with `SPREAD=1`, 30 games each way, seed 7,
15,787 s): of the 48 played, 44 at Move and 4 at Split, median turn 19 (6 to 62).

| Value | Differed of 400 | Median turn | Positions | Mean difference +- s.e. | Ahead by >14 | Behind by >14 | Exactly level |
|---|---|---|---|---|---|---|---|
| 0.6 | 328 | 19 | 48 | **-0.28 +- 1.93** | 7 | 6 | 7 |
| 0.75 | 342 | 18 | 48 | **-0.41 +- 1.93** | 6 | 4 | 3 |

Furthest ahead: g176 +36.6, g309 +23.3, g337 +20.0; furthest behind: g44 -30.0, g0 -26.7, g143 -20.0.
Log: `results/E190-60.log`. Count times mean: 328 x -0.28 / 400, about -0.2 points a game. Timing: about 5.0 hours
for the value (mining 39 minutes, play-on 4.4 hours), against 2 queued.

**`titan_floor=0.75`, mining** (400 games, seed 3, 2,388 s): **342 of 400** differ: Move 331, Split 10, Flee 1;
median turn **18** (3 to 65).

**`titan_floor=0.75`, play-on** (as for 0.6; 15,322 s): of the 48 played, 46 at Move, 1 at Split, 1 at Flee, median
turn 17.5 (6 to 61). Mean **-0.41 +- 1.93** (row above). Furthest ahead: g172 +23.3, g392 +23.3, g365 +20.0; furthest
behind: g66 -36.7, g306 -30.0, g325 -26.7. Log: `results/E190-75.log`. Count times mean: 342 x -0.41 / 400, about
-0.35 points a game. Timing: 4.9 hours for the value (mining 40 minutes, play-on 4.3 hours).

Third machine, 31 December, 07:43 to 17:41 UTC.

## Verdict

**Level at both values** (31 December): 0.6 -0.28 ± 1.93, 0.75 -0.41 ± 1.93 over 48 spread positions each; the
rule changes a decision in most games (328 and 342 of 400) and the choice it makes is worth nothing either way as
this AI continues it. No game trial. It is off by default and stays in the GUI's player only (`titan_floor = 0.6`),
at the user's word of 30 December; removing it there is the user's call.
