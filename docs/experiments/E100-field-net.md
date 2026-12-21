# E100 — a faster, truer picture of the battlefield: options, and a learned evaluator (20 December)

The tree search (E084 on) is the game's battle player, and it is slow where it matters: at depth 4 to 6
it sees a handful of placements a side, on mean dice, and values what it finds by the creatures left
standing. E098 showed what that misses - a Titan uncovered while a flier is free, a bottleneck not
taken - and four changes to the search itself tested level. This is the plan for the next step.

## The options

| | What | What the GPU does | What it would fix | Cost and risk |
|---|---|---|---|---|
| A | The battle as tensors: thousands of battles played at once with real dice | Everything: movement as repeated min-plus products of a 27 x 27 cost matrix (masked by who stands where), contact and strike numbers as table look-ups, line of sight as bit masks | Mean-dice blindness: a placement's real chance of losing the Titan | A second rules engine that must match the first (carries, summons, musters, the clock). And more playouts did not help the old player (E038): the playout's own play is the limit |
| B | A wide one-turn search: thousands of whole placements scored, not 6 to 8 | Scores them in one batch | The right placement not being among the candidates | Needs something good to score them with - which is C |
| C | A learned evaluator: a small network that says, of a battle in progress, how likely each creature is to be kept | Fits it (the laptop's, or none: it is small) | The leaves of the search: material only today | The data is the present player's battles - see "the circle" below |
| D | Small endgames solved outright (two or three creatures a side, real dice, best play) | The table arithmetic | Targets for C that owe nothing to the present player | Not sized; may be too large |

**C first**, because it needs no new engine, reuses what is here (real-game battle setups, the lab, the
loop of E027), and a good evaluator is what B and a shallower, faster search both need. A is built only
if C runs short of battles; D if C stalls.

## C in detail

**What the network says.** Read at the start of a maneuver: for every creature on the field, the chance
that its owner still has it when the battle is over; and one number more, the points to come and the
worth of creatures still to arrive (in hundreds, the attacker's counted +). A leaf of the search is
then worth

    100 x extra  +  sum over creatures of  (its stake) x (its chance of being kept),  the attacker's +, the defender's -

which is exactly what a finished battle is worth to the search today, in expectation. So the Titan's
risk and the worth of a key mustering piece are not weights to tune: they are the masterboard's stakes
times a chance the network has learned from how battles end.

**What it reads** (`ai/field_net.cpp`, 20 features a creature, 19 of the battle). Of a creature: whose
it is and whether that side moves next, power, skill, hits left, flier, rangestriker, Titan; how many
enemies are striking it and their expected hits in lives of this creature; its own best blow; friends
beside it; how many more enemies could come beside it next turn and how many of the hexes beside it
they could come to (the hole beside a Titan, the bottleneck); height; depth from its own edge. Of the
battle: round, who moves, Angel still to summon, muster still to come, first blood, numbers, terrain.
All of it from the engine's own queries (reach, contact, strike dice and numbers), so slopes, walls and
bramble are in the numbers and the network is the same for every terrain.

**Its shape.** Each creature's features make a token; tokens are summed by side; a creature's chance is
read from its own token and the two sums. Three small layers, 32 wide, about 9,000 weights, run by hand
in C++ from a file (`--field-net FILE`); no GPU when playing.
`ponytail:` no attention between creatures - who threatens whom is in the features only. Attention steered by reach, as the position judge has, is the upgrade if the fit stalls.

**The data.** `battle_lab --record` plays battles whose setups come from real games
(`game_sim --record-battles`), both sides the game's tree player with the Titan staked as in a game,
and writes the field at the start of every maneuver with how the battle ended.

**The circle, and what breaks it.** Battles by the present player teach how battles go when both sides
play as it does. Three things work against that:
1. *Exploration*: 15% of maneuvers take one of the candidate placements at random (`--explore`), so the
   data holds placements the player would not choose, with their real outcomes.
2. *Iteration*: the search with the network at its leaves is a different player; its battles are the
   next generation's data. This is E027's loop, which gained for two generations on the position judge.
3. *The gate is whole games*, not battles and not the fit: a network is kept only if the player using it
   wins more games.
What this does not cure: a good placement followed by poor play looks poor (E098's scripted placement).
Iteration has to grind that out, and may stall; D is the answer if it does.

## The loop

    tools/field_loop.py --name A --hours 8

Once: the battle setups of 1,500 games. Then each generation:
1. 150,000 battles recorded, leaves by the best network so far (material while there is none);
2. a candidate fitted to the last three generations (`train/field_net.py`);
3. the candidate against the best in games, 3,000 a line-up (`ai+r+h+f` seats use `--field-net`);
4. ahead: it is the best, committed to `results/E100-nets/`, and measured against the player with no network.
The log is `results/E100-loop-A.log`, pushed every generation. A second machine can run `--name B`; each
tries the other's promoted networks.

**What to look at after eight hours**: the margins against the player with no network (anything under
about 2 is noise at this size); whether the held-out log-loss falls from generation to generation; and
then, by hand, the Titan-defence suite with the best network:

    tools/titan_defence.sh E100-suite 300 --field-net docs/experiments/results/E100-nets/<best>.net

**If nothing is promoted**: the fit line says whether the network learns at all (log-loss well under
"guessing"); if it does and still loses games, try it at a shallower search (`--x battle_tree=2`), where
a better leaf should matter most and the player is several times faster.

## Checks made on the laptop

- The C++ network and the training script give the same numbers on recorded rows
  (`battle_lab --field-net F --field-check ROWS` beside `train/field_net.py --check`).
- Default play is untouched: with no network and `explore` 0 the new code is not reached.

## Laptop first look (20 December)

6,000 battles from the setups of 150 games, 41,560 rows. Held-out log-loss of "kept": 0.634 guessing the share kept (33%), 0.452
after the loop's 8 epochs, 0.385 after 24 - the features do say who survives; 8 epochs is too few for a set this small (the big
machines' generations are some 25 times larger). The tree player with the 24-epoch network at its leaves against the same player
with material there, 600 battles each way of the sampled suite: +0.3% wins (s.e. 0.9), +12.1 of outcome (s.e. 8.6). Level, and
not worse, from a network fitted to very little.

## Titan-defence suite with loop A's best network (laptop, 21 December)

`tools/titan_defence.sh E100-suite-A-g1 100 --field-net docs/experiments/results/E100-nets/A-g1.net`:
the network at the defender's leaves, the tree player attacking, 22 battles, 100 fights each.

| defender's leaves | Titan dead | creatures lost |
|---|---|---|
| material (E098 base, 300 fights) | 21.9% | 3.15 |
| A-g1.net (100 fights) | 21.5% | 3.02 |

Level, battle by battle as well as in the mean. With the games gate level too (best against no
network +0.6 and +1.0 of 3,000 games), the network at this size plays as material does.
