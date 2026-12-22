# E115 — the Titan at the back or the search's own opening, chosen by playouts

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build 37c8f6b, 192 threads, 22 December 22:07 to 22:59 UTC; nothing failed. The four
battle runs as queued (200 fights a battle, `--game-stakes 50 --x-titan-back 16`) were started side
by side and beside the game trial, as in E114, so no wall times are given. Base is the last line of
E112's `-base` logs and back that of E114's `-back` logs (same options otherwise).

A mean over 7 battles is +- about 1.3 and over 22 battles +- about 0.75 (dice only), a difference
of two about 1.9 and 1.1.

**Battles: the defending Titan dead**

| Suite | Attacker | Base | Always back (E114) | Chosen by 16 playouts |
|---|---|---|---|---|
| `titan-rush` (7 battles) | `rush` | 40.1% | 29.9% | 33.1% |
| `titan-rush` | `deep` | 38.7% | 34.1% | 34.3% |
| `titan-defence` (22 battles) | `rush` | 24.5% | 18.7% | 20.3% |
| `titan-defence` | `deep` | 29.0% | 22.8% | 23.9% |

**Battles: the defender's creatures lost**

| Suite | Attacker | Base | Always back (E114) | Chosen by 16 playouts |
|---|---|---|---|---|
| `titan-rush` | `rush` | 1.34 | 1.27 | 1.30 |
| `titan-rush` | `deep` | 1.75 | 1.83 | 1.72 |
| `titan-defence` | `rush` | 2.04 | 2.49 | 2.24 |
| `titan-defence` | `deep` | 2.77 | 3.27 | 2.93 |

**Games: `tools/trial.sh E115-back16 "battle_titan_back=16" 6000 ai+r+h`** (even 32.5; a share
+- 0.61, the margin +- 0.86; both line-ups in full; parts of 1,500 took 360 to 447 s beside the
battle runs, against 325 to 393 s for E114's trial run the same way)

| `+x` | Lone `+x` seat | Lone plain seat | Margin |
|---|---|---|---|
| `battle_titan_back=16` | 33.1 | 32.3 | +0.8 |
| `battle_titan_back=1` (E114) | 32.0 | 33.2 | -1.2 |

What it shows:

- In battles the Titan dies less often than the base in all four pairs (by 7.0, 4.4, 4.2 and 5.1
  points), and a little more often than with the Titan always at the back (by 3.2, 0.2, 1.6 and 1.1).
- The creatures lost fall between the base and always-back on `titan-defence` (2.24 and 2.93) and
  are about the base's on `titan-rush`.
- In games the margin is +0.8 +- 0.86, under one standard error: level. E114's always-back was -1.2.

How it was run: a first launch at 22:06 had the battle option mistyped by my wrapper as
`--x-titan-back 1616`; it was stopped within a minute, its logs deleted, and everything started
again at 22:07 with the commands as queued.

Logs: `results/E115-{rush,defence}-{rush,deep}-back16.log`, `results/E115-back16.log`.

## Verdict

Kept on trial, not on. Choosing by real dice keeps most of the battle gain of E114 (Titan dead -4 to -7
points) for a third of its cost in creatures, and games move from -1.2 to +0.8 +- 0.86: level, on the
right side. The always-back mode is deleted. E116 widens the choice to more hexes for the Titan and
measures the game margin with more games.
