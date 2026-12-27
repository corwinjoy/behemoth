# E157 — the muster picked by battle value and the legion's discounted growth

## Big run

### First machine (27 Dec, 05:48 to 13:40 UTC)

Build fc204ca (the binary for both trials; the `muster_pick=8` log's header
shows 7ab15b3+dirty, an interim commit of this file), 192 threads, default
player (64 rollouts, one searched reply) in every seat, 1,000 games a
line-up, 250 a part. Even is 32.5; a share is ± 1.49 and a margin ± 2.1.
Both trials played in full, no failures.

| `+x` | lone `+x` seat | lone plain seat | margin |
|---|---|---|---|
| `muster_pick=4` | 32.1 | 32.8 | -0.7 ± 2.1 |
| `muster_pick=8` | 31.1 | 34.5 | -3.4 ± 2.1 |

| `+x` | line-up | wins by seat | seconds a part | seconds a game |
|---|---|---|---|---|
| `muster_pick=4` | `+x,plain,plain` | 32.1 / 34.4 / 30.7 | 2,800, 1,401, 1,538, 1,433 | 7.2 |
| `muster_pick=4` | `+x,+x,plain` | 33.3 / 30.9 / 32.8 | 1,952, 1,939, 1,393, 1,725 | 7.0 |
| `muster_pick=8` | `+x,plain,plain` | 31.1 / 36.2 / 29.7 | 1,839, 1,909, 1,353, 1,939 | 7.0 |
| `muster_pick=8` | `+x,+x,plain` | 30.4 / 31.4 / 34.5 | 1,887, 1,889, 1,404, 2,024 | 7.2 |

Mean length 69 to 77 player-turns a part. Parts end with a few long games on
few threads: the first part of `muster_pick=4` had its 250 games done but for
one in about 11 minutes, and that one game then ran about 35 minutes on a
single thread.

Two interim versions of this section were pushed at the user's word while
the trials played. The first interim push replaced the `muster_pick=4` log
file under the running trial; its output was recovered whole from the file
the trial still held open, and the log here is complete.

## Verdict (laptop, 27 December)

`muster_pick=4` is level and is on by default from 27 December, at the user's word ("if it comes back at
least even, adopt it"). `muster_pick=8` is 3.4 points behind (1.6 standard errors) and is not used, though it is
the depth at which the pick matches a person's Cyclops over Gorgon: the player does not yet steer the legion
to where the longer plan pays. With the default on, the Titan's legion in `tests/positions/snap-1223/tundra.behemoth`
moves to the Tundra, which the old pick did not.
