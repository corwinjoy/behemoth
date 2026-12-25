# E135 — points and enemy value destroyed weighed lower (`points`, `enemy_loss`)

## Big run

Second machine (192 threads), 24 December 2026, 18:24 to 20:45 UTC, build `b58f7b7` (tests passed, the
same build as E132's trials). `tools/trial.sh NAME "x=..." 6000 ai+r+h` as queued. No verdict.

Both trials played both line-ups in full, 6,000 games each; no failures. Even is 32.5; a share is
+- 0.61 and the margin +- 0.86. Today both weights are 0.5.

| `+x` setting | Lone `+x` seat | Lone plain seat | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `points=0.35,enemy_loss=0.35` | 32.6 | 30.9 | +1.7 | 67 to 68 | 505 to 565 |
| `points=0.25,enemy_loss=0.25` | 32.4 | 30.7 | +1.7 | 67 to 68 | 503 to 548 |

Both margins are 2.0 standard errors (1.73 and 1.70 before rounding, against 0.86). In each the lone
`+x` seat is at even (32.6, 32.4) and the margin comes from the lone plain seat, 2.6 and 3.0 standard
errors below even against two `+x` seats.

Wins by seat, per cent:

| `+x` setting | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| 0.35 | 32.6 / 31.9 / 31.5 | 32.6 / 32.6 / 30.9 |
| 0.25 | 32.4 / 32.3 / 31.5 | 32.7 / 33.0 / 30.7 |

The third seat, plain in both line-ups, is the lowest in all four (31.5, 30.9, 31.5, 30.7). On the
same build and seeds in E132 it was 32.0 to 32.5, so this is not that seat's share whatever is
played; the second seat rises by 0.7 when it takes the setting, in both trials.

Mean length is 67 to 68 player-turns, as in E132 and E133 on this build (66 to 69).

The logs are `results/E135-both035.log` and `results/E135-both025.log`.

## Verdict (24 December, laptop)

Ahead at both values, +1.7 +- 0.86 (2.0 standard errors each; the two share seeds and are near
settings, so they are not two independent findings). Older builds had these level (E026, E048). The
GUI's player (`MasterAiConfig::strong()`) plays `points = enemy_loss = 0.35` from now; the default for
every player waits on E139, the same trial on other seeds.

## Other seeds (E139, second machine, 25 December, build `3bfb48a`)

    tools/trial.sh E139-both035 "points=0.35,enemy_loss=0.35" 6000 ai+r+h --seed 9

| Seeds | Lone `+x` | Lone plain | Margin |
|---|---|---|---|
| usual (E135) | | | +1.7 +- 0.86 |
| `--seed 9` | 32.4 | 32.5 | -0.1 +- 0.86 |

The two together are +0.8 +- 0.61. **Verdict (laptop): not confirmed, not made the default.** As with
`titan_dent=1` (E136) the first run's margin was largely the usual seeds' seat effect. 0.35 stays on
for the GUI's player only, as the user's read of play against people, until they say otherwise.
