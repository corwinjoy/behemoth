# E033 — fleeing by lookahead, and the lookahead's settings, under the new judge

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. Plain seats are the default of
16 December (B-g12 built in, `split_judge=1`).

## Big run

Machine A (192 threads), 16 December 04:50 to 06:18, built at 31ef7c3 (tests pass), the five
commands as the queue has them: `tools/trial.sh`, 6,000 games a line-up in four parts,
`ai+r+h`. Even is 32.5; one seat's share is +- 0.61 at 6,000 games. Nothing failed and no
trial stopped early. Logs: `results/E033-flee-2.log`, `E033-flee-1.log`,
`E033-flee-2-always.log`, `E033-doubt-0.log`, `E033-rollouts-32.log`.

| `+x` | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Seconds a part of 1,500: one `+x` seat; two | Mean |
|---|---|---|---|---|
| `flee_battle=2` | 33.3 (31.8 / 32.8) | 32.6 (32.8 / 32.4) | 128 to 137; 163 to 175 | 151 |
| `flee_battle=1` | 33.6 (32.8 / 31.6) | 31.6 (33.1 / 32.9) | 102 to 124; 112 to 129 | 114 |
| `flee_battle=2,hopeless=-1` | 33.8 (30.8 / 32.9) | 30.8 (33.8 / 32.4) | 143 to 151; 171 to 194 | 170 |
| `doubt=0` | 31.4 (32.2 / 33.7) | 33.5 (32.4 / 31.5) | 88 to 95; 83 to 93 | 90 |
| `rollouts=32` | 34.5 (31.5 / 31.6) | 30.1 (34.6 / 32.8) | 113 to 135; 134 to 182 | 134 |

The shares in brackets are the means of the four parts' lines in the log. For the time: E032's
`hunt=0.5` and `doubt=0.5` trials on this machine, the same line-ups, took 92 to 122 seconds a
part (the machine has other users, so a part's time varies by some seconds).

What it shows, against even and by the two-standard-error rule (1.2):

- `flee_battle=2`: level in both line-ups (+0.8, and the lone plain seat +0.1), at about a
  third more time with one such seat and a half more with two.
- `flee_battle=1`: level (+1.1, 1.8 standard errors; the lone plain seat -0.9, 1.5), on the
  ahead side in both; little or no cost in time.
- `flee_battle=2,hopeless=-1`: ahead in both line-ups (+1.3, 2.1 standard errors; the lone
  plain seat -1.7, 2.8), the slowest of the five.
- `doubt=0`: level (-1.1, 1.8 standard errors; the lone plain seat +1.0, 1.6), on the behind
  side in both, and the quickest.
- `rollouts=32`: ahead in both line-ups (+2.0, 3.3 standard errors; the lone plain seat -2.4,
  3.9), at about a fifth more time with one such seat and nearly a half more with two.

## Verdict (16 December, laptop)

- **More rollouts pay under the new judge**: `rollouts=32` against 16 is +2.0 as the lone seat
  and the lone seat without it -2.4, for a fifth to a half more time. Nothing changes in the
  code: 16 is the trial player's figure, chosen for speed, and the GUI's strong player already
  has 128. E035 asks whether 64 goes on, and trials from now on may be run at 32.
- **Fleeing by lookahead is ahead only when it is always asked** (`flee_battle=2,hopeless=-1`:
  +1.3, the lone seat without it -1.7); with the formula's hopeless flees left standing it is
  level, as on the laptop (33.5 / 32.5 and 33.7 / 33.2 of 1,000). Two standard errors, and the
  slowest of the five, so not on yet: E035 runs it again with every seat at 32 rollouts, and
  the cheap form (`flee_battle=1`) always asked. If it holds, `hopeless=-1` goes into the
  GUI's strong player, which already has `flee_battle=2`.
- **`doubt=0` is level, on the behind side; `doubt` stays 1.**
