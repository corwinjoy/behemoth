# E106 — leaf playouts only where a creature is prized

The idea: plan by the mean line (it searches deeper) except in a battle where some creature is worth
far more than its points - a Titan, or one the masterboard's stakes prize - and there value the
tree's leaves by playouts with real dice. `tree_playouts_over = R`: playouts only when some fighting
creature's worth is over R times its points. Stakes already cover both sides' creatures.

## Battles (second machine; +x against the game's 4/6 player; wins / outcome)

| Battles | 2 playouts, R = 2 | 4 playouts, R = 2 |
|---|---|---|
| 107 fresh Titan battles (`sampled-titan.txt`) | +0.6% ± 0.7 / −1.7 ± 10.4 | +0.6% ± 0.6 / +6.6 ± 10.1 |
| Titan-defence suite | +1.3% ± 1.0 / +36.7 ± 12.6 | +0.7% ± 0.9 / +25.3 ± 12.0 |
| Challenges | +0.2% ± 0.6 / +8.9 ± 6.7 | 0.0% ± 0.6 / +8.5 ± 8.1 |
| The person's 56 | −0.3% ± 0.6 / −2.7 ± 8.5 | +0.6% ± 0.6 / +2.7 ± 8.1 |

The switch removes E105's loss defending Marsh 140, but the gain shows only on the suite it was first
seen on; on Titan battles nobody had looked at it is level.

## Games (3,000 three-player games each, the lone +x seat's share; even is 33.3)

| Trial | Lone +x seat | Lone plain seat |
|---|---|---|
| 2 playouts, R = 2 | 31.3 ± 0.86 | 33.0 ± 0.86 |
| 2 playouts, R = 1.5 | 31.0 ± 0.86 | 32.9 ± 0.86 |

## Verdict

Behind in games by about two points in both trials (2.3 and 2.7 standard errors), level on fresh
battles. `tree_playouts_over` is deleted with `tree_playouts`.
