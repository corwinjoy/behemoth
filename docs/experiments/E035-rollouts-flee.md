# E035 — more rollouts, and fleeing by lookahead with them

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. Plain seats are the default with
`all.net` as the built-in judge.

## Big run

Machine A (192 threads), 16 December 07:08 to 09:15, built at 5b5520a (tests pass), the five
commands as the queue has them: `tools/trial.sh`, 6,000 games a line-up in four parts,
`ai+r+h`. Even is 32.5; one seat's share is +- 0.61 at 6,000 games. Nothing failed and no
trial stopped early. Logs: `results/E035-rollouts-64.log`, `E035-rollouts-64-v-32.log`,
`E035-flee-always-at-32.log`, `E035-flee-1-always.log`, `E035-h4-at-32.log`.

| `+x` | Every seat | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Seconds a part of 1,500: one `+x` seat; two |
|---|---|---|---|---|
| `rollouts=64` | the default (16 rollouts) | 37.5 (30.3 / 29.8) | 28.6 (35.0 / 33.4) | 151 to 166; 192 to 217 |
| `rollouts=64` | `--rollouts 32` | 33.9 (31.2 / 32.0) | 30.5 (33.3 / 33.6) | 183 to 208; 203 to 235 |
| `flee_battle=2,hopeless=-1` | `--rollouts 32` | 33.5 (31.6 / 32.2) | 31.6 (33.2 / 32.6) | 237 to 274; 304 to 330 |
| `flee_battle=1,hopeless=-1` | the default | 34.0 (32.0 / 31.2) | 31.5 (33.4 / 32.6) | 94 to 106; 100 to 111 |
| `horizon=4` | `--rollouts 32` | 31.9 (32.8 / 33.1) | 32.8 (33.3 / 30.8) | 156 to 162; 167 to 207 |

The shares in brackets are the means of the four parts' lines in the log. For the time: with
every seat the default, E033's and E032's trials of settings that cost nothing took about 90
to 120 seconds a part on this machine (it has other users, so a part varies by some seconds);
no trial here had every seat at 32 rollouts and nothing else changed.

What it shows, against even and by the two-standard-error rule (1.2):

- `rollouts=64` against 16: ahead in both line-ups (+5.0, 8.2 standard errors; the lone plain
  seat -3.9, 6.4). E033 had `rollouts=32` against 16 at +2.0 and -2.4.
- `rollouts=64` against 32: ahead in both line-ups (+1.4, 2.2 standard errors; the lone plain
  seat -2.0, 3.3).
- `flee_battle=2,hopeless=-1` with every seat at 32 rollouts: level (+1.0, 1.7 standard
  errors; the lone plain seat -0.9, 1.5), on the ahead side in both, and the slowest here. At
  16 rollouts (E033) it was +1.3 and -1.7.
- `flee_battle=1,hopeless=-1`: +1.5 as the lone `+x` seat (2.4 standard errors) and the lone
  plain seat -1.0 (1.6), at no cost in time that can be seen.
- `horizon=4` with every seat at 32 rollouts: level in both line-ups (-0.6, and the lone
  plain seat +0.3).

## Verdict (16 December, laptop)

- **Rollouts go on paying**: 64 against 16 is +5.0 (the lone seat without -3.9), 64 against 32
  +1.4 (-2.0). No change in the code: 16 is the trial player's figure and the GUI's player has
  128. E039 asks whether 128 is ahead of 64. A longer horizon at 32 rollouts is level.
- **Fleeing by lookahead, always asked, is ahead over the three trials taken together**: the
  lone seat with it +1.3, +1.0, +1.5 (mean +1.3 +- 0.35) and the lone seat without -1.7, -0.9,
  -1.0; the cheap form (`flee_battle=1`) costs no time. **Not on**: with it the unit test's two
  Ogres stand against six creatures and hand over full points for nothing. So the guard is
  narrowed instead of removed (`hopeless_dent`, new, off): the flee stands only where the
  defence neither wins nor destroys that share of the attacker's worth. E039 tries it at three
  shares beside the always-asked form.
