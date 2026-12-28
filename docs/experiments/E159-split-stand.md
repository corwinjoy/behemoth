# E159: a seven stays whole to stand (`split_stand=0.6`) - stopped part-way

Second machine, build `6cd9b54`, `tools/trial.sh E159-stand6 "split_stand=0.6" 1000 ai+r+h` on the usual seeds.
The block was withdrawn on 28 December at the user's word (game trials of this size cannot resolve a rule that
changes a few decisions in a hundred); the run was stopped at 05:26 UTC. This is what it had reached. No verdict.

A share's error is 1.5 points at 1,000 games and 3.0 at 250.

| Line-up | Games | Seat 1 | Seat 2 | Seat 3 | Seconds | s a game |
|---|---|---|---|---|---|---|
| `+x`, plain, plain | 1,000 of 1,000 | **34.0** (+x) | 33.1 | 30.6 | 6,813 | 6.8 |
| `+x`, `+x`, plain | 250 of 1,000 | 33.6 (+x) | 29.6 (+x) | **34.8** (plain) | 1,631 | 6.5 |

- The lone `+x` seat: 34.0 +- 1.5 over 1,000 games.
- The lone plain seat: 34.8 +- 3.0 over 250 games only; a margin from these (-0.8 +- 3.3) says nothing.
- Seat 2 with the setting less seat 2 without: 29.6 - 33.1 = -3.5 +- 3.3.
- The second line-up's second part was cut off mid-run and is not in the log.

Log: `results/E159-stand6.log`. E163 and E165 were withdrawn before they started; nothing was run for them.
