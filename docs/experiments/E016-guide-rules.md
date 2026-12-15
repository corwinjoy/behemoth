# E016 — rules from desJardins's guide

Three trial settings from [STRATEGY_IDEAS.md](STRATEGY_IDEAS.md), each off by
default and tried as the +x seat. No verdict here: the laptop reads these.

## Big run

15 December, 192 threads, build 40b59bb (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Logs: `results/E016-teleport.log`, `results/E016-full-flee.log`,
`results/E016-third-cyclops.log`.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `teleport_risk=1` | 31.9 | 33.6 / 32.1 | 31.5 / 33.8 | 32.1 |
| `full_flee=1` | 32.2 | 33.2 / 32.2 | 32.1 / 33.1 | 32.5 |
| `third_cyclops=1` | 32.0 | 32.1 / 33.4 | 32.6 / 32.0 | 33.2 |

No lone seat, +x or plain, is as much as two standard errors from even in any
of the three; no trial was stopped early.
