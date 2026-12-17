# E048 — the planner's weights one at a time, under the new judge

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run (first machine, 16 December)

192 threads, 19:15 to 23:39, binary built at 79ced6b (one turn ahead, `attack_battle=1`,
ganging up and `rank_once` all the default; `standoff` still in the code and off; tests
passed). The later logs' headers name 59d3dbd, which adds only a write-up. Each trial moves one
weight of the `+x` seats; plain seats are the default; 6,000 games a line-up, each share ± 0.6,
even 32.5. All 19 trials played both line-ups in full: none failed and none stopped early.

| Weight | Default | Tried | Lone `+x` seat | Lone plain seat | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `caution` | 0.7 | 0.5 | 32.2 | 31.1 | 96 to 156 |
| `caution` | 0.7 | 1 | 32.2 | 34.0 | 99 to 113 |
| `points` | 0.5 | 0.3 | 32.2 | 31.5 | 96 to 110 |
| `points` | 0.5 | 0.8 | 33.0 | 32.5 | 100 to 113 |
| `enemy_loss` | 0.5 | 0.25 | 32.1 | 32.9 | 104 to 120 |
| `enemy_loss` | 0.5 | 1 | 31.8 | 33.5 | 92 to 106 |
| `titan_dent` | 2 | 0 | 31.5 | 32.4 | 99 to 110 |
| `titan_dent` | 2 | 4 | 33.5 | 31.0 | 99 to 106 |
| `ground` | 0.3 | 0 | 32.5 | 31.9 | 95 to 102 |
| `ground` | 0.3 | 0.6 | 32.6 | 31.6 | 98 to 104 |
| `mobility` | 5 | 0 | 32.6 | 33.0 | 98 to 106 |
| `mobility` | 5 | 10 | 33.0 | 32.7 | 99 to 110 |
| `muster_set` | 0.25 | 0 | 33.2 | 31.6 | 98 to 112 |
| `muster_set` | 0.25 | 0.5 | 32.8 | 31.6 | 101 to 106 |
| `split_recruits` | 0.5 | 0 | 30.9 | 33.7 | 98 to 106 |
| `split_recruits` | 0.5 | 1 | 33.0 | 32.3 | 102 to 116 |
| `titan_keeps` | 5 | 0 | 32.5 | 31.9 | 98 to 107 |
| `titan_kill` | 400 | 200 | 32.0 | 32.1 | 101 to 110 |
| `titan_kill` | 400 | 800 | 32.3 | 31.3 | 96 to 108 |

The 156 seconds is the first part of the first trial, which shared the machine for a minute
and a half with the two `--x-standoff 1` battle runs of E055; its other parts took 96 to 108.

What it shows, by the two-standard-error rule (1.2 from even):

- Behind in both line-ups: `split_recruits=0` (-1.6 as the lone `+x` seat, 2.6 standard errors;
  the lone plain seat +1.2, 2.0).
- No weight is two standard errors ahead as the lone `+x` seat. Nearest: `titan_dent=4` (+1.0,
  1.6 standard errors; the lone plain seat -1.5, 2.5), then `muster_set=0` (+0.7; -0.9).
- One line-up of the two past two standard errors, the other level: `caution=1` (the lone plain
  seat +1.5, against it), `caution=0.5` (the lone plain seat -1.4, for it, with its lone `+x`
  seat -0.3), `titan_kill=800` (the lone plain seat -1.2), `titan_dent=0` (-1.0 as the lone
  `+x` seat, 1.6) and `enemy_loss=1` (-0.7; the lone plain seat +1.0) lean behind without
  reaching it.
- The rest are level in both line-ups: `points` either way, `enemy_loss=0.25`, `ground` either
  way, `mobility` either way, `muster_set=0.5`, `split_recruits=1`, `titan_keeps=0`,
  `titan_kill=200`.
- With 38 line-ups played, one or two past two standard errors are to be expected by chance.

## Verdict (16 December, laptop)

A flat top, as in battle (E043): with the judge choosing among the planner's candidates one
turn ahead, the planner's weights hardly show. `split_recruits` must stay (off is behind).
`ground`, `mobility`, `muster_set` and `titan_keeps` are level when off; they stay, since each
went in on evidence or at the user's word and none costs time. Only `titan_dent=4` leans ahead
(33.5 / 31.0: +1.0 and -1.5, 1.6 and 2.5 standard errors): E056 plays it and 6 over twice the
games.

## E056 big run: `titan_dent` 4 and 6 over 12,000 games (first machine, 16 to 17 December)

192 threads, 23:42 to 00:32, binary built at 6289d96 (`standoff` removed; tests passed). Plain
seats are the default (`titan_dent` 2); 12,000 games a line-up, each share ± 0.43, even 32.5.
Both trials played in full; nothing failed or stopped early.

| `+x` setting | Lone `+x` seat | Lone plain seat | Seconds a part of 3,000 |
|---|---|---|---|
| `titan_dent=4` | 32.8 | 32.0 | 179 to 187 |
| `titan_dent=6` | 32.9 | 32.1 | 179 to 188 |

What it shows: over twice the games both are level in both line-ups (+0.3 and +0.4 as the lone
`+x` seat, the lone plain seat -0.5 and -0.4, each about one standard error), on the ahead side
each time; E048's 33.5 / 31.0 for `titan_dent=4` over 6,000 games is not repeated.

## Verdict on E056 (17 December, laptop)

Level at both values over 12,000 games: the lean in E048 was chance. `titan_dent` stays at 2.
The planner's weights are done with.
