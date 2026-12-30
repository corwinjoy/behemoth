# E170: the lookahead's players muster by the pick (`muster_inner=1`)

Second machine (claimed at the user's word, 29 December), build `a2350d9`, tests passed. No verdict.

## Where it differs

`game_sim --diverge train/data/diverge/muster_inner --x "muster_inner=1" --games 400 --seed 3`: **400 of 400 games
differed**, in 103 s. Median `game turn=` of the saved positions 13. Stage of the first difference: Move 371,
Split 28, Flee 1.

As the block directs for a setting that differs in nearly every game early on, the play-on was skipped and the game
trial run instead (the switch used here: 300 or more of 400 games and a median turn of 15 or under). So there are no
per-position differences, and no mean difference by kind of decision can be given; the counts by stage above are all
the log holds.

## Game trial

`tools/trial.sh E170-muster-inner "muster_inner=1" 1000 ai+r+h`, usual seeds, 1,000 games a line-up, 14,153 s in all.
Log: `results/E170-muster-inner.log`. Shares in %, each +- 1.49.

| Line-up | Seat 1 | Seat 2 | Seat 3 | Seconds a game |
|---|---|---|---|---|
| `+x`, plain, plain | **31.8** | 32.4 | 32.2 | 6.4 |
| `+x`, `+x`, plain | 32.7 | 34.3 | **30.4** | 7.7 |

Lone `+x` seat 31.8, lone plain seat 30.4: **+1.4 +- 2.1** (0.7 standard errors). Usual seeds only; the first seat
runs high on them, and edges of this size have not repeated on other seeds (E139).

## Time

200 games, seed as the tool's default, every seat the same player, 192 threads:

| Every seat | Seconds | Seconds a game | Mean length (player-turns) | Seconds a player-turn |
|---|---|---|---|---|
| `muster_inner=1` | 2,026 | 10.1 | 67 | 0.151 |
| `muster_pick=4` (the default) | 1,414 | 7.1 | 74 | 0.096 |

About 43% more time a game and 58% more a player-turn with the setting. One run of 200 games each, so the game
lengths (67 against 74) differ partly by chance.

## Verdict (laptop, 30 December)

**Level; deleted.** `muster_inner` is removed from the code.
