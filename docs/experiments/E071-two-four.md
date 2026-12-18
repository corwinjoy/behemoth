# E071 — today's defaults with two and four players

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run

First machine, 17 December, 12:32 to 13:19 UTC, build `cf45d1d` (tests passed), 192 threads.
`game_sim`, 12,000 games a line-up, seed 81. **`+x` is the old player**: the settings turned on
on 17 December switched off (`battle_wounds=0,split_three=0,stake_sets=0,split_holds=0,
split_sets=0`); the plain seats are the present default. A share is about ± 0.45 with two
players, ± 0.43 with three and ± 0.40 with four. Nothing failed.

| line-up | old seats (`+x`) | new seats (default) | even | seconds |
|---|---|---|---|---|
| 2 players | 44.4 | 52.5 | 48.4 | 294 |
| 4 players, lone old | 20.8 | 24.9 / 25.6 / 24.9 | 24.0 | 934 |
| 4 players, lone new | 23.7 / 22.2 / 23.0 | 27.2 | 24.0 | 920 |
| 3 players, lone old (for scale) | 28.9 | 33.7 / 34.0 | 32.2 | 691 |

Even is the mean share of a seat in that line-up (draws take the rest).

What it shows: the old player is behind the present default in every line-up: by 8.1 points with
two players (44.4 against 52.5), by 4.1 to 4.8 as the lone old seat of four and by 3.5 to 5.0
against the lone new seat of four, and by 4.8 to 5.1 as the lone old seat of three. Each is
many standard errors.

Logs: `results/E071-2p.log`, `E071-4p.log`, `E071-3p.log`.

## Verdict (17 December, laptop)

The settings turned on today hold with two and four players as with three: together worth 4 to 5
points of share against the old player with three or four, 8 with two. They stay.
