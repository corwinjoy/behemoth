# E037 — a deeper judge; the refitted battle model again

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run, second machine

Machine B (192 threads, H200s for the fits), 16 December 08:27 to 09:51 UTC, build 91b6441 (tests
pass; the built-in judge is `all.net`), the commands as the queue has them, except that the two
fits ran at the same time, one a GPU. Nothing failed; no game was unfinished in the matches of the
two networks.

**The fits.** To the files `all.net` was fitted to (13,828,255 positions, 676,498 games), `--lam
0.7`. The held-out games are the same for all three, so the log-losses are on one scale. "Winner"
is the loss after the 10 epochs towards the winner, "final" after the 5 towards the `--lam` target.

| Network | Layers | Held-out, winner | Held-out, final | Fit took |
|---|---|---|---|---|
| `all` (E030) | 2 | 0.8239 | 0.8231 | 16 min |
| `deep3` | 3 | 0.8238 | 0.8228 | 19 min |
| `deep4` | 4 | 0.8236 | 0.8227 | 23 min |

**Each (`+n`) against `all.net` (plain seats)**, 12,000 games a line-up, `--seed 47`. One seat's
share is +- 0.43, the margin (lone new less lone old) +- 0.61. Logs: `results/E037-deep3.log`,
`E037-deep4.log`; the networks are in `results/E027-nets/`.

| Network | Lone new: `+n` / `all` | Lone old: `+n` / `all` | Margin | Seconds a line-up |
|---|---|---|---|---|
| `deep3` | **32.2** / 32.9, 32.5 | 32.8, 31.8 / **33.0** | -0.8 | 682, 683 |
| `deep4` | **31.8** / 32.4, 33.3 | 32.1, 32.3 / **33.0** | -1.2 | 685, 728 |

What it shows: both are level with `all.net` by the two-standard-error rule, on the behind side in
both line-ups; `deep3` is 1.3 standard errors of the margin behind and `deep4` just under 2.0. The
held-out losses are 0.0003 and 0.0004 lower than `all.net`'s. The deeper judges hardly slow the
games.

**The battle model fitted on 14 December in the rollouts** (`battle_model=1` as `+x`),
`tools/trial.sh`, 6,000 games a line-up in four parts, `ai+r+h`. Even is 32.5; one seat's share is
+- 0.61. Log: `results/E037-battle-model.log`.

| `+x` | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Games a line-up | Seconds a part of 1,500 |
|---|---|---|---|---|
| `battle_model=1` | 32.4 (32.7 / 32.3) | 32.7 (31.8 / 32.7) | 6,000 | 98 to 118 |

The shares in brackets are the means of the parts' lines in the log.

What it shows: level in both line-ups, each within half a standard error of even.
