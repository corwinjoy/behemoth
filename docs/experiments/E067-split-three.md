# E067 — three of a kind split off whole

**Question.** `split_three=1`: besides the rule's pair and not splitting, the lookahead is also
shown each split of three of a kind off a full legion that no enemy legion can reach this turn (from
a person's splits, E063: three Trolls sent away whole). Does it win more games?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `e09c35d` (`battle_wounds` still
off), 192 threads; `tools/trial.sh`, three players, `ai+r+h`, 6,000 games a line-up.

## Big run

A share is ± 0.61 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 0.86.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `split_three=1` | 34.0 | 32.0 | +2.0 | 846 |

The margin is 2.4 standard errors.

Log: `results/E067-split-three.log`.

## Verdict (17 December, laptop)

Ahead by 2.4 standard errors on one run: not on yet. As with `stake_sets` (E058, E061), a
confirmation at 12,000 games on the present default (now with `battle_wounds`) is queued as E068.
