# E028 — after the loop: is the fitted judge real, and what made it

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`; the network under test is
`results/E027-nets/B-g12.net`.

## Big run, first machine: the network on other games, and the hand terms with it

Machine A (192 threads), 15 December 22:42 to 23:58, build f12636b, the commands as the queue
has them. The loop here was stopped for it (see E027, *Big run*). Nothing failed; no game was
unfinished.

**`B-g12.net` (`+n`) against the built-in judge, `--seed 31`.** One seat's share is +- 0.43 at
12,000 games and +- 0.53 at 8,000. Logs: `results/E028-3p-lone-new.log`, `-3p-lone-old`, `-2p`,
`-4p-lone-new`, `-4p-lone-old`.

| Line-up | Games | `+n` seats | Plain seats | Draws |
|---|---|---|---|---|
| 3 players, lone new | 12,000 | 35.1 | 31.0 / 31.6 | 2.3% |
| 3 players, lone old | 12,000 | 33.2 / 33.4 | 30.9 | 3.0% |
| 2 players | 12,000 | 51.7 | 46.0 | 2.6% |
| 4 players, lone new | 8,000 | 28.5 | 22.9 / 22.9 / 22.8 | 2.3% |
| 4 players, lone old | 8,000 | 25.4 / 25.2 / 26.0 | 20.7 | 2.7% |

What it shows: the `+n` seats have the larger share in all five line-ups; with three players
the margin as E027 counts it (lone new less lone old) is 35.1 - 30.9 = +4.2, with two the
difference is 5.7, and with four the lone new seat is 5.6 above the plain seats and the lone
old seat 4.8 below the mean of the new.

**Every seat judging by `B-g12.net` (`--net-base`), the `+x` seat changed.** `tools/trial.sh`,
6,000 games asked for in four parts, `ai+r+h`; even is 32.5. Logs: `results/E028-no-terms.log`,
`E028-h2.log`, `E028-h5.log`.

| `+x` | Lone `+x` seat | Lone plain seat | Games played |
|---|---|---|---|
| `ground=0,mobility=0` | 30.2 +- 0.70 | not played | 4,500; stopped early: behind |
| `horizon=2` | 32.4 +- 0.61 | 32.2 +- 0.61 | 6,000 and 6,000 |
| `horizon=5` | 30.1 +- 0.70 | not played | 4,500; stopped early: behind |

What it shows: with the fitted judge, the seat without the two hand terms is behind (2.3 under
even, over three standard errors), `horizon=2` is level in both line-ups, and `horizon=5` is
behind (2.4 under even, over three standard errors).

## Verdict on the first machine's part (16 December, laptop)

**The fitted judge is real.** On games it never saw, `B-g12.net` is ahead with every number of
players: three, 35.1 against 30.9 (ten standard errors apart); two, 51.7 against 46.0; four,
28.5 for the lone new seat and 20.7 for the lone old one, where even is about 24.3. That is
the largest single gain of the project, and it holds outside three-player games, which the
hand terms' gain barely did (E025: four players within a standard error or two).

It becomes the built-in judge once the second machine's part is in: that part measures new
networks "against the built-in judge", so the built-in one stays as it is until then.

**The hand terms stay.** Without `ground` and `mobility` the seat is 2.3 under even with this
judge too: the judge's new inputs have not made them redundant.

**The horizon stays at 3.** Five is behind as before (E015). Two is level in both line-ups, at
about two thirds of the time: worth remembering for the GUI's speed, not a gain.

## Big run, second machine: the data or the self-play

Machine B (192 threads, an H200 for the fits), 15 December 22:43 to 16 December 00:48 UTC, build
f12636b (tests pass; lone-Titan check Red 0.0%, Blue 99.5%), the commands as the queue has them.
The loop here had been stopped by hand before it (see E027, *Big run, machine B*). Nothing failed.

- `built-in-games.net`: fitted to 90,000 games with the built-in judge in every seat (18,000 with
  two players, 54,000 with three, 18,000 with four; `--seed 71`).
- `pooled.net`: fitted to everything loop B recorded, generations 0 to 13. It fitted in memory, so
  no generation was left out. It includes generation 0's 20,000 games by the built-in player and
  generation 13's, which the loop recorded but never fitted.

Both with `--no-inc --extras --lam 0.7`. Matches of 6,000 games a line-up, `--seed 72`, against
the built-in judge. One seat's share is +- 0.61, a margin (lone `+n` share less lone plain share)
+- 0.86. Logs: `results/E028-built-in-games.log`, `results/E028-pooled.log`; the networks are in
`results/E027-nets/`.

| Network | Positions | Games fitted | Held-out log-loss | Knowing nothing |
|---|---|---|---|---|
| `built-in-games` | 1,842,359 | 87,534 | 0.8291 | 0.9981 |
| `pooled` | 8,074,569 | 394,417 | 0.8201 | 0.9853 |

| Network | Lone new: `+n` / plain | Lone old: `+n` / plain | Margin |
|---|---|---|---|
| `built-in-games` | **34.0** / 32.4, 31.0 | 33.9, 33.0 / **30.8** | +3.2 |
| `pooled` | **35.0** / 30.9, 31.6 | 33.9, 33.1 / **30.0** | +5.0 |
| the loop's twelve, average (E027) | | | +3.2 |

What it shows: both networks are ahead of the built-in judge, `built-in-games` by 3.7 standard
errors and `pooled` by 5.8. `built-in-games`, which saw no game played with a fitted judge, has
the same margin as the loop's average. `pooled` is 1.8 +- 1.2 above `built-in-games`: level by the
two-standard-error rule.

To keep in mind when reading it: the two held-out log-losses are on different games, so they are
not on one scale (nor with the loop's). `pooled` differs from `built-in-games` in two ways at
once, 4.4 times the positions and games mostly played with fitted judges, so this run does not
separate those two. The loop's margins were measured with 4,000 games a line-up and other seeds.

## Verdict on the second machine's part (16 December, laptop)

**It is the recipe and the games, not the self-play.** A network that saw only the built-in
judge's games has the loop's margin exactly (+3.2, with the same 1.8 million positions a loop
generation was fitted to), and one fitted to 4.4 times as many has +5.0. The loop's turns of
"record with the best, fit again" added nothing that the same number of games by any decent
player would not have: so games are recorded in bulk from now on, by the current player, and
fitted once (E030).

**B-g12 is the built-in judge from 16 December** (the network with the most games behind it:
two, three and four players, and E029's trials). `pooled` is 1.8 +- 1.2 above the network
fitted to built-in games and may be better still; E030 sets it against B-g12 directly. The
judge of 2 December is kept as `results/E027-nets/built-in-dec02.net`, so the old player can
still be fielded (`--net` with `+n`).
