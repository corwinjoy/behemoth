# E093 — both Titans' stake in battle, with the tree player

**Question.** `titan_stake` (50) was set when battles were played by playouts. Does the tree player
want both Titans staked higher?

**Why.** The final battle of the 19 December game (`saves/turn 16 2026-12-19T15-40-38.behemoth`,
move 235): Red's Titan legion of six attacked Green's of seven in the Brush and both Titans died.
Fought 40 times in `battle_lab`, where each Titan is worth 1,000:

| players (both sides) | attacker wins | defender wins | mutual | time loss |
|---|---|---|---|---|
| playouts (deep) | 75.0% | 10.0% | 15.0% | 0% |
| tree 4, defender 6, risk 0.5 | 87.5% | 7.5% | 0% | 5.0% |

The battle estimate at that move says the same (attacker wins 0.75, mutual 0.12), but the
lookahead's rollouts with the battle AI fighting, under the game's stakes, put the attack at
-376 +- 135 thousandths of standing. E091's `titan_own` (the player's own Titan only) was behind at
every strength.
