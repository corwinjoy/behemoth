# E095 — the kill-risk charge for all the blows on a creature together

**Question.** The tree follows the mean dice. Its kill-risk charge (`tree_risk`) looked at each
blow alone: the chance that this blow by itself kills. Three creatures on a fresh Titan, none able
to kill it alone, were charged nothing, though between them they can. Does charging the joint
chance (`battle_tree_joint=1`) help in games?

**Why.** The user's reading of the 19 December games: the Titan's danger is the enemy rolling
high, which a point estimate does not see. E091 and E093 raised the Titan's worth and were behind;
a bigger worth times a chance computed as zero is still zero where it matters, and only makes the
player timid where single blows can kill.

**The change** (`ai/battle_ai.cpp`, `tree_value`): for each creature struck in an exchange, the
distribution of its real hits is carried from blow to blow; each blow is charged what it adds to
the chance the creature is dead. With one blow on a creature it is the old charge exactly.

## What the two saved games showed (19 December, the person Blue, who won both)

`game_sim --strong --review` and `--battles` on `saves/turn 57 2026-12-19T20-14-46.behemoth` and
`saves/turn 118 2026-12-19T23-04-09.behemoth`.

- **Movement.** The lookahead plays the person's turn in 8 of 21 phases (57) and 4 of 44 (118). By
  its own rollouts it calls the person behind in 9 and 26 of the rest and ahead in 0 and 3 - of a
  player who won both games. The measure is the lookahead's own judgement, so the size of the
  disagreement is the finding, not who is right.
- **The attack that decided the 57-turn game** (move 637): Rangers and Trolls on Green's Titan
  legion in the Tundra. The estimate has it won 1.00, the game's battle players win it 48 of 48,
  and it put Green out. The review rates the turn -175 +- 42 against a turn without it, and the
  lookahead's first choice at 64 rollouts is another move for that legion. The judge gives Blue
  0.667 before and 0.691 after: it sees little in putting a player out.
- **The Titan's own attacks** (moves 801, 834 of the 57-turn game): the person attacked with the
  Titan's legion where it was strong; the review has those turns -178 +- 83 and -90 +- 11.
- **Battles.** Where the person fought, the result beat the playouts' mean in 9 of 11 battles
  (57) and 10 of 15 (118); the widest: defending 25 with Gorgon Lion Lion Lion Ranger against
  Guardian Ranger Troll Troll, +45 against -19 +- 22; defending 1 with three Rangers against
  Ranger Ranger Troll Troll, +32 against -24 +- 25; defending 12 against Red's Titan legion, -4
  against -65 +- 33.

## Big run

First machine (192 threads), build 5b48489, 20 December 07:41 to 09:00 UTC. All three trials played
both line-ups in full; nothing failed. Logs: `results/E095-joint.log`, `-joint-risk1.log`,
`-joint-stake100.log`.

`tools/trial.sh`, 3,000 games a line-up, plain seats the default; even 32.5; one share +- 0.86, the
margin +- 1.2:

| `+x` setting | lone `+x` seat | lone plain seat | margin | seconds a part of 750 |
|---|---|---|---|---|
| `battle_tree_joint=1` | 32.2 | 31.9 | +0.3 | 188 to 220 |
| `battle_tree_joint=1,battle_tree_risk=1` | 32.3 | 33.2 | -0.9 | 182 to 203 |
| `battle_tree_joint=1,titan_stake=100` | 31.4 | 34.1 | -2.7 | 183 to 201 |

What the numbers show, without a verdict:

- `battle_tree_joint=1` alone is level (0.2 standard errors on the margin), and with
  `battle_tree_risk=1` level (0.7 on the behind side).
- With `titan_stake=100` it is behind by 2.2 standard errors on the margin; E093 had
  `titan_stake=100` alone at -1.4 +- 1.2.
- None of the three changed the time a part takes.

## Verdict (20 December)

Level (+0.3 +- 1.2; with a stronger charge -0.9; with the Titan at 100, -2.7): `tree_joint` is
deleted. Counting the blows on a creature together is the right sum but changes too few choices to
show in games; the Titan's danger in the 19 December game is not cured by it.
