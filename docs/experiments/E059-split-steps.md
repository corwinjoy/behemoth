# E059 — the split rule counts only new kinds

**Question.** `split_steps=1`: a split's halves are credited only for musters of a creature the half
does not hold yet (from `tests/positions/play-1216/split-lions.behemoth`). Is it better?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `80f2c6f` (before the rules fix
for the defender's round-4 muster, `16391c2`), 192 threads; `tools/trial.sh`, three players,
`ai+r+h`, 6,000 games a line-up asked. Even is about 32.5.

## Big run

| setting | lone new seat | the two old seats | games | seconds |
|---|---|---|---|---|
| `split_steps=1` | 29.5 ± 0.86 | 31.9, 35.1 | 3,000 (stopped: behind) | 200 |

Behind by 3.5 standard errors; the second line-up was not played.

Log: `results/E059-split-steps.log`.

## Verdict (17 December, laptop)

Behind (29.5 against 32.5 even; the laptop's 1,000 games had it level) and **removed**. Counting
only new kinds of creature takes away the credit for a half that can keep mustering the creature it
has, and that credit is evidently worth more than the cases it gets wrong. The position stays in
`tests/positions/play-1216/split-lions.behemoth`: the rule still splits the Lions there, and a
narrower fix (a penalty for breaking a set of three that musters something) is the next thing to try.
