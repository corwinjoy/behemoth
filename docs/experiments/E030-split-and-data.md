# E030 — the split choice with two and four players; a judge fitted to more

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run, first machine: `split_judge=1` with two and four players

Machine A (192 threads), 16 December 01:16 to 01:40, the three commands as the queue has them
(`--seed 41`, every seat judging by `B-g12.net` through `--net-base`). The binary was the one
built at 1945872 for E029 and was not rebuilt: no file under `ai`, `engine`, `tools` or `train`
differs between 1945872 and 11d32c2, and the "New default" commit (b038306) was pulled only
after the runs had ended. Nothing failed; no game was unfinished. One seat's share is +- 0.43
at 12,000 games and +- 0.53 at 8,000.

| Line-up | Games | `+x` seats (`split_judge=1`) | Plain seats | Draws | Log |
|---|---|---|---|---|---|
| 2 players | 12,000 | 53.7 | 43.9 | 2.5% | `results/E030-split-2p.log` |
| 4 players, lone new | 8,000 | 28.1 | 23.2 / 23.4 / 22.4 | 2.9% | `results/E030-split-4p-lone-new.log` |
| 4 players, lone old | 8,000 | 25.1 / 24.9 / 26.1 | 21.2 | 2.7% | `results/E030-split-4p-lone-old.log` |

What it shows: the `+x` seats have the larger share in all three line-ups; with two players the
difference is 9.8, and with four the lone new seat is 5.1 above the mean of the plain seats
(23.0) and the lone old seat 4.2 below the mean of the new (25.4).

## Verdict on the first machine's part (16 December, laptop)

**The split choice is ahead at every player count**: 9.8 with two players, and with four the
lone seat with it 28.1 against 21.2 for the lone seat without. With E029's three-player result
(37.1 against 28.0) that settles it; it is in the default (b038306). The second machine's part
did not run; it is queued again as E032, with the commands for the new build.

## Big run, second machine: more games, and one fit to all of them

Machine B (192 threads, an H200 for the fit), 16 December 01:17 to 05:08 UTC, build 11d32c2 (the
code of d4792b5, before the "New default" commit; not rebuilt during the run), the commands as the
E030 block has them. Nothing failed; no game was unfinished. (E032's second part was queued as if
this had not run; see `E032-next.md`.)

**The games recorded** (`--seed 43`, every seat `split_judge=1` and judging by B-g12): 40,000 with
two players (17 minutes), 120,000 with three (107 minutes), 40,000 with four (43 minutes); draws
2.6%, 2.5%, 2.7%. They are in `train/data/loop/E030` on this machine only.

**The fit**, `all.net`: these 200,000 games, E028's 90,000 and everything loop B recorded
(generations 0 to 13). It fitted in memory, so nothing was left out; 16 minutes.

| Network | Positions | Games fitted | Held-out log-loss | Knowing nothing |
|---|---|---|---|---|
| `pooled` (E028) | 8,074,569 | 394,417 | 0.8201 | 0.9853 |
| `all` | 13,828,255 | 676,498 | 0.8231 | 0.9868 |

The held-out games are not the same, so the log-losses are not on one scale.

**Each against `B-g12.net`**, 12,000 games a line-up. One seat's share is +- 0.43, the margin (lone
new less lone old) +- 0.61. Logs: `results/E030-pooled-v-g12.log`, `results/E030-all-v-g12.log`;
`all.net` is in `results/E027-nets/`.

| Network (`+n`) | `split_judge` in every seat | Seed | Lone new: `+n` / B-g12 | Lone old: `+n` / B-g12 | Margin |
|---|---|---|---|---|---|
| `pooled` | off | 42 | **33.3** / 32.7, 31.3 | 33.0, 33.0 / **31.5** | +1.8 |
| `all` | on | 44 | **33.5** / 32.2, 31.9 | 33.1, 32.9 / **31.2** | +2.3 |

What it shows: both networks are ahead of B-g12, `pooled` by 3.0 standard errors of the margin and
`all` by 3.8. The two margins differ by 0.5 +- 0.9: level. They were also measured with different
settings and seeds, and `all` and `pooled` have not played each other, so this run does not say
whether the further 5.8 million positions helped.

## Verdict on the second machine's part (16 December, laptop)

**`all.net` becomes the built-in judge.** Against B-g12 it is +2.3 +- 0.61 with three players,
and `pooled` +1.8 (+1.5 again in E032): more games still help, but 7.5 times B-g12's games buy
two points and the last 200,000 about half a point (level with `pooled`). Recording more is no
longer the cheap gain; E034 varies the fit instead and checks `all.net` with two and four
players. The unit tests pass with the new tables (the C++ judge reproduces the fit's own check
rows). A same-games check against the file was not exact: on this laptop, under load, two runs
of the same command differ by a game or two in 24 with either network, so `game_sim` is not
repeatable run to run - which also means such checks prove less than earlier write-ups took
them to.
