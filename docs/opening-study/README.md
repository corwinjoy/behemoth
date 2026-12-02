# Opening study — state on 2026-12-01, and where to resume

Question (three parts): the best starting split; when to take the mulligan;
what to do with a first-turn 6. Then encode the answers as the AI's opening
policy, randomised between near-equal options so that opponents cannot read
it once legion contents are hidden. Nothing here has been encoded yet: the
AI still starts with Titan + 2 Centaurs + Ogre, never takes the mulligan, and
treats a 6 like any other roll.

## Method

Every player marked `+o` in `game_sim` draws its opening at random
(`MasterAiConfig::opening`): one of the seven splits, a mulligan rule (reroll
or keep, independently for each first roll), and a plan for a first-turn 6.
`--opening-log` writes one row per player: Tower, which Towers are taken,
what it did on its first turn, the network's estimate of its standing after 4
and 8 rounds, and whether it won. Because the choices are drawn at random,
differences between rows of `train/opening_analysis.py`'s tables are the
effect of the choice. All of it is perfect-information play.

Two kinds of player were used: the one-turn planner (`model+l+o`, fast: 250
games a second) and the lookahead player (`model+r+o`, about 3 games a second
on 16 cores). **They disagree on the split, so the planner tables alone must
not be encoded.**

## Findings so far (3 players; 33.3% is level)

Tables in this directory: `planner_3p_400k_games.txt` (complete),
`planner_3p_focused_partial.txt` (269,000 of 300,000 player-rows; splits 0
and 5 only, AI-chosen teleports), `lookahead_3p_partial_7k_games.txt`
(7,279 of 20,000 games - stopped early; standard errors about 0.9).

**Split.** T: = with the Titan, A: = with the Angel.

| Split | Planner (±0.1) | Lookahead, partial (±0.9) |
|---|---|---|
| T:CCG A:GOO (gargoyles split, pairs kept) | 37.8 | 35.3 |
| T:GOO A:CCG (gargoyles split, pairs kept) | 37.6 | 34.5 |
| T:CGO A:CGO | 33.6 | 30.8 |
| T:CGG A:COO (gargoyles with Titan) | 32.5 | 31.7 |
| T:GGO A:CCO (gargoyles with Titan) | 32.6 | 30.7 |
| T:CCO A:GGO (gargoyles with Angel; the AI's current split) | 29.7 | 35.3 |
| T:COO A:CGG (gargoyles with Angel) | 29.6 | 35.0 |

- Splitting the gargoyles and keeping the Centaur pair and the Ogre pair
  whole is at or near the top for both players, at every Tower, and whatever
  the neighbours (planner tables by neighbour are in the file).
- Gargoyles with the Angel is the planner's worst and level with the best
  for the lookahead player. Likely reading: it leaves the Titan's legion
  weak (it musters nothing on turn 1 29% of the time, against 9%), which the
  planner then loses and the lookahead player knows to keep out of harm's
  way. To be confirmed with the full lookahead run.
- Gargoyles with the Titan is poor for both, although it musters a Cyclops
  on turn 1 two times in three and stands *well* after four rounds. Not yet
  understood; worth a look at what happens to that legion afterwards.
- Colossus (`variants/Default/DefaultHint.java`) mostly puts both gargoyles
  with the Titan - the option that does worst here. Its fallback code mixes
  "CMU" (gargoyles together) and "MIT" (split) by Tower.
- Moving first matters more than any split: Tower 600 wins 41.9% with the
  best split and Tower 100 34.4% (planner). A neighbour at the next Tower up
  costs about 6 points; one at the next Tower down about 3 fewer.
- **4+ players not yet run.** The user's point: with four or more the centre
  is crowded and the choice becomes contesting it or circling the edge to
  build jungle stacks, so the split may well differ. Run and record per
  player count; do not carry the 3-player answer over.

**Mulligan** (win% keeping the first roll / rolling again):

| First roll | Planner, random 6-plans | Planner, good splits + better 6-plans | Lookahead, partial (±1.1) |
|---|---|---|---|
| 1 | 38.0 / 33.3 | 37.4 / 33.4 | 38.4 / 34.4 |
| 2 | 29.3 / 33.6 | 27.0 / 33.6 | 29.9 / 33.5 |
| 3 | 32.3 / 33.3 | 31.7 / 33.2 | 32.9 / 32.9 |
| 4 | 33.2 / 33.0 | 34.0 / 33.8 | 33.2 / 34.3 |
| 5 | 33.6 / 33.4 | 32.5 / 33.0 | 31.4 / 33.5 |
| 6 | 34.1 / 33.0 | 36.9 / 33.5 | 33.0 / 32.7 |

Reroll a 2, always (+4 to +6 points). A 1 is the best first roll: keep it.
3 leans to rerolling (+1 to +1.5 for the planner), 4 and 5 are near level.
Colossus rerolls 2 and 5. The value of rerolling rises with how well a 6 is
then played, so settle the 6 first and re-measure 3, 4 and 5 under the final
policy.

**A first-turn 6.**

| Plan | Planner | Planner, focused | Lookahead, partial (±1.8) |
|---|---|---|---|
| No teleport | 33.4 | 34.7 | 34.2 |
| Titan's legion to a Tower (musters a Warlock) - Tower at random | 40.9 | 41.2 | 40.0 |
| the same, AI chooses the Tower | | 40.3 | |
| Titan's legion to another land - at random | 29.1 | | 29.4 |
| the same, AI chooses the land | | 36.7 | |
| Angel's legion to a Tower | 34.8 | 33.4 (AI's choice) | 34.7 |
| Angel's legion to another land | 31.6 | 34.8 (AI's choice) | 31.2 |

