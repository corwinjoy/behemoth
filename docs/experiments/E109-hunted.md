# E109 — does caution pay when the others hunt?

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

### First machine

Build ca697bd, 192 threads, 22 December 01:19 to 02:51 UTC. Both trials played both line-ups in
full (6,000 games each, parts of 1,500); nothing failed. The plain seats have the `--base-x`
setting; the `+x` seats have it and `titan_doubt=2`. Even is 32.5; one seat's share is +- 0.61 and
the margin +- 0.86.

| Field (`--base-x`) | `+x` | Lone `+x` seat | Lone plain seat | Margin | Seconds a part |
|---|---|---|---|---|---|
| `hunt=0.5` | `hunt=0.5,titan_doubt=2` | 31.7 | 31.9 | -0.2 | 333 to 366 |
| `hunt=2`   | `hunt=2,titan_doubt=2`   | 32.0 | 32.0 |  0.0 | 338 to 359 |

What it shows: `titan_doubt=2` is level in both hunting fields, each margin well under one
standard error. Parts took about 340 seconds, against about 200 for recent trials without `hunt`
on this machine.

Logs: `results/E109-hunt05-doubt2.log`, `results/E109-hunt2-doubt2.log`.
