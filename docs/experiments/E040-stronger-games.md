# E040 — games by a stronger player, and a fit to them

**Question.** Is a judge fitted to games by a stronger player (every seat at 64 rollouts)
better than the built-in `all.net`: with all the games `all.net` had, or on their own?

**Set-up.** Second machine, 16 December, branch `selfplay`, build `58c3d46` (horizon 3,
`flee_battle=1`), 192 threads. 150,000 games recorded at `--rollouts 64 --seed 51`, then two
fits (`--no-inc --extras --lam 0.7`, 10 epochs to the winner and 5 to the target), each played
at the default 16 rollouts against seats with the built-in judge (`all.net`), 12,000 games a
line-up, `--seed 52`.

## Big run

**The recording took 5 h 06 min** (12:37 to 17:43 UTC): 32 min for the two-player games, 3 h
16 min for three players, 1 h 17 min for four. That is just over the block's five hours; the
estimate beforehand was 4.9, so the numbers of games were not halved.

| games | players | seconds | player-turns a game | whole-turn decisions |
|---|---|---|---|---|
| 30,000 | 2 | 1,938 | 31 | 867,445 |
| 90,000 | 3 | 11,769 | 60 | 5,168,934 |
| 30,000 | 4 | 4,625 | 83 | 2,383,242 |

The fits, side by side on two GPUs. The two losses are on different held-out games, so they do
not compare with each other:

| network | fitted to | positions | games | held-out loss | knowing nothing | time |
|---|---|---|---|---|---|---|
| `all2.net` | the new games and all of `all.net`'s | 16,697,797 | 822,085 | 0.8264 | 0.9880 | 18 min |
| `strong.net` | the new games alone | 2,869,542 | 145,587 | 0.8448 | 0.9940 | 3 min |

The matches, three players. A share is ± 0.43; the margin is the lone new seat's share less
the lone old seat's, ± 0.61:

| network | lone new seat (two old) | lone old seat (two new) | margin | seconds a line-up |
|---|---|---|---|---|
| `all2.net` | 33.1 | 32.4 | +0.7 | 775, 788 |
| `strong.net` | 32.8 | 32.7 | +0.1 | 770, 820 |

Both are level with `all.net` (under two standard errors), `strong.net` with about a fifth as
many positions as `all.net` (13.8 million).

Logs: `results/E040-recording.log`, `E040-all2.log`, `E040-strong.log`. Networks:
`results/E027-nets/all2.net`, `strong.net`. The recordings are on the second machine only
(`train/data/loop/E040`).

## Verdict (16 December, laptop)

Level: `all.net` stays. Two things to carry on. The 150,000 games at 64 rollouts alone give a
judge as good as the 676,000 earlier games did, so games by a stronger player are worth about
four of the others each. And these matches were played three turns ahead (the build was made
before E041 was read); at one turn ahead the judge is nearly the whole lookahead, so E053 plays
`all2` again on its own build beside its two new networks.
