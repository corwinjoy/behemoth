# E049 — the rollout policy scores a phase's moves once

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

## Big run (first machine, 16 December)

192 threads, 18:13 to 18:41, binary built at 0aad8dc (`attack_battle=1` the default, ganging
up not yet; tests passed). Plain seats are that default; 6,000 games a line-up, each share
± 0.6, even 32.5. Nothing failed or stopped early.

| `+x` setting | Lone `+x` seat | Lone plain seat | Seconds a part of 1,500 |
|---|---|---|---|
| `rank_once=1` | 33.6 | 31.4 | 100 to 105 |
| `rank_once=1,rollouts=21` | 33.6 | 30.8 | 99 to 112 |

No trial with every seat plain was run on this build. The two E050 trials run just before on
the same binary (`battle_focus`, which changes the battles and not the rollout policy) took 100
to 114 seconds a part, so these trials, where one or two of three seats have `rank_once`, show
at most a few seconds saved.

What it shows: `rank_once=1` at the same rollouts is not behind: +1.1 as the lone `+x` seat and
the lone plain seat -1.1, each 1.8 standard errors, so level by the rule and on the ahead side
in both line-ups. With 21 rollouts it is the same as the lone `+x` seat (+1.1) and the lone
plain seat is -1.7 (2.8 standard errors).

## Verdict (16 December, laptop)

On (`rank_once = 1`): the play it imagines is no worse - 33.6 as the lone seat with it and 31.4
as the lone seat without, 1.8 standard errors on the ahead side in each line-up - and it does
less work. At one turn ahead the time saved is a few seconds a part, not the quarter measured
at three turns, so there is nothing to spend on more rollouts (21 for 16: 33.6 / 30.8).
