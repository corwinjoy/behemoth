# E105 — real dice in the battle tree (21 December)

**Question.** E104: a deeper or wider tree does not win more battles. The tree follows one line of
dice, every roll its mean, and scores a leaf by the material on the field. Does it fight better with
real dice in it?

**The changes** (`ai/battle_ai.cpp`, both off by default):
- `tree_dice = K`: the tree is searched down K lines of real dice (a strike's roll fixed by who
  strikes whom and when, so the same in every branch) and a placement is worth its mean over them.
- `tree_playouts = N`: a leaf is worth the mean of N playouts to the battle's end with real dice.

**How.** As E104 (`tools/tree_scale.sh`, `EXTRA=`): against the game's player (4/6, risk 0.5), each
way; T and M at 200 each way, `titan-defence.txt` and `challenges.txt` at 20, the person's battles
at 8. Logs: `results/E105-dice.log`, `results/E105-playouts.log`. Edge in wins / outcome score:

| +x player | T | M | Titan defence | challenges | the person's |
|---|---|---|---|---|---|
| 2/2, 2 playouts | -0.2 ± 0.2 / +51.7 ± 3.5 | -5.9 ± 1.4 / -16.8 ± 3.7 | -0.3 ± 0.9 / +9.3 ± 11.7 | -2.4 ± 1.9 / +3.7 ± 9.2 | -2.0 ± 0.9 / +1.4 ± 8.6 |
| 2/2, 8 playouts | -0.5 ± 0.3 / +51.4 ± 3.5 | -5.4 ± 1.6 / -15.1 ± 3.8 | +0.8 ± 0.9 / +11.8 ± 12.1 | -3.9 ± 1.8 / +2.6 ± 9.5 | -0.6 ± 0.9 / +13.9 ± 6.9 |
| 4/4, 2 playouts | 0.0 / +54.0 ± 1.1 | -5.4 ± 1.6 / -15.2 ± 3.9 | +1.6 ± 1.0 / +38.8 ± 12.6 | -2.6 ± 1.8 / +2.1 ± 8.1 | -0.1 ± 0.9 / -1.7 ± 8.2 |
| 4/6, 2 playouts | 0.0 / +54.0 ± 1.1 | -4.4 ± 1.7 / -13.6 ± 4.2 | +1.3 ± 1.0 / +36.7 ± 12.6 | -0.6 ± 1.9 / +8.0 ± 8.1 | -0.2 ± 0.9 / -1.5 ± 8.7 |
| 4/6, 8 playouts | -0.1 ± 0.1 / +54.9 ± 1.1 | -3.1 ± 1.5 / -9.4 ± 3.9 | +1.4 ± 1.0 / +34.9 ± 12.3 | +0.8 ± 1.9 / +10.4 ± 8.1 | -0.3 ± 0.9 / -1.3 ± 8.1 |
| 4/6, 2 dice lines | -0.2 ± 0.7 / -9.0 ± 8.5 | -0.2 ± 1.5 / -3.0 ± 3.8 | -1.4 ± 0.8 / -24.9 ± 11.4 | -3.4 ± 1.9 / -10.8 ± 9.9 | +0.2 ± 1.0 / +6.6 ± 7.9 |
| 4/6, 4 dice lines | +1.0 ± 0.8 / +4.5 ± 9.3 | +3.0 ± 1.5 / +5.0 ± 3.7 | -0.3 ± 0.8 / -8.7 ± 10.2 | +0.4 ± 1.9 / +4.2 ± 9.3 | +0.5 ± 0.9 / +10.3 ± 7.2 |

**Reading.**
- Leaf playouts lose fewer creatures on T and in the Titan-defence suite (three standard errors and
  more in outcome score, wins unchanged) and defend Marsh 140 worse (the attacker wins about 90%
  against them, 80.8% against the game's defender): a playout's quick players charge, which
  misjudges a defender who should hold. Level elsewhere. E106 tries them only where a creature is
  prized.
- Two dice lines are level or behind; four are level (M alone at two standard errors), at 5 to 7
  times the cost. A laptop sample of 72 battles each way had four lines +6.2% ± 3.2 on the
  challenges; at 240 each way it is +0.4% ± 1.9.

## Verdict (21 December)

Eight dice lines (second machine, +x against the game's 4/6 player; wins / outcome):

| Battles | 8 lines |
|---|---|
| T | +0.2% ± 0.7 / −1.5 ± 8.0 |
| M | +1.6% ± 1.4 / +1.5 ± 3.6 |
| Titan-defence | +1.2% ± 0.8 / +9.4 ± 11.1 |
| Challenges | +0.1% ± 2.0 / +6.9 ± 9.8 |
| The person's 56 | +1.0% ± 0.9 / +16.1 ± 7.4 |

Level in wins at 2, 4 and 8 lines, at two to five times the cost. Leaf playouts went to E106 and lost
there in games. `tree_dice` and `tree_playouts` are deleted (default play unchanged on fixed seeds).
