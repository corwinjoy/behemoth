# E090 — the tree defends the Tower badly at 4 (19 December, laptop)

**Question.** Where is the tree player weaker than the 16-playout player it replaced, and why?

**By battlefield** (the 300 sampled battles split by terrain, `--compare --batch 6`, tree at 4 with
the charge at 0.5 against deep): every terrain level within two standard errors except the Tower,
-4.7% +- 2.6 on 15 scenarios.

**The Tower at four times the sample** (15 scenarios x 24 each way; share the attacker wins):

| | tree attacking | tree defending |
|---|---|---|
| deep against itself | 29.2 | 29.2 |
| tree at 4, charge 0.5 | 35.4 | 44.6 |
| tree at 4, no charge | 31.7 | 44.4 |
| tree at 6, charge 0.5 | 35.4 | 34.9 |
| tree at 4, leaves by `evaluate()` | 32.6 | 51.0 |
| tree at 4, leaves + the next exchange x1 | 36.7 | 43.3 |
| tree at 4, leaves + the next exchange x0.5 | 36.0 | 43.5 |

The tree attacks the Tower better than the playouts did and defends it much worse. Watched: the
defender leaves the walls on round 2 to strike first (Guardian, Cyclopes, Gargoyles in three
battles); four maneuvers show the first blows and not what follows outside the walls. Not the
kill-risk charge (same without it); not mended by positional leaves (worse, also -1.3% +- 1.0 on the
sampled set) nor by counting the standing contacts' next exchange (level). Only depth helped.

Also measured, the tree defending, 200 battles (survives = wins + time loss): Volcano 52.5% (46.5%
before the tree), Marsh 140 15.5% (7%); against the tree attacking, 50% and 19.5%.

**Trial.** `tree_defend = N`: the defender alone searches N deep. In games and battles on the big
machine below.

**Laptop, the Tower with only the defender deeper** (same 15 x 24): the attacker wins 34.9% against
the defender at 6 and 35.0% at 8 (44.6% at 4, 29.2% against the deep player). Depth takes back two
thirds of the gap and then stops: the rest is not the horizon.

## Big run

First machine (192 threads), build 1651f04, 19 December 23:12 to 20 December 00:43 UTC. Queued on
the second machine behind E089; taken over by the first at the user's word. All three trials played
both line-ups in full, none stopped early, nothing failed. Logs: `results/E090-defend5.log`,
`-defend6.log`, `-defend8.log`, `results/E090-battles.log`.

**Games** (`tools/trial.sh`, 3,000 games a line-up, plain seats the default; even 32.5; one share
+- 0.86, the margin +- 1.2):

| `+x` setting | lone `+x` seat | lone plain seat | margin | seconds a part of 750 |
|---|---|---|---|---|
| `battle_tree_defend=5` | 33.2 | 32.1 | +1.1 | 115 to 133 |
| `battle_tree_defend=6` | 34.3 | 31.4 | +2.9 | 137 to 175 |
| `battle_tree_defend=8` | 34.5 | 31.6 | +2.9 | 286 to 408 |

**Battles** (`battle_lab --compare`, `deep+x` against `deep`, `--x-tree 4 --x-tree-risk 0.5
--x-tree-defend N`; the edge is the `+x` player's):

| suite | N | battles each way | edge in wins, % | s.e. | edge in outcome score | s.e. | seconds |
|---|---|---|---|---|---|---|---|
| sampled | 6 | 1,800 | +1.3 | 0.5 | +11.1 | 5.1 | 47 |
| battles | 6 | 360 | -2.8 | 1.3 | -25.5 | 9.7 | 17 |
| challenges | 6 | 288 | +3.6 | 1.8 | -9.5 | 9.3 | 32 |
| sampled | 8 | 1,800 | +1.1 | 0.5 | +14.7 | 4.9 | 125 |
| battles | 8 | 360 | -0.8 | 1.3 | -11.7 | 8.8 | 35 |
| challenges | 8 | 288 | +2.0 | 1.7 | -14.5 | 8.4 | 97 |

What the numbers show, without a verdict:

- In games, 6 and 8 are each 2.4 standard errors ahead on the margin and the same size; 5 is level
  (0.9 standard errors). At 3,000 games a line-up these are single trials.
- 8 costs time: its parts took 286 to 408 seconds against 137 to 175 at 6 and 115 to 133 at 5. No
  trial of an unchanged player was timed on this build, so there is no base figure here.
- On the sampled battles both depths are ahead in wins (2.6 and 2.2 standard errors) and in outcome
  score (2.2 and 3.0).
- On `battles.txt` 6 is behind in wins (-2.8, 2.2 standard errors) and in outcome score (2.6); 8 is
  level on both.
- On `challenges.txt` the two measures disagree in sign at both depths: wins ahead (2.0 and 1.2
  standard errors), outcome score behind (1.0 and 1.7).

`battle_lab --help` does not list `--x-tree-defend`; the option is parsed (`tools/battle_lab.cpp`)
and was used as queued.

## Verdict (19 December, laptop)

**On at 6** for the defender, in games and in `strong()` (the GUI's player): +2.9 +- 1.2 at 6 and the
same at 8, two trials that agree, 8 for about twice the time; 5 is level. In battles alone it is ahead
on the sampled set and behind on `battles.txt` at 6. Checked: the default plays move for move as
`battle_tree_defend=6` did on every seat, and not as the old default. Not tried under `--strong`.
E091, running on the first machine's earlier build, compares like with like and is not disturbed.
