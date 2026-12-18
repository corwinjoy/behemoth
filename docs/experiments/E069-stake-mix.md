# E069 — battle stakes mixed with plain points

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

First machine, 17 December, 11:50 to 12:18 UTC, build `cf45d1d` (tests passed), 192 threads.
`tools/trial.sh`, three players, `ai+r+h`, 6,000 games a line-up. A share is ± 0.61 (even is
about 32.5); the margin is the lone new seat's share less the lone old seat's, ± 0.86. Both
trials played in full; nothing failed.

| setting | lone new seat | lone old seat | margin | seconds a part of 1,500 |
|---|---|---|---|---|
| `stake_mix=0.5` | 33.2 | 30.6 | +2.6 | 100 to 116 |
| `stake_mix=0.75` | 33.9 | 32.7 | +1.2 | 97 to 115 |

What it shows: `stake_mix=0.5` is ahead by 3.0 standard errors on the margin, from the second
line-up (the lone old seat -1.9, 3.1 standard errors; its lone new seat +0.7, level);
`stake_mix=0.75` is +1.2 (1.4 standard errors), from the first line-up (its lone new seat +1.4,
2.3; the lone old seat +0.2).

Logs: `results/E069-mix-050.log`, `results/E069-mix-075.log`.

## Verdict (17 December, laptop)

`stake_mix=0.5` is ahead by three standard errors on one run, 0.75 by less: half the judge's worth,
half the creature's points. Not on yet; a confirmation at 12,000 games and a look at 0.25 are
queued as E074.
