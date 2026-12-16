# E042 — a finished imagined battle valued by the judge

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

**The idea.** The battle player plays each placement out to the end of the battle and counts
what is left creature by creature (the stakes, `MasterAi::stakes`). A pair of Warbears is then
two Warbears; to their owner it is a Giant or a Unicorn to come. `outcome` (off) asks the
position judge instead how the player stands with the legions as the playout leaves them:
1, unless a Titan died in the playout (then the sum as before); 2, always.

## First look (laptop, 16 December)

The Tower battle of 13 December forced (`tests/positions/play-1213/tower-battle.behemoth`: Red's
Ogre, Ogre, Ranger, Ranger, Warbear, Warbear attacks Blue's Cyclops, Cyclops, Gargoyle in Tower
100, Blue stands), 64 battles each, Warbears Red has afterwards:

| `outcome` for | none | one | both | battle lost |
|---|---|---|---|---|
| nobody | 3 | 31 | 22 | 8 |
| Red, 1 | 3 | 31 | 23 | 7 |
| Red, 2 | 3 | 31 | 23 | 7 |
| Blue, 1 | 4 | 27 | 24 | 9 |

The judge is asked (144 times in one such battle) and answers in figures like the sums it
replaces, but the play hardly changes: the judge does not think the pair worth much more than
two Warbears. `recruiter` (E014, since removed) kept both 40 times of 60 here and was behind in
whole games. 160 games on the laptop say nothing either way; the trial is the big machine's.
