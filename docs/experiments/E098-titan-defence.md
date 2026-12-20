# E098 — a Titan legion attacked by legions that cannot win (20 December)

Asked for after the two games of 19 December: the defender has two aims, to keep its Titan alive and to keep the creatures it musters with (a Lion, a Cyclops), against attackers that come to hurt it and die - a Cyclops or two, three Rangers, a small legion that will summon an Angel.

## The battles

`tests/scenarios/titan-defence.txt`: Titan, 2 Gargoyles, 2 Centaurs, Lion, Cyclops (a power-6 Titan; no stakes, so the Titan counts 1000 over its points) in the Plains, the Brush and a Tower, against seven attackers. `battle_lab --batch` now prints, for each side, the share of each kind of creature that died.

40 battles each; attacker the tree player (4 deep, risk 0.5); defender the tree player (6 deep) or the old 16-playout player.

| Ground | Attacker | Defender | Titan dead | Creatures lost of 7 | Lion dead | Cyclops dead |
|---|---|---|---|---|---|---|
| brush | cyclops | playouts | 0% | 0.42 | 5% | 5% |
| brush | cyclops | tree | 0% | 1.02 | 2% | 0% |
| brush | cyclops cyclops | playouts | 0% | 1.62 | 15% | 10% |
| brush | cyclops cyclops | tree | 0% | 2.05 | 12% | 8% |
| brush | cyclops cyclops gargoyle gargoyle gargoyle + Angel | playouts | 65% | 5.90 | 82% | 80% |
| brush | cyclops cyclops gargoyle gargoyle gargoyle + Angel | tree | 70% | 6.10 | 95% | 85% |
| brush | gorgon gorgon cyclops cyclops + Angel | playouts | 88% | 5.88 | 88% | 65% |
| brush | gorgon gorgon cyclops cyclops + Angel | tree | 82% | 5.72 | 78% | 62% |
| brush | lion lion lion centaur | playouts | 0% | 2.12 | 55% | 38% |
| brush | lion lion lion centaur | tree | 0% | 2.38 | 42% | 20% |
| brush | ogre ogre ogre troll + Angel | playouts | 8% | 3.60 | 58% | 50% |
| brush | ogre ogre ogre troll + Angel | tree | 5% | 3.40 | 72% | 52% |
| brush | ranger ranger ranger | playouts | 2% | 2.73 | 55% | 10% |
| brush | ranger ranger ranger | tree | 2% | 2.92 | 22% | 12% |
| plains | cyclops | playouts | 2% | 0.42 | 15% | 0% |
| plains | cyclops | tree | 2% | 0.30 | 2% | 0% |
| plains | cyclops cyclops | playouts | 0% | 1.25 | 10% | 8% |
| plains | cyclops cyclops | tree | 0% | 1.60 | 22% | 8% |
| plains | cyclops cyclops gargoyle gargoyle gargoyle + Angel | playouts | 58% | 6.10 | 90% | 85% |
| plains | cyclops cyclops gargoyle gargoyle gargoyle + Angel | tree | 55% | 5.62 | 78% | 78% |
| plains | gorgon gorgon cyclops cyclops + Angel | playouts | 72% | 6.05 | 92% | 70% |
| plains | gorgon gorgon cyclops cyclops + Angel | tree | 88% | 6.25 | 88% | 88% |
| plains | lion lion lion centaur | playouts | 0% | 2.70 | 48% | 20% |
| plains | lion lion lion centaur | tree | 0% | 3.15 | 25% | 28% |
| plains | ogre ogre ogre troll + Angel | playouts | 22% | 4.47 | 70% | 68% |
| plains | ogre ogre ogre troll + Angel | tree | 10% | 3.67 | 70% | 48% |
| plains | ranger ranger ranger | playouts | 0% | 3.35 | 65% | 15% |
| plains | ranger ranger ranger | tree | 2% | 3.45 | 40% | 25% |
| tower | cyclops | playouts | 0% | 0.33 | 30% | 0% |
| tower | cyclops | tree | 0% | 0.20 | 5% | 0% |
| tower | cyclops cyclops | playouts | 0% | 0.97 | 10% | 18% |
| tower | cyclops cyclops | tree | 0% | 1.40 | 12% | 15% |
| tower | cyclops cyclops gargoyle gargoyle gargoyle + Angel | playouts | 15% | 3.30 | 48% | 45% |
| tower | cyclops cyclops gargoyle gargoyle gargoyle + Angel | tree | 30% | 4.60 | 72% | 80% |
| tower | gorgon gorgon cyclops cyclops + Angel | playouts | 38% | 3.65 | 48% | 52% |
| tower | gorgon gorgon cyclops cyclops + Angel | tree | 32% | 4.65 | 92% | 82% |
| tower | lion lion lion centaur | playouts | 5% | 1.12 | 10% | 2% |
| tower | lion lion lion centaur | tree | 0% | 1.65 | 22% | 15% |
| tower | ogre ogre ogre troll + Angel | playouts | 8% | 1.65 | 22% | 38% |
| tower | ogre ogre ogre troll + Angel | tree | 15% | 3.00 | 60% | 58% |
| tower | ranger ranger ranger | playouts | 0% | 2.15 | 12% | 0% |
| tower | ranger ranger ranger | tree | 0% | 1.52 | 12% | 0% |

