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

### Second machine

Build 779af85, 192 threads, 22 December 10:22 to 11:52 UTC (late: the queue change was seen at
00:34 but not acted on until the session was back). Both trials played both line-ups in full
(6,000 games each, parts of 1,500); nothing failed. In the first the plain seats have
`--base-x hunt=0.5`; the second has no `--base-x`, so its plain seats are the game's own player.
Even is 32.5; one seat's share is +- 0.61 and the margin +- 0.86.

| Field (`--base-x`) | `+x` | Lone `+x` seat | Lone plain seat | Margin | Seconds a part |
|---|---|---|---|---|---|
| `hunt=0.5` | `hunt=0.5,titan_doubt=4` | 31.1 | 32.7 | -1.6 | 323 to 347 |
| none       | `hunt=2`                 | 31.6 | 31.9 | -0.3 | 325 to 363 |

Wins by seat (seats 1, 2, 3):

| Trial | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| `titan_doubt=4` in a `hunt=0.5` field | 31.1 / 32.9 / 32.6 | 31.9 / 32.0 / 32.7 |
| `hunt=2` | 31.6 / 32.7 / 32.3 | 33.2 / 31.7 / 31.9 |

What it shows: `titan_doubt=4` is -1.6 in the `hunt=0.5` field, 1.9 standard errors (level by the
two-standard-error rule, leaning behind); the lone `+x` seat's 31.1 is 2.2 standard errors under
even. `hunt=2` against the game's own player is -0.3, well under one standard error. The seat
shares differ between the two line-ups in both trials, so both settings change the games played.

Logs: `results/E109-hunt05-doubt4.log`, `results/E109-hunt2.log`.

## Verdict (22 December)

Caution with the Titan's legion does not pay among hunters either: `titan_doubt=2` level in both
hunting fields (-0.2, 0.0), `titan_doubt=4` leaning behind (-1.6). `hunt=2` itself is level (-0.3).
No setting changes. Self-play still cannot see the caution a person punishes; the gap is looked for
in the battle (E110).
