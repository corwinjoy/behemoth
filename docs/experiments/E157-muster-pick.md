# E157 — the muster picked by battle value and the legion's discounted growth

## Big run

### First machine (interim, 27 Dec 11:11 UTC; `muster_pick=8` still playing)

Pushed at the user's word before the block ended. Build fc204ca (the binary
for both trials; the `muster_pick=8` log's header shows 7ab15b3+dirty, an
interim commit of this file), 192 threads, default player (64 rollouts, one
searched reply) in every seat, 1,000 games a line-up, 250 a part. Even is
32.5; a share is ± 1.49 and a margin ± 2.1 at 1,000 games.

| `+x` | line-up | games | wins by seat | seconds a part | seconds a game |
|---|---|---|---|---|---|
| `muster_pick=4` | `+x,plain,plain` | 1,000 | 32.1 / 34.4 / 30.7 | 2,800, 1,401, 1,538, 1,433 | 7.2 |
| `muster_pick=4` | `+x,+x,plain` | 1,000 | 33.3 / 30.9 / 32.8 | 1,952, 1,939, 1,393, 1,725 | 7.0 |
| `muster_pick=8` | `+x,plain,plain` | 750 so far | 32.1 / 35.7 / 29.6 | 1,839, 1,909, 1,353 | 6.8 |
| `muster_pick=8` | `+x,+x,plain` | not started | | | |

| `+x` | lone `+x` seat | lone plain seat | margin |
|---|---|---|---|
| `muster_pick=4` | 32.1 | 32.8 | -0.7 ± 2.1 |
| `muster_pick=8` | 32.1 ± 1.72 after 750 | | |

Mean length 69 to 77 player-turns a part. Parts end with a few long games on
few threads: the first part of `muster_pick=4` had its 250 games done but for
one in about 11 minutes, and that one game then ran about 35 minutes on a
single thread.

The `muster_pick=8` log is not committed yet; it is being written.

No verdict.
