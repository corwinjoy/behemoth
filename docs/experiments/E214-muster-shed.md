# E214: the muster pick charges for the pair a muster pushes out (`muster_shed`)

## Question

The multi-turn muster pick (`muster_pick = 4`, E157) adds up the fitted worth of every creature the legion musters in
the next turns and treats the pair a legion of seven sheds as free. It therefore counts musters, not what the legion
becomes. Does charging a muster for the pair it pushes out make the pick build better legions, and win more?

The case that raised it (the user's snapshot of 31 December, round 13): Titan, two Trolls, Warbear, two Warlocks in
the Woods on 11, a Centaur or a second Warbear on offer. The pick took the **Centaur** on every seed.

| Muster | Its worth | What the five left are expected to muster in 3 turns | Total |
|---|---|---|---|
| Centaur (sheds Centaur and a Troll) | 8.4 | 14.0 | 22.1 |
| Warbear (sheds both Trolls) | 13.1 | 7.9 | 20.9 |

A lone Troll and a lone Warbear can add another of either in several lands; a Warbear pair musters only a Unicorn in
the Woods or a Giant in the Tundra. The Centaur still led with the look-ahead at 12 turns. The user's reading: the
pick undervalues Warbears, Minotaurs and other growth pieces, which pay late, most of all in the Titan's legion.

On record: `shed_kept` (E189, the shed pair counted as still mustering, the opposite direction) was level;
`muster_threat` (E187) behind; `muster_skip` (E196) behind. None charges the shed pair.

## The setting

`muster_shed` (off at 0; `game_sim --x muster_shed=0.5`, study `--muster-study ... --shed 0.5`). In the pick's
look-ahead, a muster that makes seven is worth the creature, plus, only if it is positive, what the five then muster
less `muster_shed` times the fitted worth of the pair shed. So a seven may stay whole, and a creature that only pushes
another out adds little.

## Laptop checks (1 January)

The snapshot's legion, values at 4 turns (nothing / Centaur / Warbear): off 26.3 / 22.1 / 20.9; 0.25: 22.3 / 16.9 /
15.8; 0.5: 19.1 / 12.1 / 13.1; 1: 15.3 / 8.4 / 13.1. The GUI's player on the snapshot: Centaur at 0, **Warbear at 0.5
and at 1** on every seed. (At 0.25 the Centaur still leads at 4 turns.) An anecdote: one position.

Acts, and the default does not: 24 games at 8 rollouts, `--diverge`: `muster_shed=0` 0 games differ; `muster_shed=0.5`
18 of 24. The commonest change is in legions of four: the third Ogre for the Troll (Angel, Gargoyle, two Ogres in
the Hills) and the third Centaur for the Lion (Angel, two Centaurs, Gargoyle in the Plains), the Minotaur's and the
Warbear's line.

## Test

A muster policy: expected to alter most games from early on, so mine first and let the count decide (CLAUDE.md).

    d=train/data/diverge/E214; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "muster_shed=0.5" --diverge $d --games 400 --seed 3 2>&1 | tail -5 | tee docs/experiments/results/E214-diverge.log

If 300 or more of 400 differ with a median turn of 15 or under, the game trial, both seed sets (about 2.5 hours each):

    TRIAL_CHUNKS=2 tools/trial.sh E214-muster-shed "muster_shed=0.5" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E214-muster-shed-s9 "muster_shed=0.5" 1000 ai+r+h --seed 9

Otherwise the position test (about 4.5 hours):

    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E214-muster-shed 30 --threads 6

Record also, from the `--diverge` output, how many of the differing choices are at the Muster stage.

## Arm b: the pick by the board-wide plan (`muster_plan`)

Found after arm a was queued. The fault is less the objective than the horizon: `muster_pick` looks three *turns*
ahead, and a Warbear pair's Giant or Unicorn usually lies beyond that. The board-wide plan of E186 (`planned_growth`:
the value of each land by dynamic programming, depth counted in musters) already follows the lines a person names,
with or without the charge (`--plan-study "..." --musters 6 --enemy 100`):

| Stack | Line | Best lands to stand on |
|---|---|---|
| Titan, 2 Warbears, 2 Warlocks | Giant in the Tundra, twice | Plains 1, 15, 29; Marsh 22, 36 |
| Titan, 2 Trolls, Warbear, 2 Warlocks (the snapshot) | Warbear in the Woods | the same |
| 2 Lions, 2 Centaurs | Minotaur in the Mountains, Minotaur in the Hills, Dragon | the same |
| 2 Trolls, 2 Ogres | Warbear in the Tundra, Warbear in the Woods, Giant | the same |
| 2 Cyclops, 2 Gargoyles | Cyclops in the Brush, Behemoth, Behemoth | the Towers |

Best to worst land differs by about 8% of the value: a direction, weakly.

