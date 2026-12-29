# E180: what the position after a costly win is worth

OVERVIEW section 8, item 2. The flagged attack on 21 is a 95% win that the lookahead puts 30 +- 7 thousandths ahead
and play-ons put 8.7 points behind (E158, E160); the judge was found not to charge a thinned Titan legion (E015) and
to underrate thin Titan legions in two-player games (E156); it is calibrated on its own games in every slice tried
(E148), but "attacks won at a cost" was not one of the slices. Margins in standard errors cannot fix an attack rated
four errors ahead (E160), and uniform margins were level (E119, E135).

Two parts.

**A. Measurement** (`--record-attacks`, as E102): for attacks that were won, the judge's standing of the attacker
when its turn was over against how often that player went on to win, by the share of the legion's worth kept.
If the judge is right in every slice, part B has nothing to correct and a level result is expected.

**B. `costly`**: in the lookahead an attack candidate is charged
`costly x max(0, P(win) x worth - mean worth left) / (worth of all the mover's legions)`, in standing. At 0.1 an
attack expected to lose a third of the player's whole worth in winning is charged 33 thousandths. A rule that fires
in some positions: a position test at 0.1 and 0.2.

- Part A shows the judge high after costly wins by x points, and B ahead by two errors over 48 positions: adopt at
  the better value, then a game trial on two seed sets.
- A level and B level: the fault in the flagged attack is not general; it stays a case in `cases.txt`.
- B behind: delete.

## Results

First machine, 29 December. Build 58ad87e (the faster build), tests pass.

### A. Measurement

`game_sim --players ai+r+h,ai+r+h,ai+r+h --games 2000 --seed 21
--record-attacks train/data/E180-attacks.tsv`, as queued; 14:00 to 16:58 UTC
(10,663 s: the parallel play was over by about 15:30 and the last game ran
on one thread until 16:58). Wins by seat 28.1 / 36.0 / 32.4, draws 3.5%,
mean length 70 player-turns.

The file holds who won the game (`won_game`). It holds the 1,930 games with
a winner; the 70 drawn games are not written. 36,676 attacks, 22,668 of
them fought, 16,069 fought and won; 133,557 turns without an attack.

For attacks fought and won, by the share of the legion's worth kept
(`value_after / value`): the mean of the judge's standing after, and the
share of those players who won the game. Beside each, the turns without an
attack whose standing is within 0.05 of the bucket's mean.

| Worth kept | Attacks | Judge after | Won the game | Turns in the band | Judge | Won the game |
|---|---|---|---|---|---|---|
| **All legions** | | | | | | |
| under 0.4 | 520 | 47.7 | 46.7 ± 2.2 | 12,514 | 47.1 | 46.8 ± 0.4 |
| 0.4 to 0.6 | 1,651 | 51.7 | 51.5 ± 1.2 | 9,973 | 51.3 | 51.0 ± 0.5 |
| 0.6 to 0.8 | 2,877 | 51.3 | 50.3 ± 0.9 | 10,193 | 50.9 | 50.4 ± 0.5 |
| 0.8 and over | 11,021 | 52.6 | 52.3 ± 0.5 | 9,611 | 52.3 | 51.7 ± 0.5 |
| **The legion did not hold the Titan** | | | | | | |
| under 0.4 | 500 | 48.6 | 47.6 ± 2.2 | 11,844 | 48.1 | 48.0 ± 0.5 |
| 0.4 to 0.6 | 1,405 | 55.0 | 54.2 ± 1.3 | 8,747 | 54.7 | 54.6 ± 0.5 |
| 0.6 to 0.8 | 2,080 | 54.2 | 53.2 ± 1.1 | 9,043 | 53.9 | 53.7 ± 0.5 |
| 0.8 and over | 6,233 | 53.5 | 54.0 ± 0.6 | 9,281 | 53.1 | 52.9 ± 0.5 |
| **The legion held the Titan** | | | | | | |
| under 0.4 | 20 | 24.9 | 25.0 ± 9.7 | 23,465 | 25.4 | 25.3 ± 0.3 |
| 0.4 to 0.6 | 246 | 32.6 | 35.8 ± 3.1 | 32,323 | 32.7 | 32.4 ± 0.3 |
| 0.6 to 0.8 | 797 | 43.6 | 42.7 ± 1.8 | 16,821 | 42.9 | 42.7 ± 0.4 |
| 0.8 and over | 4,788 | 51.5 | 50.0 ± 0.7 | 10,085 | 51.1 | 50.7 ± 0.5 |

