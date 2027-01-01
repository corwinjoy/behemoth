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

## What would mean what

- Ahead by two errors over both seed sets (or over the 48 positions): adopt, and try 1.
- Level: the pick's objective is not what holds it back; the three-turn horizon (a Warbear pair's Unicorn or Giant
  comes later than that) is the next suspect. Delete the setting unless the user keeps it for the GUI's player.
- Behind: counting musters, crude as it is, wins self-play games; delete.

## Results

(none yet)
