# E031 — the new default against the old

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`. The `+n+x` seat is the old player
(the judge of 2 December, `built-in-dec02.net`, and `split_judge=0`); the plain seats are the
new default (B-g12 built in, `split_judge=1`).

## Big run

Machine A (192 threads), 16 December 01:41 to 02:31, built at 79f86a0 (which has the "New
default" commit b038306), the commands as the queue has them, `--seed 51`. Nothing failed; no
game was unfinished. One seat's share is +- 0.43 at 12,000 games and +- 0.53 at 8,000.

| Line-up | Games | Old seats (`+n+x`) | New seats (plain) | Draws | Log |
|---|---|---|---|---|---|
| 2 players | 12,000 | 43.5 | 54.6 | 2.0% | `results/E031-2p.log` |
| 3 players, lone old | 12,000 | 27.2 | 34.9 / 35.5 | 2.4% | `results/E031-3p-lone-old.log` |
| 3 players, lone new | 12,000 | 29.1 / 29.5 | 39.0 | 2.5% | `results/E031-3p-lone-new.log` |
| 4 players, lone old | 8,000 | 19.3 | 25.9 / 25.4 / 26.3 | 3.0% | `results/E031-4p-lone-old.log` |
| 4 players, lone new | 8,000 | 21.6 / 21.7 / 21.9 | 32.1 | 2.7% | `results/E031-4p-lone-new.log` |

The benchmark with the new default (`python3 tools/bench.py 16 -- tests/positions/*/*.behemoth
| tail -1`, `results/E031-bench.log`): 63% of 59 positions, 16 samples each, `ai+r`.

What it shows: the old player has the smaller share in all five line-ups; the lone new seat
less the lone old seat is 39.0 - 27.2 = +11.8 with three players and 32.1 - 19.3 = +12.8 with
four, and with two the new default is 11.1 ahead.

## Verdict (16 December, laptop)

**The new default stands.** The old player is behind in all five line-ups by many standard
errors: 11.1 with two players, lone seat against lone seat +11.8 with three and +12.8 with
four. That is the largest single step so far (E025's was 3.7 with two players). The benchmark
does not show it (63% against 67% before, 16 and 8 samples): the labelled positions are about
single moves the old lookahead already found or missed, and neither the judge nor the split
choice changes many of them. The benchmark stays a check for regressions, not a measure of
strength.
