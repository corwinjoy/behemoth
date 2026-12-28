# E167: rules measured where they change the decision - part-way

Second machine, build `b83d7b6`. No verdict. **For the laptop: as written this block takes days; see Timing.**

## The check

`--x "muster_pick=4" --diverge train/data/diverge/aa --games 200 --seed 3`: **0 lines** in `playon.txt` (no file
written), 2,526 s. Passed.

## `muster_rule=1`

`--diverge ... --games 400 --seed 3`: **395 of 400 games differed**, in 202 s. The positions' `game turn=` (as the
snapshot counts it): median 15, from 4 to 43; by stage, 324 at Move, 50 at Muster, 20 at Split, 1 at Flee. (This
note first said "nearly all in the opening turns" from the first lines of `playon.txt`; the median of 15 is the
measured figure.)

The play-ons of these positions were stopped at 16:08 UTC at the laptop's cut (28 December) with no position
finished, so there is no play-on result for this rule; it gets the game trial `E167-muster-rule` instead.

## Timing

- As written (`D=$d tools/flagged_playon.sh E167-muster_rule_1 100`, one position after another): the first
  position's first 100 games were still playing after 915 s, by then on 3 threads with the machine otherwise idle.
  At 30 minutes or more a position, 395 positions is about 200 hours.
- Run instead, from 15:01 UTC: the same script, games and seed over the same `playon.txt`, split into 32 parts run
  at once with `--threads 6` each (`tools/flagged_playon.sh E167-muster_rule_1-cN 100 --threads 6`); the lines are
  to be merged back in `playon.txt`'s order. All 192 threads are busy.
- After 41 minutes (15:42 UTC) none of the 32 first runs of 100 games had ended. At E158's cost of about 750
  thread-seconds a game, a run of 100 games on 6 threads is about 3.5 hours and the 790 runs about **85 hours** for
  this rule alone; the split rules and E170 would be as much again each if they differ in as many games.

Nothing else is chained behind it: the split rules, E172, E170 and E171 are held until this is cut down or
reordered. A sample of the positions (the parts finish a position at a time, so any prefix is one), fewer games a
position, or positions taken only after some turn would each shorten it.

## `muster_rule=1` as a game trial (laptop's reading, 28 December)

`results/E167-muster-rule.log`, 1,000 games a line-up, even 32.5: the lone +x seat **33.0 +- 1.5**, the lone plain
seat **30.7 +- 1.5**. Level, leaning the rule's way (+0.5 and +1.8, neither beyond two errors). It is the user's
rule and it is not behind, so it is on for the GUI's player (`MasterAiConfig::strong()`); the trial player is
unchanged.

## The split rules (`split_each=1,split_doubt=3,split_stand=0.6`), as cut down

Build `7017aa6`. `--diverge ... --games 400 --seed 3`: **398 of 400 games differed**, in 135 s; `game turn=` median
12, from 8 to 50; 209 at Move, 189 at Split. Play-ons: `D=$d MAX=32 P=32 tools/flagged_playon.sh E167-split 30
--threads 6` - the first 32 positions of `playon.txt` (turns 8 to 12; 18 at Move, 14 at Split), 30 games either
way, 6,691 s.

The first share is the rule's. At 30 games a share's error is about 8.5 points and one position's difference about
12, so the block's line of 14 points (two standard errors at 100 games) is 1.2 standard errors here.

- **Mean difference: -3.8 +- 1.6** (standard deviation of the 32 differences 9.0, over the root of 32).
- Ahead by more than 14: 1. Behind by more than 14: 4. Exactly level: 6.
- By stage: positions that differ at Split -2.6 +- 2.1 (14 positions); at Move -4.8 +- 2.3 (18 positions).
- 18 of the 32 differ at the Move stage though the settings are split rules; in each the two lines differ in which
  legions move or where (see the lines below). Not looked into here.

The five furthest behind (position; turn, stage; the rule's share; the default's; difference; the rule's line, then the default's):

