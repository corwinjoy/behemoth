# E183: a route credit inside the lookahead's comparison

E177's `route_entry` puts the route to the centre into the ground term, which only ranks moves before the lookahead.
The saved-game review (`game_sim --review-centre`, the new "R" rows: for each legion with two Trolls or two Lions
outside the centre, `entry_near` of the land it stood on and of the land it ended on, as played and as the player
given plays the same position) shows it does not steer, at any weight:

| Player, at the positions of the person's seats | Nearer the entry lands per turn (865 legion-turns) | On an entry land: stays or goes in (of 146) |
|---|---|---|
| As the person played | +0.051 ± 0.006 | 123 |
| Default | +0.037 ± 0.005 | 100 |
| `route_entry=0.5` | +0.035 | 107 |
| `route_entry=0.5,seven_ground=1,centre_rung=2` (E177's bundle) | +0.042 | 113 |
| `route_entry=2` | +0.041 | 105 |
| `route_entry=8` | +0.045 | 112 |
| **`route_credit=0.03`** | **+0.052** | 110 |
| **`route_credit=0.1`** | **+0.058** | 117 |

(Errors ± 0.005 on each; the rows share positions, so differences between them are tighter than that. At the AI
seats' positions, 1,180 legion-turns: default +0.026, `route_entry=8` +0.038, `route_credit=0.03` +0.046, `0.1` +0.057.)

`route_credit` (off by default; `MasterAi::costly`): in the lookahead's comparison of candidates, a move by a legion
that could muster a Warbear, Minotaur or higher in the centre is credited `route_credit` x (the gain in `entry_near`),
in shares of a win. It reuses the per-candidate charge of E180. 0.03 reproduces the person's approach rate.

So E177's level result (-0.6 ± 2.1 for the bundle) says nothing about routes: the switch did not make legions take
them. This experiment asks the question E177 meant to: **does steering legions to the centre at a person's rate win
games?**

## Test

It changes moves from the opening on, and its point is the turns after the approach, which a play-on by the default
player would not make. So a game trial, the setting on throughout for the `+x` seats:

    d=train/data/diverge/E183; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "route_credit=0.03" --diverge $d --games 400 --seed 3   # count, stage, median turn
    TRIAL_CHUNKS=2 tools/trial.sh E183-c03 "route_credit=0.03" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E183-c10 "route_credit=0.1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E183-c03-s9 "route_credit=0.03" 1000 ai+r+h --seed 9
    TRIAL_CHUNKS=2 tools/trial.sh E183-c10-s9 "route_credit=0.1" 1000 ai+r+h --seed 9

About 2.5 hours a trial (2,000 games at about 800 an hour), 10 hours in all.

What the result means: 1,000 games a line-up sees four points on one seed set, three on the two combined. Ahead by
two errors on the combination: confirm at twice the games, then adopt. Level: the approach by itself does not pay
among these players; before deleting, record how often the `+x` seats' legions muster a Warbear, Minotaur, Giant or
Dragon against the plain seats' (if the log shows it), since level with more centre creatures and level without them
are different findings. Behind: delete.

## Results

Third machine, build c7e2219 (after `de43cac`), 192 threads; ctest passes.

### Mining (400 games, seed 3, all seats `ai+r+h`, 255 s)

`route_credit=0.03` differs in **396 of 400** games: Move 392, Split 3, Flee 1; median turn **15** (6 to 39).

### Game trials

(running: c03, then c10, then the two seed 9 runs; `TRIAL_CHUNKS=2`)

All trials on the binary built at c7e2219 (the logs' headers name the checkout's commit when each started, which
moved with documentation pulls; the program was not rebuilt). Wins by seat are means of the two 500-game parts; the
margin is the lone `+x` seat less the lone plain seat, error 2.1. Seconds are wall time on 192 threads, no plain
reference beside them.

| Trial | Line-up | Seat 1 | Seat 2 | Seat 3 | Draws | Seconds | Seconds a game |
|---|---|---|---|---|---|---|---|
| c03, seeds 1-2 | `+x`, plain, plain | **31.7** | 35.3 | 30.3 | 2.7 | 9,760 | 9.8 |
| c03, seeds 1-2 | `+x`, `+x`, plain | 30.8 | 33.2 | **32.2** | 3.8 | 11,665 | 11.7 |
| c10, seeds 1-2 | `+x`, plain, plain | **30.5** | 33.7 | 33.2 | 2.6 | 9,423 | 9.4 |
| c10, seeds 1-2 | `+x`, `+x`, plain | 30.3 | 30.9 | **34.8** | 4.0 | 11,180 | 11.2 |
| c03, seed 9 | `+x`, plain, plain | **31.2** | 33.3 | 32.7 | 2.8 | 10,255 | 10.3 |
| c03, seed 9 | `+x`, `+x`, plain | 32.3 | 31.2 | **33.8** | 2.7 | 9,870 | 9.9 |
| c10, seed 9 | `+x`, plain, plain | **31.2** | 34.4 | 31.0 | 3.4 | 10,247 | 10.2 |
| c10, seed 9 | `+x`, `+x`, plain | 32.5 | 28.4 | **36.2** | 2.9 | 8,753 | 8.8 |

`route_credit=0.03`, usual seeds: 31.7 less 32.2 = **-0.5 +- 2.1**. Log: `results/E183-c03.log`. The trial logs do
not show musters by creature, so the Warbear / Minotaur / Giant / Dragon counts asked for are not available from them.

`route_credit=0.1`, usual seeds: 30.5 less 34.8 = **-4.3 +- 2.1**. Log: `results/E183-c10.log`. Neither line-up
reached `trial.sh`'s stop (three errors on one line-up).

`route_credit=0.03`, seed 9 (one 1,000-game part a line-up): 31.2 less 33.8 = **-2.6 +- 2.1**. Log:
`results/E183-c03-s9.log`. The two seed sets together: **-1.6 +- 1.5**.

`route_credit=0.1`, seed 9: 31.2 less 36.2 = **-5.0 +- 2.1**. Log: `results/E183-c10-s9.log`. The two seed sets
together: **-4.7 +- 1.5**.

### Summary

| Setting | Usual seeds | Seed 9 | Both |
|---|---|---|---|
| `route_credit=0.03` | -0.5 +- 2.1 | -2.6 +- 2.1 | **-1.6 +- 1.5** |
| `route_credit=0.1` | -4.3 +- 2.1 | -5.0 +- 2.1 | **-4.7 +- 1.5** |

Seconds a game by part size (wall, 192 threads, both line-ups): 500-game parts 9.4 to 11.7 (mean 10.5 over 4,000
games); one 1,000-game part 8.8 to 10.3 (mean 9.8 over 4,000 games). Third machine, 30-31 December, 03:40 to 02:14 UTC.

## Verdict (31 December, the laptop)

**Level at 0.03 (-1.6 +- 1.5), behind at 0.1 (-4.7 +- 1.5, three errors, both seed sets).** A credit strong enough to
move the legions toward the centre loses games in self-play. `route_credit` is deleted. What it leaves open is whether
the legions reached the centre line and lost anyway or were caught on the way; E199 records musters by creature for that.
