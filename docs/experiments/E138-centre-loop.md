# E138 — the judge's self-play loop with every seat taking the trip to the centre

## Big run (stopped at the user's word, 25 December 03:42 UTC)

First machine (192 threads, fits on a GPU), started 24 December 20:46 UTC, build a901e7f (tests
passed), as queued: `tools/selfplay_loop.py --name R --tag E138 --x centre_rung=2 --hours 8`. It
was stopped after 6 h 56 min, during generation 3's recording, so generation 3 has no result. No
network was promoted, so the block's final match was not played and `results/E138-nets/` does not
exist. No verdict. The log is `results/E138-loop-R.log`.

Every seat plays `centre_rung=2`. No network has been promoted, so every recording is by the
built-in judge and every match is against it. The margin is ± about 1.5 at 4,000 games a line-up
and 1.7 at 3,000.

| Generation | Games fitted to (positions) | Recipe | Held-out log-loss | Lone trial seat | Lone built-in seat | Margin | Promoted |
|---|---|---|---|---|---|---|---|
| 0 | 20,000 (424,759) | `plain` | 0.8360 | 20.1 | 46.6 | -26.5 | no |
| 0 | the same | `extras` | 0.8346 | 21.6 | 43.4 | -21.8 | no |
| 0 | the same | `extras-lam` | 0.8330 | 23.6 | 40.1 | -16.5 | no; the recipe from here on |
| 1 | 28,000 (593,761) | `extras-lam` | 0.8366 | 25.2 | 36.7 | -11.5 | no |
| 2 | 36,000 (764,929) | `extras-lam` | 0.8337 | 28.8 | 35.1 | -6.3 | no |
| 3 | 44,000 | `extras-lam` | stopped while recording | | | | |

(The held-out losses are on different held-out games each generation, so they do not compare.)

**A check beyond the queue** (a minute on a GPU, from a scratch copy of `train/` with `--no-inc
--load`, nothing written in the repository): the built-in judge, `results/E027-nets/gen2.net`,
scored on generation 0's held-out games - games under the rule, which it never saw - has
log-loss 0.8292, against 0.8330 for the generation-0 `extras-lam` network fitted to those games'
fellows (knowing nothing: 0.9854). `gen2` was fitted to 300,000 games (5,994,494 positions, E053),
about fourteen times as many.
