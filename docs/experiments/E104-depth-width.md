# E104 — how much do depth and width buy a side in battle? (21 December)

**Question.** The user's reading: the battle AI's gaps point to deeper planning over more various
layouts. Does a deeper tree, or one with more placements at every node (`tree_wide`), fight better?

**How.** `tools/tree_scale.sh`: the +x player (deeper and/or wider) against the game's own player
(4 deep, 6 defending, risk 0.5), each way, same dice. Two single battles at 200 each way (T: Angel,
3 Lions, 3 Rangers on a Titan legion in the Plains; M: Marsh 140), and the curated sets
(`titan-defence.txt`, `challenges.txt`, the person's 56 battles). Logs: `results/E104-one.log`,
`results/E104-sets.log`.

**Result** (edge in wins / outcome score; cost against the game's player):

| +x player | T | M | cost |
|---|---|---|---|
| depth 2/2 | -0.8% ± 0.5 / -9.9 ± 5.8 | -1.0% ± 1.7 / +1.2 ± 4.6 | 0.5x |
| depth 6/8 | +1.9% ± 0.7 / +28.6 ± 9.1 | +1.6% ± 1.5 / +4.9 ± 3.8 | 2x |
| depth 8/10 | +1.0% ± 0.4 / +15.8 ± 4.5 | -3.6% ± 1.6 / -13.6 ± 4.0 | 4-6x |
| wide 1 | +0.9% ± 0.6 / +10.8 ± 7.3 | -0.6% ± 1.4 / -2.9 ± 3.6 | 6x |
| wide 2 | -1.0% ± 0.7 / -0.5 ± 7.9 | +1.8% ± 1.6 / +0.6 ± 4.1 | 20-27x |
| wide 3 | +0.1% ± 0.8 / +11.5 ± 9.1 | +1.9% ± 1.6 / +3.7 ± 4.1 | 42-53x |
| 6/8 wide 2 | 0.0% ± 0.6 / +42.2 ± 7.9 | not run | 250x |
| 6/8 wide 3 | -1.1% ± 0.5 / +36.5 ± 6.5 | not run | 800x |

| +x player | Titan defence | challenges | the person's battles |
|---|---|---|---|
| depth 6/8 | +1.0% ± 0.8 / +19.1 ± 10.9 | +2.5% ± 1.8 / +20.4 ± 8.9 | +0.9% ± 0.8 / +4.0 ± 5.6 |
| wide 1 | +0.1% ± 0.8 / +7.2 ± 10.1 | +2.7% ± 1.8 / +12.0 ± 9.0 | +0.4% ± 0.8 / -3.9 ± 7.3 |
| wide 2 | +1.5% ± 0.9 / +25.9 ± 12.3 | +3.1% ± 1.8 / +10.9 ± 9.1 | +1.5% ± 0.9 / +3.7 ± 7.5 |
| wide 3 | +0.1% ± 0.9 / -2.1 ± 12.0 | +3.2% ± 1.9 / +17.8 ± 8.8 | +1.2% ± 0.9 / +5.3 ± 9.0 |

**Verdict.** Neither buys battles. Depth 6/8 is a small gain for twice the time (clear on T, leaning
on the sets, level on M); deeper is worse on M. Width gives about what depth 6/8 gives at 6 to 50
times the cost; both together raise the outcome score on T without winning more, at 250x and up.
The person's edge over the AI in the same seat is +14.5 a battle (E103): none of this is on that
scale. The remaining runs (M and the sets at 6/8 wide 2 and 3) were withdrawn: they could not go
into the game whatever they showed. `tree_wide` is to be deleted once the machines have stopped
running it. What the search sees is not the limit; how it scores what it sees is next (E105).
