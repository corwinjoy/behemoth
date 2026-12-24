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

The first machine's half (`NAME=E132 SCALE=2,2.5,0.95 KINDS=markov tools/markov_refit.sh`, as
queued), 24 December 15:53-18:56 UTC, build 52408ba (tests passed; fit on a GPU). No verdict here.

| Network | Recording 20,000 games | Held-out log-loss (the fit's two figures) |
|---|---|---|
| E131 `plain.net` (terrain as before) | 6,054 s | 0.8382 / 0.8384 |
| E131 `markov.net` (`muster_value`, no scale) | 7,030 s | 0.8427 / 0.8429 |
| E132 `markov.net` (`--markov-scale 2,2.5,0.95`) | 6,937 s | 0.8418 / 0.8420 |

Each as the `+n` seats against the built-in judge, 4,000 games a line-up (a share +- 0.74, the
margin +- about 1.5 as E131's block gives it; margin = the lone `+n` seat less the lone plain seat):

| Network | Lone `+n` line-up: `+n` / plain / plain | Two `+n` line-up: `+n` / `+n` / plain | Margin | Seconds a line-up |
|---|---|---|---|---|
| E131 `plain.net` | 27.9 / 34.0 / 34.7 | 28.7 / 30.0 / 37.6 | -9.7 | 1,241, 1,161 |
| E131 `markov.net` | 26.8 / 35.6 / 33.9 | 30.3 / 29.4 / 36.5 | -9.7 | 2,226, 2,161 |
| E132 `markov.net` | 27.1 / 35.5 / 34.3 | 30.2 / 29.0 / 37.3 | -10.2 | 1,997, 2,048 |

The scaled network is behind the built-in judge by as much as E131's two (within the error), and
its held-out log-loss lies between theirs. The log is `results/E132-markov.log`; the network is
`results/E132-nets/markov.net`.

## Verdict on the planner half (24 December, laptop)

Level: -0.6 and -0.3, both inside +- 0.86. On the Tundra snapshot that prompted it the GUI's player
still chose the Brush on 3 of 3 seeds with the scale on, because the judging network makes the final
choice and the planner only ranks candidates. `muster_top` and `muster_top_titan` are deleted. The
scale inside `muster_value` (`--markov-scale`) stays until the refit half reports.

## Verdict on the refit half (24 December, laptop)

No gain: -10.2 with the scale against -9.7 and -9.7 for E131's two, all within the error, and the fit
no better (0.842 against 0.838 plain). On the Tundra snapshot (`tests/positions/snap-1223/tundra.behemoth`,
the GUI's player, 16 rollouts, three seeds) the built-in judge, E131's `plain.net` and `markov.net` and
this scaled `markov.net` each sent the Titan's legion to the Brush on 3 of 3: what the network is told
about musters ahead does not move the choice, so the low rating of the centre comes from how the AI's
own games turn out from there, not from a missing input. `muster_value`, `--markov-scale`,
`--record-markov`, `--muster-value`, NET3 weights, `standing_net.py --markov` and
`tools/markov_refit.sh` are deleted; the three `.net` files under `results/E131-nets` and
`results/E132-nets` load only on builds up to `f15595a`.
