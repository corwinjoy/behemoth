
## Big run (first machine) — interim, 07:02 UTC 25 Dec, the seed-9 trial still playing

`fitted_worth=1` in the `+x` seats against the plain player, `ai+r+h`, 6,000 games
a line-up, build b993b4e. Even is about 32.5; each share is ± 0.61 and a margin ± 0.86.

| Trial | Lone `+x` seat | Lone plain seat | Margin | Mean length | Seconds |
|---|---|---|---|---|---|
| `E143-fitted` (usual seeds) | 31.9 | 32.3 | -0.4 | 65 to 68 player-turns | 492 to 518 a part of 1,500 |
| `E143-fitted-s9` (`--seed 9`) | 31.8 | playing | — | 66 | 1,878 for the first line-up |

With `--seed`, `trial.sh` plays each line-up's 6,000 games in one run, not in four
parts, so the seed-9 log has one line a line-up. The second line-up and the two
trials together follow when it ends.
