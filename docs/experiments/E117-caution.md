# E117 — less weight on the risk of being attacked

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run (second machine)

Build fd77293, 192 threads, 23 December 00:17 to 06:19 UTC. Seven trials of `tools/trial.sh NAME
SETTINGS 6000 ai+r+h`; every one played both line-ups in full (6,000 games each, parts of 1,500),
about 52 minutes a trial; nothing failed. `caution` is 0.7 in the plain seats and `caution_titan`
is off (the Titan's legion has the same weight as the rest). Even is 32.5; one seat's share is
+- 0.61 and the margin +- 0.86. Game length is the mean over the four parts, in player-turns.

| Trial | `+x` | Lone `+x` seat | Lone plain seat | Margin | Game length (first / second line-up) | Seconds a part |
|---|---|---|---|---|---|---|
| `E117-all05` | `caution=0.665` | 32.4 | 32.1 | +0.3 | 62.8 / 62.5 | 376 to 391 |
| `E117-all10` | `caution=0.63` | 32.1 | 32.3 | -0.2 | 63.0 / 63.3 | 380 to 402 |
| `E117-all15` | `caution=0.595` | 32.6 | 31.8 | +0.8 | 62.8 / 62.5 | 364 to 408 |
| `E117-all20` | `caution=0.56` | 32.2 | 32.3 | -0.1 | 62.8 / 62.8 | 377 to 401 |
| `E117-20-titan0` | `caution=0.56,caution_titan=0.7` | 32.2 | 32.0 | +0.2 | 63.0 / 62.8 | 368 to 407 |
| `E117-20-titan10` | `caution=0.56,caution_titan=0.63` | 32.1 | 32.0 | +0.2 | 63.0 / 62.8 | 369 to 401 |
| `E117-10-titan0` | `caution=0.63,caution_titan=0.7` | 32.0 | 32.1 | -0.1 | 63.0 / 63.3 | 377 to 406 |

(Margins are from the unrounded shares.)

Wins by seat (seats 1, 2, 3):

| Trial | `+x`, plain, plain | `+x`, `+x`, plain |
|---|---|---|
| `E117-all05` | 32.4 / 31.8 / 32.3 | 32.2 / 32.3 / 32.1 |
| `E117-all10` | 32.1 / 31.8 / 32.6 | 32.4 / 31.4 / 32.3 |
| `E117-all15` | 32.6 / 31.9 / 32.0 | 32.6 / 32.2 / 31.8 |
| `E117-all20` | 32.2 / 31.7 / 32.8 | 31.7 / 32.6 / 32.3 |
| `E117-20-titan0` | 32.2 / 31.9 / 32.6 | 32.0 / 32.9 / 32.0 |
| `E117-20-titan10` | 32.1 / 31.7 / 32.6 | 31.9 / 32.8 / 32.0 |
| `E117-10-titan0` | 32.0 / 31.8 / 32.9 | 32.3 / 32.0 / 32.1 |

What it shows: all seven margins are within one standard error of 0 (-0.2 to +0.8), with no
trend from 5 to 20 per cent and no difference from holding the Titan's legion at 0.7 or 0.63.
Game length is 62.5 to 63.3 player-turns in every line-up. The first seat's share is the same or
nearly so in the two line-ups of most trials (the same seeds), so much of each margin is the
sample's seat skew; the second seat's share moves by up to 1.0 between the line-ups, so the
settings do change some games.

Logs: `results/E117-all05.log`, `-all10`, `-all15`, `-all20`, `-20-titan0`, `-20-titan10`,
`-10-titan0`.

## Verdict (23 December)

Level in games at every setting. `caution` is cut 15% (0.7 to 0.595) in the default at the user's
word, from their play against the AI (too passive about moving to muster); the trial says it costs
nothing (+0.8 +- 0.86). `caution_titan` stays off; stage 3 (a discount fading over the game) is
not run.
