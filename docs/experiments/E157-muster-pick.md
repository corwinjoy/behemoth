# E157 — the muster picked by battle value and the legion's discounted growth

## Big run

### First machine (interim, 27 Dec 07:51 UTC; trials still playing)

Pushed at the user's word before the block ended. Build fc204ca (the binary
for both trials; later log headers may show the hash of this commit instead),
192 threads, default player (64 rollouts, one searched reply) in every seat,
1,000 games a line-up, 250 a part. Even is 32.5.

| `+x` | line-up | games | wins by seat | seconds a part | seconds a game |
|---|---|---|---|---|---|
| `muster_pick=4` | `+x,plain,plain` | 1,000 | 32.1 / 34.4 / 30.7 | 2,800, 1,401, 1,538, 1,433 | 7.2 (5.8 without the first part) |
| `muster_pick=4` | `+x,+x,plain` | started 07:49 | | | |
| `muster_pick=8` | both | not started | | | |

The lone `muster_pick=4` seat: 32.1 ± 1.49. No margin yet.

Mean length 74, 74, 69, 71 player-turns. The first part's 250 games were done
but for one in about 11 minutes; that one game then ran about 35 minutes on a
single thread.

No verdict.
