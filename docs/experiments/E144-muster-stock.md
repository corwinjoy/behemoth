# E144 — the muster value counts the caretaker's stock

## Big run (first machine)

The `+x` seats against the plain player, `ai+r+h`, 6,000 games a line-up, build 2a2395d,
07:48 to 14:36 UTC 25 Dec, 192 threads, no failures. Even is about 32.5; each share is
± 0.61 and a margin ± 0.86 (two trials together: ± 0.43 and ± 0.61).

| Trial | `+x` setting | Lone `+x` seat | Lone plain seat | Margin | Seconds |
|---|---|---|---|---|---|
| `E144-ref` | `fitted_worth=1,muster_future=5` | 31.8 | 33.6 | -1.8 | 550 to 624 a part of 1,500 |
| `E144-stock01` | the same with `muster_stock=0.1` | 32.1 | 33.2 | -1.1 | 583 to 723 a part |
| `E144-stock03` | the same with `muster_stock=0.3` | 31.5 | 32.9 | -1.4 | 639 to 793 a part |

Mean length 65 to 67 player-turns in all three.

Furthest ahead of `E144-ref` on the usual seeds was `muster_stock=0.1` (by 0.7), so it
and the reference were repeated with `--seed 9` (one run of 6,000 games a line-up):

| Trial | `+x` setting | Lone `+x` seat | Lone plain seat | Margin | Seconds a line-up |
|---|---|---|---|---|---|
| `E144-ref-s9` | `fitted_worth=1,muster_future=5` | 31.6 | 32.9 | -1.3 | 1,987 and 1,993 |
| `E144-stock01-s9` | the same with `muster_stock=0.1` | 30.9 | 33.1 | -2.2 | 2,209 and 2,396 |

The two seed sets together:

| `+x` setting | Lone `+x` seat | Lone plain seat | Margin |
|---|---|---|---|
| `fitted_worth=1,muster_future=5` | 31.7 | 33.25 | -1.55 |
| the same with `muster_stock=0.1` | 31.5 | 33.15 | -1.65 |
