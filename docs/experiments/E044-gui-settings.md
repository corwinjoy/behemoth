# E044 — what only the GUI's player has, measured

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run (first machine, 16 December)

192 threads, 16:47 to 17:34, binary built at ac81303 (tests passed; the logs' headers name
c903065, which adds only a write-up). Plain seats are the default (one turn ahead, 16
rollouts); even 32.5. Nothing failed, nothing stopped early, and `policy_playouts=1` finished
in 13 minutes, far inside its two hours.

| `+x` setting | Lone `+x` seat | Lone plain seat | Games a line-up | Seconds a part |
|---|---|---|---|---|
| `attack_battle=1` | 34.0 ± 0.6 | 30.6 ± 0.6 | 6,000 | 84 to 98 (of 1,500) |
| `titan_doubt=2` | 33.0 ± 0.6 | 32.1 ± 0.6 | 6,000 | 79 to 87 (of 1,500) |
| `titan_doubt=1` | 32.9 ± 0.6 | 31.4 ± 0.6 | 6,000 | 76 to 84 (of 1,500) |
| `policy_playouts=1` | 34.8 ± 1.5 | 32.7 ± 1.5 | 1,000 | 61 to 112 (of 250) |

What it shows: `attack_battle=1` is ahead in both line-ups (+1.5, 2.5 standard errors; the lone
plain seat -1.9, 3.1) for some ten seconds a part more; both `titan_doubt` settings are level
(`titan_doubt=1`'s lone plain seat, -1.1, is 1.8 standard errors); `policy_playouts=1` is level
at 1,000 games (+2.3, 1.5 standard errors; +0.2) and takes about as long for 250 games as the
others take for 1,500.

## Verdict (16 December, laptop)

- **`attack_battle=1` is on for every player** (34.0 as the lone seat, 30.6 as the lone seat
  without): the battles a move leads to are fought in its rollouts by the quick players, not
  drawn from the model. About a tenth more time.
- `titan_doubt` is level at 1 and 2, on the ahead side: it stays as it is, on for the GUI's
  player only (a person punishes a thinned Titan where self-play does not).
- `policy_playouts=1` is level at 1,000 games (+- 1.5) for several times the time. Not enough
  to take it from the GUI's player or to give it to the others.
