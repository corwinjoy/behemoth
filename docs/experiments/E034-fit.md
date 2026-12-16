# E034 — the fit's target and length, on the games in hand

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run, second machine

Machine B (192 threads, H200s for the fits), 16 December 05:45 to 07:49 UTC, the commands as the
queue has them, except that the three fits ran at the same time, one a GPU. `game_sim` was built
at fd9b83b, before `all.net` became the built-in judge (f135c7b); every seat was given its network
by file. Seats are the default player of that build (`split_judge=1`). Nothing failed; no game was
unfinished.

**The fits.** Each to the files `all.net` was fitted to: 13,828,255 positions, 676,498 games. The
held-out games are the same for all four, so here the log-losses are on one scale (knowing nothing:
0.9868). "Winner" is the loss at the end of the epochs towards the winner, "final" after the
further half as many towards the `--lam` target; both are measured against the winner.

| Network | `--lam` | `--epochs` | Held-out, winner | Held-out, final | Fit took |
|---|---|---|---|---|---|
| `all` (E030) | 0.7 | 10 | 0.8239 | 0.8231 | 16 min |
| `lam50` | 0.5 | 10 | 0.8239 | 0.8230 | 16 min |
| `lam90` | 0.9 | 10 | 0.8239 | 0.8233 | 15 min |
| `ep20` | 0.7 | 20 | 0.8237 | 0.8228 | 30 min |

**Each (`+n`) against `all.net`**, 12,000 games a line-up, `--seed 45`. One seat's share is
+- 0.43, the margin (lone new less lone old) +- 0.61. Logs: `results/E034-lam50.log`,
`E034-lam90.log`, `E034-ep20.log`; the networks are in `results/E027-nets/`.

| Network | Lone new: `+n` / `all` | Lone old: `+n` / `all` | Margin |
|---|---|---|---|
| `lam50` | **33.5** / 32.2, 31.5 | 31.8, 32.5 / **33.0** | +0.5 |
| `lam90` | **32.6** / 32.7, 32.3 | 32.1, 31.9 / **33.1** | -0.5 |
| `ep20` | **32.9** / 33.1, 31.6 | 31.9, 32.7 / **32.9** | 0.0 |

What it shows: all three are level with `all.net`, none by as much as one standard error of the
margin from it. The held-out losses span 0.0005.

**`all.net` (`+n`) against `B-g12.net` with two and four players**, `--seed 46`. Logs:
`results/E034-all-2p.log`, `E034-all-4p-lone-new.log`, `E034-all-4p-lone-old.log`.

| Line-up | Games | `all` seats | B-g12 seats | Draws |
|---|---|---|---|---|
| 2 players | 12,000 | 48.9 | 48.9 | 2.2% |
| 4 players, lone new | 8,000 | **25.5** | 23.9 / 23.1 / 24.8 | 2.8% |
| 4 players, lone old | 8,000 | 24.6 / 24.4 / 24.5 | **23.7** | 2.7% |
| 3 players, lone new (E030) | 12,000 | **33.5** | 32.2 / 31.9 | 2.4% |
| 3 players, lone old (E030) | 12,000 | 33.1 / 32.9 | **31.2** | 2.9% |

What it shows: with two players the two are level (0.0 +- 0.9). With four, one seat's share is
+- 0.53, and the lone new seat less the lone old one is +1.8 +- 0.75, 2.4 standard errors. With
three it was +2.3 +- 0.61.

## Verdict (16 December, laptop)

**The fit is at its limit for this network and these games.** A shorter or longer target and
twice the epochs are all level with `all.net` (within one standard error), and the held-out
losses span 0.0005. `all.net` stays the built-in judge: level with B-g12 with two players, +2.3
with three, +1.8 with four. Next for the judge is its size (E037: three and four layers);
after that the gains have to come from elsewhere.
