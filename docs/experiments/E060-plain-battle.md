# E060 — the battle AI without the game's creature worths

**Question.** Blue's lost attack in `tests/positions/play-1216/marsh-140-game.behemoth` went better
in 48 replays when the battle AI was not told what each creature is worth to the game. Does
withholding the stakes win more games: when attacking (`plain_battle=1`), or always (`=2`)?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `80f2c6f` (before the rules fix
for the defender's round-4 muster, `16391c2`), 192 threads; `tools/trial.sh`, three players,
`ai+r+h`, 6,000 games a line-up asked. Even is about 32.5.

## Big run

| setting | lone new seat | the two old seats | games | seconds |
|---|---|---|---|---|
| `plain_battle=1` | 28.0 ± 1.21 | 33.9, 34.8 | 1,500 (stopped: behind) | 104 |
| `plain_battle=2` | 26.7 ± 1.21 | 35.3, 34.3 | 1,500 (stopped: behind) | 118 |

Both are behind, by 3.7 and 4.8 standard errors; the second line-ups were not played.

Logs: `results/E060-plain-attack.log`, `results/E060-plain-both.log`.

## Verdict (17 December, laptop)

Both behind, clearly (28.0 and 26.7), and **removed**. What each creature is worth to the game is
worth four to six points of win rate to the battle AI, even though in the one battle that prompted
this (Marsh 140) it made the attacker hang back and lose. The timidity there is real but is not
cured by taking the stakes away; it wants a fix inside the battle AI that keeps them.
