# E061 — confirming the sets and the hunt

**Question.** In E058 `stake_sets=1` (+1.9) and `hunt=0.5` (+1.7, ± 0.86) came out near two standard
errors ahead, the best of six trials. Do they hold over twice the games?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `0672cfc` (with the rules fix for
the defender's round-4 muster, which E058 did not have), 192 threads; `tools/trial.sh`, three
players, `ai+r+h`, 12,000 games a line-up.

## Big run

A share is ± 0.43 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 0.61.

| setting | lone new seat | lone old seat | margin | E058's margin (± 0.86) | seconds |
|---|---|---|---|---|---|
| `stake_sets=1` | 32.9 | 31.2 | +1.6 | +1.9 | 1,416 |
| `hunt=0.5` | 32.6 | 31.6 | +1.0 | +1.7 | 1,414 |

`stake_sets=1` is ahead by 2.7 standard errors, most of it in the second line-up (the lone new seat
alone is level). `hunt=0.5` is level (1.6 standard errors).

Logs: `results/E061-stake-sets.log`, `results/E061-hunt.log`.

## Verdict (17 December, laptop)

- `stake_sets` is **on by default** from 17 December: +1.9 over 6,000 games a line-up and +1.6 over
  12,000, two separate runs on two builds, together about +1.7 +- 0.5. The gain shows where two
  seats have it against one that does not; the lone seat with it is level. A creature's stake in a
  battle is now no less than its share of what all of its kind in the legion are worth together.
- `hunt=0.5` stays **off**: +1.7 then +1.0, level each time on its own. It stays in the code.
