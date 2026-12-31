# E187: a muster pick that depends on how at risk the legion is (`muster_threat`)

The user, 30 December, on the planner's tables (E186): "These come from uncontested growth optimization. The reason
for taking things like a gorgon or ranger is so that a stack can survive to muster ... What I am arguing for is a
more context sensitive muster depending on how at risk a legion is."

What the default pick (`muster_pick=4`, E157) does: the creature's fitted value plus the legion's growth four turns
ahead, discounted by a survival rate that goes by the legion's plain points against the strongest enemy legion
anywhere on the board. So every legion is treated as equally threatened wherever the enemy stands, and a Gorgon and
a Cyclops (18 points each) are the same to its survival.

`muster_threat=1` (off by default; `MasterAi::choose_muster`): the pick is by what the legion expects to keep,

    (1 - risk) x (the legion's worth + the default's score for the creature)

where risk is, over each enemy legion that can reach this one, the chance it comes (rolls of six that reach it in
one move; 1 in 12 if only in two moves) x the chance it beats the legion with the creature added (`chance_to_beat`
on `worth`, where rangestrikers and flyers count a quarter more). No enemy near: the default's pick exactly. A strong
enemy beside it: the creature that most improves its odds. One turn of risk; each enemy counted apart; an enemy is
taken to attack whenever it can reach.

Checks: tests pass; `muster_threat=0` gives no differing lines in 24 quick games; `muster_threat=1` differs in 24 of
24, from the first musters (a Lion over a third Centaur, a Troll over a third Ogre, a Warlock over a Centaur: an
enemy legion is usually within two moves even early, and a few percent of risk tips a close choice to the stronger
creature now).

## Test

It changes the musters of every game from the opening: a game trial, two seed sets.

    d=train/data/diverge/E187; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "muster_threat=1" --diverge $d --games 400 --seed 3   # count, stage, median turn
    TRIAL_CHUNKS=2 tools/trial.sh E187-mt "muster_threat=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E187-mt-s9 "muster_threat=1" 1000 ai+r+h --seed 9

About 2.5 hours a trial. From the mining run's `playon.txt` also count, among the first differences at Muster, which
creature each line took (default | setting), most common pairs first.

Ahead by two errors over both seed sets: confirm at twice the games. Level: the risk as built does not pay among
these players; try it with the two-move chance at 0 (only enemies one roll away) before deleting. Behind: delete.

## Results

Second machine, build `c9f9b34` (the newest at the start, after the `muster_skip` change), tests passed. No verdict.

### Mining

`--x "muster_threat=1" --diverge ... --games 400 --seed 3`: **400 of 400 games differed, every one at Muster**, median
turn 1 (1 to 4); under a second of wall time, since every game stops at its first musters.

Creature taken at each land where the two lines differ, from `playon.txt` (646 musters in the 400 positions; a
position can hold two):

| Default took | `muster_threat=1` took | Musters |
|---|---|---|
| Troll | Ogre | 341 |
| Lion | Centaur | 206 |
| Warlock | Centaur | 99 |

**For the laptop: this is the reverse of the checks above.** The file says the setting tips a close choice to the
stronger creature (a Lion over a third Centaur, a Troll over a third Ogre, a Warlock over a Centaur). On this build
the setting's line takes the weaker one in all 646, from turn 1: the Ogre where the default takes the Troll, the
Centaur where the default takes the Lion or the Warlock. `game_sim.cpp` writes the `--x` line first and the plain
line second (`twin_end`, `plain_end`), and the first lines read e.g.
`g15|Red: Muster a Centaur in 600; Red: Muster an Ogre in 36|Red: Muster a Warlock in 600; Red: Muster a Troll in 36`.
Either the setting acts backwards on this build or the file's description has the two sides swapped; the trials
below run as queued either way.

### Trials

Second machine, build `c9f9b34`, `TRIAL_CHUNKS=2`.

| Run | Line-up | Games | Wins by seat (%) | Lone `+x` seat |
|---|---|---|---|---|
| `E187-mt`, usual seeds | `+x,plain,plain` | 500 of 1,000 | 13.6 / 47.8 / 36.4 | 13.6 +- 2.1, 9.0 errors under 32.5 |
| | `+x,+x,plain` | not played | | |

`trial.sh` stopped the trial as behind after the first part of 500 games (2,764 s); the second line-up was
not played, so there is no margin. This agrees with the mining above: the setting takes the weaker creature
at every early muster.

`E187-mt-s9` (seed 9) started at 09:35 UTC as queued; its first line-up runs as one part of 1,000 games.

## 30 December: the first run is void

The machine's mining was right and the file's checks were read the wrong way round (`playon.txt` is
`game|the setting's line|the default's line`). `muster_ahead` switches the planner's worth table; the first candidate's
legion and enemies were priced before the switch and every later candidate's after it, so the first candidate (the
weakest creature) scored highest in every pick. Fixed by counting the growth first. Everything recorded above under
Trials measured "always the weakest creature", not the rule. Rerun as E187b.

## Results, E187b (both fixes)

Second machine, build `7732561` (after the second fix, `6888cea`), tests passed. A first start on `c23124e` was
stopped during its mining at the user's word and nothing from it is recorded. Numbers only.

### Mining

`--x "muster_threat=1" --diverge train/data/diverge/E187b --games 400 --seed 3`: **334 of 400 games differed**, 333 at
Muster and 1 at Reinforce, **median turn 26** (1 to 112), 1,532 s. By CLAUDE.md's line (300 or more games and a
median turn of 15 or under) this is no longer a game trial but a position test; the two game trials were run as
queued all the same.

