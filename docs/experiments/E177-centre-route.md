# E177: toward the centre - the route credit, the seven's land, the centre trip

From E174 (30 saved games): a person's legions holding the pair (two Trolls, two Lions, or a centre creature) enter the
centre 39% of the time, the AI's 19%; offered the way in, the two enter about as often (53% and 46%), so the gap is in
reaching the six lands the centre is entered from (1, 8, 15, 22, 29, 36). And a person's sevens sit two turns of three
6% of the time, the AI's 38%.

Three settings, one change each, all off by default:

| Setting | What it does |
|---|---|
| `route_entry=0.5` | A legion that would muster a Warbear, Minotaur or better in the centre is credited that share of the creature's worth times `entry_near(land)`: the chance, discounted 0.8 a turn, of reaching an entry land from where it stands (1 on the entry lands). In the land value, so the lookahead's own players follow it too. |
| `seven_ground=1` | A full legion's land is valued for the five it will be after its split. Before, a land was worth nothing to a seven. |
| `centre_rung=2` | Existing (E137, -1.0, level alone): a legion the roll lets into a free Tundra or Mountains to muster there goes. Here because the AI enters with two Trolls on 34% of chances, a person on 54%. |

Shown to act (laptop, 6 games at 8 rollouts, seed 3): `route_entry=0.5` differs in 6 of 6, `seven_ground=1` in 5 of 6,
`route_entry=0` in none.

## What result would mean what

- Each alone and the three together, as game trials if the mining says so (300 or more of 400 differ, median turn 15
  or under), else as position tests.
- Ahead by two errors over both seed sets: adopt. Level: delete, unless the three together are ahead (then the parts
  are kept as one). Behind: delete, and the route goes back to the tables of E174 for a better rule.
- A position test here understates a route: the play-on's players have the setting off. If the game trial is level
  and the position test level, the next step is the play-on with the setting on in every seat (`--base-x`).

## Results

Third machine, 29 December, build 99732e3 (faster build), 192 threads.

### Mining (400 games, seed 3, all seats `ai+r+h`)

| Setting | Games that differed | Split | Move | Flee | Median turn (range) | Seconds |
|---|---|---|---|---|---|---|
| `route_entry=0.5` | 396 | 40 | 355 | 1 | 16 (4 to 46) | 245 |
| `seven_ground=1` | 380 | 37 | 341 | 2 | 19 (8 to 74) | 504 |
| `centre_rung=2` | 382 | 55 | 326 | 1 | 19 (4 to 68) | 565 |
| all three | 396 | 36 | 357 | 3 | 13 (4 to 40) | 206 |

Counts are the positions saved (`g*.behemoth`); the turn is the save's `game turn=`. By the CLAUDE.md rule
(300 or more differ, median 15 or under) only the three together is clearly a game trial; the three alone differ
in as many games but later (median 16 to 19). The trials run as queued.

### Game trials

Wins by seat are means of the four 250-game parts (seeds 1 to 4); the margin is the lone `+x` seat less the lone
plain seat, its error sqrt(2) x 47/sqrt(1000) = 2.1. Seconds are wall time on 192 threads in 250-game parts, which
leave most cores idle at the end of each part (see the timing note); no plain-player reference was run in the same
shape, so they say nothing about the settings' cost.

| Trial | Line-up | Seat 1 | Seat 2 | Seat 3 | Draws | Seconds |
|---|---|---|---|---|---|---|
| all three | `+x`, plain, plain | **32.4** | 32.9 | 31.9 | 2.8 | 10,897 |
| all three | `+x`, `+x`, plain | 32.5 | 30.8 | **33.0** | 3.7 | 11,630 |
| `route_entry=0.5` | `+x`, plain, plain | **35.2** | 30.5 | 31.0 | 3.3 | 11,987 |
| `route_entry=0.5` | `+x`, `+x`, plain | 35.7 | 30.6 | **31.0** | 2.7 | 11,384 |
| `seven_ground=1` | `+x`, plain, plain | **30.5** | 33.0 | 32.5 | 4.0 | 8,019 |
| `seven_ground=1` | `+x`, `+x`, plain | 33.6 | 30.5 | **33.2** | 2.7 | 9,121 |

All three together: lone `+x` 32.4 less lone plain 33.0 = **-0.6 +- 2.1**. Log: `results/E177-all.log`. Below +2.0,
so no seed 9 rerun is due for it.

