# E103 — the person's battles as a yardstick (21 December, laptop)

**The set.** `tests/scenarios/person-battles.tsv`: the 56 battles a person fought in the saved games
of 13-19 December (`game_sim --battles FILE --playouts -1`), as `battle_lab --setups` reads them,
each with the person's side and the margin they got.

**The person against the AI in the same seat** (`game_sim --battles`, 64 fights of each battle by
the deep player on both sides): the person's margin less the AI's mean +15.5 +- 3.1 points a battle
(median +12); 40% of the AI's fights did as well. Under 10% did as well in 10 battles of 56, over 90%
in 5. Rangestrikers are on the person's side in five of the eight widest gaps. The person's
opponents were the AI of the day, at times weaker than today's.

**Is it standing back and shooting?** No. `battle_lab`'s shy player (stands off, shoots, never
closes) in the person's seat against the game's tree player, 30 fights a battle: wins 8% against the
AI's 44% from the same seat; worse in all eight battles where the person's side shoots and the
other does not.

**Reading (with E101).** The person's edge is real, is not in single placements, and is not the
crude stand-off. What it is has still to be read out of the widest-gap battles' records.

## The yardstick corrected, and luck (21 December)

The review's second pass now fights each battle with the game's own players (its battle settings,
its stakes), 48 times, and gives their margin on the person's scale.

| | n | the person's margin less the game's own players' |
|---|---|---|
| all | 56 | +14.5 +- 2.9 |
| the person attacking | 25 | +14.2 +- 3.2 |
| the person defending | 31 | +14.6 +- 4.6 |

The edge is the same on both sides. (In wins: 80% against 75% attacking, 32% against 18% defending.)
Dice: the person's net luck was +0.6 +- 0.7 hits a battle; the widest gaps were lucky battles
(Marsh 140 +8 hits, land 25 +9), but at even luck the gap is still about 14. The six battles between
AIs in the same games had the attacker 14 below today's players - the AI of the day, or chance.
