# E070 — a pair split off a legion of six

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

First machine, 17 December, 12:18 to 12:32 UTC, build `cf45d1d` (tests passed), 192 threads.
`tools/trial.sh`, three players, `ai+r+h`, 6,000 games a line-up. A share is ± 0.61 (even is
about 32.5); the margin is the lone new seat's share less the lone old seat's, ± 0.86. Played in
full; nothing failed.

| setting | lone new seat | lone old seat | margin | seconds a part of 1,500 |
|---|---|---|---|---|
| `split_six=1` | 32.4 | 31.9 | +0.5 | 99 to 106 |

What it shows: `split_six=1` is level in both line-ups (-0.1 as the lone new seat; the lone old
seat -0.6), margin +0.5 (0.6 standard errors).

Log: `results/E070-split-six.log`.

## Verdict (17 December, laptop)

Level (+0.5 +- 0.86). `split_six` is removed.
