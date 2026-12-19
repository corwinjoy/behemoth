# E088 — against the new default (the tree at 4 with the kill-risk charge at 0.5)

**Question.** With the games' battle player now the tree at 4 with `tree_risk = 0.5`: is the tree at
6 better, do gang-up replies still help, and does this battle player beat the deep one under
`--strong`?

**Set-up.** Second machine, 19 December, branch `selfplay`, build `99d65b4` (the code of `b764d09`),
192 threads.

## Big run

`tools/trial.sh NAME "x" 3000 ai+r+h`, three players, 3,000 a line-up; the last with `--strong`. A
share is ± 0.86 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 1.21.

| setting | against | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|---|
| `battle_tree=6` | the default | 32.1 | 31.7 | +0.5 | 1,080 |
| `battle_tree_gang=1` | the default | 33.2 | 30.4 | +2.8 | 792 |
| `battle_tree=4,battle_tree_risk=0.5`, `--strong` | deep player | 32.0 | 31.6 | +0.4 | 3,068 |

In standard errors: the tree at 6 level (0.4); gang-up replies ahead by 2.3, line-up by line-up from
even +0.9 and −2.4 (E087, without the charge, 6,000 a line-up: +2.6 ± 0.86); under `--strong` the
default's battle player level with the deep one (0.3).

Times: the tree at 6 took 1,080 s against 792 for gang-up replies, whose plain seats are the default
(E086's trials of the tree at 4: about 725 s). The `--strong` trial ran at 2.0 games a second.

Logs: `results/E088-tree6.log`, `results/E088-gang.log`, `results/E088-strong.log`.

## Verdict (19 December, laptop)

- **Gang-up replies are permanent** (the flag is gone): +2.1, +2.6, +2.8 in three trials, the last
  against a different default, so not the same games.
- **`strong()` (the GUI's player) moves to the tree at 4 with the charge at 0.5**: level with 16
  playouts in games (+0.4 +- 1.2; E085 -0.3, E087 +1.1) at a fraction of the time. Its 16 playouts
  still serve the battle estimates. The lab's single battle keeps the deep playout player.
- **Depth stays at 4** (6: +0.5).
- Deleted as level or worse on the laptop (E084): `tree_eval`, `tree_random`.
- Checked: the default plays as `battle_tree_gang=1` did on every seat, and `--strong` as
  `battle_tree=4,battle_tree_risk=0.5,battle_tree_gang=1` did.