| Position | Turn, stage | Rule | Default | Diff | Lines |
|---|---|---|---|---|---|
| `g43` | 10, Split | 16.7 | 33.3 | -16.6 | Red: Done splitting <br>**default:** Red 135 (Centaur Centaur Cyclops Gargoyle Gargoyle Lion Titan): Split off Gargoyle Gargoyle; Red: Done splitting |
| `g26` | 9, Move | 16.7 | 33.3 | -16.6 | Green 102 (Centaur Centaur Cyclops Gargoyle Gargoyle Titan): Move to 138; Green: Done moving <br>**default:** Green 102 (Centaur Centaur Cyclops Gargoyle Gargoyle Titan): Move to 138; Green 12 (Angel Gargoyle Gargoyle Ogre Ogre Troll): Move to 108; Green: Done moving |
| `g24` | 8, Move | 26.7 | 43.3 | -16.6 | Blue 4000 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 22; Blue: Done moving <br>**default:** Blue 15 (Centaur Centaur Gargoyle Lion Titan Warlock): Move to 3000; Blue 4000 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 22; Blue: Done moving |
| `g33` | 10, Move | 26.7 | 43.3 | -16.6 | Red 142 (Gargoyle Ogre Ogre Titan Troll Troll): Move to 137; Red 127 (Gargoyle Gargoyle): Move to 122; Red: Done moving <br>**default:** Red 127 (Gargoyle Gargoyle): Move to 30; Red 142 (Gargoyle Ogre Ogre Titan Troll Troll): Move to 137; Red: Done moving |
| `g39` | 9, Move | 33.3 | 46.7 | -13.4 | Green 2000 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 9; Green 10 (Centaur Centaur Gargoyle Gargoyle Titan Warlock): Move to 6; Green: Done moving <br>**default:** Green 10 (Centaur Centaur Gargoyle Gargoyle Titan Warlock): Move to 6; Green: Done moving |

The five furthest ahead:

| Position | Turn, stage | Rule | Default | Diff | Lines |
|---|---|---|---|---|---|
| `g1` | 9, Move | 40.0 | 23.3 | +16.7 | Green 6000 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 37; Green 29 (Centaur Centaur Gargoyle Lion Titan Warlock): Move to 31; Green: Done moving <br>**default:** Green 29 (Centaur Centaur Gargoyle Lion Titan Warlock): Move to 31; Green: Done moving |
| `g173` | 10, Split | 30.0 | 20.0 | +10.0 | Red 124 (Centaur Centaur Gargoyle Gargoyle Lion Lion Titan): Split off Centaur Centaur; Red: Done splitting <br>**default:** Red 124 (Centaur Centaur Gargoyle Gargoyle Lion Lion Titan): Split off Centaur Centaur; Red 104 (Angel Cyclops Gargoyle Gargoyle Ogre Ogre Troll): Split off Gargoyle Gargoyle; Red: Done splitting |
| `g65` | 9, Move | 46.7 | 36.7 | +10.0 | Green 600 (Centaur Centaur Gargoyle Titan Warlock): Teleport to 500; Green 6000 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 41; Green: Done moving <br>**default:** Green 600 (Centaur Centaur Gargoyle Titan Warlock): Teleport to 400; Green 6000 (Angel Gargoyle Ogre Ogre Troll Troll): Move to 41; Green: Done moving |
| `g114` | 8, Move | 30.0 | 23.3 | +6.7 | Blue 20 (Angel Centaur Centaur Centaur Gargoyle Gargoyle): Move to 27; Blue: Done moving <br>**default:** Blue 20 (Angel Centaur Centaur Centaur Gargoyle Gargoyle): Move to 119; Blue: Done moving |
| `g111` | 10, Split | 46.7 | 40.0 | +6.7 | Red 100 (Angel Gargoyle Gargoyle Ogre Ogre Troll Troll): Split off Ogre Ogre; Red: Done splitting <br>**default:** Red 1000 (Centaur Centaur Gargoyle Gargoyle Lion Lion Titan): Split off Centaur Centaur; Red 100 (Angel Gargoyle Gargoyle Ogre Ogre Troll Troll): Split off Ogre Ogre; Red: Done splitting |

Log: `results/E167-split.log` (all 32 lines).
