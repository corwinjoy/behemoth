# E024 — terrain in the risk, and the bait

Two trial settings, each alone and off by default: `risk_model`
([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md) 22: the risk to a legion takes the
terrain from the fitted battle model, by this share) and `bait` (30: credit for
a legion whose taker another of mine could then reach and beat). No verdict
here: the laptop reads these.

## Big run

15 December, 192 threads, build 3057453 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Log: `results/E024-risk-bait.log`.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `risk_model=1` | 28.7 (1,500 games, +- 1.2) | 33.9 / 35.1 | not played | |
| `risk_model=0.5` | 31.1 | 33.6 / 32.8 | 32.0 / 32.9 | 32.5 |
| `bait=1` | 31.4 | 33.0 / 33.2 | 30.9 / 32.4 | 33.8 |
| `bait=3` | 30.0 (4,500 games, +- 0.7) | 34.0 / 33.3 | not played | |

In standard errors, the lone seats against an even 32.5 and against a third:

| +x setting | Lone +x, from 32.5 | from 33.3 | Lone plain, from 32.5 | from 33.3 |
|---|---|---|---|---|
| `risk_model=1` | -3.1 | -3.8 | | |
| `risk_model=0.5` | -2.2 | -3.6 | +0.1 | -1.3 |
| `bait=1` | -1.7 | -3.1 | +2.1 | +0.7 |
| `bait=3` | -3.5 | -4.7 | | |

`tools/trial.sh` stopped `risk_model=1` and `bait=3` as behind. At the lower
weights `risk_model=0.5` is behind by the lone +x seat and level by the lone
plain one; `bait=1` is level by the lone +x seat and behind by the lone plain
one. No setting is ahead in any line-up. All four trials use seeds 1 to 4, so
they are not independent of one another.

**Speed**, games a second from the logs. The plain run is 1,500 games with
every seat plain, seed 1, on the same build (`results/E024-plain-speed.log`),
added for this comparison:

| | One +x seat | Two +x seats |
|---|---|---|
| every seat plain | 16.0 | |
| `risk_model=1` | 16.7 | not played |
| `risk_model=0.5` | 16.1 | 15.1 |
| `bait=1` | 16.1 | 15.3 |
| `bait=3` | 15.8 | not played |

`risk_model` shows no cost in time beyond the spread between runs (single parts
of 1,500 games took 90 to 105 s; the plain run 94 s).

**On the benchmark** (`results/E024-bench.log`; `tools/bench.py 32 --player
ai+r+x`, the 59 labelled positions, 32 samples each; `bench.py` prints no
error, and the dice alone give at most +- 1.1 points):

| `--x` | Score |
|---|---|
| `doubt=1` (the standard player) | 65% |
| `risk_model=1` | 62% |
| `risk_model=0.5` | 60% |
| `bait=1` | 66% |
| `bait=3` | 66% |
