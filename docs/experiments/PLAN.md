# Research plan: stronger masterboard play

**The working order from 31 December 2026 is [PLAN_DEC31.md](PLAN_DEC31.md).** This file is the plan the work started from.

Started December 2026. The ledger and the way to run things are in
[README.md](README.md).

## The problem

Against a person the AI plays each legion well and the whole position
badly. The symptoms, as seen in play:

| | Symptom | Cause in the code (`AI.md` §8) |
|---|---|---|
| W1 | No plans that need two legions: a blocker left in the way so another legion can come up behind an enemy Titan; a screen for our own | A candidate is one legion's move; the planner has no term linking two of the mover's legions |
| W2 | Wins a battle and leaves the winner crippled where something else takes it | An attack is scored for the attacking legion; what the remnant is worth to the enemy afterwards is seen only if it happens inside the rollouts, with battles drawn from the model |
| W3 | No sense of position: the centre, Towers, lands with several ways on, moving as a group | No land has any worth beyond this turn's recruit and danger; the judge is told only legion-to-legion reach |
| W4 | Does not trap or hunt, and can be trapped | Enemy mobility is never counted; ours only as exposure this round |
| W5 | Splits and musters by recipe | Outside the lookahead |

Self-play cannot see most of this: every seat is the same AI, and what a
careful person punishes it does not (design/history §6.7). So there are **two
measures** throughout:

- **Self-play** (`tools/trial.sh`): a change must not lose, and should
  win.
- **Positions from games against people** (`tests/positions/`,
  `game_sim --review`): turns where a person did something the AI would
  not. A change should move the AI toward the turns that were right, and
  must be shown the ones that were wrong.

## Principles (from what has been measured)

1. Keep the rollouts, the planner as rollout policy, common random
   numbers and the doubt threshold. Change what is proposed and what the
   judge sees.
2. More depth, a stronger rollout policy and retuned weights are dead
   ends (ledger).
3. A hand-made term's job is to get a move *proposed*. The rollouts
   decide. So a term may be crude.
4. Network inputs come last: they can only be learned from games in
   which the new play happens.

## Queue

In order. *Here* means the laptop (16 threads, small runs); *big* means
the other machine.

| # | Experiment | Aimed at | Needs | Where |
|---|---|---|---|---|
| E001 | Go over a human's game turn by turn against the AI (`game_sim --review`); collect the turns that differ as positions | measure | done here | here |
| E002 | Whole-turn candidates: one decision per movement phase; besides the planner's turn and single changes to it, pairs of moves on different legions | W1 | `joint` in `MasterAiConfig` | here, then big |
| E003 | The remnant after a win: what the attacker is left with (from the playouts the estimator kept), set against each enemy legion that can reach the land, the Titan's remnant above all; judged on `ethan1/behind-1150`, where the planner's top move lost the game, not only in self-play, where `remnant_risk` was level | W2 | positions from E001 | here |
| E004 | Screening credit: a move scored by the change in exposure of all the mover's legions | W1 | a `Reach` that can be asked "with this land occupied" | here |
| E005 | Follow-up and enemy mobility terms: chance a beatable enemy is still in our reach next turn; an enemy Titan's safe rolls. The prey is not Titans only: short or weak legions with a strong muster ahead (Warbears, Minotaurs, Behemoths on the way), to be caught before they muster up (`prospect`, begun in E003); and those creatures aimed at on the battlefield | W4 | | here |
| E006 | Position terms in the planner: rolls with a move, lands in reach, mean best recruit over the six rolls from the destination ("muster potential"), Tower and inner ring | W3 | | here |
| E007 | Plan generators as whole-turn candidates: trap, screen, hold together | W1, W4 | E002 | here, then big |
| E008 | Sequential Halving over candidates in place of a fixed count with racing | cost of E002/E007 | E002 | big |
| E009 | The same position quantities as inputs to the network; retrain on games of the players that came out of E002 to E007 | W3 | 100,000+ games | big |
| E010 | Splits by context instead of by recipe: at six high, or three of a kind off a seven, when there is room, nothing near beats either half, and the part split off is its own recruiter (what the person did in E001; the blanket rules lost in design/history §6.4) | W5 | a safety measure (E004's) | here |
| E011 | A benchmark of positions, each verified by playing it out after either turn; `tools/bench.py` scores a player on them in a minute | measure | `--from`, `position_study.py` | here and big |
| E012 | More positions, found by the AI itself (the user's idea): three-player games played to the middle (10 to 15 rounds); at each movement phase a shallow player's turn and a deep one's; where they differ, both played out; the wide gaps are the tricky positions, and go into the benchmark | measure | E011; `--review` on self-play records | big |

E001 found W2 deciding a game, so E003 may go before E002's big run.
Each gets its file when it starts. An experiment that changes what is
next is a reason to reorder this table; say why in its verdict.

## Collecting positions

The position suite is the scarce thing. Every game played against the AI
in the GUI and saved is worth keeping:

    build/release/game_sim --review saves/GAME.behemoth --rollouts 128 --horizon 4 --review-out tests/positions/NAME

writes each movement phase where the person's turn and the AI's differ by
two standard errors, marked *ahead* (the AI's own rollouts prefer what
the person did: it failed to find it) or *behind* (the rollouts prefer
the AI's turn: either the person erred or the AI misjudges). *Behind*
turns need a person's word on which it is; a line in the file's notes is
enough (`# verdict: human right - ...`). The saved game itself goes in
`tests/games/` so the review can be run again when the AI changes.

## Big-machine runs

The queue, and the rules for whoever runs it, are in
[BIG_MACHINE.md](BIG_MACHINE.md). Results come back in each experiment's
file under *Big run* and as raw lines in `results/`.
