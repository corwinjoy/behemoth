# E131 — the judge refitted with a legion's discounted musters ahead in place of its terrain

## Big run

First machine (192 threads, fit on a GPU), 24 December 10:15–15:48 UTC, build beeb40e (tests
passed). `tools/markov_refit.sh` as queued, no arguments. No verdict.

| Network | Recording 20,000 games | Held-out log-loss (the fit's two figures) |
|---|---|---|
| `plain.net` (terrain as before) | 6,054 s | 0.8382 / 0.8384 |
| `markov.net` (`muster_value` in place of terrain) | 7,030 s | 0.8427 / 0.8429 |

Each network as the `+n` seats against the built-in judge, 4,000 games a line-up (even 33.3;
a share is ± 0.74 by the queue's 47/√G, the margin ± about 1.5 as the block gives it):

| Network | Lone `+n` line-up: `+n` / plain / plain | Two `+n` line-up: `+n` / `+n` / plain | Margin | Seconds a line-up |
|---|---|---|---|---|
| `plain.net` | 27.9 / 34.0 / 34.7 | 28.7 / 30.0 / 37.6 | -9.7 | 1,241, 1,161 |
| `markov.net` | 26.8 / 35.6 / 33.9 | 30.3 / 29.4 / 36.5 | -9.7 | 2,226, 2,161 |

Both refits are behind the built-in judge by the same margin, and `markov.net` fits the held-out
positions slightly worse than `plain.net`; its games took nearly twice as long.

The log is `results/E131-markov.log`; the networks are in `results/E131-nets/`.
