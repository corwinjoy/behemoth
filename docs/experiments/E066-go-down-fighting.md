# E066 — a side that cannot win goes down fighting

**From play (16 December).** A defender's last Cyclops, attacked by Gorgons that stood back and
shot, kept away and was shot dead without striking a blow. Seen in several battles against
rangestrikers.

**Reproduced (laptop).** `battle_lab --attacker shy` is a new attacker that stands back and shoots
and never closes; `--stakes A,D` tells the battle players each creature is worth A (attacker) or
D (defender) times its points to the game, as a real game does. Lone Cyclops against three
Gorgons (Plains) and against three Gorgons and a Behemoth (Brush), 10 battles each:

| defender | never struck a blow |
|---|---|
| as it is, no stakes | 4 of 10 (Plains), 4 of 10 (Brush) |
| as it is, its creature worth 5 times its points | 10 of 10, 10 of 10 |
| with `wounds=0.3`, the same stakes | 2 of 10, 3 of 10 |

**Why.** Every placement the planner considers is built by an evaluation that will not walk a
creature into a blow it does not survive, and the more the creature is worth to the game the less
it will: with much at stake the charge is never even a candidate (two candidates, run and stay,
both -69.0 in the playouts). Rangestrikes in the enemy's turn are not in that evaluation, so the
corner looks safe.

**Setting.** `BattleWeights::wounds` (`--xw wounds=`, in games `--x battle_wounds=`), off at 0. With
it (a) one more candidate placement in which each creature goes where it can do most harm now,
whatever becomes of it, and (b) in a playout's score, that share of the value of the hits left on
the enemy's survivors, which breaks the tie between ways of losing in favour of the one that
fought. Wounds heal after a battle, so the credit is small by design.

**Not this.** Counting rangestrikers as a threat everywhere (tried first) made the Cyclops run
further. Rangers cannot stand off a Cyclops on open ground: their range is four hexes counting both
ends, exactly what a Cyclops covers to reach them; against two Rangers the lone Cyclops does close
and strike (0 of 10 never struck), and loses.
