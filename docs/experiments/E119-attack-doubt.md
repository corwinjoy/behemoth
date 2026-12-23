# E119 — a safety margin before any attack

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run

First machine, build dada4c2 (the code of 7d1c942), 192 threads, 23 December 06:23 to 09:58 UTC.
The four trials as queued, one after another, each both line-ups in full (6,000 games, parts of
1,500); nothing failed. Even is 32.5; a share is +- 0.61 and the margin +- 0.86. Mean game length
is in player-turns, the mean of the four parts' figures (each printed to the whole turn).

| `+x` | Lone `+x` seat | Lone plain seat | Margin | Mean length, lone `+x` line-up | Mean length, lone plain line-up | Seconds a part |
|---|---|---|---|---|---|---|
| `attack_doubt=1` | 32.9 | 32.1 | +0.8 | 62.5 | 63.5 | 383 to 417 |
| `attack_doubt=2` | 32.5 | 33.0 | -0.5 | 63.0 | 64.5 | 392 to 426 |
| `attack_doubt=3` | 32.3 | 33.7 | -1.4 | 63.5 | 63.8 | 385 to 411 |
| `attack_doubt=2,titan_doubt=2` | 32.5 | 33.0 | -0.5 | 63.0 | 64.5 | 392 to 417 |

What it shows:

- Every margin is within two standard errors: +0.8, -0.5, -1.4 (1.6 standard errors behind), -0.5.
  The margin falls as the setting rises from 1 to 3.
- Games are a little longer with more `+x` seats (62.5 to 64.5 player-turns; E108's unchanged
  three-player games had 62).
- `attack_doubt=2,titan_doubt=2` is all but the same run as `attack_doubt=2`: the running shares
  agree part by part to 0.1 (29.8 against 29.9 after the first part, then identical). With
  `attack_doubt=2` the Titan's legion already has a margin of 2 (`ai/master_ai.cpp:359`, `:454`),
  so adding `titan_doubt=2` changes almost nothing; it is not a second measurement.

Logs: `results/E119-doubt{1,2,3}.log`, `results/E119-both2.log`.

## Verdict (23 December)

A flat margin before any attack does not help: +0.8, -0.5, -1.4 as it rises from 1 to 3, all inside
two standard errors and falling. `attack_doubt` is deleted. The attacks a person sees as reckless
are particular ones the battle estimate gets wrong (62% estimated, 19% fought out, in the game of
22 December), which a uniform margin does not single out; E121's refit is aimed at those.
