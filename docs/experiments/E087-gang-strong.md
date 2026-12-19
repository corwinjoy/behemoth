# E087 — gang-up replies again, and the tree with the charge under --strong

**Question.** Do gang-up replies (`battle_tree_gang=1`) hold their E085 lean at twice the games, and
does the tree at 4 with the kill-risk charge, with or without them, beat the deep battle player
`--strong` uses?

**Set-up.** Second machine, 19 December, branch `selfplay`, build `1c1abd1` (the code of `b924beb`:
the plain seats are the tree at 4 without the charge, or under `--strong` the deep player), 192
threads.

## Big run

`tools/trial.sh NAME "x" GAMES ai+r+h`, three players; the last two with `--strong`. The margin is
the lone new seat's share less the lone old seat's. At 6,000 a line-up a share is ± 0.61 and the
margin ± 0.86; at 3,000, ± 0.86 and ± 1.21.

| setting | against | games a line-up | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|---|---|
| `battle_tree_gang=1` | tree at 4 | 6,000 | 34.4 | 31.9 | +2.6 | 1,396 |
| `battle_tree=4,battle_tree_risk=1`, `--strong` | deep player | 3,000 | 32.8 | 31.7 | +1.1 | 3,114 |
| `battle_tree=4,battle_tree_risk=1,battle_tree_gang=1`, `--strong` | deep player | 3,000 | 32.7 | 31.9 | +0.8 | 3,072 |

Gang-up replies are ahead of the tree at 4 by 3.0 standard errors; line-up by line-up from even,
+3.2 and −1.0 (E085, 3,000 a line-up: +2.1 ± 1.21). `trial.sh` uses seeds 1 to 4 at any size, so
this run may contain E085's games rather than be independent of them; not checked.

Under `--strong` both are level with the deep player (0.9 and 0.7 standard errors), as the tree at 4
alone was (E085: −0.3). The two trials ran at 1.9 and 2.0 games a second.

Logs: `results/E087-gang4.log`, `results/E087-strong-tree4-risk1.log`,
`results/E087-strong-tree4-risk1-gang.log`.
