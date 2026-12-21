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

## Big run

### Loop B (first machine)

`tools/field_loop.py --name B --hours 8`, 192 threads, built at ff4752c, 20 December 22:17 to
21 December 04:17 UTC. Loop B ran on the first machine and A on the second at the user's word (the
queue has them the other way round). It stopped by itself after 6.0 hours and 4 generations, with
no time left for a fifth; nothing failed. Log: `results/E100-loop-B.log`; networks in
`results/E100-nets/`. Each generation records 150,000 battles; margins are of 3,000 games a
line-up, +- 1.2.

| generation | leaves while recording | battles a second | rows fitted | held-out log-loss | margin against the best | promoted | margin against no network |
|---|---|---|---|---|---|---|---|
| 0 | material | 64.6 | 1,000,391 | 0.3566 | +1.4 | yes | not measured |
| 1 | `A-g0.net` | 56.9 | 1,973,108 | 0.3546 | +0.2 | yes | +1.0 |
| 2 | `B-g1.net` | 57.1 | 2,943,336 | 0.3507 | -2.9 | no | |
| 3 | `A-g1.net` | 56.6 | 2,915,048 | 0.3517 | +1.3 | yes | +3.2 |

Guessing the share kept gives a log-loss of 0.632 to 0.637 on the same held-out rows.

Loop A's networks tried here before a generation:

| network | margin against the best here | taken |
|---|---|---|
| `A-g0.net` (before generation 1) | +0.6 | yes |
| `A-g1.net` (before generation 3) | +1.5 | yes |

What the numbers show, without a verdict:

- The best at the end, `B-g3.net`, is +3.2 against the player with no network (2.7 standard
  errors): lone trial seat 33.4, lone other seat 30.2. The earlier measure, `B-g1.net`, was +1.0.
- Of the gate margins only generation 2's is beyond two standard errors, and it is behind (-2.9);
  the three promotions were by +1.4, +0.2 and +1.3, each level by the rule (the loop promotes on
  any margin above 0).
- Held-out log-loss fell from 0.3566 to 0.3507 as the rows grew from one to three million, and
  was 0.3517 at generation 3.
- Recording runs at about 57 battles a second with a network at the leaves, 65 with material.

### Loop A (second machine)

`tools/field_loop.py --name A --hours 8`, 192 threads, built at 5937cf1, 20 December 22:17 to
21 December 06:32 UTC. It stopped by itself after 8.2 hours and 6 generations; nothing failed.
(A loop named B was started here first, as the queue has it, and stopped after two minutes when
the user said A; its two files were removed and never pushed.) Log: `results/E100-loop-A.log`;
networks in `results/E100-nets/`. The setups are 14,625 battles from 1,500 games. Each generation
records 150,000 battles; margins are of 3,000 games a line-up, +- 1.2 as in loop B's table
(`field_loop.py`'s own header says "about 1.7").

| generation | leaves while recording | battles a second | rows fitted | held-out log-loss | margin against the best | promoted | margin against no network |
|---|---|---|---|---|---|---|---|
| 0 | material | 65.0 | 1,004,837 | 0.3572 | +1.2 | yes | not measured |
| 1 | `A-g0.net` | 57.3 | 1,980,286 | 0.3535 | +2.7 | yes | +0.6 |
| 2 | `A-g1.net` | 56.6 | 2,955,841 | 0.3523 | -0.2 | no | |
| 3 | `B-g1.net` | 57.0 | 2,924,947 | 0.3529 | -0.2 | no | |
| 4 | `B-g1.net` | 57.3 | 2,923,989 | 0.3516 | -0.2 | no | |
| 5 | `B-g1.net` | 57.3 | 2,923,655 | 0.3527 | +0.6 | yes | +0.8 |

Generation 0's "best" is the player with no network, so its +1.2 is also a margin against no
network. Guessing the share kept gives a log-loss of 0.631 to 0.635 on the same held-out rows.

Loop B's networks tried here before a generation:

| network | margin against the best here | taken |
|---|---|---|
| `B-g1.net` (before generation 3, against `A-g1.net`) | +2.7 | yes |
| `B-g3.net` (before generation 5, against `B-g1.net`) | -1.0 | no |

Neither loop pulled the other's generation 0 network in time to try it before generation 1 here.

What the numbers show, without a verdict:

- The best at the end, `A-g5.net`, is +0.8 against the player with no network (0.7 standard
  errors): lone trial seat 33.6, lone other seat 32.8. The earlier measures here were +1.2
  (`A-g0.net`) and +0.6 (`A-g1.net`).
- Two gate margins are beyond two standard errors, both +2.7 (2.2 standard errors): `A-g1.net`
  over `A-g0.net`, and `B-g1.net` over `A-g1.net`. The three generations after that were each
  -0.2, and generation 5 was promoted on +0.6.
- `B-g3.net`, which measured +3.2 against no network on the first machine, was -1.0 here against
  `B-g1.net`, which measured +1.0 there.
- Across both loops there are six margins against no network, one for each of six networks: +1.2, +0.6,
  +0.8 here and +1.4, +1.0, +3.2 on the first machine. All are above 0; one is beyond two
  standard errors.
- Held-out log-loss fell from 0.3572 to 0.3535 with the second million rows and has been
  between 0.3516 and 0.3529 since, with about 2.9 million rows fitted each time.
- Recording runs at about 57 battles a second with a network at the leaves, 65 with material; a
  generation takes about 67 minutes, or 90 with a network from the other loop to try and a
  promotion to measure.
