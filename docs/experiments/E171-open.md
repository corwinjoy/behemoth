# E171: what seeing every legion is worth

Third machine (192 threads), branch `selfplay` at `12704e8` (no AI change since), the four line-ups of the queue,
1,000 games each, seed 3. No verdict.

**So far (29 December, 05:10 UTC):** line-ups 1 to 3 of 4 done (6,371 s, 6,644 s, 6,003 s).

| Line-up | Seat 1 | Seat 2 | Seat 3 | Draws | Open less hidden mean |
|---|---|---|---|---|---|
| `ai+r,ai+r+h,ai+r+h` | **34.6** | 31.6 | 30.8 | 3.0 | +3.4 +- 2.2 |
| `ai+r+h,ai+r+h,ai+r` | 30.8 | 35.5 | **29.8** | 3.9 | -3.3 +- 2.2 |
| `ai+r+h,ai+r,ai+r` | 31.6 | **33.9** | **31.8** | 2.7 | +1.2 +- 2.2 (open mean less the hidden seat) |

The lone open seat over both: 32.2 against the hidden seats' 32.2, **+0.0 +- 1.6**. The four take about 7 hours,
more than the 4.3 estimated from 750 thread-seconds a game; started before that was known and left running.

Log: `results/E171-open.log` (the last three lines of each line-up, as the queue's command keeps them; the wins
lines are kept on the machine and copied in below when done).
