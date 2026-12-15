# E021 — `mobility`

A land is worth a little for each land a legion could go on to from it
([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md), 29). Off by default, tried as the +x
seat. No verdict here: the laptop reads these.

## Big run

15 December, 192 threads, build 1e24054 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Log: `results/E021-mobility.log`. No trial was stopped early.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `mobility=1` | 34.0 | 30.3 / 33.0 | 31.8 / 33.0 | 32.7 |
| `mobility=2` | 32.7 | 32.0 / 32.5 | 31.8 / 33.8 | 31.8 |
| `mobility=5` | 34.4 | 31.7 / 31.2 | 33.2 / 33.0 | 31.2 |

The lone +x seat is 1.5 over even at weight 1 (2.5 standard errors) and 1.9
over at weight 5 (3.1); at weight 2 it is level. The lone plain seat is 1.3
under even at weight 5 (2.1 standard errors) and within two at 1 and 2.

**On the benchmark** (`results/E021-bench.log`; `tools/bench.py 32 --player
ai+r+x`, the 59 labelled positions, 32 samples each; the share of sampled turns
that are right; `bench.py` prints no error):

| `--x` | Score |
|---|---|
| `doubt=1` (the standard player) | 65% |
| `mobility=1` | 64% |
| `mobility=2` | 64% |
| `mobility=5` | 66% |
