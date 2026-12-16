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
