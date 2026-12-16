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
