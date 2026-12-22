# E112 — random openings as candidates for the search

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build 4c7bf94 (the code of 546b533), 22 December 19:10 to 20:46 UTC. The eight runs
as queued, 200 fights a battle, `--game-stakes 50`, one after another; `r20` adds
`--x-tree-random 20`. Each figure is the last line of its log: the mean over the suite's battles
of the share of fights in which the defending Titan died, and of the defender's creatures lost.

A share over 200 fights has a standard error of up to 3.5 points, so the mean over 7 battles is
+- about 1.3 and over 22 battles +- about 0.75 (dice only), and a difference of two about 1.9 and 1.1.

| Suite | Attacker | Titan dead, base | Titan dead, r20 | Lost, base | Lost, r20 | Wall, base | Wall, r20 |
|---|---|---|---|---|---|---|---|
| `titan-rush` (7 battles) | `rush` | 40.1% | 40.7% | 1.34 | 1.11 | 506 s | 639 s |
| `titan-rush` | `deep` | 38.7% | 39.1% | 1.75 | 1.57 | 614 s | 721 s |
| `titan-defence` (22 battles) | `rush` | 24.5% | 29.9% | 2.04 | 1.85 | 705 s | 782 s |
| `titan-defence` | `deep` | 29.0% | 30.8% | 2.77 | 2.41 | 796 s | 870 s |

What it shows:

- With 20 random placements among the round-1 candidates the Titan dies no less often in any of
  the four pairs: +0.6 and +0.4 on `titan-rush`, +5.4 and +1.8 on `titan-defence`.
- The defender loses fewer creatures with them in all four pairs (by 0.18 to 0.36).
- E111's best random opening had the Titan dying 16.7% (`titan-rush`) and 15.3% (`titan-defence`)
  of the time over both attackers; `r20` is at about 40% and 30%.
- `r20` runs took 10 to 26 per cent longer.

How it was run: the first attempt's wrapper script (mine, not the queue's) reused one shell
variable for the suite name and a timer. The four runs against `rush` were fought with the right
suite and options, but the two `r20` logs among them were written under wrong names and renamed
afterwards; the four runs against `deep` failed at once without a fight and were run again at
19:55. The commands themselves were as queued.

Logs: `results/E112-{rush,defence}-{rush,deep}-{base,r20}.log`, `results/E112-times.log`.

## Verdict

The search cannot tell a safe opening from an unsafe one: with safe openings among its candidates it
takes those that save creatures and the Titan dies as often or more (+5.4 on `titan-defence` against the
rush). More candidates are not the fix (as E104 found for width); `tree_random` is left in only for
E114's comparison and goes when that is judged. What the E111 data says instead: grouped by battle, the
hex the Titan stands on in round 1 explains 54-86% of the variance in its death rate on `titan-rush`
and over 70% in most of `titan-defence` that are in doubt; the safe hexes are the back rank (4-7% dead
there against 90%+ in the middle of the field). E114 tries that directly.
