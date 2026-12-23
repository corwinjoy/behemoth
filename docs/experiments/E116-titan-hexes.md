# E116 — the Titan's opening hex chosen by playouts, more hexes

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build 59efdf0, 192 threads, 22 December 23:18 to 23 December 06:20 UTC; nothing
failed. The last trial (every hex) was stopped at the user's word after its first line-up; its
second line-up (the lone plain seat) has no figure, so it has no margin.

**Battles** (as queued: 200 fights a battle, `--game-stakes 50 --x-titan-back 16 --x-titan-hexes K`).
Base is the last line of E112's `-base` logs and 1 hex that of E115's `-back16` logs. A mean over 7
battles is +- about 1.3 and over 22 battles +- about 0.75 (dice only), a difference of two about 1.9
and 1.1.

The defending Titan dead:

| Suite | Attacker | Base | 1 hex (E115) | 4 hexes | Every hex (99) |
|---|---|---|---|---|---|
| `titan-rush` (7 battles) | `rush` | 40.1% | 33.1% | 26.3% | 27.0% |
| `titan-rush` | `deep` | 38.7% | 34.3% | 34.0% | 34.6% |
| `titan-defence` (22 battles) | `rush` | 24.5% | 20.3% | 18.8% | 24.2% |
| `titan-defence` | `deep` | 29.0% | 23.9% | 22.9% | 24.2% |

The defender's creatures lost:

| Suite | Attacker | Base | 1 hex (E115) | 4 hexes | Every hex (99) |
|---|---|---|---|---|---|
| `titan-rush` | `rush` | 1.34 | 1.30 | 1.07 | 0.91 |
| `titan-rush` | `deep` | 1.75 | 1.72 | 1.74 | 1.57 |
| `titan-defence` | `rush` | 2.04 | 2.24 | 2.27 | 1.65 |
| `titan-defence` | `deep` | 2.77 | 2.93 | 2.82 | 2.31 |

Wall time of each battle run. The four runs of one K were started side by side (at most 58
single-core processes on 192 cores, nothing else on the machine), not one at a time, so these are
close to but not exactly the one-at-a-time times. E112's base runs, one at a time, took 506 to 796 s.

| Suite | Attacker | 4 hexes | Every hex |
|---|---|---|---|
| `titan-rush` | `rush` | 3,108 s | 6,257 s |
| `titan-rush` | `deep` | 3,300 s | 6,314 s |
| `titan-defence` | `rush` | 2,166 s | 5,600 s |
| `titan-defence` | `deep` | 2,233 s | 5,739 s |

**Games** (`tools/trial.sh`, 12,000 games a line-up in parts of 3,000, each trial alone on the
machine; even 32.5; a share +- 0.43, the margin +- 0.61)

| `+x` | Lone `+x` seat | Lone plain seat | Margin | Seconds a part of 3,000 |
|---|---|---|---|---|
| `battle_titan_back=16` (1 hex) | 32.9 | 31.4 | +1.5 | 640 to 716 |
| `battle_titan_back=16,battle_titan_hexes=4` | 33.1 | 31.4 | +1.7 | 722 to 880 |
| `battle_titan_back=16,battle_titan_hexes=99` | 33.8 | not played (stopped) | — | 890 to 938 |

What it shows:

- In games 1 hex and 4 hexes are both ahead, +1.5 and +1.7 (2.5 and 2.8 standard errors), and
  alike. Every hex has only its first line-up: 33.8, against 32.9 and 33.1 for the other two there.
- In battles 4 hexes has the Titan dying less often than 1 hex in all four pairs, clearly only
  against `rush` on `titan-rush` (33.1 to 26.3); the other three differ by 0.3 to 1.5.
- Every hex has the Titan dying no less often than 4 hexes in any pair, and more often against
  `rush` on `titan-defence` (18.8 to 24.2); it loses fewer creatures in all four pairs.
- Cost: battle runs took 36 to 55 minutes with 4 hexes and 93 to 105 with every hex; a trial part
  took about 680 s with 1 hex, about 800 s with 4 and about 910 s with every hex.

Logs: `results/E116-{rush,defence}-{rush,deep}-h{4,99}.log`, `results/E116-h{1,4,99}.log`,
`results/E116-times.log`.

## Verdict (23 December)

Four hexes is the default for every player (`titan_hexes = 4` in `BattleAiConfig`): ahead in games
(+1.7), the Titan dying no more often than with one hex in any battle set, for about a fifth more
time. Every hex is not taken: twice the battle time and the Titan dies more often against `rush`.
Added the same day at the user's word, unmeasured: a Titan defending its Tower always takes the
centre hex (D4), before any of the above is tried.
