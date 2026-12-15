# E017 — two more ideas from the guides

Trial settings from [STRATEGY_IDEAS.md](STRATEGY_IDEAS.md) (12 and 3), each off
by default and tried as the +x seat. No verdict here: the laptop reads these.

## Big run

15 December, 192 threads, build 81d2eef (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Logs: `results/E017-feeds.log`, `results/E017-split-waits.log`,
`results/E017-attack-line.log`.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `feeds=1` | 32.1 | 33.1 / 32.5 | 31.8 / 33.2 | 32.6 |
| `feeds=2` | 32.3 | 33.3 / 31.9 | 32.1 / 32.3 | 33.2 |
| `split_waits=1` | 31.4 | 33.3 / 32.9 | 31.4 / 31.4 | 35.2 (3,000 games, +- 0.9) |
| `attack_line=1` | 32.1 | 31.9 / 33.1 | 32.1 / 32.4 | 32.6 |

`feeds` at 1 and 2 and `attack_line` are within two standard errors of even in
both line-ups. `split_waits=1`: the lone +x seat is 1.1 under even (1.8
standard errors), and its second line-up was stopped by `tools/trial.sh` after
3,000 games as behind, the lone plain seat 2.7 over even (three standard
errors).

**The planner's settings on the benchmark** (`results/E017-bench.log`;
`tools/bench.py 32 --player ai+r+x`, the 59 labelled positions, 32 samples
each; the share of sampled turns that are right; `bench.py` prints no error):

| `--x` | Score |
|---|---|
| `doubt=1` (the standard player) | 65% |
| `feeds=1` | 65% |
| `feeds=2` | 64% |
| `attack_line=1` | 66% |
| `alone=1` | 65% |
| `feeds=1,attack_line=1,alone=1` | 68% |

No whole-game line for `alone` was in the block when it ran, so none was run.
