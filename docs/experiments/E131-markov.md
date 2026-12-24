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

## Verdict (24 December, laptop)

No gain from the input: `markov.net` and `plain.net` are both 9.7 behind the built-in judge, and
the markov fit is slightly worse on held-out positions (0.843 against 0.838). Two things follow.
One refit on 20,000 games is far weaker than the built-in network (the product of many loop
generations), so this recipe cannot say much about an input worth a point or two. And as a
predictor of who wins AI games, the terrain category is at least as good as the muster value: the
network's low rating of the centre is what AI games show, not a gap in what it is told. E132's
refit (top creatures counted above their points) is the same test with a scaled input and is
already running; NET3 stays in the code until it reports.

E132 (24 December): the scaled refit was no better either, and the input is deleted; see E132's verdict.
