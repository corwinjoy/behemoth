# E074 — confirming the stake mix

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

First machine, 17 December, 13:20 to 13:59 UTC, build `a9bbb0a` (tests passed; the second log's
header names 753ce6b, which adds only write-ups), 192 threads. `tools/trial.sh`, three players,
`ai+r+h`. The margin is the lone new seat's share less the lone old seat's. Both trials played
in full; nothing failed.

| setting | games a line-up | lone new seat | lone old seat | margin | seconds a part |
|---|---|---|---|---|---|
| `stake_mix=0.5` | 12,000 | 33.8 ± 0.43 | 30.6 ± 0.43 | +3.2 ± 0.61 | 184 to 195 (of 3,000) |
| `stake_mix=0.25` | 6,000 | 33.9 ± 0.61 | 31.2 ± 0.61 | +2.7 ± 0.86 | 94 to 106 (of 1,500) |

What it shows: `stake_mix=0.5` is ahead again over twice the games, +3.2 (5.2 standard errors;
+2.6 in E069), and this time in both line-ups (the lone new seat +1.3, 3.0 standard errors; the
lone old seat -1.9, 4.4). `stake_mix=0.25` is +2.7 (3.1 standard errors), level with 0.5.

Logs: `results/E074-mix-050.log`, `results/E074-mix-025.log`.

## Verdict (17 December, laptop)

On at 0.5: ahead twice, +2.6 and +3.2 (5.2 standard errors), with 0.25 level with it. Same-play
check passed (8 fixed games against `stake_mix=0.5` on the old binary).
