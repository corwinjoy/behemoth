# E161 — four fixes from the 27 December game, one trial each

## Big run

### First machine (started 27 Dec 23:49 UTC)

Build 39ea02f for all four trials (the checkout was pulled between trials to
push each row, so later log headers show later hashes; the binary was not
rebuilt). 192 threads, against the default player, 1,000 games a line-up, 250
a part. Even is 32.5; a share is ± 1.49 and a margin ± 2.1.

| `+x` | lone `+x` seat | lone plain seat | margin |
|---|---|---|---|
| `hopeless_any=1` | 31.3 | 33.2 | -1.9 ± 2.1 |
| `split_each=1` | 32.8 ± 2.10 after 500, then stopped | not played | |
| `split_each=1,split_doubt=3` (500 a line-up) | 30.2 | 34.6 | -4.4 ± 3.0 |
| `muster_skip=1` | not played | | |

| `+x` | line-up | wins by seat | seconds a part | seconds a game |
|---|---|---|---|---|
| `hopeless_any=1` | `+x,plain,plain` | 31.3 / 32.8 / 33.6 | 1,773, 1,911, 1,714, 1,491 | 6.9 |
| `hopeless_any=1` | `+x,+x,plain` | 33.4 / 30.7 / 33.2 | 1,303, 2,255, 1,619, 1,567 | 6.7 |
| `split_each=1,split_doubt=3` | `+x,plain,plain` | 30.2 / 33.8 / 33.2 | 1,690, 954, 1,685, 1,536 (125 games a part) | 11.7 |
| `split_each=1,split_doubt=3` | `+x,+x,plain` | 27.6 / 33.8 / 34.6 | 1,622, 1,557, 1,478, 1,692 (125 games a part) | 12.7 |

At the user's word (28 Dec 05:16 UTC) the trials were stopped: `split_each=1`
after two parts of its first line-up (1,643 and 2,196 s), `muster_skip=1`
not started. Only `split_each=1,split_doubt=3` is played, cut to 500 games a
line-up (a share ± 2.1, a margin ± 3.0), on the same binary.

The `split_doubt` trial ran 05:16 to 08:40 UTC (header b03c33e, binary
39ea02f), no failures. Its seconds a game are wall time over parts of 125
games, each of which waits on its few longest games; they are not comparable
with the parts of 250 above.

No verdict.
