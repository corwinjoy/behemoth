# E125 — the E121 refit of the battle estimate, in games (`battle_model=1`)

Second machine, build `4ae9da6` (ctest passed), 24 December 2026, 00:51 to 02:01 UTC.
`tools/trial.sh E125-refit "battle_model=1" 6000 ai+r+h`: three players, 6,000 games a line-up in four
parts of 1,500, the same seeds in both line-ups. Not stopped early; nothing failed.
Log: `results/E125-refit.log`.

Share of wins, per cent, each +- 0.61; the margin is the lone `+x` seat's share less the lone plain
seat's, +- 0.86.

| Line-up | Seat 1 | Seat 2 | Seat 3 |
|---|---|---|---|
| `+x`, plain, plain | **32.6** (`+x`) | 32.0 | 31.4 |
| `+x`, `+x`, plain | 32.4 (`+x`) | 33.4 (`+x`) | **30.7** (plain) |

**Margin: +1.9 +- 0.86** (32.65 less 30.70; 2.3 standard errors).

| | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| Mean game length, player-turns, by part | 64, 65, 65, 64 | 65, 65, 66, 65 |
| Seconds a part | 507, 510, 518, 529 | 528, 506, 528, 536 |

For comparison, E120's parts on build `04b5fef` the day before: 62 to 65 player-turns; 505 to 525 s
with `muster_future=3`, 541 to 638 s with `muster_future=5`. E118's on `086fb83`: 385 to 400 s.

## Verdict (24 December)

Ahead: +1.9 +- 0.86 (2.3 standard errors), at no cost in time, and the first refit of the estimate
to gain in games (E037, E065 were level). The E121 refit is now the built-in model
(`ai/battle_net_generated.inc`); `battle_model=1` selects the same file until a next refit.
