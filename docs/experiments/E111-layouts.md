# E111 — random openings for a defending Titan legion

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build 86947e8 (the code of c7ad617), 192 threads, 22 December 12:34 to 13:23 UTC.
The three runs as queued, one after another; nothing failed. Each figure is the last line of its
log: the mean over the suite's battles of the share of fights in which the defending Titan died,
over both attackers (`rush` and the tree player), in the refight of 200 fights on fresh dice — the
defender's own opening beside the best random opening of each battle.

| Run | Suite | Stake | Battles | Own opening | Best random opening | Wall time |
|---|---|---|---|---|---|---|
| `E111-rush-50` | `titan-rush.txt` | 50 | 7 | 38.6% | 16.7% | 742 s |
| `E111-rush-1000` | `titan-rush.txt` | 1000 | 7 | 32.8% | 15.6% | 692 s |
| `E111-defence-50` | `titan-defence.txt` | 50 | 22 | 25.9% | 15.3% | 1,450 s |

What it shows: in all three runs the best of 400 random openings, refought on fresh dice, has the
Titan dying less often than under the defender's own opening: by 21.9 points on `titan-rush` at
stake 50, by 17.2 at stake 1000, and by 10.6 on `titan-defence` at stake 50.

Files: `results/E111-{rush-50,rush-1000,defence-50}.{log,tsv}`, `results/E111-times.log`.
