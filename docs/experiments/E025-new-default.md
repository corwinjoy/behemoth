# E025 — the new default against the old, two and four players

The default from 46a598b: the territory count corrected (`ground_ends=1`) at
0.3, and `mobility=5`. Here the +x seat is the *old* player
(`ground_ends=0,ground=0.6,mobility=0`), so the new default is ahead where +x
is behind. No verdict here: the laptop reads this.

## Big run

15 December, 192 threads, build 46a598b (tests pass; lone-Titan check Red 0.5%,
Blue 99.0%). `ai+r+h` seats. Logs: `results/E025-2p.log`,
`results/E025-4p-lone-old.log`, `results/E025-4p-lone-new.log`,
`results/E025-3p.log`. "Even" is the share of a seat when no seat is better:
the games not drawn, divided by the seats.

| Game | Games | Seat | Win share | +- | Even | From even, in standard errors |
|---|---|---|---|---|---|---|
| Two players | 12,000 | old (+x) | 47.0 | 0.46 | 48.85 | -4.1 |
| | | new | 50.7 | 0.46 | | +4.1 |
| Four players, one old | 8,000 | old (+x) | 23.3 | 0.47 | 24.25 | -2.0 |
| | | new, three seats | 24.7 / 24.3 / 24.8 | 0.48 | | +0.9 / +0.1 / +1.1 |
| Four players, one new | 8,000 | new | 24.8 | 0.48 | 24.25 | +1.1 |
| | | old (+x), three seats | 24.1 / 23.9 / 24.2 | 0.48 | | -0.3 / -0.7 / -0.1 |
| Three players, one old | 3,000 | old (+x) | 29.9 | 0.86 | 32.5 | -3.0 |
| | | new, two seats | 32.8 / 34.9 | 0.86 | | +0.3 / +2.8 |

The three-player trial was stopped by `tools/trial.sh` after 3,000 games as
behind, so its second line-up (two old seats against one new) was not played.
Draws: 2.3% with two players, 3.0% with four.

The old seat is under even in every game: by four standard errors with two
players, three with three, two with four. The lone new seat among three old
ones in the four-player game is 1.1 standard errors over even.

## Verdict (15 December, laptop)

The new default stays. The old player is under even with two, three and four
players (4.1, 3.0 and 2.0 standard errors); the gain is clearest with two
players (50.7 against 47.0) and smallest with four, where a lone new seat among
three old ones is only 1.1 standard errors over even.
