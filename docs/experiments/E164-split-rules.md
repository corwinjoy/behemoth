# E164 — the split rules as the GUI's player now has them

## Big run

### First machine (28 Dec, 08:43 to 12:23 UTC; stopped)

Stopped at the user's word during the third part of the second line-up; the
trial is to be redone. Build 6110e13, 192
threads, against the default player, 1,000 games a line-up, 250 a part.
Even is 32.5. `+x` is `split_each=1,split_doubt=3,split_stand=0.6,split_strike=0.6`.

| line-up | games | lone seat's share | wins by seat | seconds a part |
|---|---|---|---|---|
| `+x,plain,plain` | 1,000 | the `+x` seat 31.9 ± 1.49 | 31.9 / 32.1 / 32.1 | 1,516, 1,643, 1,788, 2,223 (7.2 s a game) |
| `+x,+x,plain` | 500, then stopped | the plain seat 33.8 ± 2.10 | 30.4 / 31.6 / 33.8 | 1,845, 1,899 |

No margin: the second line-up was not finished.

Beside it, E161's rows (build 39ea02f): `split_each=1` 32.8 ± 2.10 after 500
games of its first line-up, then stopped; `split_each=1,split_doubt=3` 30.2 /
34.6, -4.4 ± 3.0 at 500 a line-up.

No verdict.
