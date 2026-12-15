# E020 — the Titan's pair by Tower, four players

The table of [E018](E018-split-thread.md) section 2 again for four players:
does the three-player result hold, the Centaurs ahead from Towers 100, 300
and 500 and level from 200, 400 and 600? No verdict here: the laptop reads
this.

## Big run

15 December, 192 threads, build 0b071b4 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). 80,000 games in two runs of 40,000 (seeds 41 and 42, about 580 s
each), every seat drawing its opening, the split from 0 and 5 only:

    build/release/game_sim --players model+r+o,model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --seed 41 --o-splits 0,5 --opening-log train/data/E020_opening_4p_41.tsv

Win %, about 26,000 player-games a cell. The log leaves out the 2.4% of games
drawn, so level is 25.0. The raw rows are in the ignored `train/data/` of the
machine that ran this.

| Home Tower | Titan with Centaurs (split 0) | Titan with Ogres (split 5) | Difference | In standard errors | Seed 41 / 42 |
|---|---|---|---|---|---|
| 100 | 22.1 ± 0.3 | 21.4 ± 0.3 | +0.7 ± 0.4 | +1.9 | +0.7 / +0.7 |
| 200 | 23.3 ± 0.3 | 23.1 ± 0.3 | +0.2 ± 0.4 | +0.5 | +0.5 / -0.1 |
| 300 | 24.6 ± 0.3 | 24.4 ± 0.3 | +0.2 ± 0.4 | +0.5 | +0.1 / +0.3 |
| 400 | 24.9 ± 0.3 | 25.3 ± 0.3 | -0.4 ± 0.4 | -1.2 | -0.4 / -0.5 |
| 500 | 26.9 ± 0.3 | 26.2 ± 0.3 | +0.7 ± 0.4 | +1.7 | +0.7 / +0.7 |
| 600 | 28.9 ± 0.3 | 28.8 ± 0.3 | +0.1 ± 0.4 | +0.3 | -0.0 / +0.3 |
| **100, 300, 500** | 24.5 ± 0.2 | 24.0 ± 0.2 | +0.5 ± 0.2 | +2.3 | +0.4 / +0.6 |
| **200, 400, 600** | 25.7 ± 0.2 | 25.7 ± 0.2 | -0.1 ± 0.2 | -0.3 | +0.0 / -0.2 |
| all | 25.1 ± 0.1 | 24.9 ± 0.1 | +0.2 ± 0.2 | +1.4 | +0.2 / +0.2 |

The pooled rows go the same way as with three players: the Centaurs ahead by
2.3 standard errors from 100, 300 and 500, level from 200, 400 and 600. No
single Tower is past two standard errors, and the gap between the two pooled
rows is 0.6 ± 0.3 (1.9 standard errors).

The same pooling of E018's three-player rows, for comparison:

| Home Towers, 3 players | Centaurs | Ogres | Difference | In standard errors | Seed 41 / 42 |
|---|---|---|---|---|---|
| 100, 300, 500 | 33.2 ± 0.2 | 32.0 ± 0.2 | +1.2 ± 0.3 | +4.4 | +0.9 / +1.5 |
| 200, 400, 600 | 34.0 ± 0.2 | 34.1 ± 0.2 | -0.1 ± 0.3 | -0.3 | +0.3 / -0.5 |

The leads the old four-player table showed at Towers 400 and 600 (+3.3 and
+4.8, +- 1.4; quoted in E018) are not here: -0.4 and +0.1, +- 0.4.

## Verdict (15 December, the laptop)

The four-player games agree with the three-player ones: the Centaurs ahead
from Towers 100, 300 and 500, level from 200, 400 and 600. The opening
turned on on 15 December (Centaurs from the three, a draw from the others)
stands for both, and the Ogres are no better from the even Towers at either
count.
