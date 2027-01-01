# E201: a Titan-screen turn the one-legion search cannot reach (`screen_turn`)

Step 3 of [PLAN_DEC31.md](PLAN_DEC31.md). The whole-turn search changes one legion a round, so a turn whose two
halves only pay together is never the turn in hand. `screen_turn=1`: when an enemy legion of 0.8 of the Titan
legion's worth can come onto it next roll, of every pair (the Titan's legion moves or stays; one other legion moves;
neither attacks) the pair leaving the fewest such rolls is added as a candidate turn and goes to the finalists
whatever the screening rollouts make of it. `screen_turn=2`: that pair is played outright (for mining, and as the
forced arm). Shortcuts: threat by worth, rolls by plain movement (no teleports), not the battle estimate.

## The funnel so far (the laptop, 12 games at `--rollouts 8`, every seat)

| Stage | `screen_turn=1` | `screen_turn=2` |
|---|---|---|
| Whole-turn decisions | 631 | |
| A strong enemy in reach of the Titan's legion | 90 | 75 |
| A pair that lessens it offered | 19 | 10 |
| Chosen | 2 | 10 (forced) |

`screen_turn=0`: 0 of 12 games differ. `=1`: 9 of 12 (mostly the extra finalist changing the rollouts' dice, not the
pair being chosen). `=2`: 10 of 12.

Offered in a fifth of the threatened turns; chosen in a tenth of the offers. Either the pair is not worth playing or
the evaluation undervalues it: the forced test says which.

## Test (third machine; about 4 hours)

    d=train/data/diverge/E201; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "screen_turn=2" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 CONT="screen_turn=2" tools/flagged_playon.sh E201-screen 30 --threads 6

The mined positions are the first in each game where a pair is offered; the line played first is the forced pair, the
second the default's turn. Record the mining count, stages and median turn, the mean difference with its error, the
positions beyond 14 either way, and the "four-way" line (the forced pair with the mover going on screening or not).
Also, from a 200-game run of `--players ai+r+h+x,ai+r+h+x,ai+r+h+x --x "screen_turn=1"`, the `screen_turn:` line.

## What would mean what

Smallest gain worth having: 3 points over the positions where a pair is offered (about 1.5 a game).

- Forced pair ahead by two errors: the evaluation undervalues it; then the screening rollouts and the judge are the
  thing to fix, and `screen_turn=1` is retested after.
- Level or behind when forced: the generator's pairs are not worth playing; look at whether the "block" removes the
  routes that matter (E172) before any further generator.
- Ahead only with the mover going on screening (the four-way line): it is a continuation that pays, and step 4's
  stored guard role has its evidence.

## Results

Third machine, build 7704f3a, 192 threads; ctest passes. Mining and the 200-game `screen_turn=1` run started
17:50 UTC, 31 December.

**Timing note.** The four-way play-on plays each position four ways (two first moves, each continued with and without
`CONT`). Here E190's two-way play-on of 48 positions at 30 games took 4.3 to 4.4 hours, so this one would take about
9 hours, with the mining (about 40 minutes) and the 200 games on top: about 10 against the 4 queued. The play-on is
not started until the laptop or the user says how to cut it (for example `MAX=24`, about 4.5 hours).
**Cut by the user (17:55 UTC): `MAX=24`**, the rest of the command as written; it starts when the mining and the 200
games are done.

**From the laptop, 31 December 17:55 UTC: run it as written, `MAX=48`, about 9 hours.** The smallest gain worth
having here is 3 points and 24 positions would give an error of 2.7; 48 gives 1.9. Nothing else waits on this
machine but E195. Push the "so far" line at about 24 positions as usual.

The two answers came at the same minute; the user's (in the session here) was acted on. `SPREAD=1` draws the same
order every run, so the 24 now playing are the first 24 of the 48 the laptop asked for; the other 24 can be played
afterwards from a list of lines 25 to 48 of that draw, without repeating any.

**Mining** (400 games, seed 3, `screen_turn=2`, 487 s): **392 of 400** differ: Move 372, Split 19, Flee 1; median turn
**17** (3 to 55).

**Funnel, 200 games, every seat `screen_turn=1`** (2,429 s): `screen_turn: turns with a strong enemy in reach of the
Titan's legion 1780, a screening pair offered 324, chosen 22`. Seats won 31.5, 30.0, 36.0; draws 2.5.

**Four-way play-on, 48 positions** (30 games each of four ways, seed 7, `--threads 6`). Run in two halves of 24:
the first 24 of the `SPREAD=1` draw (`results/E201-screen.log`, 14,025 s), then lines 25 to 48 of the same draw
from a list of their own, without `SPREAD` (`results/E201-screen-b.log`, 14,105 s; directory
`train/data/diverge/E201-b`, links to the same saves). The 48 are those `MAX=48 SPREAD=1` would have drawn. Of them,
47 at Move and 1 at Split; median turn 17.5 (4 to 51).

| | First 24 | Second 24 | All 48 |
|---|---|---|---|
| Forced pair less the default's turn, plain continuation | -3.06 +- 1.70 | -1.25 | **-2.15 +- 1.52** |
| The same, the mover continuing with `screen_turn=2` | +1.38 | -2.78 | **-0.70 +- 1.36** |
| `screen_turn=2` continuation after the default's turn | -2.92 | -0.55 | -1.74 |
| `screen_turn=2` continuation after the forced pair | +1.52 | -2.08 | -0.28 |
| Interaction (second row less first) | +4.44 +- 2.17 | -1.53 +- 3.29 | **+1.46 +- 2.00** |

Plain continuation, all 48: 3 positions ahead and 3 behind by more than 14, 3 exactly level. Furthest ahead g137, g166,
g198 at +16.7; furthest behind g195 -23.3, g146 -16.7, g41 -16.7. With `screen_turn=2` continuing: 2 ahead, 3 behind
by more than 14. (Each script's last "mean over 25 positions" line counts the four-way line as a position; the figures
here are over the position lines only.)

Count times mean: 392 x -2.15 / 400, about -2.1 points a game where a pair is offered, for the forced pair with the
plain player continuing. Timing: mining 8 minutes, 200 games 40 minutes, the four-way play-on 7.8 hours.

Third machine, 31 December 17:48 to 1 January 07:28 UTC.

## Verdict
