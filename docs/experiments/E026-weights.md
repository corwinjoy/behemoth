# E026 — the weights fitted again on the new default

The plain seats play the default from 15 December (`ground_ends=1`,
`ground=0.3`, `mobility=5`), with `points` and `enemy_loss` 0.5 and `caution`
0.7. The +x seat moves one of these: the worth of points and of an enemy's
losses together ([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md) 25, attack more),
`caution`, or `mobility`. No verdict here: the laptop reads this.

## Big run

15 December, 192 threads, build 46a598b (tests pass; lone-Titan check Red 0.5%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Log: `results/E026-weights.log`.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `points=0.35,enemy_loss=0.35` | 32.5 | 32.2 / 32.8 | 33.2 / 31.6 | 32.9 |
| `points=0.65,enemy_loss=0.65` | 32.0 | 32.1 / 33.4 | 32.7 / 31.7 | 32.9 |
| `points=0.8,enemy_loss=0.8` | 30.7 | 33.7 / 33.4 | 32.2 / 30.4 | 34.6 |
| `caution=0.5` | 32.1 | 32.4 / 32.9 | 32.1 / 33.2 | 32.0 |
| `caution=0.9` | 30.3 (4,500 games, +- 0.7) | 33.9 / 33.3 | not played | |
| `mobility=3` | 32.2 | 32.0 / 32.7 | 32.0 / 32.8 | 32.8 |
| `mobility=8` | 32.6 | 32.7 / 32.5 | 33.2 / 31.5 | 32.5 |

In standard errors, the lone seats against an even 32.5 and against a third:

| +x setting | Lone +x, from 32.5 | from 33.3 | Lone plain, from 32.5 | from 33.3 |
|---|---|---|---|---|
| `points=0.35,enemy_loss=0.35` | -0.0 | -1.4 | +0.6 | -0.8 |
| `points=0.65,enemy_loss=0.65` | -0.9 | -2.2 | +0.6 | -0.8 |
| `points=0.8,enemy_loss=0.8` | -3.0 | -4.3 | +3.5 | +2.1 |
| `caution=0.5` | -0.7 | -2.0 | -0.8 | -2.2 |
| `caution=0.9` | -3.1 | -4.3 | | |
| `mobility=3` | -0.4 | -1.8 | +0.5 | -0.9 |
| `mobility=8` | +0.1 | -1.2 | +0.0 | -1.3 |

`points=0.8,enemy_loss=0.8` is behind in both line-ups and `caution=0.9` in the
one played (`tools/trial.sh` stopped it). The other five are level with the
default in both line-ups, and no setting passes. All seven trials use seeds 1 to
4, so they are not independent of one another.

## Verdict (15 December, laptop)

No change. `points` and `enemy_loss` at 0.8 and `caution=0.9` are behind; 0.35 and 0.65,
`caution=0.5`, and `mobility` at 3 and 8 are level with the defaults (0.5, 0.5, 0.7, 5). The
hand weights are where they should be for this judge; the next gains are looked for in the
judge itself (E027, branch `selfplay`).
