# E145 — the judging network refitted on the new player's games (loop S)

## Big run

Second machine (192 threads), 25 December 08:05 UTC to 26 December 02:05 UTC, build `1028bd7` (tests
passed), as queued:

    tools/selfplay_loop.py --name S --tag E145 --x fitted_worth=1,muster_future=5,muster_stock=0.1 --games 100000 --window 20 --hours 20

The loop stopped itself after 18.0 hours and three generations (a fourth would have passed 20
hours). **No network was promoted**, so `results/E145-nets/` is empty, every recording is by the
built-in judge and the best is still the built-in judge. No verdict. The log is
`results/E145-loop-S.log`.

Every seat plays `fitted_worth=1,muster_future=5,muster_stock=0.1`. Memory was no constraint (under
200 GB in use of 6,047 GB). Generation 0's 100,000 games took 10 h 52 min (2.6 games a second); each
later generation's 11,500 games about 80 minutes.

A share is +- 0.74 at 4,000 games a line-up and +- 0.86 at 3,000; the margin (lone trial seat less
lone other seat) is +- 1.05 and +- 1.21 by the rule used for `tools/trial.sh` (root two times a
share's error).

| Generation | Games fitted to (positions) | Recipe | Held-out log-loss | Against | Lone trial seat | Lone other seat | Margin | Games a line-up | Promoted |
|---|---|---|---|---|---|---|---|---|---|
| 0 | 100,000 (2,050,728) | `plain` | 0.8460 | built-in judge | 26.0 | 42.0 | -16.0 | 4,000 | no |
| 0 | the same | `extras` | 0.8436 | built-in judge | 29.3 | 33.9 | -4.6 | 4,000 | no |
| 0 | the same | `extras-lam` | 0.8425 | built-in judge | 31.8 | 34.0 | -2.2 | 4,000 | no; the recipe from here on |
| 1 | 111,500 (2,288,000) | `extras-lam` | 0.8413 | the best (built-in judge) | 31.0 | 31.5 | -0.5 | 3,000 | no |
| 2 | 123,000 (2,523,762) | `extras-lam` | 0.8426 | the best (built-in judge) | 32.4 | 33.4 | -1.0 | 3,000 | no |

(The held-out games differ each generation, so the losses do not compare across generations.)

Shares by seat, per cent, lone-trial line-up then two-trial line-up (trial seats first):

| Generation, recipe | Trial / other / other | Trial / trial / other |
|---|---|---|
| 0, `plain` | 26.0 / 36.7 / 33.6 | 26.5 / 28.4 / 42.0 |
| 0, `extras` | 29.3 / 33.4 / 33.4 | 30.9 / 31.7 / 33.9 |
| 0, `extras-lam` | 31.8 / 31.7 / 32.9 | 30.7 / 31.5 / 34.0 |
| 1, `extras-lam` | 31.0 / 33.0 / 32.3 | 32.0 / 33.2 / 31.5 |
| 2, `extras-lam` | 32.4 / 32.4 / 31.3 | 31.9 / 30.7 / 33.4 |

Generation 0's `extras-lam` fit is 2.1 standard errors behind the built-in judge; generations 1 and
2 are under one standard error behind it. None was ahead, which is what the loop needs to promote.
In E138 the same recipe on 20,000, 28,000 and 36,000 games was -16.5, -11.5 and -6.3.
