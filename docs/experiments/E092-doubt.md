# E092 — the Titan-attack rule again, in the default player

Queued in `BIG_MACHINE.md` after E091 (`docs/experiments/E091-titan-risk.md`).

## Big run

First machine (192 threads), build d4cb496 (the default has the defender's tree 6 deep), 20 December
04:31 to 05:19 UTC. Both line-ups played in full; nothing failed. Log: `results/E092-doubt2.log`.

`tools/trial.sh E092-doubt2 "titan_doubt=2" 6000 ai+r+h` (plain seats the default; even 32.5; one
share +- 0.61, the margin +- 0.86):

| `+x` setting | lone `+x` seat | lone plain seat | margin | seconds a part of 1,500 |
|---|---|---|---|---|
| `titan_doubt=2` | 32.3 | 32.5 | -0.2 | 342 to 372 |

What the numbers show, without a verdict: level, -0.2 on the margin (0.2 standard errors). E091 had
+2.1 +- 1.2 for the same setting over 3,000 games a line-up on the build before the deeper defender;
the lone `+x` seat here was 34.1 after 1,500 games and fell to 32.3 by 6,000.

## Verdict (20 December)

Level: E091's +2.1 was noise. `titan_doubt` stays as it is — off in the default player, 2 under
`--strong` (the GUI's player), where its own earlier trial put it.
