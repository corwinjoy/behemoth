# E129 — no split while a strong enemy can reach the legion

## Big run

First machine (192 threads), 24 December 09:21–10:12 UTC, build 1138525 (tests passed). No verdict.

All three trials were stopped early by `tools/trial.sh` as behind in the lone-`+x` line-up
(`split_threat=0.8` only after all 6,000 games of it); the second line-up was not played, so there
is no margin. Even is 32.5; a share is ± 1.21 at 1,500 games and ± 0.61 at 6,000.

| `+x` setting | Games played | Lone `+x` seat | The two plain seats | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `split_threat=0.5` | 1,500 | 27.5 | 34.8 / 34.4 | 67 | 508 |
| `split_threat=0.8` | 6,000 | 30.2 | 33.3 / 33.1 | 65 to 67 | 509 to 523 |
| `split_threat=0.3` | 1,500 | 26.8 | 35.1 / 35.2 | 67 | 512 |

Each is behind as the lone `+x` seat, by 4.1, 3.8 and 4.7 standard errors; the stricter the test
(a smaller enemy stops the split), the further behind.

## Verdict (24 December, laptop)

`split_threat` is **removed**: behind at every value tried (27.5, 30.2, 26.8 against an even 32.5), and
further behind the more often it stops a split. Holding a seven whole because it is threatened loses
more musters than the points it saves. The other side of the person's habit - holding a seven whole
because it has something to attack - is E133 (`split_holds` for the player with lookahead).
