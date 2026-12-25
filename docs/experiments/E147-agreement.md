# E147 — which settings play the person's turn

`tools/agree.sh NAME "x-settings"` replays the 24 games in `tests/games` and counts, over the person's 527 movement
phases that replay, how often the player with those settings plays the same whole turn (16 rollouts unless said;
one standard error is about 1.9 points). Laptop, 24 seconds a setting.

| Setting | Same turn | Where different: rated ahead / behind |
|---|---|---|
| E147-g5 `hold_doubt=100` | 169 (32.1%) | 27 / 212 |
| E147-g4 `hold_doubt=3` | 151 (28.7%) | 13 / 253 |
| E147-r64 `` | 147 (27.9%) | 11 / 313 |
| E147-g3 `caution=0` | 145 (27.5%) | 27 / 238 |
| E147-g10 `points=0.2,enemy_loss=0.2` | 144 (27.3%) | 15 / 249 |
| E147-g15 `muster_third=0` | 144 (27.3%) | 14 / 262 |
| E147-g2 `caution=0.3` | 143 (27.1%) | 17 / 255 |
| E147-g9 `points=0.35,enemy_loss=0.35` | 143 (27.1%) | 16 / 258 |
| E147-g1 `caution=0.5` | 143 (27.1%) | 14 / 263 |
| E147-g13 `fitted_worth=1,muster_future=5,muster_stock=0.1` | 142 (26.9%) | 31 / 242 |
| E147-g6 `centre_rung=2` | 142 (26.9%) | 16 / 249 |
| E147-g7 `prey_doubt=1` | 142 (26.9%) | 14 / 267 |
| E147-plain `` | 142 (26.9%) | 14 / 264 |
| E147-g18 `ground=0.3` | 142 (26.9%) | 14 / 264 |
| E147-g12 `fitted_worth=1` | 141 (26.8%) | 29 / 247 |
| E147-g8 `titan_doubt=2` | 140 (26.6%) | 15 / 264 |
| E147-g11 `muster_future=5` | 140 (26.6%) | 13 / 260 |
| E147-g14 `fitted_worth=1,muster_future=5,muster_stock=0.1,muster_worth=1` | 139 (26.4%) | 30 / 230 |
| E147-r0 `` | 139 (26.4%) | 0 / 0 |
| E147-strong `` | 138 (26.2%) | 41 / 223 |
| E147-g17 `ground=1.2` | 135 (25.6%) | 20 / 242 |
| E147-g16 `mobility=1` | 131 (24.9%) | 16 / 255 |

E147-r0 is the planner alone, E147-r64 has 64 rollouts, E147-strong is the GUI's player.

## Reading

Only `hold_doubt=100` (the lookahead never holds a legion back) moves towards the person: 32.1% against 26.9%.
It was 3 points behind in self-play (E140). Every weight tried leaves the count within one standard error.
With 64 rollouts the judge rates the person's turn behind in 313 of the 380 turns that differ, in games the person won.
