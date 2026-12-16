# E032 — what to run now (16 December)

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. Plain seats are the new default
(B-g12 built in, `split_judge=1`).

## Big run, first machine: settings tried again under the new judge

Machine A (192 threads), 16 December 03:52 to 04:37, built at 56104b5 (tests pass), the four
commands as the queue has them: `tools/trial.sh`, 6,000 games a line-up in four parts,
`ai+r+h`. Even is 32.5; one seat's share is +- 0.61 at 6,000 games. Nothing failed. Logs:
`results/E032-split-wide.log`, `E032-hunt.log`, `E032-doubt-half.log`, `E032-doubt-2.log`.

| `+x` | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Games a line-up | Seconds a part of 1,500 |
|---|---|---|---|---|
| `split_judge=2` | 31.4 (32.2 / 33.6) | 33.1 (32.4 / 32.1) | 6,000 | 106 to 131 |
| `hunt=0.5` | 33.5 (31.7 / 32.4) | 32.3 (32.9 / 32.6) | 6,000 | 94 to 122 |
| `doubt=0.5` | 33.6 (31.4 / 32.4) | 32.0 (32.4 / 33.2) | 6,000 | 92 to 105 |
| `doubt=2` | 27.4 +- 1.21 (36.8 / 33.5) | not played | 1,500; stopped early: behind | 110 |

The shares in brackets are the means of the parts' lines in the log.

What it shows: `split_judge=2` is under even as the lone `+x` seat by 1.1 (1.8 standard errors)
and the lone plain seat is 0.6 over, so level by the two-standard-error rule, on the behind
side in both line-ups; `hunt=0.5` (+1.0, and the lone plain seat -0.2) and `doubt=0.5` (+1.1,
and the lone plain seat -0.5) are level, on the ahead side in both line-ups; `doubt=2` was 5.1
under even after 1,500 games (4.2 standard errors) and was stopped by the script.

## Verdict on the first machine's part (16 December, laptop)

- **`split_judge=2` is level, on the behind side in both line-ups, and is removed.** Showing the
  lookahead three more splits (three off a seven, a six splitting) gains nothing over choosing
  between the rule's split and none: at this horizon it cannot see what a split of a six pays.
- **`hunt=0.5` and `doubt=0.5` are level**, each about one point on the ahead side; neither is
  turned on. `doubt=2` is behind. `doubt=0` is queued (E033) to see whether the side continues.

## Big run, second machine: what E030's run covers, and `pooled` under the new default

Machine B (192 threads), 16 December. **This part was not run as a whole.** E030's second part,
which it was to replace, had been running here since 01:17 UTC, and it finished (see
`E030-split-and-data.md`). Which command here is covered by what:

| E032 command | Done as |
|---|---|
| `pooled.net` against the built-in judge | run here, on the new default's build (below) |
| 200,000 games recorded, `--seed 43` | E030's recordings, build 11d32c2 with `--net-base B-g12.net --x split_judge=1`; not repeated |
| the fit `all.net` | E030's, to those recordings |
| `all.net` against B-g12, `--seed 44` | E030's match, same build and settings as the recordings; not repeated |

So there is no `train/data/loop/E032` and no `results/E032-all-v-g12.log`.

The reason for not repeating them: 11d32c2 with those two settings should be the new default
player. Checked with 120 games each of two, three and four players at `--seed 43` on both builds
(11d32c2 and 56104b5): the same shares with three players, and a difference of one or two games a
seat with two and four. The recordings are not the same byte for byte, but neither are two runs of
11d32c2 itself.

**`pooled.net` (`+n`) against the new default**, 05:08 to 05:30 UTC, build 56104b5 (tests pass),
12,000 games a line-up, `--seed 42`, the split choice on in every seat. One seat's share is
+- 0.43, the margin (lone new less lone old) +- 0.61. Nothing failed; no game was unfinished. Log:
`results/E032-pooled-v-g12.log`. The last two rows are E030's, for comparison.

| Network (`+n`) | `split_judge` in every seat | Seed | Lone new: `+n` / B-g12 | Lone old: `+n` / B-g12 | Margin |
|---|---|---|---|---|---|
| `pooled` | on | 42 | **32.6** / 32.6, 32.0 | 32.3, 34.1 / **31.1** | +1.5 |
| `all` (E030) | on | 44 | **33.5** / 32.2, 31.9 | 33.1, 32.9 / **31.2** | +2.3 |
| `pooled` (E030) | off | 42 | **33.3** / 32.7, 31.3 | 33.0, 33.0 / **31.5** | +1.8 |

What it shows: `pooled` is ahead of B-g12 by 2.5 standard errors of the margin; that comes from the
lone old seat, 3.3 standard errors under the even 32.5, while the lone new seat (32.6) is level.
With the split choice on in both, `all` is 0.8 +- 0.9 above `pooled`: level.
