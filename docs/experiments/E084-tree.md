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

`tree_risk=R`: each blow's chance of a kill the mean line does not show is charged at R times the
creature's worth. Build `4c2b1ef`, where the plain seats are still the player without the tree, as
in the table above.

In games: `tools/trial.sh E084-tree6-riskR "battle_tree=6,battle_tree_risk=R" 3000 ai+r+h`, 3,000 a
line-up; a share is ± 0.86, a margin ± 1.21. The first line is `battle_tree=6` alone, from above.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_tree=6` | 35.8 | 28.6 | +7.2 | 1,070 |
| `battle_tree=6,battle_tree_risk=1` | 38.8 | 26.8 | +12.0 | 1,091 |
| `battle_tree=6,battle_tree_risk=3` | 32.0 | 31.7 | +0.3 | 1,099 |

Against the player without the tree, R = 1 is ahead by 9.9 standard errors and R = 3 is level. Set
against `battle_tree=6` alone (separate trials, the difference of two margins ± 1.7): R = 1 is +4.8
(2.8 standard errors), R = 3 is −6.9 (4.0). R = 1 against `battle_tree=4`'s +10.2 is +1.8 ± 1.7.
The charge was not tried with the tree at 4, nor against a tree player directly.

In battles alone (`battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker
deep+x --defender deep --x-tree 6 --x-tree-risk R`), where there are no stakes:

| R | battles each way | edge in wins | edge in outcome score | seconds |
|---|---|---|---|---|
| 0 (from above) | 1,800 over 300 scenarios | −0.4% ± 0.6 | −5.6 ± 5.0 | 43 |
| 1 | 1,800 over 300 scenarios | −0.8% ± 0.6 | −7.9 ± 5.1 | 45 |
| 3 | 1,800 over 300 scenarios | −2.8% ± 0.5 | −30.1 ± 4.8 | 45 |

Logs: `results/E084-tree6-risk1.log`, `results/E084-tree6-risk3.log`, and the end of
`results/E084-battles.log`.

## Verdict (19 December, laptop)

**On in games at N = 4** (`MasterAiConfig`'s battle player: `tree = 4`, in place of 4 playouts):
+10.2 +- 1.2, the largest single gain the battle player has had, at about the same cost. Checked:
the new default plays move for move as `battle_tree=4` did on every seat, and not as the old default.
`strong()` (the GUI's deep player, 16 playouts) is unchanged until E085 sets the tree against it in
games: in battles alone the tree at 6 and 8 is level with it, at 4 behind on the large set.

Laptop, 200 battles each, the tree defending against the present attacker (survives = wins + time loss):

| N | Volcano survives (46.5% now) | Marsh 140 survives (7% now) |
|---|---|---|
| 3 | 34% | 18.5% |
| 4 | 43% | 11% |
| 5 | 50% | 16% |
| 6 | 57.5% | 12.5% |
| 8 | 55.5% (38 s a battle) | 13% |

At N = 6 on the Volcano: leaves by the full evaluation 56% (material alone does as well); with 8
random placements at the root 45.5% - the search takes placements that only look good because the
five replies below do not hold the one that punishes them. So depth runs out at 6 and the replies
are what limits it (E085: gang-up replies). The kill-risk charge on the 117 battles with a Titan,
N = 6 against deep: -2.1% +- 1.4 without, -3.3% at 1, -3.5% at 3; its games are still running.

Also tried and dropped before this (laptop): `terrain_worth`, a creature's ground valued by the
dice and skill it adds there, in place of the flat `native_ground` - level at 0.5, behind at 1
(sampled -1.2% +- 0.7), Volcano unmoved. Removed.


### Gang-up replies (laptop, 200 battles each, N = 6, the tree defending)

| | without | with `tree_gang` |
|---|---|---|
| Volcano survives | 57.5% | 52.5% |
| Volcano, 8 random placements at the root | 45.5% | 52.5% |
| Marsh 140 survives | 12.5% | 10.5% |
| Sampled x2 against deep | -0.9% +- 1.0 | -0.9% +- 1.0 |

Level or a little behind in battles; it does take away the penalty for random root placements (the
replies now punish them). E085's game trial decides whether it stays.

### Kill-risk verdict

R = 1 is worth a direct trial against the tree player at 4 (E086); R = 3 is too timid.
