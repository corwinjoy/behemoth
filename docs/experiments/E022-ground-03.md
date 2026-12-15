# E022 — the corrected territory count at 0.3, again and with `mobility`

[E019](E019-ground-ends.md) had `ground_ends=1,ground=0.3` a little ahead.
Here it is played once more with other games, and then together with
`mobility` (STRATEGY_IDEAS 29). The plain seats play the shipped form
(`ground=0.6`, uncorrected, no mobility). No verdict here: the laptop reads
this.

## Big run

15 December, 192 threads, build 1e24054 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Log: `results/E022-ground-03.log`. No line-up stopped early.

| +x setting | Seeds | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|---|
| `ground_ends=1,ground=0.3` (E019) | 1 to 4 | 33.2 | 31.8 / 32.4 | 32.9 / 33.5 | 31.1 |
| `ground_ends=1,ground=0.3` | 77 | 33.6 | 31.8 / 32.4 | 32.8 / 32.9 | 31.7 |
| both runs together (12,000 games, +- 0.4) | | 33.4 | 31.8 / 32.4 | 32.9 / 33.2 | 31.4 |
| `ground_ends=1,ground=0.3,mobility=2` | 1 to 4 | 35.2 | 31.1 / 30.9 | 32.1 / 33.7 | 31.8 |
| `ground_ends=1,ground=0.3,mobility=1` | 1 to 4 | 34.4 | 30.7 / 32.2 | 33.8 / 32.5 | 31.4 |

In standard errors, the lone seats against an even 32.5 and against the third
that CONTRIBUTING.md's test names:

| +x setting | Lone +x, from 32.5 | from 33.3 | Lone plain, from 32.5 | from 33.3 |
|---|---|---|---|---|
| `ground=0.3`, seed 77 | +1.8 | +0.4 | -1.3 | -2.7 |
| `ground=0.3`, both runs | +2.1 | +0.2 | -2.6 | -4.5 |
| with `mobility=2` | +4.5 | +3.2 | -1.2 | -2.6 |
| with `mobility=1` | +3.0 | +1.7 | -1.8 | -3.2 |

`mobility=2` passes the test as written (the lone +x seat two standard errors
over a third, the lone plain seat under it); `mobility=1` and `ground=0.3` alone
do not, short on the lone +x seat.

Two cautions. The gain with `mobility` over `ground=0.3` alone is in the first
line-up only (lone +x 35.2 and 34.4 against 33.2); in the second the lone plain
seat is no lower (31.8 and 31.4 against 31.1). And the two `mobility` trials
were played on the same seeds as each other and as E019, so they are not
independent of one another.
