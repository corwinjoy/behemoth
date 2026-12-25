# E146 — a legion's value at stake counts what it could yet muster

## Big run (first machine)

The `+x` seats against the plain player, `ai+r+h`, 6,000 games a line-up, build 59f5f58,
14:51 to 19:18 UTC 25 Dec, 192 threads, no failures. Even is about 32.5; each share is
± 0.61 and a margin ± 0.86. Every `+x` seat has `fitted_worth=1,muster_future=5,muster_stock=0.1`.

| Trial | `+x` adds | Lone `+x` seat | Lone plain seat | Margin | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `E146-ref` | nothing | 32.1 | 33.2 | -1.1 | 582 to 720 |
| `E146-mw05` | `muster_worth=0.5` | 31.0 | 32.0 | -1.0 | 620 to 720 |
| `E146-mw1` | `muster_worth=1` | 30.9 | 34.0 | -3.1 | 594 to 692 |

Mean length 65 to 67 player-turns in all three.

`E146-ref` was played, not taken from `E144-stock01`: the shares agree to the digit
(32.1 and 33.2 in both) but the seats' win lines differ by 0.1 here and there, so the
two builds' play is not the same game for game.

The `--seed 9` repeats of `muster_worth=0.5` (furthest ahead of the reference, by 0.1)
and of the reference, 19:20 to 21:55 UTC, one run of 6,000 games a line-up. Their logs'
headers show 1f7f008, the commit of the first write-up; the binary is the one built at 59f5f58.

| Trial | `+x` adds | Lone `+x` seat | Lone plain seat | Margin | Seconds a line-up |
|---|---|---|---|---|---|
| `E146-ref-s9` | nothing | 30.9 | 33.0 | -2.1 | 2,186 and 2,380 |
| `E146-mw05-s9` | `muster_worth=0.5` | 30.8 | 33.9 | -3.1 | 2,213 and 2,437 |

The two seed sets together (each share ± 0.43, margin ± 0.61):

| `+x` adds | Lone `+x` seat | Lone plain seat | Margin |
|---|---|---|---|
| nothing | 31.5 | 33.1 | -1.6 |
| `muster_worth=0.5` | 30.9 | 32.95 | -2.05 |
