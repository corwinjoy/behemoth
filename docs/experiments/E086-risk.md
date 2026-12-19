# E086 — the kill-risk charge against the tree player

**Question.** `battle_tree_risk=R` set directly against the games' default (the tree at 4, no
charge): does the charge help at 4, at which R, and does the tree at 6 with it beat the default?

**Set-up.** Second machine, 19 December, branch `selfplay`, build `6c64a23` (E085's, no rebuild),
192 threads.

## Big run

`tools/trial.sh E086-NAME "x" 3000 ai+r+h`, three players, 3,000 a line-up. A share is ± 0.86 (even
is about 32.5); the margin is the lone new seat's share less the lone old seat's, ± 1.21. Every plain
seat is the tree at 4 without the charge.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_tree_risk=0.5` | 34.8 | 31.6 | +3.2 | 720 |
| `battle_tree_risk=1` | 33.5 | 31.2 | +2.3 | 726 |
| `battle_tree_risk=2` | 30.9 | 33.6 | −2.7 | 738 |
| `battle_tree=6,battle_tree_risk=1` | 34.2 | 29.9 | +4.3 | 1,107 |

In standard errors: R = 0.5 ahead by 2.6, R = 1 by 1.9 (level), R = 2 behind by 2.2; the tree at 6
with R = 1 ahead by 3.6. R = 0.5 and R = 1 differ by 0.9 ± 1.7. The tree at 6 with R = 1 against the
tree at 4 with R = 1: +2.0 ± 1.7 (separate trials), for half as long again a trial (1,107 s against
726).

Line-up by line-up, from even: R = 0.5 +2.6 and −1.0; R = 1 +1.2 and −1.5; R = 2 −1.9 and +1.2;
the tree at 6 with R = 1 +2.0 and −3.0.

Logs: `results/E086-risk05.log`, `-risk1`, `-risk2`, `-tree6-risk1`.

## Verdict (19 December, laptop)

**On in games at 0.5** (`MasterAiConfig`'s battle player: `tree_risk = 0.5`): +3.2 +- 1.2 against the
tree at 4 without it. 1 is level with 0.5, 2 is behind, 3 (E084) undoes the tree. Checked: the new
default plays move for move as `battle_tree_risk=0.5` did on every seat, and not as the old default.
The tree at 6 with the charge is a little ahead of 4 with it (+2.0 +- 1.7, separate trials) for half
as long again; not taken. `strong()` waits for E087.