Creature taken at each land where the two lines differ (352 musters in the 334 positions):

| Default took | `muster_threat=1` took | Musters |
|---|---|---|
| Cyclops | Gorgon | 192 |
| Centaur | Lion | 72 |
| Gargoyle | Centaur | 15 |
| Ogre | Troll | 15 |
| Troll | Ranger | 14 |
| Lion | Ranger | 10 |
| Gargoyle | Warlock, Gorgon or Cyclops | 5 each |
| Ranger | Lion or Troll | 4 each |
| Lion | Centaur | 2 |
| Warbear | Unicorn or Centaur | 1 each |
| a muster on one line only | | 7 |

### Trials

`TRIAL_CHUNKS=2`, 1,000 games a line-up, build `7732561`.

| Run | Line-up | Wins by seat (%) | Lone seat | s a game (wall) | Mean length |
|---|---|---|---|---|---|
| `E187b-mt`, usual seeds | `+x,plain,plain` | 34.8 / 32.8 / 28.7 | `+x` 34.8 | 5.5 | 73 player-turns |
| | `+x,+x,plain` | 30.3 / 34.5 / 31.3 | plain 31.3 | 5.6 | 72 |
| `E187b-mt-s9`, seed 9 | `+x,plain,plain` | 29.7 / 35.9 / 31.2 | `+x` 29.7 | 4.4 | 72 |
| | `+x,+x,plain` | 31.4 / 33.6 / 32.3 | plain 32.3 | 4.6 | 72 |

Margin on the usual seeds: **+3.5 +- 2.1** (34.8 less 31.3). 11,145 s in all.

Margin on seed 9: **-2.6 +- 2.1** (29.7 less 32.3); each line-up ran as one part of 1,000 games, 9,025 s in all.

The two seed sets together: lone `+x` 32.25, lone plain 31.8, **+0.45 +- 1.5**.

**For the laptop (second machine, 17:05 UTC): the build E187b ran on did have the second fix.** `git merge-base
--is-ancestor 6888cea 7732561` holds (`6888cea` is the commit "the enemies' chances as independent"; `7732561` is the
commit after it), and the first start on `c23124e`, which lacked it, was stopped and not recorded. So point 1 below
does not apply to the numbers above. E187c is claimed and will run as queued, after E193.

## Verdict so far (30 December, the laptop)

**Level as a game trial: +0.45 +- 1.5 over the two seed sets** (+3.5 on the usual seeds, -2.6 on seed 9; the usual
seeds' favour for the first seat again). One thing keeps it from being deleted yet (the first reason given here was wrong):

1. ~~The build tested had the first fix only.~~ Wrong: the second machine confirms `7732561` included the second
   fix (`6888cea`), so the trials were on both fixes.
2. The mining says this is a rule for a position test, not a game trial: 334 of 400 games differ but at a median
   turn of 26, past the guide's limit of 15.

So one position test with the complete fix decides it (E187c below). Level or behind there: deleted.

## E187c: the position test, both fixes in (about 2 hours)

    d=train/data/diverge/E187c; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "muster_threat=1" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E187c 30 --threads 6

Report the count that differed, by stage, the median turn, which creature is taken for which (as before), the mean
with its error, and the positions beyond 14 either way.

**What would mean what.** Beyond two errors ahead: a candidate for the default, confirmed head to head. Otherwise
deleted.

### Results, E187c

Second machine, build `5dbcb91` (has both fixes), tests passed. Numbers only.

| Measure | `muster_threat=1` |
|---|---|
| Games of 400 that differed | 331 (Muster 330, Reinforce 1) |
| Median turn of those | 26 (1 to 90) |
| Positions played on (`MAX=48 SPREAD=1`, 30 games each way) | 48 (Muster 47, Reinforce 1), median turn 24 (1 to 67) |
| Mean difference, the setting's line less the default's | **-4.51 +- 1.75** (error from the positions' spread) |
| Positions ahead / behind by more than 14 | 4 / 10 |

Mining took 954 s, the play-ons 7,195 s. Log: `results/E187c.log`.

Creature taken at each land where the two lines differ, over all 331 mined positions (349 musters):

| Default took | `muster_threat=1` took | Musters |
|---|---|---|
| Cyclops | Gorgon | 199 |
| Centaur | Lion | 72 |
| Ogre | Troll | 15 |
| Gargoyle | Centaur | 13 |
| Troll | Ranger | 12 |
| Lion | Ranger | 10 |
| Ranger | Troll | 6 |
| Gargoyle | Cyclops, Warlock or Gorgon | 5, 4, 3 |
| other pairs and a muster on one line only | | 10 |

The 48 played positions by the swap made (the larger groups; the rest are one position each):

| Default took, setting took | Positions | Mean difference |
|---|---|---|
| Cyclops, Gorgon | 22 | -5.5 +- 3.0 |
| Centaur, Lion | 12 | -2.8 +- 2.8 |
| Lion, Ranger | 4 | -2.5 +- 3.2 |
| Gargoyle, Centaur | 3 | -4.4 +- 8.0 |

## Verdict (31 December, the laptop)

**Behind from positions: -4.51 +- 1.75 over 48** (4 ahead, 10 behind; 331 of 400 games differ at Muster, median turn
26), after a level game trial (+0.45 +- 1.5). Its commonest pick, the Gorgon for the Cyclops, is -5.5 +- 3.0 over 22.
Weighting the muster by the legion's own risk, as built (one turn of risk, by worth), takes the better fighter where
the better grower was right. `muster_threat` is deleted. Not shown: that no risk-aware muster could pay; this one
does not, and the Cyclops-first finding of E182 points the same way.
