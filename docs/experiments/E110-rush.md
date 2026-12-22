# E110 — a Titan rushed

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build 832fa85 (the code of 7a21910), 22 December 08:02 to 08:10 UTC. The twelve
runs as queued, 100 fights a battle, started side by side (each run is one core a battle); nothing
failed. The defender is the game's tree player in every run; `ATT` is the attacker and
`--game-stakes` what a Titan is worth beyond its points. Each figure is the last line of its log:
the mean over the suite's battles of the share of fights in which the defending Titan died, and of
the defender's creatures lost.

A share over 100 fights has a standard error of up to 5 points, so the mean over 22 battles is
+- about 1.1 and over 7 battles +- about 1.9 (dice only; the battles are the same in every column).

**`titan-rush.txt` (7 battles)**

| Attacker | Stake 50 | Stake 200 | Stake 1000 |
|---|---|---|---|
| `rush`: Titan dead | 41.6% | 31.3% | 29.4% |
| `rush`: creatures lost | 1.35 | 1.41 | 1.43 |
| `deep`: Titan dead | 37.1% | 39.3% | 37.0% |
| `deep`: creatures lost | 1.69 | 1.86 | 1.84 |

**`titan-defence.txt` (22 battles)**

| Attacker | Stake 50 | Stake 200 | Stake 1000 |
|---|---|---|---|
| `rush`: Titan dead | 24.3% | 22.5% | 17.6% |
| `rush`: creatures lost | 2.07 | 2.16 | 2.42 |
| `deep`: Titan dead | 28.8% | 27.2% | 23.8% |
| `deep`: creatures lost | 2.76 | 2.77 | 2.88 |

What it shows:

- Against `rush` the Titan dies less often the more it is worth, on both suites: 41.6 to 29.4 on
  `titan-rush` and 24.3 to 17.6 on `titan-defence` from stake 50 to 1000, while the creatures lost
  rise a little (1.35 to 1.43, 2.07 to 2.42).
- Against `deep` the stake moves the Titan's deaths on `titan-defence` (28.8 to 23.8) and not on
  `titan-rush` (37.1, 39.3, 37.0).
- At the game's stake of 50, `rush` kills the Titan more often than `deep` on `titan-rush` (41.6
  against 37.1) and less often on `titan-defence` (24.3 against 28.8). At 200 and 1000 `rush` kills
  it less often than `deep` on both suites.
- `deep` costs the defender more creatures than `rush` in every cell.

Logs: `results/E110-{titan-rush,titan-defence}-{rush,deep}-{50,200,1000}.log`.

## Verdict (22 December)

The Titan's worth is part of the gap and not the whole of it. Against `rush` a worth of 1,000 takes
7 to 12 points off the Titan's deaths, and the Titan still dies in 29% of the rush battles; against
the tree attacker on those battles the worth changes nothing (37%). Battle by battle at 1,000: Plains,
four Rangers and a Troll on the 11-4 Titan with three Gorgons and two Cyclops, 29% to `rush` and 42%
to the tree attacker; Plains, Angel and two Rangers on Titan, Angel, Lion, 74 to 80%.
The stake stays 50 (E093, E094: higher is behind in games).

What the benchmark lacks is a yardstick: how seldom the Titan dies under good defence. Earlier
attempts at the search itself are on record and are not repeated here: blows taken together (E095,
level), worst-case dice (E098, nothing at 60 battles, stopped), a scripted sealed corner (E098, worse).

Found on the way: the going-down-fighting plan left the Titan off the board in round 1 (slain; the
22 December game, land 127). Fixed in 97cd040, with a test; these runs were played before the fix.
