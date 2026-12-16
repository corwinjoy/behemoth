# E047 — the form of the battle player: three ideas from the literature

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

E038 and E043 say the battle player's budget and its weights are not what limit it. A search of
what is written on placing many units at once (Churchill and Buro's Portfolio Greedy Search,
2013; Justesen and others' Online Evolutionary Planning, 2018; Moraes and Lelis's asymmetric
abstractions, 2018; the battle code of Colossus and of Wesnoth) gave these to try first:

1. go over a finished placement again, one creature at a time, with the others where they
   ended up (the hill-climbing that PGS and OEP have in common);
2. stop each playout after a round or two and score the position (OEP found one-turn rollouts
   best);
3. have the playouts played by something better than the one-ply player (what a learned
   evaluation would amount to) - here, as a diagnostic, by players that plan by playouts of
   their own.

## First looks (laptop, 16 December)

The deep player with the change against the deep player without, 600 battles each way round
over the 300 battles of `tests/scenarios/sampled.txt` (`battle_lab --batch 2 --compare`); the
edge is the changed player's.

| Change | Edge in wins, % | s.e. | Edge in outcome score | s.e. |
|---|---|---|---|---|
| placements gone over once more | -0.1 | 0.8 | -5.7 | 7.6 |
| placements gone over three times more | 0.0 | 0.8 | -2.7 | 7.7 |
| playouts stop after 1 round | -1.7 | 0.9 | -29.8 | 8.6 |
| playouts stop after 2 rounds | -0.3 | 0.9 | -4.2 | 7.8 |
| playouts stop after 3 rounds | -0.9 | 0.9 | -12.9 | 8.6 |
| playouts played by planning players (`--x-nested 1`), both with 4 outer playouts | +1.5 | 0.9 | +12.6 | 9.0 |

Going over the placements changes nothing and short playouts are level or behind: both removed
from the code. Playouts by planning players are on the ahead side at many times the cost; the
big machine measures that one properly (it is a ceiling for a learned evaluation, not a player).

The one-ply player is 8.7% of battles behind the deep one (E038) and nothing tried since is
worth 2%: on battles taken from games, most are decided by who meets whom.
