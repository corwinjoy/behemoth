# E046 — the benchmark's labels made again by the present player

**Question.** The mined positions were labelled by the player of 13 to 15 December. Which labels
does the present player still give, and what does it score on the new ones?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `bceb3e9` (one turn ahead,
`gen2.net` built in), 192 threads: not E040's build as first asked, but the new judge's, as the
queue asked later. All `label`, `want` and `avoid` lines of `mined-planner-big` (90 positions) and
`mined-planner` (8) were removed and `tools/label.py 1000` run over the 98, then the benchmark
with 16 samples. The labelling took 4 h 31 min.

## Big run

| | mined-planner-big | mined-planner | together |
|---|---|---|---|
| positions | 90 | 8 | 98 |
| with a want or avoid before | 48 | 5 (by hand) | 53 |
| kept it as it was | 36 | 1 (g2) | 37 |
| same legion, another move | 1 (g1392) | 1 (g0) | 2 |
| another legion | 2 (g293, g534) | 1 (g40) | 3 |
| lost it | 9 | 2 (g19, g43) | 11 |
| gained one | 7 | 0 | 7 |
| with a want or avoid now | 46 | 3 | 49 |

- **The better side changed** (the deep turn was better, now the shallow one) in 7 of the 90; of
  those with a label before or now: g1392, g293, g291 and g935. The 8 of `mined-planner` had no
  note of the side before.
- **Lost:** in g1221, g15, g1617, g30, g692 and g935 the two turns are level now; in g1528, g414,
  g606, g19 and g43 no one legion carries the gap.
- **Gained:** g107, g1265, g1406, g201, g291, g656, g838.
- **No label now:** 49 positions, 23 with the two turns level and 26 where no one legion carries the gap.
- **The five made by hand** (the old lines are in git, before this commit): g2 the same; g0 the
  same legion, now to stay put rather than only not go to 36; g40 had two wants, for Red 3000 and
  Red 5000, and now has one avoid, Red 5000 not to move; g19 and g43 have none.

The benchmark, `ai+r`, 16 samples a position. The second line is the same build on the old
labels, run for comparison (not asked for; not in the log):

| labels | score | positions |
|---|---|---|
| new | 76% | 55 |
| old | 73% | 59 |

On the 48 positions labelled in both the two scores are 75% and 74%; nearly all the difference is
in which positions have a label.

Never or hardly ever made (of 16): g1525, g1612, g444, g690, g838, g988 and g40 0%, g394 6%, g886
12%. All but g838, which is newly labelled, scored the same on the old labels.

**g444 kept its stale label.** `label.py` compares only the two turns stored in the file: in the
shallow one Red 400 (the Titan's legion) moves to 21, in the deep one to 121. Its label is again
"move to 21" (83.1% against 43.7%). Leaving Red 400 where it is, which the laptop found best
(92.0% against 83.0%), is in neither turn and so is never tried, and it is what the player does
in all 16 samples. Other labels may have the same fault; the rest were not looked at for it.

Logs: `results/E046-label.log`, `results/E046-bench.log`.

## Verdict (17 December, laptop)

The new labels stand: they are the present player's, and the benchmark is now **76% of 55
positions**. That is the figure to compare later players with; scores on the old labels (73% of
59) are no longer comparable. g444's label is changed by hand to "not to 121", which staying put
and moving to 21 both satisfy. `label.py` only ever compares the two stored turns; a third,
better move is not found by it, and the other labels were not checked for that.
