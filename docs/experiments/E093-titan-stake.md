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

## Big run

First machine (192 threads), build 03a6c16 (the default has the defender's tree 6 deep), 20 December
05:55 to 06:51 UTC. Nothing failed. Logs: `results/E093-stake100.log`, `-stake200.log`,
`-stake400.log`, `-stake1000.log`.

`tools/trial.sh E093-stakeV "titan_stake=V" 3000 ai+r+h` (plain seats the default, `titan_stake`
50; even 32.5; one share +- 0.86 at 3,000, the margin +- 1.2):

| `titan_stake` | lone `+x` seat | lone plain seat | margin | seconds a part of 750 |
|---|---|---|---|---|
| 100 | 30.4 | 31.8 | -1.4 | 189 to 230 |
| 200 | 29.6 | not played (`trial.sh` skipped it after the first line-up) | | 186 to 200 |
| 400 | 29.5 +- 0.99 after 2,250, stopped early: behind | not played | | 181 to 211 |
| 1000 | 27.6 +- 1.21 after 1,500, stopped early: behind | not played | | 182 to 192 |

What the numbers show, without a verdict:

- Every value is below even as the lone `+x` seat, and lower the higher the stake: 2.4 standard
  errors under at 100, 3.4 at 200, 3.0 at 400 (2,250 games), 4.0 at 1,000 (1,500 games).
- 100 is the only one that played both line-ups: its lone plain seat is 31.8, also under even, and
  the margin is -1.4 (1.2 standard errors), level by the rule.
- No value made the games noticeably slower or faster.

## Verdict (20 December)

Behind, and further behind the higher the stake: `titan_stake` stays 50. One battle that goes
better at the lab's stakes does not carry over to games; a battle player that values Titans more
plays worse overall, whether the raise is its own Titan (E091) or both. Since higher is steadily
worse, lower is tried next (E094).
