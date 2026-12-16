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

## Big run (first machine, 16 December)

192 threads, 16:34 to 16:47, binary built at ac81303 (tests passed; the logs' headers name
c903065, which adds only a write-up). Plain seats are the default (one turn ahead, 16
rollouts); even 32.5.

| `+x` setting | Lone `+x` seat | Lone plain seat | Games a line-up | Seconds a part of 1,500 |
|---|---|---|---|---|
| `outcome=1` | 33.1 ± 0.6 | 32.2 ± 0.6 | 6,000 | 75 to 86 |
| `outcome=2` | 27.9 ± 1.2 | not played | 1,500, stopped early: behind | 83 |

What it shows: `outcome=1` is level in both line-ups and costs no time that shows (E052's
trials at the default's settings took 75 to 84 seconds a part); `outcome=2` was 4.6 under even
(3.8 standard errors) after the first part and the script stopped it.

## Verdict (16 December, laptop)

Level where a Titan's death is still counted the old way (33.1 / 32.2) and well behind where
the judge counts that too (27.9, stopped). As the Tower battle suggested, the judge sees no
more in what is left of a legion than the creatures' own stakes do. `outcome` is removed.
