# E133 — the player with lookahead holds a seven whole to attack (`split_holds` above 1)

## Big run

Second machine (192 threads), 24 December 2026, 17:11 to 18:24 UTC, build `b58f7b7` (tests passed, the
same build as E132's trials). No verdict.

All three trials were stopped early by `tools/trial.sh` as behind in the lone-`+x` line-up; the
second line-up was not played, so there is no margin. Even is 32.5; a share is +- 0.86 at 3,000 games
and +- 0.70 at 4,500.

| `+x` setting | Games played | Lone `+x` seat | The two plain seats | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|
| `split_holds=2` | 4,500 | 29.8 | 32.6 / 34.1 | 66 to 68 | 503 to 666 |
| `split_holds=3` | 3,000 | 29.8 | 32.4 / 34.4 | 66 to 67 | 509 to 527 |
| `split_holds=4` | 4,500 | 30.1 | 32.1 / 34.7 | 66 to 67 | 500 to 534 |

Each is behind as the lone `+x` seat, by 3.8, 3.2 and 3.4 standard errors, and by about the same
amount at each value (29.8, 29.8, 30.1).

(`E133-holds2`'s first part, 666 s, ran beside a 200-game check for E132.)

The logs are `results/E133-holds2.log`, `E133-holds3.log` and `E133-holds4.log`.

## Verdict (24 December, laptop)

Behind at every value, by about the same amount (29.8, 29.8, 30.1 against an even 32.5): the player
with lookahead does worse holding a seven for a possible attack than splitting it. As with E129, this
measures the AI holding and then playing on as the AI does; it does not show that a person who holds
and then follows through on the attack or the block is wrong. The `split_holds` > 1 branch is deleted;
`split_holds=1` (rollout players only, E062) stays.
