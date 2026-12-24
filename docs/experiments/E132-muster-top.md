# E132 — the top of a muster line counted for more than its points (`muster_top`, `muster_top_titan`)

## The planner: two game trials

Second machine (192 threads), 24 December 2026, 14:18 to 17:11 UTC, build `b58f7b7` (ctest passed).
`tools/trial.sh NAME "x=..." 6000 ai+r+h` as queued. No verdict.

Both trials played both line-ups in full, 6,000 games each; no failures. Even is 32.5; a share is
+- 0.61 and the margin +- 0.86.

| `+x` setting | Lone `+x` seat | Lone plain seat | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `muster_future=5,muster_top=2,muster_top_titan=2.5` | 31.9 | 32.5 | -0.6 | 67 to 69 | 570 to 621 |
| `muster_future=5,muster_top=1.5,muster_top_titan=2` | 32.2 | 32.5 | -0.3 | 66 to 68 | 568 to 655 |

Both margins are under one standard error. (`muster_future=5` alone, with `muster_third=1`, was -0.4
in E127.)

Wins by seat, per cent:

| `+x` setting | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| top 2, Titan 2.5 | 31.9 / 32.4 / 32.4 | 31.7 / 32.4 / 32.5 |
| top 1.5, Titan 2 | 32.2 / 32.3 / 32.0 | 32.3 / 32.0 / 32.6 |

For the first setting the shares by seat are the same in both line-ups to 0.2, so the line-ups say
little apart from each other. The settings do change play: 200 games on one seed (`--seed 5`, the
`+x` seat first, run beside E133 on the same build), shares by seat:

| `+x` setting | Seat 1 (`+x`) | Seat 2 | Seat 3 |
|---|---|---|---|
| `muster_future=0` | 25.5 | 36.0 | 36.0 |
| `muster_future=5` | 29.0 | 32.5 | 36.5 |
| `muster_future=5,muster_top=2,muster_top_titan=2.5` | 30.5 | 31.0 | 36.0 |
| `muster_future=5,muster_top=1.5,muster_top_titan=2` | 30.0 | 34.0 | 34.5 |

(200 games: each share +- 3.3; this shows only that the games differ.)

The logs are `results/E132-top2.log` and `results/E132-top15.log`.

## The judge: the markov refit

The first machine's half (`NAME=E132 SCALE=2,2.5,0.95 KINDS=markov tools/markov_refit.sh`), claimed
by it at 15:50 UTC; its log and the comparison with E131's two networks are for it to add here.

## Verdict on the planner half (24 December, laptop)

Level: -0.6 and -0.3, both inside +- 0.86. On the Tundra snapshot that prompted it the GUI's player
still chose the Brush on 3 of 3 seeds with the scale on, because the judging network makes the final
choice and the planner only ranks candidates. `muster_top` and `muster_top_titan` are deleted. The
scale inside `muster_value` (`--markov-scale`) stays until the refit half reports.
