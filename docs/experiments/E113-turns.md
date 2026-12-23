# E113 — the person's turns played on

The block is in `BIG_MACHINE.md`. Results only; no verdict.

## Big run (second machine)

`tools/turn_playouts.sh E113-turns 1000` on the three saved games, build 5505d55, 192 threads,
22 December 19:10 to 23 December 00:00 UTC; wall time 17,349 s (4 h 49 min), about five minutes a
turn. Nothing failed. The script was run from a copy with line 27's `basename "$save" | .behemoth`
corrected to `basename "$save" .behemoth`, so that each line carries its game's name; the laptop
made the same fix in ea51581 while this ran. The build is before aea8770 (a defending Titan's
opening chosen by playouts, on by default).

The log's last line:

    mean over 57 turns: played ahead of the lookahead by -0.55 points; 33 turns where the person moved more legions -0.29; 11 where only the person moved the Titan's legion -3.35

The tool found 57 turns in which the person and the lookahead differ (the block says 56). Each
turn is 1,000 games from the person's turn and 1,000 from the lookahead's, the AI (`ai+r`) in
every seat; the difference in the mover's share of wins is +- 2.2 for one turn.

Worked out from the log's lines (the standard errors are from the spread of the turns'
differences, which is 7.1 points, wider than the 2.2 of the dice alone):

| Turns | n | Mean difference, person less lookahead | s.e. |
|---|---|---|---|
| all | 57 | -0.55 | 0.94 |
| the person moved more legions | 33 | -0.29 | 0.99 |
| the person moved as many or fewer | 24 | -0.90 | 1.81 |
| only the person moved the Titan's legion | 11 | -3.35 | 1.62 |
| the rest | 46 | +0.12 | 1.09 |

| Game | n | Mean | Person ahead by over 4.4 | Lookahead ahead by over 4.4 | Within 4.4 |
|---|---|---|---|---|---|
| `play-1222-turn85` | 25 | -0.39 | 2 | 3 | 20 |
| `play-1222-turn72` | 15 | -0.44 | 1 | 1 | 13 |
| `play-1221-turn48` | 17 | -0.89 | 2 | 6 | 9 |

(4.4 is two standard errors of one turn's difference.) 29 turns are above 0 and 28 below; the
median is +0.1; with the three largest and three smallest left out the mean is -0.42.

The six largest differences:

| Game, position | Person's turn | Lookahead's turn | Difference | Legions moved (person / lookahead; T: the Titan's legion moved) |
|---|---|---|---|---|
| `play-1221-turn48` after-1595 | 42.8 | 14.0 | +28.8 | 2 - / 2 - |
| `play-1222-turn72` after-1271 | 31.6 | 55.6 | -24.0 | 5 T / 6 T |
| `play-1221-turn48` after-751 | 62.7 | 84.4 | -21.7 | 9 T / 7 T |
| `play-1221-turn48` after-879 | 79.9 | 64.8 | +15.1 | 8 T / 7 T |
| `play-1221-turn48` after-1314 | 41.4 | 55.5 | -14.1 | 5 T / 5 - |
| `play-1222-turn85` after-1598 | 70.1 | 79.1 | -9.0 | 8 T / 6 - |

What it shows: played on by the AI in every seat, the person's turns and the lookahead's are
level on average (-0.55 +- 0.94), and so are the turns where the person moved more legions
(-0.29 +- 0.99). The 11 turns where only the person moved the Titan's legion are -3.35 +- 1.62,
two standard errors behind. A few single turns differ by 15 to 29 points, in both directions.
All of it is with AIs playing the rest of the game, not the person.

Log: `results/E113-turns.log`.

## Verdict

The lookahead's one-turn mark was too harsh on the person's turns (behind in 42 of 56 by its rollouts;
level when played on, -0.55 +- 0.94), but the person's busier turns are not ahead of the lookahead's
either (-0.29 +- 0.99), and the turns where only the person moved the Titan's legion are behind
(-3.35 +- 1.62). No sign here that the AI loses by moving and mustering too little. The limit: the AI
plays the rest of each game, and the person won these games largely in battles and in keeping a thin
Titan legion alive, which the AI playing on does not do as well. E117 asks the same question from the
other side, with a slider on the weight of exposure to attack.
