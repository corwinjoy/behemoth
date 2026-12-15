# E018 — ideas from the splitting thread

`split_calm` and `split_rung` from [STRATEGY_IDEAS.md](STRATEGY_IDEAS.md) (17
and 14), each off by default and tried as the +x seat, and the Titan's pair by
Tower (19). No verdict here: the laptop reads these.

## Big run

15 December, 192 threads, build 2ce61b7 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%).

### 1. The split settings, three players

`ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is about 32.5.
Logs: `results/E018-split-calm.log`, `results/E018-split-rung.log`.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `split_calm=0.5` | 29.4 | 34.1 / 34.4 | not played | not played |
| `split_calm=0.3` | 31.8 | 31.6 / 33.9 | 32.2 / 31.6 | 33.8 |
| `split_rung=1` | 32.4 | 33.1 / 32.3 | 33.1 / 32.6 | 31.7 |

`split_calm=0.5` was stopped early, behind: 3,000 games (+- 0.9), the second
line-up not played. With `split_calm=0.3` the lone +x seat is level and the
lone plain seat 2.1 standard errors above even, so against the setting.
`split_rung=1` is level in both line-ups.

### 1b. `split_rung=1`, two players

`ai+r+h+x` against `ai+r+h`, 6,000 games, +- 0.65; even is 49.0 (2.0% of the
games had no winner). +x 48.6, plain 49.4: level. Log:
`results/E018-split-rung-2p.log`.

### 2. The Titan's pair by Tower

The opening study's raw logs are not on this machine, so three-player games
were recorded again: 80,000, in two runs of 40,000 (seeds 41 and 42), every
seat drawing its opening, the split from 0 and 5 only:

    build/release/game_sim --players model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --seed 41 --o-splits 0,5 --opening-log train/data/E018_opening_3p_41.tsv

Win %, about 19,600 player-games a cell. The log leaves out the 1.9% of games
drawn, so level is 33.3. The raw rows are in the ignored `train/data/` of the
machine that ran this.

| Home Tower | Titan with Centaurs (split 0) | Titan with Ogres (split 5) | Difference | In standard errors | Seed 41 / 42 |
|---|---|---|---|---|---|
| 100 | 30.6 ± 0.3 | 28.9 ± 0.3 | +1.7 ± 0.5 | +3.7 | +1.1 / +2.4 |
| 200 | 30.7 ± 0.3 | 31.4 ± 0.3 | -0.7 ± 0.5 | -1.4 | -0.5 / -0.8 |
| 300 | 33.3 ± 0.3 | 32.2 ± 0.3 | +1.1 ± 0.5 | +2.3 | +1.0 / +1.2 |
| 400 | 33.3 ± 0.3 | 33.5 ± 0.3 | -0.2 ± 0.5 | -0.4 | +0.6 / -1.0 |
| 500 | 35.8 ± 0.3 | 35.0 ± 0.3 | +0.8 ± 0.5 | +1.7 | +0.8 / +0.8 |
| 600 | 37.9 ± 0.3 | 37.3 ± 0.3 | +0.6 ± 0.5 | +1.2 | +0.8 / +0.3 |
| all | 33.6 ± 0.1 | 33.1 ± 0.1 | +0.6 ± 0.2 | +2.9 | +0.6 / +0.5 |

Yes: at Towers 100 and 300 the Centaurs are ahead by more than two standard
errors. With six Towers looked at, the 2.3 at Tower 300 could be luck; the 3.7
at Tower 100 is unlikely to be.

The opening study's own tables (`docs/opening-study/lookahead_3p_80k_games.txt`
and `lookahead_4p_20k_games.txt`) have the same split by Tower, from the player
before whole-turn search and with opponents drawing all seven splits. Centaurs
minus Ogres there, from the rounded figures:

| Home Tower | 100 | 200 | 300 | 400 | 500 | 600 | all |
|---|---|---|---|---|---|---|---|
| 3 players, +- 0.9 | -0.7 | +0.1 | +1.7 | +0.7 | -0.5 | +0.1 | +0.3 |
| 4 players, +- 1.4 | +1.0 | +1.2 | +0.3 | +3.3 | -0.6 | +4.8 | +1.6 |

With three players Tower 300 agrees and Tower 100 does not (-0.7 there). With
four, Towers 400 and 600 are the ones past two standard errors. No new
four-player games were played: the queue asks for three-player ones.

## Verdict (15 December, the laptop)

`split_calm` behind, `split_rung` level: both gone from the code.

**The Titan's pair is now chosen by home Tower** (at the user's word, by
their rule: the pair that musters on more first rolls). Where a first roll
can end, from each Tower (P Plains, M Marsh, B Brush or Jungle):

| Tower | 1 | 2 | 3 | 4 | 5 | 6 | Plains | Marsh |
|---|---|---|---|---|---|---|---|---|
| 100, 500 | PMB | - | PB | PM | B | PM | 4 | 3 |
| 300 | PMB | B | PB | PM | B | PM | 4 | 3 |
| 200, 400 | PMB | - | MB | PM | B | PM | 3 | 4 |
| 600 | PMB | B | MB | PM | B | PM | 3 | 4 |

The whole difference is the 3. From 100, 300 and 500 the rule says Centaurs,
and the games agree at all three (+1.7, +1.1, +0.8; pooled +1.2 ± 0.27): the
Titan takes the Centaurs there. From 200, 400 and 600 the rule says Ogres,
and the games do not bear it out (-0.7, -0.2, +0.6 for the Centaurs; pooled
-0.1 ± 0.27, level): there the pair is still drawn at random, which costs
nothing by this table and keeps the Titan's legion hidden. Worth about 0.3
of a point a seat over all Towers; too little for a whole-game trial to
show, so none is queued.
