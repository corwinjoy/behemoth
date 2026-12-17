# E041 — the lookahead's shape under the new judge

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. Plain seats are the default of
16 December (`all.net` built in, `split_judge=1`, `flee_battle=1`, `hopeless_dent=0.25`).

## Big run

Machine A (192 threads), 16 December 12:13 to 14:08, the seven commands as the queue has
them: `tools/trial.sh`, 6,000 games a line-up in four parts, `ai+r+h`. Even is 32.5; one
seat's share is +- 0.61 at 6,000 games. Nothing failed and no trial stopped early. Logs:
`results/E041-horizon-2.log`, `E041-horizon-1.log`, `E041-horizon-2-r24.log`,
`E041-candidates-24.log`, `E041-joint-wide.log`, `E041-joint-rounds-6.log`,
`E041-race-off.log`.

The binary was built once, at 58c3d46 (tests pass), and not rebuilt until E045 had ended. The
later logs' first lines name 4a9c3f4 and 614d849: those are what was checked out when the trial
began (pulled for the queue), not what was built. After `horizon=1` the run was interrupted
for E043 (ten minutes of `battle_lab`, as its block asks) and went on with the same binary; no
part of a trial was lost.

| `+x` | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Seconds a part of 1,500: one `+x` seat; two |
|---|---|---|---|
| `horizon=2` | 36.4 (30.1 / 31.0) | 29.4 (33.7 / 34.2) | 102 to 117; 97 to 112 |
| `horizon=1` | 38.8 (28.4 / 30.1) | 25.9 (36.7 / 34.8) | 99 to 109; 85 to 89 |
| `horizon=2,rollouts=24` | 36.5 (30.7 / 29.9) | 28.1 (34.5 / 34.9) | 109 to 121; 108 to 118 |
| `candidates=24` | 33.0 (32.5 / 31.9) | 31.4 (32.5 / 33.3) | 111 to 123; 110 to 123 |
| `joint_top=8,joint_finalists=8` | 32.1 (33.0 / 32.3) | 31.2 (32.2 / 33.9) | 114 to 135; 115 to 123 |
| `joint_rounds=6` | 33.3 (32.5 / 31.5) | 31.9 (32.8 / 32.7) | 113 to 120; 113 to 126 |
| `race=0` | 32.2 (32.6 / 32.3) | 32.1 (32.6 / 32.7) | 115 to 132; 114 to 130 |

The shares in brackets are the means of the four parts' lines in the log. The machine has
other users, so a part's time varies by some seconds; `race=0`, which changes little in the
play, gives the time of a trial at the default on this build: 114 to 132.

What it shows, against even and by the two-standard-error rule (1.2):

- `horizon=2`: ahead in both line-ups (+3.9, 6.3 standard errors; the lone plain seat -3.1,
  5.0). Under B-g12 (E028) it was level.
- `horizon=1`: ahead in both, and further (+6.3, 10.3 standard errors; the lone plain seat
  -6.6, 10.8); with two such seats a part took 85 to 89 seconds, the quickest here.
- `horizon=2,rollouts=24`: ahead in both (+4.0 and -4.4); as the lone `+x` seat the same as
  `horizon=2` at 16 rollouts (36.5 against 36.4), the lone plain seat 1.3 lower (28.1 against
  29.4, a difference of 1.5 standard errors of a difference).
- `candidates=24`: level (+0.5; the lone plain seat -1.1, 1.8 standard errors).
- `joint_top=8,joint_finalists=8`: -0.4 as the lone `+x` seat (level), and the lone plain seat
  -1.3 (2.1 standard errors): the two line-ups point opposite ways.
- `joint_rounds=6`: level (+0.8; the lone plain seat -0.6), on the ahead side in both.
- `race=0`: level in both (-0.3 and -0.4).

## Verdict (16 December, laptop)

- **The horizon is 1 from now on** (`MasterAiConfig::horizon`, 3 until today; `strong()`, the
  GUI's player, had 4 and now has the default). One player-turn ahead is 6.3 points above even
  as the lone seat and leaves the lone seat with three turns 6.6 below, the largest margin of
  any setting since the judge itself, and it is the quickest. Under the old judge three turns
  were best: the judge fitted by self-play knows more about a position than three turns of the
  planner's play add to it, and the play adds noise.
- The other shapes (more candidates, a wider or longer joint search, no racing) are level:
  nothing changed.
- E045 asks whether no turns ahead is better still. What was measured at three turns and may
  not hold at one - more rollouts, the doubt, the planner's own weights - is E051's and E048's.

## Big run, E045: the judge asked straight after the move (horizon 0)

Machine A (192 threads), 16 December 14:09 to 14:34, straight after E041 and on its binary
(built at 58c3d46; the logs' first lines name f3d4b1b and d63d164, which were checked out but
not built). So the plain seats here still look three turns ahead, as in E041, not one as the
default has been since. The two commands as the queue has them: `tools/trial.sh`, 6,000 games
a line-up in four parts, `ai+r+h`. Even is 32.5; one seat's share is +- 0.61. Nothing failed
and neither trial stopped early. Logs: `results/E045-horizon-0.log`,
`results/E045-horizon-0-r4.log`.

| `+x` | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Seconds a part of 1,500: one `+x` seat; two |
|---|---|---|---|
| `horizon=0` | 39.3 (29.1 / 28.5) | 26.4 (35.5 / 34.5) | 98 to 112; 83 to 92 |
| `horizon=0,rollouts=4` | 34.5 (30.9 / 31.8) | 30.4 (32.7 / 33.7) | 98 to 108; 85 to 92 |
| `horizon=1` (E041, for comparison) | 38.8 (28.4 / 30.1) | 25.9 (36.7 / 34.8) | 99 to 109; 85 to 89 |

What it shows: against seats that look three turns ahead, `horizon=0` is ahead in both
line-ups (+6.8, 11.2 standard errors; the lone plain seat -6.1, 10.0), within one standard
error of a difference (0.86) of `horizon=1` in each (39.3 against 38.8, 26.4 against 25.9),
and no quicker than `horizon=1` here. With 4 rollouts in place of 16 it is still ahead of
those seats in both line-ups (+2.0, 3.3 standard errors; the lone plain seat -2.1, 3.4), and
4.8 lower as the lone `+x` seat than at 16 rollouts, at the same seconds a part. Horizon 0 was
not set against horizon 1 directly.

## Verdict on E045 (16 December, laptop)

No turns ahead is as good as one (39.3 / 26.4 against 38.8 / 25.9 on the same footing; set
against each other directly on the laptop, 480 games a line-up, the lone seat with none 32.1
and the lone seat with one 31.0: level) and no quicker. The horizon stays 1. What the 16
rollouts still buy at no turns ahead (4 are 4.8 lower) is the drawing of what cannot be seen
and of the battles the turn starts, not play: so the judge is now nearly the whole of the
lookahead, and the way on is a better judge (E040, E053) and better turns to put to it (E052).
