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

### Big run (first machine)

Build f5c5ac5 (native, link-time optimisation), 192 threads, 30 December.

**Mining** (`--diverge`, 400 games, seed 3): `shed_kept=1` differs from the default in 366 of 400 games, all at
Muster; median turn 26 (1 to 69). 1,027 seconds. The median turn is over 15, so by the Test section's rule the
position test was run in place of the two game trials.

**Position test** (`D=train/data/diverge/E189 MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E189-shed 30 --threads 6`):

| Test | Differed (of 400) | Stage of the difference | Median turn, all / the 48 | Mean difference | Ahead / behind by more than 14 | Time |
|---|---|---|---|---|---|---|
| `shed_kept=1` against the default | 366 | 366 Muster (the 48: all Muster) | 26 (1 to 69) / 25 (1 to 59) | -1.0 ± 1.7 | 3 / 6 | mining 1,027 s, play-on 6,529 s |

Furthest behind: g0 (turn 19) -33.3, g13 (turn 1) -23.3, g270 (turn 1) -23.3. Furthest ahead: g41 (turn 37) +26.7,
g119 (turn 59) +20.0, g282 (turn 19) +20.0. One position's difference is about ± 12.

**Seconds a game.** No game trial was run, so there is no seconds-a-game figure of the trial's shape. What there is:
the play-on of 48 positions took 6,529 seconds, against 8,250 and 8,777 for E180's two play-ons of 48 (another build,
58ad87e, and positions from a median turn of 15, so longer games to play on) and 8,017 for E179's. Nothing here
suggests a game costs 1.5 times the reference; it is not a like-for-like measure. The mining run's 1,027 seconds is
long beside other settings' (15 to 265 seconds) because the first difference comes late (median turn 26, the latest
at turn 69), not because of the setting's cost.

## Verdict

**Level: -1.0 ± 1.7 over 48 spread positions (3 ahead, 6 behind); deleted.** Counting the shed pair as still
mustering changes the muster in 366 of 400 games (median turn 26) and the games come out the same. With E185 and
E186 this is the third form of "plan the uncontested growth better" to come out level: the growth count is not what
holds the player back. (The twelve-turn study column was never obtained with it: the count doubles at each seven.)
