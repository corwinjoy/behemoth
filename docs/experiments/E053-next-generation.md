# E053 — the next generation: games by the new default, and a fit to them

**Question.** The player is now much stronger than the one whose games the built-in judge was
fitted to (one turn ahead, E041). Is a judge fitted to its games better than `all.net`: on their
own (`gen2`), or with everything before (`all3`)? And is E040's `all2`, level at three turns
ahead, better at one?

**Set-up.** Second machine, 16 and 17 December, branch `selfplay`, build `886e2f2` (horizon 1,
`attack_battle=1`, ganging up on; `rank_once` still off: it became the default as the block
began), 192 threads. 300,000 games recorded by the default player with the built-in judge,
`--seed 61`; two fits (`--no-inc --extras --lam 0.7`, 10 epochs to the winner and 5 to the
target); then each network against seats with the built-in judge (`all.net`), 12,000 games a
line-up, `--seed 62`. E040's networks were level, so nothing was changed on their account.

## Big run

**The recording took 4 h 41 min** (18:54 to 23:35 UTC):

| games | players | seconds | player-turns a game | whole-turn decisions |
|---|---|---|---|---|
| 60,000 | 2 | 1,582 | 32 | 1,797,086 |
| 180,000 | 3 | 10,581 | 63 | 10,835,906 |
| 60,000 | 4 | 4,652 | 89 | 5,102,200 |

The fits, side by side on two GPUs (the losses are on different held-out games, so they do not
compare with each other):

| network | fitted to | positions | games | held-out loss | knowing nothing | time |
|---|---|---|---|---|---|---|
| `gen2.net` | the new games alone | 5,994,494 | 289,966 | 0.8460 | 0.9990 | 7 min |
| `all3.net` | the new games, E040's and all of `all.net`'s | 22,692,291 | 1,112,051 | 0.8314 | 0.9909 | 26 min |

The matches, three players. A share is ± 0.43; the margin is the lone new seat's share less the
lone old seat's, ± 0.61:

| network | lone new seat (two old) | lone old seat (two new) | margin | seconds a line-up |
|---|---|---|---|---|
| `gen2.net` | 35.6 | 28.6 | +7.0 | 739, 744 |
| `all3.net` | 35.5 | 29.3 | +6.2 | 737, 727 |
| `all2.net` (E040) | 33.3 | 31.9 | +1.4 | 734, 747 |

`gen2` and `all3` are both ahead of `all.net` by ten standard errors or more; `all2` is ahead by
2.3 (it was +0.7, level, at three turns ahead in E040). The difference between `gen2` and `all3`,
0.8 ± 0.86, is level; they have not played each other.

Logs: `results/E053-recording.log`, `E053-gen2.log`, `E053-all3.log`, `E053-all2.log`. Networks:
`results/E027-nets/gen2.net`, `all3.net`. The recordings are on the second machine only
(`train/data/loop/E053`).

## Verdict (17 December, laptop)

**`gen2.net` is the built-in judge** (35.6 as the lone seat with it, 28.6 as the lone seat
without): the largest step from a refit yet. The games of the player it will judge for count
for more than four times as many older ones, and adding the older ones makes it no better
(`all3` +6.2), so the next generation (E057) is fitted to its own games alone. E040's `all2`,
level at three turns ahead, is +1.4 at one. The old judge is kept as
`results/E027-nets/all.net`; the built-in tables were checked to play as the file does (12
fixed games, one thread).