Averages over those runs:

| Attackers | Defender | Titan dead | Creatures lost of 7 | Lion dead | Cyclops dead |
|---|---|---|---|---|---|
| No Angel (12 runs) | tree | 0.5% | 1.80 | 18% | 11% |
| No Angel (12 runs) | playouts | 0.8% | 1.60 | 28% | 10% |
| Angel to summon (9 runs) | tree | 43.0% | 4.78 | 78% | 70% |
| Angel to summon (9 runs) | playouts | 41.6% | 4.51 | 66% | 61% |

Without an Angel the Titan is safe; the cost is one or two creatures. With an Angel to summon the Titan is lost in two battles of five. The plainest case: three Ogres and a Troll with an Angel to come take the Titan of the seven in 10-23% of battles in the Plains, and four of its creatures.

## The battle from the simulator (snapshots of 20 December, 03:12 and 03:30)

`woods bottom A: lion lion troll angel troll | D: centaur ogre ogre titan centaur gargoyle | reinforce=centaur`, 40 battles a pairing:

| Attacker | Defender | Attacker wins | Titan dead |
|---|---|---|---|
| playouts | playouts | 65.0% | 65% |
| playouts | tree | 90.0% | 90% |
| tree | playouts | 65.0% | 70% |
| tree | tree | 72.5% | 75% |

- The simulator played both sides with the old 16-playout player, not the tree player of the game's AI seats. It now takes `MasterAiConfig::strong().battle`.
- The Titan sealed into the corner D6 by script (guards on C5 and D5, the rest in front) and held there all seven rounds: dead in 92-98% of battles; with the AI taking over from round 2, 82-88%. Standing still in a corner is no answer here: the attacker kills the guards one at a time.
- The placement that won in the second snapshot (Titan on F4 behind Ogres on E4 and F3; Centaurs C5 and D5, Gargoyle D6), set by script, 60 battles: with the tree defender taking over from round 2 the Titan dies in 70% against the tree attacker (75% without the script) and 97% against the playout attacker; held all seven rounds, 85% and 88%. The battle favours the attacker whatever the opening.
- The passive attacker of the second snapshot (it went back to its own edge for rounds 3 to 5) is the playout player. Time losses in 40 battles against the playout defender: 3 for the playout attacker, 1 for the tree attacker.

## Where the search goes wrong

A private build printed the tree's value for every root placement (seed 14 of that battle, where the Titan left a corner in round 2 and died in the same round):

- Round 1: the placement chosen (+476) leaves a hex beside the Titan open; the one-ply evaluation, which has the Titan-exposure term, rated it -1328. The tree's leaves are material only.
- Round 2: every placement is worth -880 to -1340: on mean dice the Titan is lost whatever the defender does. It takes the least bad, the Titan out to fight the Angel (-881), and not the one that keeps it in the corner (-1262 to -1338): the values differ by what is taken down with it, not by how long or how likely the Titan is to live.
- On mean dice the Titan and a Gargoyle kill an Angel (4.33 hits a phase against its 6) a blow before it kills the Titan (3 a phase against 6). With real dice that race is near even. The risk charge sees one blow at a time: six hits from one roll of six dice, 1.6%.

## Tried: the Titan's chance of death followed down the whole line (`tree_joint`)

