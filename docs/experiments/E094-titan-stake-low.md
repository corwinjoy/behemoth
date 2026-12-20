# E094 — the Titans' stake in battle, lower

Queued in `BIG_MACHINE.md` after E093 (`docs/experiments/E093-titan-stake.md`), where every stake
above 50 was behind.

## Big run

First machine (192 threads), 20 December 06:54 to 07:28 UTC, on the binary built at 03a6c16 for
E093 (no code changed since; the logs' header shows 38862e3, the claim commit). Nothing failed.
Logs: `results/E094-stake25.log`, `results/E094-stake0.log`.

`tools/trial.sh E094-stakeV "titan_stake=V" 3000 ai+r+h` (plain seats the default, `titan_stake`
50; even 32.5; one share +- 0.86 at 3,000, the margin +- 1.2):

| `titan_stake` | lone `+x` seat | lone plain seat | margin | seconds a part of 750 |
|---|---|---|---|---|
| 25 | 33.0 | 31.2 | +1.8 | 190 to 212 |
| 0 | 28.2 +- 1.21 after 1,500, stopped early: behind | not played | | 191 to 204 |

What the numbers show, without a verdict:

- 25 is +1.8 on the margin, 1.5 standard errors: level by the rule, on the ahead side in both
  line-ups (0.5 over even as the lone `+x` seat, the lone plain seat 1.3 under).
- 0 is 3.6 standard errors under even after 1,500 games and was stopped.
- With E093 (same build): 0 behind, 25 +1.8, 100 -1.4, 200 and above behind.

## Verdict (20 December)

25 is level (+1.8 +- 1.2), 0 is behind: `titan_stake` stays 50. With E093 the stake has a flat top
around 25 to 50 and falls off on both sides.
