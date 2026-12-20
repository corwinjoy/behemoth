# E099 — the attacker keeps its most mobile creature free (20 December)

The claim, from watching the simulator: the attacker sends its Angel in at once, where it is pinned; better to send the lesser creatures first and land the flier (or any fast creature) where a hole opens. The search may undervalue being able to choose.

`BattleAiConfig::tree_reserve`: the attacker's portfolio gets one more placement, in which its most mobile creature not yet in contact (a flier first; with 2, failing a flier, a creature of skill 4) stays out of contact. With 4, a diagnostic, in rounds 1 and 2 the attacker must play such a placement.

80 battles a cell, the tree attacker against the playout defender; the share the attacker wins, and its mean outcome:

| Battle | As it is | Offered: flier | Offered: flier or fast | Forced, rounds 1-2 |
|---|---|---|---|---|
| brush: gorgon gorgon cyclops cyclops + Angel to summon | 75.0%, +910 | 66.2%, +796 | 66.2%, +796 | 77.5%, +945 |
| hills: angel ogre ogre ogre troll | 35.0%, -18 | 30.0%, -29 | 30.0%, -29 | 40.0%, +2 |
| marsh: angel cyclops cyclops gargoyle | 72.5%, +60 | 70.0%, +50 | 70.0%, +50 | 45.0%, +16 |
| plains: angel lion lion centaur centaur | 87.5%, +90 | 90.0%, +95 | 90.0%, +95 | 46.2%, +12 |
| plains: cyclops cyclops gargoyle gargoyle gargoyle + Angel to summon | 41.2%, +624 | 30.0%, +509 | 30.0%, +509 | 45.0%, +630 |
| woods: lion lion troll angel troll | 67.5%, +762 | 67.5%, +762 | 67.5%, +762 | 66.2%, +833 |

(Share of battles the attacker wins, then its mean outcome; where the defender has a Titan the outcome counts it at 1000.)

- Offered to the search, it is not taken up: identical play in the Woods, the Marsh and the Plains, and no gain in the two battles where play differs (within the error of 80 battles, about 5 points).
- Forced for two rounds it costs the open battles dearly - 46% for 88% in the Plains, 45% for 72% in the Marsh: an Angel idle for two rounds of seven is a quarter of the attack. Against a Titan's legion it is level or a little ahead (the Woods +833 for +762 of outcome, the Brush 77.5% for 75.0%).

## Which creature the attack misses most (the Woods battle, 100 battles a cell)

| Attacker | Tree players: attacker wins, mutual | Playout players: attacker wins, mutual |
|---|---|---|
| Lion, Lion, Troll, Troll, Angel | 79%, 7% | 68%, 6% |
| without a Lion | 51%, 8% | 49%, 10% |
| without a Troll | 47%, 15% | 45%, 12% |
| without the Angel | 4%, 5% | 2%, 3% |

A Lion and a Troll are worth the same to this attack, within the error (5 points). The Angel is the attack: without it the Titan dies one battle in eleven.

## By hand

Played as the attacker (E098, "As the attacker"): the Angel was not held back idle - it picked off a Centaur where nothing else could reach it - but it was never committed where it could be pinned, and it was free when the defender took its guards off the Titan in round 3. That is the form of the idea that worked: stay unpinned, not stay back.

## Verdict

`tree_reserve` deleted: not taken up when offered, a heavy loss when forced. What the claim does describe is a fault of the defender - it uncovers its Titan while a flier is still free - and that is E098's business.
