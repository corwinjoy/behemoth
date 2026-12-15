# E019 — the territory count corrected

`ground` (on, 0.6) counted the musters in every land a roll passes through, not
where the move can end; `ground_ends=1` counts it as it was meant. The plain
seats here play the shipped form (`ground=0.6`, uncorrected). No verdict here:
the laptop reads these.

## Big run

15 December, 192 threads, build ea209a3 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%). `ai+r+h`, 6,000 games a line-up, +- 0.6 a seat; an even seat is
about 32.5. Log: `results/E019-ground-ends.log`.

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `ground_ends=1` (weight 0.6) | 32.8 | 31.8 / 32.6 | 32.1 / 33.2 | 31.9 |
| `ground_ends=1,ground=0.3` | 33.2 | 31.8 / 32.4 | 32.9 / 33.5 | 31.1 |
| `ground_ends=1,ground=1` | 32.5 | 32.9 / 32.2 | 32.1 / 32.4 | 33.2 |
| `ground_ends=1,ground=1.5` | 29.7 (4,500 games, +- 0.7) | 33.7 / 33.9 | not played | |

At 0.6 and 1 every lone seat is within two standard errors of even. At 0.3 the
lone +x seat is 0.7 over even (1.1 standard errors) and the lone plain seat 1.4
under it (2.3). At 1.5 the lone +x seat is four standard errors under even;
`tools/trial.sh` stopped it after 4,500 games as behind.

**On the benchmark** (`results/E019-bench.log`; `tools/bench.py 32 --player
ai+r+x`, the 59 labelled positions, 32 samples each; the share of sampled turns
that are right; `bench.py` prints no error):

| `--x` | Score |
|---|---|
| `doubt=1` (the standard player) | 65% |
| `ground_ends=1` | 63% |
| `ground_ends=1,ground=0.3` | 63% |
| `ground_ends=1,ground=1` | 62% |
| `ground_ends=1,ground=1.5` | 64% |

## Verdict (15 December, the laptop)

The corrected count is no better than the mistaken one at the same weight
(0.6: level in both line-ups) and worse above it. At 0.3 it is the better
of the two by the outnumbered plain seat (31.1, 2.3 standard errors under
even) and level by the lone +x seat (33.2): the same strength of evidence
`ground` itself was turned on with. The benchmark does not tell them apart.
For the planner alone the corrected count at 0.6 gave the +x seat 35.1
against 33.7 for the same 2,000 games unchanged. Not turned on: one more
run of `ground_ends=1,ground=0.3` is queued (E022), alone and with
`mobility`.
