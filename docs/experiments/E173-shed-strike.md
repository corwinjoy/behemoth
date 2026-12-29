# E173: the shed pair at half value, and never holding to strike

Second machine, build `ae10051` (the faster build), tests passed. No verdict. Each test: positions where the setting
changes the decision, mined from 400 games (`--diverge`, seed 3); 48 drawn from the whole list (`SPREAD=1`), each
played on 30 games either way, 32 at once with `--threads 6`. A difference is the mover's share of wins after the
setting's choice less after the other's, in points; one position's difference has an error of about 12, so "by more
than 14" is a little over one such error.

| Test | Differed (of 400) | Stage of the difference | Median turn, all / the 48 | Mean difference | Ahead / behind by more than 14 | Time |
|---|---|---|---|---|---|---|
| `core_shed=0.5` against 0, both with `titan_core=1` | 383 | Move 332, Split 40, Flee 11 | 20 / 18 | **+1.4 +- 1.4** | 3 / 3 | mine 495 s, play-on 5,517 s |
| `split_strike=0` against the default (hold for a prize of 20 or more) | 267 | Split 267 | 21 / 18 | **+2.7 +- 1.7** | 9 / 2 | mine 1,478 s, play-on 6,362 s |

By stage among the 48 of `core_shed`: at Move +0.6 +- 1.5 (44 positions), at Split +10.0 +- 3.6 (4 positions).
Turns of the 48 ran from 7 to 71. Log: `results/E173-core-shed.log`.

`split_strike`: every difference is at a Split; turns of the 48 ran from 10 to 124. The mean is 1.6 standard errors.
Log: `results/E173-strike.log`.

Seconds a game on the faster build: not measured directly here (the play-on prints none); 2,880 games in 5,517 s on
192 threads is 1.9 s a game from mid-game positions, against 3.5 s a game for E167's split play-on (1,920 games in
6,691 s) - the positions differ, so this is a rough comparison only.
