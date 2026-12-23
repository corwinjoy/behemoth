# E123 — the six games of 22 to 23 December against the current AI

Laptop, 23 December, build `3b7f9c1` (Tower-centre rule, four-hex Titan placement, the attacking
Titan's entry by playouts, caution 0.595). The saves are not in the repository.

## Battles (`game_sim --battles`, 48 fights each by the game's players)

68 battles; the person fought 53 (27 attacks, 26 defences).

| | Person's play | The AI's 48 fights |
|---|---|---|
| Person's attacks, mean margin | 60 | 50 |
| Person's defences, mean margin | -14 | -19 |

The person did better than the AI's mean in 31 of 53. The person's attacks win 82% by the AI's own
fights (4 of 27 under half); the AI's 41 attacks win 71% (11 under half, 6 under a quarter).

## Would the current AI repeat its eleven losing attacks?

`--explain` at the turn of each, three hidden-information seeds (it prints one chosen move a seed,
so "no" below is only "not shown"): repeated on 3 of 3 seeds - Cyclops x3 Gorgon x3 on a Titan
seven-stack (4% by the fights), Gorgon x4 Guardian on Dragon Guardian Minotaur x2 Ranger x2 in the
Brush (17%), Centaur Lion Lion on Cyclops Gargoyle Gargoyle (35%); on 2 of 3 - Lion Lion on Troll
Troll (38%).

## What the estimates make of the Gorgon attack (real fights: 17%)

| Estimate | Attacker wins |
|---|---|
| The quick players' playouts, 16 (the planner's estimate in `--explain`; the GUI uses 12) | 94% |
| The same, 192 playouts | 89% |
| The built-in battle model (what self-play seats use) | 70% |
| The game's players, 48 fights | 17% |

For Ranger x3 Troll x3 on the Titan seven-stack in the Woods the model gives the attacker 2% with
48% mutual; the fights give 17%.

Across the 68 battles the quick players, fought through the game's seats, average the same as the
real ones (attacker wins 74% against 75%) but differ by 25 points or more in 12 and point the
other way in 6, mostly battles with a Titan or with Rangers. Making the quick defender stand back
raises the attacker's mean to 78% (worse for the defender in 14 battles, better in 9).

## Reading

The attacks a person sees as reckless are ones where the planner's estimate of the battle is far
from what the game's fighters do; the fighters have changed (tree search, Titan placement) since
the estimate's players and the model's data were made. E121 refits the model on battles fought by
the game's players; if it predicts those better, the next step is to give it to the GUI's player
too in place of the 12 quick playouts.
