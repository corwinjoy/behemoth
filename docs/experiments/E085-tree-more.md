# E085 — the tree search: depth, the deep player, gang-up replies

**Question.** With the tree at 4 now the games' battle player: is another depth better, does the
tree beat the deep battle player `--strong` still uses, and do gang-up replies (`tree_gang`) help?

**Set-up.** Second machine, 19 December, branch `selfplay`, build `6c64a23` (the code of `5a3fd9d`),
192 threads.

## Big run

Games, three players, 3,000 a line-up (`tools/trial.sh NAME "x" 3000 ai+r+h`, the last two with
`--strong`). A share is ± 0.86 (even is about 32.5); the margin is the lone new seat's share less the
lone old seat's, ± 1.21. The plain seats are the tree at 4, or under `--strong` the deep player.

| setting | against | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|---|
| `battle_tree=2` | tree at 4 | 30.9 | 34.8 | −3.9 | 650 |
| `battle_tree=3` | tree at 4 | 32.2 | 32.0 | +0.2 | 649 |
| `battle_tree=5` | tree at 4 | 31.2 | 30.9 | +0.4 | 849 |
| `battle_tree_gang=1` | tree at 4 | 34.5 | 32.4 | +2.1 | 804 |
| `battle_tree=4`, `--strong` | deep player | 32.7 | 33.0 | −0.3 | 3,140 |
| `battle_tree=6`, `--strong` | deep player | 30.4 | 33.8 | −3.4 | 3,460 |

In standard errors: depth 2 behind by 3.2; depths 3 and 5 level (0.2, 0.3); gang-up replies +1.7,
level, its first line-up ahead on its own (34.5, +2.3 from even) and its second not (32.4). Under
`--strong`, the tree at 4 is level with the deep player (0.2) and the tree at 6 behind it by 2.8.

Times: a trial with every plain seat the tree at 4 took 650 s at depths 2 and 3, 849 s at 5, 804 s
with gang-up replies. Under `--strong` the trials ran at 1.9 and 1.7 games a second; E083's, with the
deep player on every seat, ran at 1.6 (an earlier build).

In battles alone, each way round (`battle_lab --compare --attacker deep+x --defender deep --x-tree N
--x-tree-gang`), with E084's lines without gang-up beside them:

| N | suite | battles each way | edge in wins | without gang-up (E084) | edge in outcome score | seconds |
|---|---|---|---|---|---|---|
| 4 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −1.3% ± 0.5 | −0.3% ± 0.5 | −17.1 ± 5.0 | 30 |
| 4 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −2.8% ± 1.3 | −4.7% ± 1.3 | −44.0 ± 10.1 | 12 |
| 4 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | −2.0% ± 1.8 | −3.1% ± 1.7 | −25.1 ± 9.0 | 17 |
| 6 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | +0.1% ± 0.5 | −0.4% ± 0.6 | −4.3 ± 4.8 | 60 |
| 6 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −1.0% ± 1.3 | −1.1% ± 1.3 | −14.4 ± 8.8 | 22 |
| 6 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | +3.1% ± 1.7 | +2.3% ± 1.9 | −2.2 ± 9.1 | 41 |

No line moves by two standard errors of the difference with gang-up replies (the largest is the
sampled set at N = 4, −1.0 ± 0.7). They cost time: 60 s against 43 on the sampled set at N = 6.

Logs: `results/E085-battles.log`, `results/E085-tree2.log`, `-tree3`, `-tree5`, `-gang4`,
`-strong-tree4`, `-strong-tree6`.

## Verdict (19 December, laptop)

- **Depth stays at 4.** 2 is behind; 3 and 5 are level.
- **`strong()` unchanged for now.** The tree at 4 is level with the deep player in games (and several
  times cheaper), at 6 behind. E087 tries the tree at 4 with the kill-risk charge under `--strong`;
  if that is ahead or level, `strong()` moves to the tree.
- **`tree_gang` undecided**: +2.1 +- 1.2 in games, level in battles, about a quarter slower. E087
  repeats it at 6,000 a line-up; it is deleted unless that is ahead by two standard errors.

