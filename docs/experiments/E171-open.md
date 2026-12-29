# E171: what seeing every legion is worth

Third machine (192 threads), branch `selfplay` at `12704e8` (no AI change since), the queue's four line-ups,
1,000 games each, seed 3. One seat sees every legion (`ai+r`, **bold** below); the others see what the rules show
(`ai+r+h`). 25,509 s for the four (6,003 to 6,644 s a line-up, 8.5 thread-minutes a game). No verdict.

Wins by seat, and the open seats' mean share less the hidden seats' mean share in the same line-up. Because the
three shares add to 100 less the draws, that difference's error is 1.5 times the lone seat's (± 2.2 here).

| Line-up | Seat 1 | Seat 2 | Seat 3 | Draws | Open less hidden |
|---|---|---|---|---|---|
| `ai+r,ai+r+h,ai+r+h` | **34.6** | 31.6 | 30.8 | 3.0 | +3.4 +- 2.3 |
| `ai+r+h,ai+r+h,ai+r` | 30.8 | 35.5 | **29.8** | 3.9 | -3.4 +- 2.2 |
| `ai+r+h,ai+r,ai+r` | 31.6 | **33.9** | **31.8** | 2.7 | +1.3 +- 2.2 |
| `ai+r,ai+r,ai+r+h` | **33.3** | **33.6** | 30.1 | 3.0 | +3.4 +- 2.2 |

Means of the line-ups' differences:

| | Open less hidden |
|---|---|
| One open seat (line-ups 1 and 2) | +0.0 +- 1.6 |
| One hidden seat (line-ups 3 and 4) | +2.3 +- 1.6 |
| **All four** | **+1.2 +- 1.1** |

Each line-up alone, and the mean over all four, lies within two errors of level. The two line-ups with one open
seat differ from each other by 6.8 points (an error of 3.1 for the difference), which is the open seat's swing
between playing first and playing last.

Log: `results/E171-open.log`, the last three lines of each line-up as the queue's command keeps them. Those lines
do not give the wins by seat, so the table above was copied from the full output kept on the machine. The log for
line-ups 3 and 4 was rebuilt from that output: `tee` kept writing to the old copy of the file after a mid-run
`git pull --rebase` replaced it. The first two line-ups' lines rebuilt the same way match the original exactly.
