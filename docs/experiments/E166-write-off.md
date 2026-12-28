# E166: the defender writes its expected loss off its cheapest creatures (`--x-sunk 8`)

Second machine, build `e6b4621`, `tools/battle_suites.sh E166-sunk 100 "--x-sunk 8"` (seed 5; 100 fights a battle,
25 in the sampled suites; all 14 runs at once). 12,267 s (3.4 hours). No verdict.

A share's error is 50/sqrt(battles) at most: 1.0 at 2,500, 1.9 at 700, 1.0 at 2,675, 0.6 at 7,500; a difference
between the arms is 1.4 times that (and less than that where the two arms fight the same battles alike).

| Suite | Battles | Defender | Attacker wins | Defender wins | Time loss | Defender's Titan dead | Creatures lost: attacker | defender |
|---|---|---|---|---|---|---|---|---|
| titan-defence | 2,500 | plain | 23.0 | 68.3 | 4.4 | 27 | 3.49 | 3.32 |
| titan-defence | 2,500 | sunk 8 | 22.8 | 66.8 | 5.0 | 28 | 3.49 | 3.53 |
| titan-rush | 700 | plain | 23.6 | 60.7 | 0.1 | 39 | 3.62 | 1.72 |
| titan-rush | 700 | sunk 8 | 20.7 | 63.6 | 0.0 | 36 | 3.65 | 1.79 |
| battles | 1,500 | plain | 55.3 | 33.7 | 3.9 | 42 | 4.21 | 5.09 |
| battles | 1,500 | sunk 8 | 55.3 | 33.7 | 3.9 | 42 | 4.21 | 5.09 |
| challenges | 1,200 | plain | 45.8 | 42.7 | 3.3 | 64 | 5.60 | 4.82 |
| challenges | 1,200 | sunk 8 | 45.8 | 42.7 | 3.3 | 64 | 5.60 | 4.82 |
| outmatched | 1,000 | plain | 98.9 | 0.8 | 0.1 | - | 1.85 | 3.55 |
| outmatched | 1,000 | sunk 8 | 98.9 | 0.8 | 0.1 | - | 1.85 | 3.55 |
| sampled-titan | 2,675 | plain | 43.7 | 41.1 | 9.6 | 49 | 4.22 | 3.93 |
| sampled-titan | 2,675 | sunk 8 | 42.5 | 41.6 | 10.4 | 47 | 4.25 | 3.98 |
| sampled | 7,500 | plain | 46.9 | 43.7 | 4.6 | 50 | 3.56 | 3.51 |
| sampled | 7,500 | sunk 8 | 47.3 | 43.5 | 4.8 | 48 | 3.55 | 3.60 |

The Titan's column is the lab's "dead, of those that fought" for the defender's Titan, which it prints in whole
percent; the number of battles with a defending Titan is not in the summary.

- **battles, challenges, outmatched**: the two arms are identical in every figure, as on the laptop - the write-off
  never applied (the eight playouts were not all won).
- **Wins**: the largest differences are titan-defence, defender wins 68.3 to 66.8 (-1.5, error 1.4), and
  titan-rush, 60.7 to 63.6 (+2.9, error 2.7); none reaches two standard errors.
- **Creatures lost by the defender** rise in every suite where the arms differ: titan-defence 3.32 to 3.53,
  titan-rush 1.72 to 1.79, sampled-titan 3.93 to 3.98, sampled 3.51 to 3.60. The lab prints no error for these.

## The defender's dead by kind, where the arms differ

The summary gives each kind's share dead "of those that fought" in whole percent and not how many fought, so a
standard error cannot be put on a kind from this log. These are the kinds that moved by 8 points or more:

| Suite | Kind | plain | sunk 8 |
|---|---|---|---|
| titan-defence | Giant | 22 | 0 |
| titan-defence | Gargoyle | 56 | 64 |
| titan-defence | Ranger | 77 | 89 |
| titan-rush | Gargoyle | 36 | 44 |
| sampled-titan | Behemoth | 35 | 19 |
| sampled-titan | Unicorn | 20 | 36 |
| sampled-titan | Ranger | 68 | 78 |
| sampled | Behemoth | 26 | 15 |
| sampled | Unicorn | 27 | 15 |
| sampled | Warbear | 76 | 66 |
| sampled | Wyvern | 58 | 66 |

Angels: titan-rush 84 and 84; sampled-titan 76 and 75; sampled 76 and 76. Over these suites the Angel's share dead
did not move.

Log: `results/E166-sunk.log`.

## Verdict (28 December, at the user's word)

**On for every player** (`BattleAiConfig::sunk = 8`): wins level, and the dead shift from dear creatures to cheap
ones. Kept out of the quick players of playouts and of the battle estimates (a playout's player running its own
playouts does not end).
