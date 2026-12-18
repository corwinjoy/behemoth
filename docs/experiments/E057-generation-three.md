# E057 — generation three

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run (first machine, 17 December)

192 threads, 01:24 to 09:51 UTC, binary built at bceb3e9 (`gen2.net` the built-in judge; tests
passed). The games, the fit and the matches are all from that build: it is from before the
round-4 muster rule was corrected (16391c2) and before `stake_sets`, `split_holds` and
`split_sets` became the default.

**The recording took 4 h 28 min** (01:24 to 05:52), seed 71:

| games | players | seconds | player-turns a game | whole-turn decisions |
|---|---|---|---|---|
| 60,000 | 2 | 1,508 | 33 | 1,837,568 |
| 180,000 | 3 | 9,989 | 64 | 10,950,887 |
| 60,000 | 4 | 4,558 | 91 | 5,196,903 |

**The fit**, to these games alone (`--no-inc --extras --lam 0.7`):

| network | positions | games | held-out loss | knowing nothing | time |
|---|---|---|---|---|---|
| `gen3.net` | 6,060,237 | 289,353 | 0.8498 | 0.9962 | 400 s on one GPU |

The fit was run twice. `train/.venv` on this machine had the CPU-only torch (2.15.0+cpu), so the
first fit ran on the CPU at about a quarter of an hour an epoch; it was stopped at the user's
word in its last stage (epoch 4 of 5 towards the `--lam` target, loss 0.8498) before it saved a
network. The CUDA build (2.15.0+cu132) was put into `train/.venv` and the same command run
again; `gen3.net` is from that second fit. Epoch by epoch the two agree to 0.0003. Both are in
`results/E057-recording.log`. The three hours and a half from 05:52 to 09:21 are that first fit.

**The matches**, three players, 12,000 games a line-up, seed 72; the old seats are the built-in
judge (`gen2.net`). A share is ± 0.43; the margin is the lone new seat's share less the lone
old seat's, ± 0.61:

| network | lone new seat (two old) | lone old seat (two new) | margin | seconds a line-up |
|---|---|---|---|---|
| `gen3.net` | 32.5 | 32.7 | -0.2 | 699, 687 |

In the first line-up the old seats had 31.8 and 32.1; in the second the new seats had 32.2 and
31.7.

What it shows: `gen3.net` is level with `gen2.net` (-0.2 ± 0.61); the step of E053 (+7.0) is not
repeated by a second generation fitted the same way.

Logs: `results/E057-recording.log`, `results/E057-gen3.log`. Network:
`results/E027-nets/gen3.net`. The recordings are on the first machine only
(`train/data/loop/E057`, 5.1 GB).

## Verdict (17 December, laptop)

Level with `gen2` (32.5 / 32.7). The judge fitted to the games of the player it serves gained +7.0
the first time round (E053) and nothing the second: this recipe (same inputs, same size of
network, games by the current player alone) has given what it has. `gen2.net` stays built in and
no fourth generation is queued. What could still move the judge is something it does not have: a
different input (what legions are within reach of what), or games from stronger play than its own
(more rollouts while recording). Neither is queued yet.
