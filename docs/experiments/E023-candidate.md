# E023 — the candidate default, on other games

`ground_ends=1,ground=0.3,mobility=2` passed in [E022](E022-ground-03.md) on
the seeds [E019](E019-ground-ends.md) used. Here it is played on other games,
and at `mobility=5`. The plain seats play the shipped form (`ground=0.6`,
uncorrected, no mobility). No verdict here: the laptop reads this.

## Big run

15 December, 192 threads, build 3057453 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat, each in one part
with its own seed, so none could stop early; an even seat is about 32.5. Log:
`results/E023-candidate.log`.

| +x setting | Seed | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|---|
| `ground_ends=1,ground=0.3,mobility=2` | 78 | 32.4 | 33.6 / 31.2 | 33.2 / 33.9 | 30.4 |
| `ground_ends=1,ground=0.3,mobility=2` | 79 | 34.5 | 31.5 / 31.2 | 33.2 / 33.2 | 31.5 |
| both seeds together (12,000 games, +- 0.4) | | 33.5 | 32.6 / 31.2 | 33.2 / 33.6 | 31.0 |
| `ground_ends=1,ground=0.3,mobility=5` | 78 | 34.4 | 31.6 / 31.3 | 32.7 / 34.0 | 30.6 |

In standard errors, the lone seats against an even 32.5 and against the third
that CONTRIBUTING.md's test names:

| +x setting | Lone +x, from 32.5 | from 33.3 | Lone plain, from 32.5 | from 33.3 |
|---|---|---|---|---|
| `mobility=2`, seed 78 | -0.2 | -1.5 | -3.4 | -4.8 |
| `mobility=2`, seed 79 | +3.3 | +2.0 | -1.6 | -3.0 |
| `mobility=2`, both seeds | +2.2 | +0.3 | -3.6 | -5.5 |
| `mobility=5`, seed 78 | +3.1 | +1.8 | -3.1 | -4.4 |

With `mobility=2` the lone +x seat is level on seed 78 and ahead on seed 79;
over both it is 0.3 standard errors over a third, against E022's 3.2 on the
E019 seeds. The lone plain seat is under a third in every run. `mobility=5`
and `mobility=2` were both played on seed 78, so those two rows are not
independent of each other.

**On the benchmark** (`results/E023-bench.log`; `tools/bench.py 32 --player
ai+r+x`, the 59 labelled positions, 32 samples each; the share of sampled turns
that are right; `bench.py` prints no error):

| `--x` | Score |
|---|---|
| `doubt=1` (the standard player) | 65% |
| `ground_ends=1,ground=0.3,mobility=2` | 63% |
| `ground_ends=1,ground=0.3,mobility=5` | 64% |
