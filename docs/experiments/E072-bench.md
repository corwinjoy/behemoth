# E072 — the benchmark with the present default

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

First machine, 17 December, 13:19 UTC, build `cf45d1d` (tests passed), 192 threads:
`python3 tools/bench.py 16 -- tests/positions/*/*.behemoth`, the positions as they are at that
commit.

**80% of 55 positions** (16 samples each, `ai+r`), against E046's 76% of 55
(`results/E046-bench.log`, build `bceb3e9`).

Twelve positions score differently; the other 43 are the same to the sample. "Changed side" is
a position that went from under half to half or more, or back:

| position | E046 | E072 | |
|---|---|---|---|
| `mined-planner-big/g1612` | 0 | 100 | changed side |
| `mined-planner-big/g444` | 0 | 100 | changed side |
| `mined-planner-big/g394` | 6 | 56 | changed side |
| `mined-planner-big/g201` | 62 | 94 | |
| `mined-planner-big/g724` | 81 | 100 | |
| `mined-planner-big/g1071` | 62 | 75 | |
| `mined-planner-big/g914` | 69 | 81 | |
| `mined-planner-big/g1123` | 94 | 100 | |
| `mined-planner-big/g1392` | 38 | 0 | |
| `mined-planner-big/g461` | 81 | 69 | |
| `mined-planner-big/g656` | 100 | 88 | |
| `play-1214/tower-200` | 69 | 56 | |

`g444`'s label was set by hand after E046's log was made (c9d9dc9), so its change may be the
label's and not the player's; this run does not tell the two apart. One sample of 16 is 6
points, so the smaller differences are within the dice.

What it shows: 80% against 76%; three positions changed side, all three to the right one, and
none changed to the wrong one (`g1392` fell from 38 to 0, on the wrong side both times).

Log: `results/E072-bench.log`.

## Verdict (17 December, laptop)

**80% of 55 is the baseline now.** `g444`'s change is the label's (set by hand after E046), so the
player's own gain is nearer two positions than three.