`route_entry=0.5` alone (build ceaa673, four 250-game parts): lone `+x` 35.2 less lone plain 31.0 = **+4.2 +- 2.1**.
The first seat has 35.2 and 35.7 in the two line-ups, the other seats 30.5 to 31.0 in both. Log: `results/E177-route.log`.

`seven_ground=1` alone (build 073b1d5, `TRIAL_CHUNKS=2`: two 500-game parts, seeds 1 and 2, so not the same games as
the two trials above): lone `+x` 30.5 less lone plain 33.2 = **-2.7 +- 2.1**. Log: `results/E177-seven.log`.
This trial should not have run: the laptop's cut (11:20 UTC, 29 December) skipped `seven_ground` and `centre_rung`
alone since the three together were under +3.0, but this machine reads the queue only between jobs and saw the cut at
03:29 UTC on the 30th, after `seven_ground` had finished. `centre_rung=2` had run 8 minutes; it was stopped and its
log deleted. Per the same queue (E183's line), the seed 9 reruns and the play-on of step 3 are withdrawn and were not run.

**Seconds a game by part size** (wall time on 192 threads, both line-ups):

| Part size | Trials | Games | Seconds | Seconds a game | Games an hour |
|---|---|---|---|---|---|
| 250 | all three, `route_entry` | 4,000 | 45,898 | 11.5 | 314 |
| 500 | `seven_ground` | 2,000 | 17,140 | 8.6 | 420 |

Different settings, so the two rows are not a clean comparison of part sizes; no plain-player reference was run.

(running: the three together first)

**Timing note (10:50 UTC).** The first 250-game part took 2,384 s: about 380 games an hour, not the 1,200 the
queue assumed. `trial.sh` plays 250-game parts, and 250 games on 192 threads run as one full wave and a second of 58,
so most cores sit idle for the second half of each part. At this rate a 1,000-game trial (both line-ups) takes about
5.3 hours and the four about 21; the seed 9 reruns and the play-on would come on top. Running on unless the laptop
cuts it down. So far: the three together, lone `+x` seat 37.2 +- 3.0 after 250 games.

So far (13:52 UTC): the three together, first line-up done (1,000 games, 10,897 s): lone `+x` seat 32.4 +- 1.5.
Second line-up after 250 games: lone plain seat 26.8 +- 3.0.

## Verdict (laptop, 29 December)

**The switches did not do what they were for; the game result is not a verdict on routes.** The saved-game review
(E183's table) has the default player moving a Troll or Lion pair +0.037 nearer the entry lands a turn at the
positions of the person's seats, `route_entry=0.5` +0.035, the bundle +0.042, `route_entry=8` +0.045, the person
+0.051: the ground term only ranks moves, and the lookahead decides without it. The bundle in games: -0.6 ± 2.1.
The remaining steps are withdrawn; E183 puts the credit inside the lookahead's comparison, where 0.03 reproduces the
person's rate. `route_entry` and `seven_ground` stay in the code until E183 reports (the rollouts' players, which
have no lookahead, do read the ground term).

30 December: `seven_ground` (-2.7 ± 2.1) is deleted from the code. `route_entry=0.5` alone waits on its seed 9 repeat (E177b).

### E177b: `route_entry=0.5` alone on seed 9

Third machine, 31 December, from 02:20 UTC; same binary as the E183 trials (built at c7e2219). `--seed 9` plays each
line-up as one 1,000-game part (`trial.sh` sets one part whenever `--seed` is given, `TRIAL_CHUNKS` notwithstanding).

| Line-up (1,000 games, seed 9) | Seat 1 | Seat 2 | Seat 3 | Draws | Seconds |
|---|---|---|---|---|---|
| `+x`, plain, plain | **31.4** | 31.7 | 34.6 | 2.3 | 9,276 |
| `+x`, `+x`, plain | 31.9 | 32.7 | **32.1** | 3.3 | 9,797 |

`route_entry=0.5`, seed 9: lone `+x` 31.4 less lone plain 32.1 = **-0.7 +- 2.1**. Log: `results/E177-entry-s9.log`.
With the usual seeds (+4.2 +- 2.1): **+1.75 +- 1.5** over the two seed sets.

**Verdict (laptop, 31 December): level.** +4.2 ± 2.1 on the usual seeds and -0.7 ± 2.1 on seed 9 is +1.75 ± 1.5
over both, and the usual seeds favour the first seat by about 1.5. The seventh result of that size to vanish on seed 9.
`route_entry=0.5` stays in the GUI's player only, where the user asked to try it (30 December); it is not a default
and gets no further trial. It does not steer the real player in any case (E183).