`muster_plan=N` (off at 0): the real player's muster pick scored by `planned_growth` N musters deep, in place of
`muster_ahead`. On record: `plan_muster` (E199) was this, tested only together with `plan_quiet` (the move override,
-8) and deleted with it; alone it is untested. The snapshot: Centaur at 0, **Warbear at 4 and at 6**. Acts: 24 games
at 8 rollouts, `muster_plan=0` 0 differ, `muster_plan=6` 24 of 24, from the opening: the third Centaur for the Lion
and the third Ogre for the Troll (the Warbear's and the Minotaur's lines), and once a Centaur for a Warlock in a Tower.

It alters every game from the first musters: a game trial, both seed sets (about 2.5 hours each):

    TRIAL_CHUNKS=2 tools/trial.sh E214b-muster-plan "muster_plan=6" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E214b-muster-plan-s9 "muster_plan=6" 1000 ai+r+h --seed 9

Caution for the reading: the AI does not yet route legions to the centre, so a third Centaur may wait long for its
Woods. Behind here would say the line does not pay *for this mover*, not that the line is wrong.

## What would mean what

- Ahead by two errors over both seed sets (or over the 48 positions): adopt, and try 1.
- Level: the pick's objective is not what holds it back; the three-turn horizon (a Warbear pair's Unicorn or Giant
  comes later than that) is the next suspect. Delete the setting unless the user keeps it for the GUI's player.
- Behind: counting musters, crude as it is, wins self-play games; delete.

## Results

Second machine, 1 January 2027, build `641abff` (192 threads, ctest passed). Numbers only.

**Mining** (`results/E214-diverge.log`, 1,987 s): `muster_shed=0.5` differs in **305 of 400** games, every one at the
Muster stage, median turn 27 (1 to 107). That is past 300 games but not at a median turn of 15 or under, so by the
Test section's rule the position test is run, not the game trial.

What differs at the first differing muster, by land (the default's creature, then the setting's): Cyclops to Gorgon
71, Troll to Ogre 41, Ranger to Troll 35, Lion to Centaur 32, Gargoyle to Centaur 23, Ranger to Lion 20, Centaur to
Warlock 19, Troll to Ranger 15.

**Position test** (`results/E214-muster-shed.log`, 6,714 s): 48 positions, spread (median turn 26, 1 to 79), 30 games
each way.

| Measure | Result |
|---|---|
| Mean difference, the setting's muster less the default's | **+0.84 +- 1.73** (0.5 errors) |
| Positions ahead / behind by more than 14 | 7 / 6 |
| Stage | all 48 at a Muster |

### Arm b (`muster_plan=6`)

Second machine, 1 January, build `be597df` (ctest passed, six-game check at `--rollouts 8` ran). Log:
`results/E214b-muster-plan.log`.

| Line-up (usual seeds) | Games | Wins by seat | Lone seat | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `+x`, plain, plain | 1,000 | 27.4 / 34.2 / 35.3 | `+x` 27.4 +- 1.5 | 5.0 and 5.2 (parts of 500: 2,485 s and 2,586 s) | 69 and 72 player-turns |
| `+x`, `+x`, plain | not played | | | | |

`trial.sh` ruled the trial behind at the end of the first line-up (the lone `+x` seat 3.4 errors below the even 32.5)
and did not play the second, so there is no margin. The two parts differ: 31.2 +- 2.1 over the first 500 games
(seed 1), and so 23.6 over the second 500 (seed 2). The seed 9 trial was not run, as in earlier blocks when the first
trial was ruled behind. The run took 5,077 s.

## Verdict (1 January)

- **`muster_shed=0.5`: level.** +0.84 +- 1.73 over 48 spread positions, 7 ahead and 6 behind by more than 14. It changes a
  muster in 305 of 400 games (median turn 27), mostly a first-rank creature or a Gorgon in place of the next rung
  (Cyclops to Gorgon 71, Troll to Ogre 41, Lion to Centaur 32). Not adopted for the trial player. **On in the GUI's two players** (`MasterAiConfig::strong()`): it takes the Warbear in
  the snapshot that started this, and in the 29 December case (a Lion over a second Minotaur, failing again since
  `muster_skip` went off) it musters nothing in place of the Lion.
- **`muster_plan=6`: behind, deleted.** The lone seat won 27.4 +- 1.5 against an even 32.5 (3.4 errors; seed 1 31.2,
  seed 2 23.6). The board-wide plan takes the third Centaur and third Ogre from the opening, and this mover does not then
  walk them to the Woods and Hills, so it gives up the Lion and Troll it would have had. The same lesson as E199: the
  empty-board plan is right about the lines and wrong as a rule for a player that does not follow them.
- So the Centaur-for-Warbear pick is not fixed by a better muster objective alone. What is left is the pair: muster and
  route together (E185's credits were level; E199's override was behind), or the narrow rule for the Titan's legion.
