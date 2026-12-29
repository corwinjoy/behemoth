# E169 — the split hold rules, their thresholds tuned from positions

## Big run

### First machine (28 Dec; as cut down)

Binary b677be0 (not rebuilt for the cut-down run, as the block says), 192
threads. Method as E167: `game_sim --players ai+r+h,ai+r+h,ai+r+h --x SETTING
--diverge DIR --games 400 --seed 3`, then `D=DIR MAX=32 P=32
tools/flagged_playon.sh NAME 30 --threads 6`: the first 32 positions of
`playon.txt`, 30 games either way. The first share is the setting's, the
second the default player's. At 30 games one position's difference has a
standard error of about 12 points, so the block's line of 14 points is 1.2
standard errors of one position.

**E167's check, run here** (the second machine had not reached it when this
block was started): `--x "muster_pick=4" --diverge train/data/diverge/aa
--games 200 --seed 3` gave 0 lines in `playon.txt`, 2,344 s. Passed.

| setting | games of 400 that differed | median turn (all; the 32 played) | mean difference ± s.e. (32 positions) | ahead by > 14 | behind by > 14 | count x mean |
|---|---|---|---|---|---|---|
| `split_strike=0` | 302 | 20 (10 to 95); 11 (10 to 14) | +3.3 ± 2.2 | 6 | 4 | +1,009 |
| `split_prize=20` | 115 | 29 (10 to 104); 14 (10 to 32) | +3.1 ± 1.7 | 4 | 2 | +360 |
| `split_stand=0.6` | 396 | 13 (8 to 65); 10 (8 to 12) | -5.9 ± 1.9 | 1 | 6 | -2,348 |
| `split_stand=0.6,split_rolls=2` | 394 | 13 (8 to 65); 10 (8 to 12) | -7.4 ± 2.2 | 1 | 8 | -2,912 |
| `split_each=1,split_doubt=3` | 381 | 24 (10 to 95); 12 (10 to 16) | +5.7 ± 2.0 | 6 | 1 | +2,187 |

`split_strike=0`: the sign is as measured, the setting's share less the
default's; the default is the one that holds to strike. All 302 positions
differ at the Split stage. The 32 played are the first in `playon.txt` and
are early ones (turns 10 to 14, against a median of 20 for all 302). Six of
the 32 were exactly level. Furthest ahead: g130 +26.7, g26 +23.3, g25 +23.3;
furthest behind: g94 -20.0, g126 -16.7, g190 -16.6. Play-on 6,294 s.

`split_prize=20`: all 115 positions differ at the Split stage; seven of the
32 played were exactly level. Furthest ahead: g164 +23.4, g107 +20.0, g42
+16.7; furthest behind: g170 -23.4, g190 -16.6, g58 -13.3. Mining 2,137 s,
play-on 6,234 s.

`split_stand=0.6`: it differs in nearly every game (396 of 400) and early
(median turn 13), which the block says makes it a game trial and not a
position test; its play-on had run before this was read, so the figure is
given. Of the 396, 244 differ at the Move stage, 151 at Split, 1 at Flee;
of the 32 played, 19 at Move and 13 at Split. Six of the 32 were exactly
level. Furthest ahead: g1 +16.7, g173 +10.0, g114 +6.7; furthest behind:
g64 -30.0, g33 -20.0, g43 -20.0. Mining 215 s, play-on 6,639 s.

`split_stand=0.6,split_rolls=2`: differs in nearly every game too (394 of
400, median turn 13; 242 at Move, 151 at Split, 1 at Flee). Its play-on
was first skipped as the block says (stopped two minutes in, 03:33 UTC
29 Dec), then run at the laptop's word of 29 Dec because it is the GUI
player's setting (03:42 to 05:32 UTC, 6,619 s, same binary). Of the 32
played, 18 at Move and 14 at Split; six were exactly level. Furthest
ahead: g1 +16.7, g65 +10.0, g121 +10.0; furthest behind: g175 -40.0,
g64 -30.0, g33 -23.3. Its `playon.txt` has the same line as
`split_stand=0.6`'s in 368 games and a different one in 26: the two
settings first part from the default at the same place in most games, so
the two rows are largely the same positions played again.

`split_each=1,split_doubt=3`: differs in 381 of 400 games, every one at
the Split stage, median turn 24 (10 to 95). The first machine's script
skipped its play-on on the count alone (380 or more); that was not what
the block says (it differs late, not "in its first turns"), so the play-on
was run after the one above (05:33 to 07:18 UTC 29 Dec, 6,284 s, same
binary). The 32 played are the first 32 of the list, turns 10 to 16. Two
were exactly level. Furthest ahead: g97 +30.0, g122 +23.4, g41 +20.0;
furthest behind: g26 -16.6, g16 -13.3, g52 -13.3. Beside it: E161's game
trial of the same setting, 500 games a line-up, was -4.4 ± 3.0.

**The block as first written was run here from 12:53 to 21:30 UTC**, because
the cut-down of 16:07 UTC was not seen until then (no queue poll was running
during the job). It mined `split_strike=0`'s 302 positions, which the
cut-down run reuses, and played the first 8 on at 100 games either way, one
after another: `results/E169-split_strike_0-first8-100games.log` (differences
+1.0, +3.0, -3.0, +8.0, -7.0, +8.0, +6.0, +4.0; the same eight positions
are the first eight of the 32 above).

No verdict.