- Under perfect information the Warlock wins clearly: Titan to a Tower is 4
  to 6 points better than the best the AI finds by teleporting the Titan to a
  land for a strong muster (Lion or Troll, about 37%), and 6 to 7 better than
  not teleporting.
- Which Tower: one nobody started in (42.6% against 36.9% for a Tower that is
  some player's home). Distance round the board hardly matters.
- A few individual lands did as well as the Towers for the Titan in the
  focused run (lands 31, 20, 41, 27: 41-42%, but n = 350-1,100 each). That is
  the "next to the inner ring" idea and it has not had a fair test yet: the
  AI's own choice of land is evidently not the best one. Next step below.
- Caveat already noted by the user: this is with every legion's contents
  visible. With hidden contents the Warlock teleport announces where the
  Titan is.

## To resume

1. Rebuild (`cmake --preset release && cmake --build build/release -j`).
   Data is not in git (`train/data/` is ignored); regenerate it. On 16 cores
   the planner run took 27 minutes and the lookahead run would have taken
   about 110.
2. Finish the lookahead confirmation, ideally bigger than planned (the split
   question needs standard errors near 0.5):

       build/release/game_sim --players model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 \
           --seed 41 --opening-log train/data/opening_lookahead.tsv
       train/.venv/bin/python train/opening_analysis.py train/data/opening_lookahead.tsv

3. Titan-teleport destinations, fairly: restrict to the Titan's legion and
   look at land by land, per home Tower, with the lookahead player
   (`--o-six 1,2,5,6 --o-splits 0,5`; plans 1-4 draw the land at random, 5-8
   let the AI choose - see `Opening` in `ai/master_ai.h`). The log has
   `tele_land`; the analysis script lists best and worst lands but not yet
   by home Tower.
4. 4, 5 and 6 players (planner first, then lookahead):

       build/release/game_sim --players model+l+o,model+l+o,model+l+o,model+l+o --games 150000 \
           --opening-log train/data/opening_planner_4p.tsv

   Note the standing network was trained on 3-player games, so `s8` is less
   trustworthy there; use the win column.
5. Re-measure the mulligan under the chosen split and 6 policy
   (`--o-splits`, `--o-six` fix those arms; the mulligan stays random).
6. Encode: an opening policy in `ai/master_ai.cpp` used when
   `Opening` fields are -1 - per player count and Tower, a weighted draw
   between the near-equal splits (which also randomises whether the Titan is
   with the Centaurs or the Ogres), the mulligan rule, and the 6 plan with a
   weighted second choice. Then check the policy against the current AI
   (`game_sim --players model+r+x,model+r,model+r`) and write it up as
   DESIGN.md section 6.6.