The chances of each count of real hits on a Titan are carried down the line of the search and every blow on it added in, in place of the blow-by-blow charge (E095's version reset at every maneuver). 60 battles a cell, the defender under trial against the playout attacker:

| Battle | As it is | Joint, risk 0.5 | Joint, risk 1 |
|---|---|---|---|
| Woods: Lions, Trolls, Angel | 90% | 80% | 77% |
| Plains: 2 Cyclops, 3 Gargoyles + Angel | 48% | 68% | 60% |
| Brush: the same | 77% | 73% | 75% |
| Plains: 3 Ogres, Troll + Angel | 23% | 23% | 10% |
| Brush: the same | 10% | 10% | 7% |
| Tower: the same | 12% | 20% | 13% |
| Plains: 3 Lions, Centaur | 2% | 2% | 2% |
| Plains: 2 Cyclops | 0% | 0% | 0% |
| Plains: Cyclops | 0% | 0% | 0% |
| Mean Titan dead | 29.1% | 30.7% | 27.1% |
| Mean creatures lost | 3.64 | 3.67 | 3.67 |

Level: deleted. It follows the mean line's blows only, so an Angel the mean kills on schedule is counted for the blows the mean gives it, and that is the error.

## Played by hand (Claude as the defender)

Plains, the seven against three Ogres and a Troll with an Angel to summon, seed 11, against the tree attacker. The Titan sealed into corner A1 behind two Gargoyles and the Cyclops; Lion and Centaurs in front. Won in round 5 with the Titan on 5 hits of 6 and four creatures lost (both Centaurs, the Lion, a Gargoyle) - the AI's own average here is 4.3 lost. What it showed:

- Three guards round the Titan leave three creatures to fight four. The front was taken apart two-on-one: a Centaur dies to a Troll and an Ogre in one phase four times in ten.
- Against Ogres and Trolls (skill 2) the Titan is the best fighter of the legion, not a piece to hide: they hit it on sixes, it hits them on twos. The Angel is what makes it unsafe, and the Angel comes with the first defender killed.
- When the Titan did come out, to kill a pinned Ogre, it took 5 hits from 20 dice needing sixes (3.3 expected) and lived by one.

### As the attacker, the Woods battle (seed 21, against the tree defender)

- Round 1 the defender left D5 open beside its Titan on D6; round 2 it closed it (an Ogre to D5) and sent an Ogre and a Centaur out. I kept the Angel off the Titan and used it on the Centaur that had come out, where nothing else could touch it.
- Round 3 the defender took both guards away to fight (the Ogre from D5 to B4, the Gargoyle from C5 to C2). The Angel, still free, landed on C5 beside a Titan with nobody next to it.
- The Angel hit 2 and 2 and died; the Titan, on 4 of 6 and alone, fell to a Lion and a Troll in round 5 (mutual elimination).

So the fault is the defender's, and it is the one named above. On mean dice the Titan and a dying Ogre kill a wounded Angel in the strike-back of the turn it lands (4 hits against the 4 it has left), so the Angel is worth one blow of 3 and the guards are free to go. With real dice the Angel lives to strike again about one time in three, and the Titan that survives is left wounded and alone.

## On trial (queued for the big machine)

- `battle_tree_worst` Z: with a Titan of its own in the fight, a placement is worth half its value on mean dice and half its value on the same search with every roll Z deviations against the player (blows on its creatures up, its own blows down). The race the mean wins by a blow is lost in that world, so the guards stay. Costs a second search at the root, and no pruning there.
- `battle_tree_leaf`: the tree's leaves are scored by the one-ply evaluation - what the enemy can reach next, one enemy to a hex so that a bottleneck counts, a Titan's danger and exposure, ground - and not by material alone.
- `tools/titan_defence.sh NAME BATTLES [options]` runs the suite for one variant: the game's tree player attacks (`battle_lab --tree-all`), the same player with the options defends.

Laptop first look at `battle_tree_worst` (60 battles a cell, the defender under trial against the playout attacker; the cells that finished): the Woods 90% as it is, 87% at 0.5, 97% at 1; Plains, 2 Cyclops and 3 Gargoyles with an Angel 48%, 68%, 70%; Plains, 3 Ogres and a Troll with an Angel 23%, 12%, 20%; the Brush, the same 10%, 17%, 10%. Nothing in it at this size (a cell's error is 6 points); the 300-battle runs will say.
