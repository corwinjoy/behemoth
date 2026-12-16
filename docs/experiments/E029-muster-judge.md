# E029 — the judge chooses the muster, and whether a seven splits

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`: `muster_judge` (STRATEGY_IDEAS 7 and
23) and `split_judge` (ideas 3, 17, 18), every seat judging by `results/E027-nets/B-g12.net`.

## Big run

Machine A (192 threads), 16 December 00:00 to 00:43, build 1945872, the three commands as the
queue has them: `tools/trial.sh`, 6,000 games a line-up in four parts, `ai+r+h`,
`--net-base B-g12.net`. Even is 32.5; one seat's share is +- 0.61 at 6,000 games. Nothing
failed and no run stopped early. Logs: `results/E029-muster-1.log`, `E029-muster-2.log`,
`E029-split.log`.

| `+x` | Lone `+x` seat (the two plain) | Lone plain seat (the two `+x`) | Seconds a part of 1,500 games |
|---|---|---|---|
| `muster_judge=1` | 31.7 | 32.5 | 103 to 132 |
| `muster_judge=2` | 31.2 | 33.8 | 95 to 130 |
| `split_judge=1` | 37.1 (29.3 / 31.0) | 28.0 (35.3 / 33.8) | 95 to 116 |

The shares in brackets are the means of the four parts' lines in the log. E028's `horizon=2`
trial, the same line-ups with nothing changed that costs time, took 91 to 114 seconds a part.

What it shows: `muster_judge=1` is level in both line-ups (the laptop's 34.9 over 1,500 games
with the planner alone is not seen here); `muster_judge=2` is behind in both, by 1.3 each, about
two standard errors each time; `split_judge=1` is ahead in both, the lone `+x` seat 4.6 above
even and the lone plain seat 4.5 below, each over seven standard errors, and ahead in all eight
parts.

## Verdict (16 December, laptop)

**`split_judge=1` is on by default.** The lone seat 37.1 and the lone seat without it 28.0, a
margin of 9: more than the fitted judge's own gain, from one decision made by the lookahead
where a fixed rule made it. Ten hand rules for the same decision were level or behind (E010,
E017, E018). It costs no measurable time. E030 checks it with two and four players.

**`muster_judge` is removed.** Choosing the creature is level; declining is behind. The laptop's
planner-alone 34.9 did not carry over to the real player, once more.
