# E039 — the flee guard narrowed; rollouts past 64

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

Machine A (192 threads), 16 December 09:33 to 11:00, built at 5dd0050 (tests pass), the five
commands as the queue has them: `tools/trial.sh` in four parts, `ai+r+h`. Even is 32.5; one
seat's share is +- 0.61 at 6,000 games and +- 0.86 at 3,000. Nothing failed and no trial
stopped early. Logs: `results/E039-dent-25.log`, `E039-dent-15.log`, `E039-dent-40.log`,
`E039-always.log`, `E039-rollouts-128-v-64.log`.

| `+x` | Games a line-up | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Seconds a part: one `+x` seat; two |
|---|---|---|---|---|
| `flee_battle=1,hopeless_dent=0.25` | 6,000 | 33.7 (31.8 / 32.1) | 31.1 (32.9 / 33.2) | 106 to 110; 100 to 113 |
| `flee_battle=1,hopeless_dent=0.15` | 6,000 | 33.3 (31.2 / 33.0) | 31.7 (33.6 / 31.8) | 101 to 110; 106 to 134 |
| `flee_battle=1,hopeless_dent=0.4` | 6,000 | 32.8 (32.1 / 32.7) | 31.3 (33.2 / 33.0) | 106 to 119; 114 to 127 |
| `flee_battle=1,hopeless=-1` | 6,000 | 33.9 (32.0 / 31.3) | 31.7 (33.2 / 32.4) | 91 to 124; 96 to 108 |
| `rollouts=128`, every seat `--rollouts 64` | 3,000 | 35.1 (30.1 / 32.5) | 31.1 (33.7 / 32.2) | 152 to 195; 200 to 253 |

The shares in brackets are the means of the four parts' lines in the log. A part is 1,500
games in the first four trials and 750 in the last, so the last one's seconds are for half as
many games. For the time: trials of settings that cost nothing have taken about 90 to 120
seconds a part of 1,500 on this machine; no trial here had every seat at 64 rollouts and
nothing else changed.

What it shows, against even and by the two-standard-error rule (1.2 at 6,000 games, 1.7 at
3,000):

- `hopeless_dent=0.25`: +1.2 as the lone `+x` seat (2.0 standard errors) and the lone plain
  seat -1.4 (2.4).
- `hopeless_dent=0.15`: level (+0.8 and -0.8, 1.3 standard errors each), on the ahead side in
  both line-ups.
- `hopeless_dent=0.4`: +0.3 as the lone `+x` seat (level) and the lone plain seat -1.2 (2.0).
- `flee_battle=1,hopeless=-1` again: +1.4 (2.2 standard errors) and the lone plain seat -0.8
  (1.3); E035 had 34.0 and 31.5 on other games.
- The four fleeing settings lie within 1.1 of one another as the lone `+x` seat and within 0.6
  as the lone plain seat, under two standard errors of a difference (1.7); none costs time that
  can be seen.
- `rollouts=128` against 64: +2.6 as the lone `+x` seat (3.0 standard errors) and the lone
  plain seat -1.4 (1.6, level), at 3,000 games a line-up.
