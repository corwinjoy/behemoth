# E090 — the tree defends the Tower badly at 4 (19 December, laptop)

**Question.** Where is the tree player weaker than the 16-playout player it replaced, and why?

**By battlefield** (the 300 sampled battles split by terrain, `--compare --batch 6`, tree at 4 with
the charge at 0.5 against deep): every terrain level within two standard errors except the Tower,
-4.7% +- 2.6 on 15 scenarios.

**The Tower at four times the sample** (15 scenarios x 24 each way; share the attacker wins):

| | tree attacking | tree defending |
|---|---|---|
| deep against itself | 29.2 | 29.2 |
| tree at 4, charge 0.5 | 35.4 | 44.6 |
| tree at 4, no charge | 31.7 | 44.4 |
| tree at 6, charge 0.5 | 35.4 | 34.9 |
| tree at 4, leaves by `evaluate()` | 32.6 | 51.0 |
| tree at 4, leaves + the next exchange x1 | 36.7 | 43.3 |
| tree at 4, leaves + the next exchange x0.5 | 36.0 | 43.5 |

The tree attacks the Tower better than the playouts did and defends it much worse. Watched: the
defender leaves the walls on round 2 to strike first (Guardian, Cyclopes, Gargoyles in three
battles); four maneuvers show the first blows and not what follows outside the walls. Not the
kill-risk charge (same without it); not mended by positional leaves (worse, also -1.3% +- 1.0 on the
sampled set) nor by counting the standing contacts' next exchange (level). Only depth helped.

Also measured, the tree defending, 200 battles (survives = wins + time loss): Volcano 52.5% (46.5%
before the tree), Marsh 140 15.5% (7%); against the tree attacking, 50% and 19.5%.

**Trial.** `tree_defend = N`: the defender alone searches N deep. In games and battles on the big
machine below.

**Laptop, the Tower with only the defender deeper** (same 15 x 24): the attacker wins 34.9% against
the defender at 6 and 35.0% at 8 (44.6% at 4, 29.2% against the deep player). Depth takes back two
thirds of the gap and then stops: the rest is not the horizon.
