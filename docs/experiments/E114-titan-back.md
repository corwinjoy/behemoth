# E114 — a defending Titan enters at the back

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build 798ef99, 192 threads, 22 December 20:58 to 21:44 UTC; nothing failed. The four
battle runs as queued (200 fights a battle, `--game-stakes 50 --x-titan-back`) were started side by
side and beside the game trial, so no wall times are given. The base figures are the last lines of
E112's `-base` logs (same options without `--x-titan-back`, build 4c7bf94).

A mean over 7 battles is +- about 1.3 and over 22 battles +- about 0.75 (dice only), a difference
of two about 1.9 and 1.1.

**Battles: the defending Titan dead, and the defender's creatures lost**

| Suite | Attacker | Titan dead, base | Titan dead, back | Lost, base | Lost, back |
|---|---|---|---|---|---|
| `titan-rush` (7 battles) | `rush` | 40.1% | 29.9% | 1.34 | 1.27 |
| `titan-rush` | `deep` | 38.7% | 34.1% | 1.75 | 1.83 |
| `titan-defence` (22 battles) | `rush` | 24.5% | 18.7% | 2.04 | 2.49 |
| `titan-defence` | `deep` | 29.0% | 22.8% | 2.77 | 3.27 |

**Games: `tools/trial.sh E114-back "battle_titan_back=1" 6000 ai+r+h`** (even 32.5; a share +- 0.61,
the margin +- 0.86; both line-ups in full; parts of 1,500 took 325 to 393 s beside the battle runs)

| `+x` | Lone `+x` seat | Lone plain seat | Margin |
|---|---|---|---|
| `battle_titan_back=1` | 32.0 | 33.2 | -1.2 |

What it shows:

- In battles the Titan dies less often with `--x-titan-back` in all four pairs: by 10.2 and 4.6
  points on `titan-rush`, 5.8 and 6.2 on `titan-defence`.
- The defender loses more creatures with it on `titan-defence` (2.04 to 2.49, 2.77 to 3.27) and
  about the same on `titan-rush`.
- E111's best random opening had the Titan dying 16.7% (`titan-rush`) and 15.3% (`titan-defence`)
  of the time over both attackers; `back` is at about 32% and 21%.
- In games the margin is -1.2 +- 0.86, 1.4 standard errors on the behind side: level by the rule.

Logs: `results/E114-{rush,defence}-{rush,deep}-back.log`, `results/E114-back.log`.

## Verdict

Not turned on. The rule does what E111 said it would in battles (the Titan dies 5-10 points less often)
but pays in creatures where the Titan was safe already - Tower against three Rangers: creatures lost
0.57 to 3.74 - and does nothing against fliers (Angel and Rangers: 60% to 61%). In games that comes
to -1.2 +- 0.86. E115 makes it a choice: this opening or the search's own, by quick playouts on real dice.
