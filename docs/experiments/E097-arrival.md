# E097 — the tree's leaves count the defender's muster still to come

**Question.** A leaf of the battle tree is scored by the creatures on the field. A defender whose
search ends before round 4 sees no difference between reaching its muster and dying a maneuver
short of it. Does counting the creature its living can still muster (`battle_tree_arrival`) help?

**Where it came from.** The 118-turn game of 19 December, move 1089: a person held land 1 (Plains)
with Ranger Ranger Ranger against Ranger Ranger Troll Troll, mustered a fourth Ranger in round 4
and won. In `battle_lab`, 40 battles, `reinforce=ranger`:

| attacker | defender | defender wins | defender mustered | mean last round |
|---|---|---|---|---|
| playouts (deep) | playouts (deep) | 55.0% | 70.0% | 4.42 |
| playouts | tree 4, defender 6, risk 0.5 | 40.0% | 50.0% | 3.70 |
| tree | tree | 60.0% | 67.5% | 4.40 |
| tree | playouts | 50.0% | 67.5% | 4.28 |

Against the old attacker the tree defender is done before round 4 in half its battles.

## Verdict (20 December): withdrawn before the big run

With `battle_tree_arrival` at 1 and at 2 the tree defender plays this battle move for move as
without it (40.0% wins, mustered 50.0%, last round 3.70 each time). The credit is the same at every
leaf where any Ranger lives, and by its second maneuver the search already reaches round 4 and
makes the muster itself. The setting is deleted and the game trials taken off the queue. The table
above is also thinner than it reads: 40% against 55% over 40 battles is under two standard errors.
