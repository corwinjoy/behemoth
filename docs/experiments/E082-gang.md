# E082 — the reach threat lets enemies gang up

**Question.** `reach_gang=G`: in the reach threat, several enemies may strike one creature, and the
blow that brings it down counts (1 + G) times its share. Is it better in battles and in games, at
G = 1 and G = 0.3?

**Set-up.** Second machine, 18 December, branch `selfplay`, build `4630ea6` (the code of `039a9d2`),
192 threads.

## Big run

In battles alone, each way round (`battle_lab --compare --attacker deep+x --defender deep --xw
reach_threat=1,reach_gang=G`):

| G | suite | battles each way | edge in wins | edge in outcome score | seconds |
|---|---|---|---|---|---|
| 1 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −1.9% ± 0.5 | −18.7 ± 4.7 | 43 |
| 1 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −2.9% ± 1.4 | −9.9 ± 9.7 | 18 |
| 0.3 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −1.6% ± 0.5 | −12.9 ± 4.6 | 43 |
| 0.3 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −1.0% ± 1.3 | −2.7 ± 8.9 | 18 |

Behind on the sampled battles at both values (3.8 and 3.2 standard errors); on the large ones behind
at G = 1 (2.1) and level at G = 0.3 (0.8).

In games, as queued: `tools/trial.sh E082-gang1 "battle_reach_gang=1" 6000 ai+r+h` and
`tools/trial.sh E082-gang03 "battle_reach_gang=0.3" 6000 ai+r+h`, three players, 6,000 a line-up.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_reach_gang=1` | 32.3 | 32.4 | 0.0 | 803 |
| `battle_reach_gang=0.3` | 32.3 | 32.3 | 0.0 | 804 |

**These two game lines measure nothing, and nor did E081's.** In `tools/trial.sh`'s games
`reach_threat` is off on every seat, so a weight that only changes the reach threat does nothing
there. `reach_threat` was turned on in `MasterAiConfig::strong()`; `game_sim` builds its players from
`MasterAiConfig()` unless given `--strong`, and `trial.sh` does not give it. Checks, 600 games at
`--seed 1`, the setting on all three seats, same build:

| `--x` on all three seats | wins by seat | battle line-ups estimated | seconds |
|---|---|---|---|
| `battle_reach_gang=0` | 31.3 / 31.8 / 34.5 | 93,324 | 48 |
| `battle_reach_gang=1` | 31.3 / 31.8 / 34.5 | 93,324 | 49 |
| `battle_reach_gang=100` | 31.2 / 32.0 / 34.5 | 93,390 | 49 |
| `battle_reach_threat=0` | 31.2 / 31.8 / 34.7 | 93,342 | 49 |
| `battle_reach_threat=1` | 32.8 / 30.7 / 31.7 | 94,346 | 70 |
| `battle_reach_threat=1,battle_reach_gang=1` | 32.8 / 32.5 / 30.8 | 95,404 | 73 |

Turning `reach_threat` off changes almost nothing (it was already off); turning it on changes the
games and takes 45% longer; `reach_gang` changes the games only once `reach_threat` is on. The same
shows in the times: these trials took 800 s, as trials did before E080 (E075: 837 s), where E080's
with the threat on took 975 s.

So the game player `trial.sh` measures (`ai+r+h`, not `--strong`) does not have E080's gain switched
on, and E081's "level in games" is the same no-op (its margin of 0.0 and "one game in 1,500" were
this).

A game trial that would test it, not run (it is outside the block, and the laptop's to choose):

- `tools/trial.sh NAME "battle_reach_gang=G" 6000 ai+r+h --strong` has the threat on for every seat.
  Timed here: 384 games in 258 s, so about 2.2 hours for one setting's 12,000 games.
- `"battle_reach_threat=1,battle_reach_gang=G"` without `--strong` takes about 16 minutes but sets
  threat-with-gang against no threat at all, to be read against E080's +4.9 ± 0.86.

Logs: `results/E082-battles.log`, `results/E082-gang1.log`, `results/E082-gang03.log`.
