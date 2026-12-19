# E084 — battle placements judged by a tree search

**Question.** `tree=N`: the battle player judges its placements not by playouts but by a minimax
search N maneuvers deep over whole placements, every strike resolved by its expected hits. Is it
better in battles and in games, and what does the depth cost?

**Set-up.** Second machine, 19 December, branch `selfplay`, build `848d7cb` (the code of `969fbed`),
192 threads.

## Big run

In battles alone, each way round (`battle_lab --compare --attacker deep+x --defender deep --x-tree
N`). The seconds are the wall time of the whole line, both players' moves together.

| N | suite | battles each way | edge in wins | edge in outcome score | seconds |
|---|---|---|---|---|---|
| 4 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −0.3% ± 0.5 | −11.6 ± 4.7 | 27 |
| 4 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −4.7% ± 1.3 | −39.5 ± 9.9 | 11 |
| 4 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | −3.1% ± 1.7 | −30.6 ± 8.6 | 14 |
| 6 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −0.4% ± 0.6 | −5.6 ± 5.0 | 43 |
| 6 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −1.1% ± 1.3 | −11.5 ± 9.7 | 15 |
| 6 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | +2.3% ± 1.9 | −5.7 ± 9.6 | 30 |
| 8 | `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −0.1% ± 0.5 | +2.2 ± 5.1 | 95 |
| 8 | `battles.txt`, `--batch 24` | 360 over 15 scenarios | −1.0% ± 1.3 | −8.8 ± 8.9 | 27 |
| 8 | `challenges.txt`, `--batch 24` | 288 over 12 scenarios | +2.0% ± 1.8 | +2.9 ± 9.3 | 74 |

For the times: the same lines with the present player on both sides took 45, 19 and 25 s (E083's
H = 2 lines, an earlier build). In wins, N = 4 is behind on the large battles (3.6 standard errors)
and level elsewhere; N = 6 and N = 8 are level on all three. In outcome score N = 4 is behind on all
three sets (2.5, 4.0, 3.6).

In games: `tools/trial.sh E084-treeN "battle_tree=N" 3000 ai+r+h`, three players, 3,000 a line-up. A
share is ± 0.86 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 1.21.

| setting | lone new seat | lone old seat | margin | seconds | games a second |
|---|---|---|---|---|---|
| `battle_tree=4` | 37.6 | 27.4 | +10.2 | 709 | 8.5 |
| `battle_tree=6` | 35.8 | 28.6 | +7.2 | 1,070 | 5.6 |

Ahead in games at both depths: N = 4 by 8.4 standard errors, N = 6 by 5.9, each line-up well clear on
its own (N = 4: +5.9 and −6.0 from even; N = 6: +3.8 and −4.5). N = 4 is 3.0 ± 1.7 ahead of N = 6.
The games ran at 8.5 and 5.6 a second. A trial of the present player alone was not timed on this
build; in the 192-game check below, all seats, the present player took 33 s and `battle_tree=4` 38 s.

The setting was first checked to act in `trial.sh`'s games (192 games at `--seed 1`, all seats:
`battle_tree=0` 32.3 / 28.6 / 33.9, `battle_tree=4` 28.6 / 31.8 / 36.5).

The games and the battles disagree: `ai+r+h` in games is the light battle player, and `battle_lab`'s
`deep` is the deep one, so the tree is set against different players in the two.

Logs: `results/E084-battles.log`, `results/E084-tree4.log`, `results/E084-tree6.log`.

## Big run: the kill-risk charge

Running (`tree_risk`, build `4c2b1ef`); to be added here.
