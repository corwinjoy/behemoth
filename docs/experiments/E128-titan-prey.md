# E128 — fights against a Titan's legion valued lower (`titan_dent`, `prey_doubt`)

Second machine, build `74dd319` (ctest passed), 24 December 2026, 05:23 to 08:35 UTC.
`tools/trial.sh NAME "x=..." 6000 ai+r+h`: three players, 6,000 games a line-up in parts of 1,500, the
same seeds in both line-ups.

**Stopped at the user's word at 08:35 UTC.** Two trials are whole. `E128-prey1` has its first line-up
only (no margin). `E128-prey2`, `E128-both` and the Tundra play-ons (both positions) were **not run**;
there is no `E128-tundra.log`.

Share of wins, per cent, each +- 0.61; the margin is the lone `+x` seat's share less the lone plain
seat's, +- 0.86.

| `+x` setting | Games a line-up | Lone `+x` against two plain | Lone plain against two `+x` | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|---|
| `titan_dent=0` | 6,000 / 6,000 | 32.5 | 31.9 | +0.6 +- 0.86 | 66 to 68 | 541 to 579 |
| `titan_dent=1` | 6,000 / 6,000 | 33.1 | 31.4 | +1.7 +- 0.86 | 66 to 68 | 547 to 603 |
| `prey_doubt=1` | 6,000 / 0 | 33.3 | not played | none | 67 to 68 | 546 to 579 |

## Wins by seat

The two line-ups share seeds, so a setting that changes few games gives near-identical rows.

| Setting | Line-up | Seat 1 | Seat 2 | Seat 3 |
|---|---|---|---|---|
| dent0 | `+x`, plain, plain | 32.5 | 31.6 | 32.4 |
| dent0 | `+x`, `+x`, plain | 32.1 | 32.6 | 31.9 |
| dent1 | `+x`, plain, plain | 33.1 | 32.1 | 31.4 |
| dent1 | `+x`, `+x`, plain | 33.2 | 32.1 | 31.4 |
| prey1 | `+x`, plain, plain | 33.3 | 31.8 | 31.1 |

For `titan_dent=1` the two rows agree to 0.1 in every seat: giving the second seat the setting changed
almost no results, so its +1.7 is the first seat's share less the third's in these seeds.
