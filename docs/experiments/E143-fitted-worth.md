# E143 — the fitted battle values as a creature's worth

## Big run (first machine)

`fitted_worth=1` in the `+x` seats against the plain player, `ai+r+h`, 6,000 games
a line-up, build b993b4e, 05:09 to 07:18 UTC 25 Dec, no failures. Even is about 32.5;
each share is ± 0.61 and a margin ± 0.86 (the two together: ± 0.43 and ± 0.61).

| Trial | Lone `+x` seat | Lone plain seat | Margin | Mean length | Seconds |
|---|---|---|---|---|---|
| `E143-fitted` (usual seeds) | 31.9 | 32.3 | -0.4 | 65 to 68 player-turns | 492 to 518 a part of 1,500 |
| `E143-fitted-s9` (`--seed 9`) | 31.8 | 33.0 | -1.2 | 66 | 1,878 and 1,818 a line-up of 6,000 |
| the two together | 31.85 | 32.65 | -0.8 | | |

With `--seed`, `trial.sh` plays each line-up's 6,000 games in one run, not in four
parts, so the seed-9 log has one line a line-up.
