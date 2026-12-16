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