All figures in points of a hundred. The errors are binomial on the count
of rows; rows of one game are not independent, so they are somewhat too
small. An attack that ended the game counts with a standing of 100 and a
win. The largest gap between the judge and the outcome after a won attack
is the Titan's legion keeping 0.8 or more (51.5 against 50.0 ± 0.7); the
gaps in the costly buckets (under 0.6) are within their errors, on 20 to
1,651 attacks each.

### B. Position tests

Binary built at 58ad87e, mined on seed 3 as the block gives, 48 positions drawn with `SPREAD=1`, 30 games either way.

| Test | Differed (of 400) | Stage of the difference | Median turn, all / the 48 | Mean difference | Ahead / behind by more than 14 | Time |
|---|---|---|---|---|---|---|
| `costly=0.1` against the default | 393 | 369 Move, 23 Split, 1 Flee (the 48: 45 Move, 3 Split) | 17 (3 to 63) / 16 (4 to 63) | +1.0 ± 1.9 | 8 / 5 | mining 265 s, play-on 8,777 s |
| `costly=0.2` against the default | 398 | 382 Move, 16 Split (the 48: 46 Move, 2 Split) | 14 (3 to 45) / 15 (5 to 35) | -3.2 ± 1.6 | 2 / 6 | mining 163 s, play-on 8,250 s |

Furthest behind at `costly=0.1`: g238 (turn 4) -33.4, g395 (turn 17) -23.3, g160 (turn 9) -20.0. Furthest ahead: g363
(turn 6) +23.3, g360 (turn 5) +23.3, g172 (turn 27) +20.0. One position's difference is about ± 12.

Which side attacks at the first difference, counted from the two choice lines in `playon.txt` (a move marked
"attacking from"):

| `costly=0.1` | All 393 | Of the 48 played | Mean difference over those played |
|---|---|---|---|
| The default attacks, the setting does not | 38 | 5 | +7.3 ± 6.3 |
| The setting attacks, the default does not | 7 | 1 | -33.4 (g238) |
| Both attack, the same number of attacks | 59 | 11 | -0.3 ± 4.2 |
| Both attack, the default more | 4 | 0 | |
| Both attack, the setting more | 1 | 0 | |
| Neither attacks | 284 | 31 | +1.5 ± 2.0 |

Furthest behind at `costly=0.2`: g49 (turn 13) -23.3, g62 (turn 5) -23.3, g180 (turn 23) -20.0. Furthest ahead: g7
(turn 24) +30.0, g72 (turn 14) +23.3, g176 (turn 19) +13.3. Seven of its 48 positions are games also played at
`costly=0.1` (the draw is from each setting's own list).

| `costly=0.2` | All 398 | Of the 48 played | Mean difference over those played |
|---|---|---|---|
| The default attacks, the setting does not | 45 | 7 | 0.0 ± 2.7 |
| The setting attacks, the default does not | 4 | 2 | -15.0 ± 5.0 |
| Both attack, the same number of attacks | 43 | 9 | +0.7 ± 3.9 |
| Both attack, the default more | 7 | 0 | |
| Both attack, the setting more | 1 | 0 | |
| Neither attacks | 298 | 30 | -4.3 ± 2.0 |

Both play-ons ran in full with no failures; the chain ended at 21:48 UTC on 29 December.

## Verdict (30 December)

Level at 0.1 (+1.0 ± 1.9 over 48 positions), behind at 0.2 (-3.2 ± 1.6; 2 ahead, 6 behind). Part A had already shown
the judge prices the position after a costly win correctly. No charge pays: the `costly` setting is deleted. The
per-candidate charge it introduced in the lookahead's comparison stays, as the carrier of `route_credit` (E183),
`hunt_credit` (E184) and `growth_credit` (E185).
