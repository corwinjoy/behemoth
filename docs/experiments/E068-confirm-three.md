# E068 — confirming the three-split

**Question.** In E067 `split_three=1` (the lookahead is also shown each split of three of a kind off
a full legion no enemy can reach) was at +2.0 ± 0.86. Does it hold over twice the games, on the
present default?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `e2c2fc2` (`battle_wounds` now on
at 0.3, which E067 did not have), 192 threads; `tools/trial.sh`, three players, `ai+r+h`, 12,000
games a line-up.

## Big run

A share is ± 0.43 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 0.61.

| setting | lone new seat | lone old seat | margin | E067's margin (± 0.86) | seconds |
|---|---|---|---|---|---|
| `split_three=1` | 32.5 | 31.7 | +0.8 | +2.0 | 1,497 |

Level (1.3 standard errors).

Log: `results/E068-split-three.log`.

## Verdict (17 December, laptop)

Level on the confirmation (+0.8 +- 0.61) after +2.0 +- 0.86: not behind, at best slightly ahead.
On, as an exception like `split_sets`: it is a split a person asked for and makes, and it costs
nothing measurable. To be removed if a later trial has it behind.
